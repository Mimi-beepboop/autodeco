#pragma once
// Modelo de "estilo" (template): motivos de decoração aprendidos + paleta + densidade.
#include <cctype>
#include <sstream>

#include "Types.hpp"

namespace ad {

// Um objeto de decoração dentro de um motivo. Coordenadas LOCAIS à borda:
// du = ao longo da borda, dv = para fora da borda, rot = relativo à direção "para fora".
// mainSlot/detailSlot: 0..3 = cor da paleta; >= 1000 = canal especial do jogo (mantido); -1 = padrão.
struct Item {
    int id = 1;
    double du = 0, dv = 0, rot = 0, sx = 1, sy = 1;
    bool flipX = false, flipY = false;
    int mainSlot = 0, detailSlot = -1, zLayer = 0, zOrder = 0;
};

struct Motif {
    int role = 0;          // 0 = borda de cima, 1 = borda de baixo, 2 = lateral
    double weight = 1;     // frequência no exemplo
    double width = 30;     // largura ocupada ao longo da borda
    std::vector<Item> items;
};

struct Template {
    std::string name = "Sem nome";
    double density = 0.8;           // motivos por 30 unidades de borda
    std::vector<Rgb> palette;       // 4 cores (slots 0..3)
    std::vector<Motif> motifs;
};

inline std::string serialize(Template const& T) {
    std::ostringstream o;
    o << "ADTPL 1\nname " << T.name << "\ndensity " << num(T.density) << "\npalette";
    for (auto const& c : T.palette) o << ' ' << c.r << ' ' << c.g << ' ' << c.b;
    o << '\n';
    for (auto const& m : T.motifs) {
        o << "motif " << m.role << ' ' << num(m.weight) << ' ' << num(m.width) << ' ' << m.items.size() << '\n';
        for (auto const& i : m.items)
            o << "i " << i.id << ' ' << num(i.du) << ' ' << num(i.dv) << ' ' << num(i.rot) << ' ' << num(i.sx) << ' '
              << num(i.sy) << ' ' << int(i.flipX) << ' ' << int(i.flipY) << ' ' << i.mainSlot << ' ' << i.detailSlot
              << ' ' << i.zLayer << ' ' << i.zOrder << '\n';
    }
    return o.str();
}

inline bool parseTemplate(std::string const& text, Template& T) {
    std::istringstream in(text); std::string line;
    if (!std::getline(in, line) || line.rfind("ADTPL", 0) != 0) return false;
    T = Template{};
    bool have = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream ls(line); std::string key; ls >> key;
        if (key == "name") { std::getline(ls, T.name); size_t p = T.name.find_first_not_of(' '); T.name = p == std::string::npos ? "Sem nome" : T.name.substr(p); }
        else if (key == "density") ls >> T.density;
        else if (key == "palette") { Rgb c; while (ls >> c.r >> c.g >> c.b) T.palette.push_back(c); }
        else if (key == "motif") { Motif m; int n = 0; ls >> m.role >> m.weight >> m.width >> n; T.motifs.push_back(m); have = true; }
        else if (key == "i" && have) {
            Item i; int fx = 0, fy = 0;
            if (ls >> i.id >> i.du >> i.dv >> i.rot >> i.sx >> i.sy >> fx >> fy >> i.mainSlot >> i.detailSlot >> i.zLayer >> i.zOrder) {
                i.flipX = fx != 0; i.flipY = fy != 0; T.motifs.back().items.push_back(i);
            }
        }
    }
    while (T.palette.size() < 4) T.palette.push_back({255, 255, 255});
    T.palette.resize(4);
    T.motifs.erase(std::remove_if(T.motifs.begin(), T.motifs.end(), [](Motif const& m) { return m.items.empty(); }), T.motifs.end());
    return !T.motifs.empty();
}

// ---------- Paletas ----------
inline Rgb hexToRgb(std::string s, bool* ok = nullptr) {
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    Rgb c; bool good = s.size() == 6;
    if (good) for (char ch : s) if (!std::isxdigit((unsigned char)ch)) good = false;
    if (good) { unsigned v = (unsigned)std::stoul(s, nullptr, 16); c = {int((v >> 16) & 255), int((v >> 8) & 255), int(v & 255)}; }
    if (ok) *ok = good;
    return c;
}
inline std::string rgbToHex(Rgb c) { char b[8]; std::snprintf(b, sizeof b, "%02X%02X%02X", clamp255(c.r), clamp255(c.g), clamp255(c.b)); return b; }

