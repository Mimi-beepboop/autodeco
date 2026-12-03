#pragma once
// Geometria do layout: pegadas das peças, estruturas (peças coladas) e bordas expostas.
#include "Types.hpp"

namespace ad {

struct Poly { std::vector<V2> p; V2 lo, hi; };   // polígono convexo, sentido anti-horário
struct LayoutObj { Kind kind = Kind::Block; int id = 0; Poly poly; };

inline bool isSawId(int id) {
    static const int ids[] = {88, 89, 98, 186, 187, 188, 397, 398, 399, 675, 676, 677, 678, 679,
                              680, 740, 741, 742, 1705, 1706, 1707};
    for (int i : ids) if (i == id) return true;
    return false;
}

inline Poly makePoly(std::vector<V2> pts) {
    double a = 0;
    for (size_t i = 0; i < pts.size(); ++i) a += cross(pts[i], pts[(i + 1) % pts.size()]);
    if (a < 0) std::reverse(pts.begin(), pts.end());
    Poly P; P.p = std::move(pts); P.lo = P.hi = P.p[0];
    for (auto const& q : P.p) {
        P.lo.x = std::min(P.lo.x, q.x); P.lo.y = std::min(P.lo.y, q.y);
        P.hi.x = std::max(P.hi.x, q.x); P.hi.y = std::max(P.hi.y, q.y);
    }
    return P;
}

// Decide se o objeto é uma peça de layout (bloco, rampa, espinho ou serra).
inline bool classify(Obj const& o, IdInfo const& inf, Kind& k) {
    switch (inf.type) {
        case 0: k = Kind::Block; return true;
        case 25: k = Kind::Slope; return true;
        case 2: k = isSawId(o.id) ? Kind::Saw : Kind::Spike; return true;
        default: return false;
    }
}

inline LayoutObj makeLayout(Obj const& o, IdInfo const& inf, Kind k) {
    double w = std::max(2.0, inf.w * std::fabs(o.sx)), h = std::max(2.0, inf.h * std::fabs(o.sy));
    std::vector<V2> pts;
    switch (k) {
        case Kind::Block: pts = {{-w / 2, -h / 2}, {w / 2, -h / 2}, {w / 2, h / 2}, {-w / 2, h / 2}}; break;
        case Kind::Slope: pts = {{-w / 2, -h / 2}, {w / 2, -h / 2}, {w / 2, h / 2}}; break;   // sobe para a direita
        case Kind::Spike: pts = {{-w / 2, -h / 2}, {w / 2, -h / 2}, {0, h / 2}}; break;
        case Kind::Saw: {
            double r = std::max(w, h) / 2;
            for (int i = 0; i < 16; ++i) pts.push_back({r * std::cos(2 * kPi * i / 16), r * std::sin(2 * kPi * i / 16)});
            break;
        }
    }
    for (auto& q : pts) {
        if (o.flipX) q.x = -q.x;
        if (o.flipY) q.y = -q.y;
        q = rotCW(q, o.rot) + V2{o.x, o.y};
    }
    LayoutObj L; L.kind = k; L.id = o.id; L.poly = makePoly(std::move(pts));
    return L;
}

// Ponto dentro do polígono (margin > 0 aceita pontos um pouco fora).
inline bool inside(Poly const& P, V2 q, double margin = 0) {
    if (q.x < P.lo.x - margin || q.x > P.hi.x + margin || q.y < P.lo.y - margin || q.y > P.hi.y + margin) return false;
    size_t n = P.p.size();
    for (size_t i = 0; i < n; ++i) {
        V2 a = P.p[i], b = P.p[(i + 1) % n];
        if (cross(b - a, q - a) < -margin * len(b - a)) return false;
    }
    return true;
}

inline double distSeg(V2 a, V2 b, V2 q) {
    V2 d = b - a; double l2 = dot(d, d);
    double t = l2 > 0 ? std::clamp(dot(q - a, d) / l2, 0.0, 1.0) : 0.0;
    return len(q - (a + d * t));
}

inline double distPoint(Poly const& P, V2 q) {
    if (inside(P, q)) return 0;
    double best = 1e18; size_t n = P.p.size();
    for (size_t i = 0; i < n; ++i) best = std::min(best, distSeg(P.p[i], P.p[(i + 1) % n], q));
    return best;
}

// Duas peças estão coladas (ou sobrepostas)?
inline bool touching(Poly const& A, Poly const& B, double gap = 1.5) {
    if (A.lo.x > B.hi.x + gap || A.hi.x < B.lo.x - gap || A.lo.y > B.hi.y + gap || A.hi.y < B.lo.y - gap) return false;
    auto test = [&](Poly const& X, Poly const& Y) {
        size_t n = X.p.size();
        for (size_t i = 0; i < n; ++i) {
            V2 a = X.p[i], b = X.p[(i + 1) % n];
            int steps = std::max(1, int(std::ceil(len(b - a) / 7.5)));
            for (int k = 0; k <= steps; ++k)
                if (distPoint(Y, a + (b - a) * (double(k) / steps)) <= gap) return true;
        }
        return false;
    };
    return test(A, B) || test(B, A);
}

// Grade espacial para buscas rápidas.
struct Grid {
    double cell = 60;
    std::unordered_map<int64_t, std::vector<int>> m;
    static int64_t key(int cx, int cy) { return (int64_t(cx) << 32) ^ int64_t(uint32_t(cy)); }
    void add(int i, V2 lo, V2 hi) {
        for (int cx = int(std::floor(lo.x / cell)); cx <= int(std::floor(hi.x / cell)); ++cx)
            for (int cy = int(std::floor(lo.y / cell)); cy <= int(std::floor(hi.y / cell)); ++cy)
                m[key(cx, cy)].push_back(i);
    }
    void query(V2 lo, V2 hi, std::vector<int>& out) const {
        out.clear();
        for (int cx = int(std::floor(lo.x / cell)); cx <= int(std::floor(hi.x / cell)); ++cx)
            for (int cy = int(std::floor(lo.y / cell)); cy <= int(std::floor(hi.y / cell)); ++cy) {
                auto it = m.find(key(cx, cy));
                if (it != m.end()) out.insert(out.end(), it->second.begin(), it->second.end());
            }
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
    }
};

inline Grid buildGrid(std::vector<LayoutObj> const& L, double cell = 60) {
    Grid g; g.cell = cell;
    for (size_t i = 0; i < L.size(); ++i) g.add(int(i), L[i].poly.lo, L[i].poly.hi);
    return g;
}

inline bool coveredBy(std::vector<LayoutObj> const& L, Grid const& g, V2 q, int skip, double margin = 0) {
    thread_local std::vector<int> c;
    g.query(q, q, c);
    for (int j : c) if (j != skip && inside(L[j].poly, q, margin)) return true;
    return false;
}

// ---- Estruturas: peças selecionadas que se tocam formam um grupo ----
struct Cluster { std::vector<int> members; V2 lo, hi; };

inline std::vector<Cluster> clusterize(std::vector<LayoutObj> const& L, Grid const& g, std::vector<int> const& sel) {
    std::vector<int> pos(L.size(), -1), par(sel.size());
    for (size_t i = 0; i < sel.size(); ++i) { pos[sel[i]] = int(i); par[i] = int(i); }
    auto find = [&](int x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; };
    std::vector<int> cand;
    for (size_t i = 0; i < sel.size(); ++i) {
        auto const& A = L[sel[i]].poly;
        g.query({A.lo.x - 2, A.lo.y - 2}, {A.hi.x + 2, A.hi.y + 2}, cand);
        for (int j : cand) {
            if (pos[j] < 0 || pos[j] <= int(i)) continue;
            if (find(int(i)) != find(pos[j]) && touching(A, L[j].poly)) par[find(pos[j])] = find(int(i));
        }
    }
    std::map<int, Cluster> groups;
    for (size_t i = 0; i < sel.size(); ++i) groups[find(int(i))].members.push_back(sel[i]);
    std::vector<Cluster> out;
    for (auto& kv : groups) {
        Cluster c = kv.second; c.lo = c.hi = L[c.members[0]].poly.lo;
        for (int m : c.members) {
            c.lo.x = std::min(c.lo.x, L[m].poly.lo.x); c.lo.y = std::min(c.lo.y, L[m].poly.lo.y);
            c.hi.x = std::max(c.hi.x, L[m].poly.hi.x); c.hi.y = std::max(c.hi.y, L[m].poly.hi.y);
        }
        out.push_back(std::move(c));
    }
    return out;
}

// ---- Bordas expostas (trechos de contorno que ficam livres para decorar) ----
struct Run { V2 a, b, n; double len = 0; Kind kind = Kind::Block; };

inline int roleOf(V2 n) { return n.y > 0.5 ? 0 : (n.y < -0.5 ? 1 : 2); }   // 0 = cima, 1 = baixo, 2 = lateral

inline std::vector<Run> exposedRuns(std::vector<LayoutObj> const& L, Grid const& g, std::vector<int> const& members) {
    struct Seg { V2 a, b; V2 n; double d, t0, t1; Kind kind; };
    std::map<int, std::vector<Seg>> buckets;
    for (int i : members) {
        auto const& P = L[i].poly; size_t n = P.p.size();
        for (size_t e = 0; e < n; ++e) {
            V2 a = P.p[e], b = P.p[(e + 1) % n], d = b - a; double ln = len(d);
            if (ln < 1e-6) continue;
            V2 nrm = {d.y / ln, -d.x / ln};
            int N = std::max(1, int(std::ceil(ln / 2.5)));
            int runStart = -1;
            auto flush = [&](int endK) {
                if (runStart < 0) return;
                Seg s; s.a = a + d * (double(runStart) / N); s.b = a + d * (double(endK) / N);
                s.n = nrm; s.kind = L[i].kind; s.d = dot(s.a, nrm);
                V2 tg = {nrm.y, -nrm.x}; s.t0 = dot(s.a, tg); s.t1 = dot(s.b, tg);
                if (s.t0 > s.t1) { std::swap(s.t0, s.t1); std::swap(s.a, s.b); }
                if (s.t1 - s.t0 > 1.0) buckets[int(std::llround(rad2deg(std::atan2(nrm.y, nrm.x)) * 2))].push_back(s);
                runStart = -1;
            };
            for (int k = 0; k < N; ++k) {
                V2 q = a + d * ((k + 0.5) / N) + nrm * 1.5;
                bool cov = coveredBy(L, g, q, i);
                if (!cov && runStart < 0) runStart = k;
                if (cov) flush(k);
            }
            flush(N);
        }
    }
    std::vector<Run> runs;
    for (auto& kv : buckets) {
        auto& v = kv.second;
        std::sort(v.begin(), v.end(), [](Seg const& x, Seg const& y) { return x.d < y.d; });
        for (size_t i = 0; i < v.size();) {
            size_t j = i; std::vector<Seg> grp;
            while (j < v.size() && std::fabs(v[j].d - v[i].d) < 0.75) grp.push_back(v[j++]);
            std::sort(grp.begin(), grp.end(), [](Seg const& x, Seg const& y) { return x.t0 < y.t0; });
            Seg cur = grp[0];
            auto emit = [&](Seg const& s) {
                Run r; r.a = s.a; r.b = s.b; r.n = s.n; r.len = len(s.b - s.a); r.kind = s.kind;
                if (r.len > 1.0) runs.push_back(r);
            };
            for (size_t k = 1; k < grp.size(); ++k) {
                if (grp[k].t0 <= cur.t1 + 1.0) { if (grp[k].t1 > cur.t1) { cur.t1 = grp[k].t1; cur.b = grp[k].b; } }
                else { emit(cur); cur = grp[k]; }
            }
            emit(cur);
            i = j;
        }
    }
    return runs;
}

} // namespace ad
