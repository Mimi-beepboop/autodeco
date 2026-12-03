#pragma once
// Tipos básicos do núcleo. Este código NÃO depende do Geode: pode ser testado fora do jogo.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ad {

constexpr double kPi = 3.14159265358979323846;

struct V2 { double x = 0, y = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, double k) { return {a.x * k, a.y * k}; }
inline double dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline double cross(V2 a, V2 b) { return a.x * b.y - a.y * b.x; }
inline double len(V2 a) { return std::sqrt(dot(a, a)); }
inline double deg2rad(double d) { return d * kPi / 180.0; }
inline double rad2deg(double r) { return r * 180.0 / kPi; }
inline double wrap360(double a) { a = std::fmod(a, 360.0); return a < 0 ? a + 360.0 : a; }
// Rotação HORÁRIA (convenção do Geometry Dash) de um vetor.
inline V2 rotCW(V2 v, double deg) {
    double r = deg2rad(deg), c = std::cos(r), s = std::sin(r);
    return {v.x * c + v.y * s, -v.x * s + v.y * c};
}

struct Rgb { int r = 255, g = 255, b = 255; };
inline int clamp255(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

// Tipos de peça de LAYOUT que o mod decora (os do desenho que você enviou).
enum class Kind { Block, Slope, Spike, Saw };

// Informação de um ID de objeto, fornecida pelo jogo (GameObjectType e tamanho do sprite).
// type: 0 = sólido, 2 = perigo (espinho/serra), 25 = rampa, 7 = decoração.
struct IdInfo { int type = 7; double w = 30, h = 30; };

// Um objeto do nível (lido da string do nível ou do editor).
struct Obj {
    int id = 0;
    double x = 0, y = 0, rot = 0, sx = 1, sy = 1;
    bool flipX = false, flipY = false, noTouch = false;
    int zLayer = 0, zOrder = 0;
    int mainCh = -1, detailCh = -1;   // canais de cor (chaves 21 e 22); -1 = padrão
};

// Gerador pseudoaleatório determinístico (mesma semente = mesmo resultado em qualquer PC).
struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed = 1) : s(seed * 0x9E3779B97F4A7C15ULL + 0x1234567ULL) {}
    uint64_t next() {
        uint64_t z = (s += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    double uni() { return (next() >> 11) * (1.0 / 9007199254740992.0); }
    double range(double a, double b) { return a + (b - a) * uni(); }
    int pick(int n) { return n <= 1 ? 0 : int(next() % uint64_t(n)); }
};

inline std::string num(double v) {
    char buf[40];
    if (std::fabs(v - std::round(v)) < 1e-6) std::snprintf(buf, sizeof buf, "%lld", (long long)std::llround(v));
    else {
        std::snprintf(buf, sizeof buf, "%.3f", v);
        std::string s = buf;
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
        return s;
    }
    return buf;
}

} // namespace ad