struct PalettePreset { const char* name; const char* c[4]; };
inline std::vector<PalettePreset> const& palettePresets() {
    static const std::vector<PalettePreset> v = {
        {"Neon Roxo", {"9B30FF", "FF2BD6", "3DE2FF", "FFFFFF"}}, {"Ciano Eletrico", {"00E5FF", "0091FF", "7CFFEA", "E8FDFF"}},
        {"Fogo", {"FF3B00", "FF9100", "FFD000", "FFF2C2"}}, {"Floresta", {"1B7F3B", "5CD65C", "B8F25C", "E8FFD6"}},
        {"Oceano", {"0A3D91", "1E88E5", "4DD0E1", "C8F7FF"}}, {"Por do Sol", {"FF4E50", "FC913A", "F9D423", "6A1B9A"}},
        {"Gelo", {"A5F2FF", "6EC6FF", "3B82F6", "FFFFFF"}}, {"Toxico", {"76FF03", "CCFF00", "1B5E20", "F1FFC4"}},
        {"Rosa Chiclete", {"FF4FA3", "FF8AD1", "B3359B", "FFE0F4"}}, {"Ouro", {"FFC400", "FF9800", "8D6E00", "FFF3C4"}},
        {"Sangue", {"B00020", "FF1744", "4A0010", "FFCDD2"}}, {"Noite", {"1A237E", "3949AB", "7986CB", "E8EAF6"}},
        {"Lava", {"3E0A00", "FF3D00", "FF9E00", "FFE082"}}, {"Aurora", {"00E676", "00B0FF", "D500F9", "E0FFF4"}},
        {"Cobre", {"B87333", "E29A5A", "6D3B1A", "FFE5CC"}}, {"Menta", {"3EB489", "8FFFD4", "1F7A5C", "EAFFF6"}},
        {"Cereja", {"D50057", "FF5C8D", "6A0030", "FFE0EA"}}, {"Mono Branco", {"FFFFFF", "C0C0C0", "808080", "404040"}},
        {"Preto e Vermelho", {"111111", "444444", "E53935", "FFFFFF"}}, {"Pastel", {"FFB3BA", "BAFFC9", "BAE1FF", "FFFFBA"}},
        {"Deserto", {"E0A458", "C46D3B", "7A3E1D", "FFF1D6"}}, {"Espaco", {"0B0B3B", "5E35B1", "00E5FF", "FFFFFF"}},
        {"Retro Wave", {"FF00A8", "7A00FF", "00E5FF", "FFE600"}}, {"Esmeralda", {"00C853", "009688", "69F0AE", "E0F2F1"}},
        {"Candy", {"FF6F91", "FF9671", "FFC75F", "F9F871"}}, {"Vulcao", {"212121", "D84315", "FFAB00", "FFFFFF"}},
    };
    return v;
}

inline Rgb hsv(double h, double s, double v) {
    h = std::fmod(h, 360.0); if (h < 0) h += 360.0;
    double c = v * s, x = c * (1 - std::fabs(std::fmod(h / 60.0, 2.0) - 1)), m = v - c, r = 0, g = 0, b = 0;
    if (h < 60) { r = c; g = x; } else if (h < 120) { r = x; g = c; } else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; } else if (h < 300) { r = x; b = c; } else { r = c; b = x; }
    return {clamp255(int(std::lround((r + m) * 255))), clamp255(int(std::lround((g + m) * 255))), clamp255(int(std::lround((b + m) * 255)))};
}
inline std::vector<Rgb> randomPalette(Rng& rng) {
    double h = rng.range(0, 360);
    return {hsv(h, rng.range(0.7, 0.95), 1.0), hsv(h + rng.range(25, 50), rng.range(0.6, 0.9), rng.range(0.8, 1.0)),
            hsv(h + 180 + rng.range(-25, 25), rng.range(0.55, 0.9), 1.0), hsv(h, rng.range(0.05, 0.2), 1.0)};
}

// ---------- Estilos que já vêm no mod (simples; o ideal é aprender de um nível) ----------
inline Item mk(int id, double du, double dv, double rot, double s, int main = 0, int detail = -1) {
    Item i; i.id = id; i.du = du; i.dv = dv; i.rot = rot; i.sx = i.sy = s; i.mainSlot = main; i.detailSlot = detail;
    i.zOrder = 0; return i;
}
inline void addAllRoles(Template& T, Motif m) {
    for (int r = 0; r < 3; ++r) { m.role = r; T.motifs.push_back(m); }
}
inline std::vector<Template> builtinTemplates() {
    std::vector<Template> out;
    {   // Espinhos viram cristais
        Template T; T.name = "Cristais (padrao)"; T.density = 0.9;
        for (auto h : {"9B30FF", "FF2BD6", "3DE2FF", "FFFFFF"}) T.palette.push_back(hexToRgb(h));
        addAllRoles(T, {0, 3, 34, {mk(8, -10, 5, -14, 0.45), mk(8, 0, 11, 0, 0.8), mk(8, 11, 7, 12, 0.55, 1)}});
        addAllRoles(T, {0, 2, 44, {mk(8, 0, 14, 0, 1.0), mk(8, -15, 5, -25, 0.4, 1), mk(8, 15, 5, 25, 0.4, 2)}});
        addAllRoles(T, {0, 2, 24, {mk(8, -4, 4, -8, 0.35, 2), mk(8, 5, 6, 8, 0.5)}});
        out.push_back(T);
    }
    {   // Serras viram engrenagens
        Template T; T.name = "Engrenagens (padrao)"; T.density = 0.5;
        for (auto h : {"FF9100", "FFD000", "FF3B00", "FFF2C2"}) T.palette.push_back(hexToRgb(h));
        addAllRoles(T, {0, 3, 40, {mk(89, 0, 10, 0, 0.5), mk(98, 22, 6, 0, 0.45, 1)}});
        addAllRoles(T, {0, 2, 26, {mk(98, 0, 6, 0, 0.55, 2)}});
        out.push_back(T);
    }
    {   // Blocos pequenos viram pixels
        Template T; T.name = "Pixel (padrao)"; T.density = 1.0;
        for (auto h : {"00E5FF", "FF2BD6", "FFE600", "FFFFFF"}) T.palette.push_back(hexToRgb(h));
        addAllRoles(T, {0, 3, 30, {mk(1, -8, 4, 0, 0.25), mk(1, 0, 4, 0, 0.25, 1), mk(1, 8, 4, 0, 0.25), mk(1, 0, 12, 0, 0.25, 2)}});
        addAllRoles(T, {0, 2, 22, {mk(1, -4, 4, 0, 0.25, 1), mk(1, 4, 4, 0, 0.25), mk(1, 4, 12, 0, 0.25, 2)}});
        out.push_back(T);
    }
    return out;
}

} // namespace ad
