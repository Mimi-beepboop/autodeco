#pragma once
// Aprendizado de estilo: lê um nível (string do nível), separa layout de decoração e extrai motivos.
#include <cstdlib>
#include <functional>
#include <numeric>
#include <string_view>

#include "Layout.hpp"
#include "Style.hpp"

namespace ad {

struct ParsedLevel { std::vector<Obj> objs; std::map<int, Rgb> chColor; };

inline std::vector<std::string_view> splitSv(std::string_view s, char sep) {
    std::vector<std::string_view> out; size_t st = 0;
    for (size_t i = 0; i <= s.size(); ++i)
        if (i == s.size() || s[i] == sep) { out.push_back(s.substr(st, i - st)); st = i + 1; }
    return out;
}
inline double toD(std::string_view v) {
    char b[48]; size_t n = std::min(v.size(), sizeof b - 1);
    for (size_t i = 0; i < n; ++i) b[i] = v[i];
    b[n] = 0; return std::strtod(b, nullptr);
}
inline int toI(std::string_view v) { return int(std::lround(toD(v))); }

inline ParsedLevel parseLevel(std::string const& s) {
    ParsedLevel R;
    auto segs = splitSv(s, ';');
    if (segs.empty()) return R;
    size_t first = 0;
    if (!segs[0].empty() && segs[0][0] == 'k') {           // cabeçalho do nível
        first = 1;
        size_t p = segs[0].find("kS38,");
        if (p != std::string_view::npos) {
            size_t st = p + 5, en = segs[0].find(',', st);
            for (auto ch : splitSv(segs[0].substr(st, en == std::string_view::npos ? en : en - st), '|')) {
                auto f = splitSv(ch, '_'); std::map<int, int> m;
                for (size_t i = 0; i + 1 < f.size(); i += 2) m[toI(f[i])] = toI(f[i + 1]);
                if (m.count(6)) R.chColor[m[6]] = {clamp255(m[1]), clamp255(m[2]), clamp255(m[3])};
            }
        }
    }
    std::map<std::pair<int, int>, int> trigCount;     // (canal, cor) -> quantas vezes um color trigger usou
    for (size_t si = first; si < segs.size(); ++si) {
        auto f = splitSv(segs[si], ',');
        if (f.size() < 4) continue;
        Obj o; double su = 1, sx = 1, sy = 1; bool hx = false, hy = false; int tr = 0, tg = 0, tb = 0, target = 0;
        for (size_t i = 0; i + 1 < f.size(); i += 2) {
            int k = toI(f[i]); auto v = f[i + 1];
            switch (k) {
                case 1: o.id = toI(v); break;
                case 2: o.x = toD(v); break;
                case 3: o.y = toD(v); break;
                case 4: o.flipX = toI(v) != 0; break;
                case 5: o.flipY = toI(v) != 0; break;
                case 6: o.rot = toD(v); break;
                case 7: tr = toI(v); break;
                case 8: tg = toI(v); break;
                case 9: tb = toI(v); break;
                case 21: o.mainCh = toI(v); break;
                case 22: o.detailCh = toI(v); break;
                case 23: target = toI(v); break;
                case 24: o.zLayer = toI(v); break;
                case 25: o.zOrder = toI(v); break;
                case 32: su = toD(v); break;
                case 121: o.noTouch = toI(v) != 0; break;
                case 128: sx = toD(v); hx = true; break;
                case 129: sy = toD(v); hy = true; break;
                default: break;
            }
        }
        o.sx = hx ? sx : su; o.sy = hy ? sy : su;
        if (o.id == 899 && target > 0) { trigCount[{target, (clamp255(tr) << 16) | (clamp255(tg) << 8) | clamp255(tb)}]++; continue; }
        if (o.id > 0) R.objs.push_back(o);
    }
    std::map<int, int> best;
    for (auto const& kv : trigCount) {
        int ch = kv.first.first;
        if (!best.count(ch) || kv.second > trigCount[{ch, best[ch]}]) best[ch] = kv.first.second;
    }
    for (auto const& kv : best) R.chColor[kv.first] = {(kv.second >> 16) & 255, (kv.second >> 8) & 255, kv.second & 255};
    return R;
}

struct LearnStats { int layout = 0, deco = 0, used = 0, motifs = 0; };

inline Template learn(ParsedLevel const& PL, std::function<IdInfo(int)> const& info, std::string const& name, LearnStats* st = nullptr) {
    Template T; T.name = name;
    for (auto h : {"9B30FF", "FF2BD6", "3DE2FF", "FFFFFF"}) T.palette.push_back(hexToRgb(h));

    std::unordered_map<int, IdInfo> cache;
    auto I = [&](int id) -> IdInfo const& {
        auto it = cache.find(id);
        if (it == cache.end()) it = cache.emplace(id, info(id)).first;
        return it->second;
    };
    std::vector<LayoutObj> lay; std::vector<Obj const*> deco;
    for (size_t k = 0; k < PL.objs.size() && k < 90000; ++k) {
        Obj const& o = PL.objs[k]; IdInfo const& inf = I(o.id); Kind kind;
        bool solid = classify(o, inf, kind);
        if (solid && !o.noTouch && (o.zLayer == 0 || o.zLayer >= 3)) { if (lay.size() < 40000) lay.push_back(makeLayout(o, inf, kind)); }
        else if (inf.type == 7 || solid) deco.push_back(&o);
    }
    if (st) { st->layout = int(lay.size()); st->deco = int(deco.size()); }
    if (lay.empty() || deco.empty()) return T;

    Grid grid = buildGrid(lay);
    std::vector<int> all(lay.size()); std::iota(all.begin(), all.end(), 0);
    auto runs = exposedRuns(lay, grid, all);

    // índice espacial das bordas (células de 90 unidades)
    const double CS = 90;
    std::unordered_map<int64_t, std::vector<int>> rg;
    for (size_t i = 0; i < runs.size(); ++i) {
        int steps = std::max(1, int(std::ceil(runs[i].len / 45.0)));
        int64_t lastKey = INT64_MIN;
        for (int k = 0; k <= steps; ++k) {
            V2 p = runs[i].a + (runs[i].b - runs[i].a) * (double(k) / steps);
            int64_t key = Grid::key(int(std::floor(p.x / CS)), int(std::floor(p.y / CS)));
            if (key != lastKey) { auto& v = rg[key]; if (v.empty() || v.back() != int(i)) v.push_back(int(i)); lastKey = key; }
        }
    }

    struct Ent { double s, v; Obj const* o; };
    std::map<int, std::vector<Ent>> byRun;
    std::vector<int> seen(runs.size(), -1);
    size_t stride = std::max<size_t>(1, deco.size() / 9000);
    for (size_t di = 0; di < deco.size(); di += stride) {
        Obj const& o = *deco[di]; V2 p = {o.x, o.y};
        int best = -1; double bd = 80.0;
        int cx = int(std::floor(p.x / CS)), cy = int(std::floor(p.y / CS));
        for (int dx = -1; dx <= 1; ++dx) for (int dy = -1; dy <= 1; ++dy) {
            auto it = rg.find(Grid::key(cx + dx, cy + dy));
            if (it == rg.end()) continue;
            for (int ri : it->second) {
                if (seen[size_t(ri)] == int(di)) continue;
                seen[size_t(ri)] = int(di);
                double d = distSeg(runs[size_t(ri)].a, runs[size_t(ri)].b, p);
                if (d < bd) { bd = d; best = ri; }
            }
        }
        if (best < 0) continue;
        Run const& r = runs[size_t(best)];
        V2 tg = {r.n.y, -r.n.x};
        double v = dot(p - r.a, r.n);
        if (v < -12) continue;
        byRun[best].push_back({dot(p - r.a, tg), v, &o});
    }

    struct RawItem { Item it; int rawMain, rawDetail; };
    struct RawMotif { int role; double width; std::vector<RawItem> items; };
    std::vector<RawMotif> raw;
    std::map<int, int> chCount;
    double usedLen = 0;
    for (auto& kv : byRun) {
        Run const& r = runs[size_t(kv.first)];
        auto& v = kv.second;
        std::sort(v.begin(), v.end(), [](Ent const& a, Ent const& b) { return a.s < b.s; });
        double theta = rad2deg(std::atan2(r.n.x, r.n.y));
        size_t before = raw.size();
        for (size_t i = 0; i < v.size();) {
            size_t j = i + 1;
            while (j < v.size() && v[j].s - v[j - 1].s <= 20 && j - i < 10) ++j;
            double mean = 0; for (size_t k = i; k < j; ++k) mean += v[k].s; mean /= double(j - i);
            RawMotif m; m.role = roleOf(r.n); double mn = 1e9, mx = -1e9;
            for (size_t k = i; k < j; ++k) {
                Obj const& o = *v[k].o; IdInfo const& inf = I(o.id);
                RawItem ri; ri.it.id = o.id; ri.it.du = v[k].s - mean; ri.it.dv = v[k].v;
                double rr = wrap360(o.rot - theta); ri.it.rot = rr > 180 ? rr - 360 : rr;
                ri.it.sx = o.sx; ri.it.sy = o.sy; ri.it.flipX = o.flipX; ri.it.flipY = o.flipY;
                ri.it.zLayer = o.zLayer; ri.it.zOrder = std::clamp(o.zOrder, -30, 30);
                ri.rawMain = o.mainCh; ri.rawDetail = o.detailCh;
                double half = std::max(inf.w * std::fabs(o.sx), inf.h * std::fabs(o.sy)) / 2;
                mn = std::min(mn, ri.it.du - half); mx = std::max(mx, ri.it.du + half);
                if (o.mainCh > 0 && o.mainCh < 1000) chCount[o.mainCh]++;
                if (o.detailCh > 0 && o.detailCh < 1000) chCount[o.detailCh]++;
                m.items.push_back(ri);
            }
            m.width = std::clamp(mx - mn, 16.0, 140.0);
            raw.push_back(std::move(m));
            i = j;
        }
        if (raw.size() > before) usedLen += r.len;
    }
    if (raw.empty()) return T;

    // canais mais usados viram os 4 "slots" de cor da paleta
    std::vector<std::pair<int, int>> rank(chCount.begin(), chCount.end());
    std::sort(rank.begin(), rank.end(), [](auto const& a, auto const& b) { return a.second != b.second ? a.second > b.second : a.first < b.first; });
    std::map<int, int> slotOf;
    for (size_t i = 0; i < rank.size(); ++i) slotOf[rank[i].first] = int(i % 4);
    for (size_t i = 0; i < rank.size() && i < 4; ++i) {
        auto it = PL.chColor.find(rank[i].first);
        if (it != PL.chColor.end()) T.palette[i] = it->second;
    }
    auto slot = [&](int ch, bool isMain) {
        if (ch >= 1000) return ch;
        if (ch > 0) return slotOf[ch];
        return isMain ? 0 : -1;
    };

    // agrupa motivos iguais e calcula pesos
    std::map<std::string, size_t> sig; std::vector<Motif> motifs;
    for (auto& rm : raw) {
        Motif m; m.role = rm.role; m.width = rm.width; std::string key = std::to_string(rm.role);
        for (auto& ri : rm.items) {
            ri.it.mainSlot = slot(ri.rawMain, true); ri.it.detailSlot = slot(ri.rawDetail, false);
            m.items.push_back(ri.it);
            key += "|" + std::to_string(ri.it.id) + ":" + std::to_string(int(std::lround(ri.it.du / 6))) + ":" +
                   std::to_string(int(std::lround(ri.it.dv / 6))) + ":" + std::to_string(int(std::lround(ri.it.rot / 15)));
        }
        auto f = sig.find(key);
        if (f == sig.end()) { m.weight = 1; sig[key] = motifs.size(); motifs.push_back(std::move(m)); }
        else motifs[f->second].weight += 1;
    }
    double totalMotifs = 0; for (auto& m : motifs) totalMotifs += m.weight;
    std::stable_sort(motifs.begin(), motifs.end(), [](Motif const& a, Motif const& b) { return a.weight > b.weight; });
    if (motifs.size() > 60) motifs.resize(60);
    T.motifs = std::move(motifs);
    T.density = std::clamp(totalMotifs / std::max(1.0, usedLen / 30.0), 0.15, 3.0);
    if (st) { st->used = int(totalMotifs); st->motifs = int(T.motifs.size()); }
    return T;
}

} // namespace ad
