#pragma once
// Gerador: recebe o layout, a seleção do jogador e um estilo; devolve a decoração.
#include "Layout.hpp"
#include "Style.hpp"

namespace ad {

struct GenParams {
    uint64_t seed = 1;
    double density = 1.0;      // multiplicador da densidade do estilo
    double scale = 1.0;        // multiplicador de tamanho
    int editorLayer = 50;      // camada do editor onde tudo é colocado (50 ou mais)
    int channelBase = 940;     // slots 0..3 usam os canais de cor base..base+3
    Rgb colors[4] = {{155, 48, 255}, {255, 43, 214}, {61, 226, 255}, {255, 255, 255}};
    bool front = false;        // true = decoração na frente do gameplay
    double bpm = 0;            // > 0 liga pulsos de cor na batida
    double speed = 311.58;     // unidades/segundo (1x = 311.58)
    int maxObjects = 2500;
};

struct GenObj {
    int id = 1;
    double x = 0, y = 0, rot = 0, sx = 1, sy = 1;
    bool flipX = false, flipY = false;
    int slotMain = -1, slotDetail = -1;      // cor da paleta (para a prévia)
    int mainCh = -1, detailCh = -1;          // canal de cor final
    int zLayer = 1, zOrder = 0;
};

struct GenResult {
    std::vector<GenObj> objs;
    std::string text;          // objetos + triggers, no formato de string de nível
    int structures = 0, singles = 0, triggers = 0;
    bool truncated = false;
};

inline void kv(std::string& s, int k, double v) { s += std::to_string(k); s += ','; s += num(v); s += ','; }
inline void endObj(std::string& s) { if (!s.empty() && s.back() == ',') s.back() = ';'; }

inline std::string objectToString(GenObj const& g, GenParams const& P) {
    std::string s; kv(s, 1, g.id); kv(s, 2, g.x); kv(s, 3, g.y);
    if (g.flipX) kv(s, 4, 1);
    if (g.flipY) kv(s, 5, 1);
    if (std::fabs(g.rot) > 1e-3) kv(s, 6, g.rot);
    if (g.mainCh >= 0) kv(s, 21, g.mainCh);
    if (g.detailCh >= 0) kv(s, 22, g.detailCh);
    kv(s, 24, g.zLayer);
    if (g.zOrder != 0) kv(s, 25, g.zOrder);
    if (std::fabs(g.sx - g.sy) < 1e-4) { if (std::fabs(g.sx - 1) > 1e-4) kv(s, 32, g.sx); }
    else { kv(s, 128, g.sx); kv(s, 129, g.sy); }
    kv(s, 20, P.editorLayer);
    kv(s, 121, 1);            // NO TOUCH: o jogador nunca interage com a decoração
    endObj(s);
    return s;
}

inline GenResult generate(Template const& T, std::vector<LayoutObj> const& L, std::vector<int> const& sel, GenParams const& P) {
    GenResult R;
    if (sel.empty() || T.motifs.empty()) return R;
    Grid grid = buildGrid(L);
    auto clusters = clusterize(L, grid, sel);

    std::vector<int> pool[3];
    for (size_t i = 0; i < T.motifs.size(); ++i) pool[std::clamp(T.motifs[i].role, 0, 2)].push_back(int(i));

    std::unordered_map<int64_t, std::vector<V2>> placed;
    auto cellKey = [](V2 p, int dx, int dy) { return Grid::key(int(std::floor(p.x / 10)) + dx, int(std::floor(p.y / 10)) + dy); };
    auto tooClose = [&](V2 p) {
        for (int dx = -1; dx <= 1; ++dx) for (int dy = -1; dy <= 1; ++dy) {
            auto it = placed.find(cellKey(p, dx, dy));
            if (it != placed.end()) for (V2 q : it->second) if (len(q - p) < 3.5) return true;
        }
        return false;
    };
    static const double kindMul[4] = {1.0, 1.0, 0.5, 0.8};   // bloco, rampa, espinho, serra
    auto chOf = [&](int s) { return s < 0 ? -1 : (s >= 1000 ? s : P.channelBase + std::clamp(s, 0, 3)); };

    V2 lo = clusters[0].lo, hi = clusters[0].hi;
    for (size_t ci = 0; ci < clusters.size() && !R.truncated; ++ci) {
        auto const& C = clusters[ci];
        (C.members.size() == 1 ? R.singles : R.structures)++;
        lo.x = std::min(lo.x, C.lo.x); lo.y = std::min(lo.y, C.lo.y); hi.x = std::max(hi.x, C.hi.x); hi.y = std::max(hi.y, C.hi.y);
        Rng rng(P.seed * 1000003ULL + uint64_t(std::llabs(std::llround(C.lo.x * 7 + C.lo.y * 13))) + ci);

        // "Família" do trecho: poucos motivos escolhidos por peso => a estrutura inteira tem um tema coerente.
        std::vector<int> fam[3];
        double fbMul[3] = {1.0, 1.0, 1.0};   // se o estilo nunca decorou esse tipo de borda, decora menos
        for (int r = 0; r < 3; ++r) {
            std::vector<int> src = pool[r];
            if (src.empty()) fbMul[r] = 0.6;
            for (int q = 0; q < 3 && src.empty(); ++q) src = pool[q];
            while (fam[r].size() < 3 && !src.empty()) {
                double tot = 0; for (int m : src) tot += std::max(0.01, T.motifs[m].weight);
                double x = rng.uni() * tot; size_t k = 0;
                for (; k + 1 < src.size(); ++k) { x -= std::max(0.01, T.motifs[src[k]].weight); if (x <= 0) break; }
                fam[r].push_back(src[k]); src.erase(src.begin() + long(k));
            }
        }

        auto runs = exposedRuns(L, grid, C.members);
        std::sort(runs.begin(), runs.end(), [](Run const& a, Run const& b) { return a.a.x != b.a.x ? a.a.x < b.a.x : a.a.y < b.a.y; });
        for (auto const& run : runs) {
            if (R.truncated) break;
            if (run.len < 8) continue;
            int role = roleOf(run.n);
            auto const& F = fam[role];
            if (F.empty()) continue;
            double spacing = 30.0 / std::max(0.05, T.density * P.density * kindMul[int(run.kind)] * fbMul[role]);
            V2 tang = {run.n.y, -run.n.x};
            double theta = rad2deg(std::atan2(run.n.x, run.n.y));   // ângulo horário a partir de "cima"
            double t = 2.0 + rng.range(0, std::min(spacing * 0.5, run.len * 0.3));
            int prev = -1, cnt = 0;
            while (t < run.len - 2.0 && !R.truncated) {
                int mi = F[size_t(rng.pick(int(F.size())))];
                for (int tries = 0; tries < 4 && mi == prev && F.size() > 1; ++tries) mi = F[size_t(rng.pick(int(F.size())))];
                prev = mi; ++cnt;
                Motif const& M = T.motifs[size_t(mi)];
                double sc = P.scale * rng.range(0.9, 1.12) * ((cnt % 5 == 0 && run.len >= 60) ? 1.35 : 1.0);
                double w = M.width * sc, center = t + w / 2;
                bool last = false;
                if (center + w / 2 > run.len + 6) {
                    if (cnt == 1 && run.len >= 0.5 * w) { center = run.len / 2; last = true; } else break;
                }
                for (auto const& it : M.items) {
                    V2 p = run.a + tang * (center + it.du * sc + rng.range(-1.5, 1.5)) + run.n * (it.dv * sc);
                    if (it.dv * sc > 2 && coveredBy(L, grid, p, -1)) continue;   // nunca dentro de uma peça de layout
                    if (tooClose(p)) continue;
                    GenObj g; g.id = it.id; g.x = p.x; g.y = p.y;
                    g.rot = wrap360(it.rot + theta + rng.range(-6, 6));
                    double v = rng.range(0.92, 1.1);
                    g.sx = std::max(0.05, it.sx * sc * v); g.sy = std::max(0.05, it.sy * sc * v);
                    g.flipX = it.flipX; g.flipY = it.flipY;
                    g.slotMain = it.mainSlot; g.slotDetail = it.detailSlot;
                    g.mainCh = chOf(it.mainSlot); g.detailCh = chOf(it.detailSlot);
                    g.zLayer = P.front ? (it.zLayer >= 5 ? it.zLayer : 5) : ((it.zLayer == 0 || it.zLayer > 1) ? 1 : it.zLayer);
                    g.zOrder = it.zOrder;
                    placed[cellKey(p, 0, 0)].push_back(p);
                    R.objs.push_back(g);
                    if (int(R.objs.size()) >= P.maxObjects) { R.truncated = true; break; }
                }
                if (last) break;
                t += std::max(w + 2, spacing) * rng.range(0.85, 1.2);
            }
        }
    }

    // ---- Triggers (somente cor e pulso) ----
    bool used[4] = {false, false, false, false};
    for (auto const& g : R.objs) {
        if (g.slotMain >= 0 && g.slotMain < 4) used[g.slotMain] = true;
        if (g.slotDetail >= 0 && g.slotDetail < 4) used[g.slotDetail] = true;
    }
    double minX = lo.x, maxX = hi.x, maxY = hi.y;
    for (auto const& g : R.objs) { minX = std::min(minX, g.x); maxX = std::max(maxX, g.x); maxY = std::max(maxY, g.y); }
    std::string txt;
    for (auto const& g : R.objs) txt += objectToString(g, P);
    double tx = std::max(-15.0, minX - 300.0), ty = maxY + 60.0;
    for (int s = 0; s < 4; ++s) {
        if (!used[s]) continue;
        std::string t;
        kv(t, 1, 899); kv(t, 2, tx); kv(t, 3, ty + 30.0 * s);
        kv(t, 7, clamp255(P.colors[s].r)); kv(t, 8, clamp255(P.colors[s].g)); kv(t, 9, clamp255(P.colors[s].b));
        kv(t, 10, 0); kv(t, 23, P.channelBase + s); kv(t, 35, 1); kv(t, 17, 0); kv(t, 36, 1); kv(t, 20, P.editorLayer);
        endObj(t); txt += t; ++R.triggers;
    }
    if (P.bpm > 20 && P.bpm < 400 && used[0]) {
        double step = 60.0 / P.bpm * P.speed;
        int n = 0;
        for (double x = std::max(0.0, minX); x <= maxX && n < 300; x += step, ++n) {
            std::string t;
            kv(t, 1, 1006); kv(t, 2, x); kv(t, 3, ty + 150);
            kv(t, 7, 255); kv(t, 8, 255); kv(t, 9, 255); kv(t, 45, 0.05); kv(t, 46, 0); kv(t, 47, 0.25);
            kv(t, 48, 0); kv(t, 52, 0); kv(t, 51, P.channelBase); kv(t, 36, 1); kv(t, 20, P.editorLayer);
            endObj(t); txt += t; ++R.triggers;
        }
    }
    R.text = txt;
    return R;
}

} // namespace ad
