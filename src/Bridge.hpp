#pragma once
// Ponte entre o jogo (Geode) e o núcleo (src/core). Todo acesso a membros incertos do jogo é feito
// com "if constexpr (requires ...)": se algum nome mudar numa versão do Geode, o mod AINDA COMPILA
// e apenas perde aquela função específica (em vez de dar erro).
#include <Geode/Geode.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_set>

#if __has_include(<asp/fs/std.hpp>)
#include <asp/fs/std.hpp>   // Geode v6: ponte entre asp::fs::Path (do Geode) e std::filesystem::path
#endif

#include "core/Generate.hpp"
#include "core/Learn.hpp"

using namespace geode::prelude;

namespace bridge {

// ---------------- Informações sobre IDs de objeto ----------------
inline int fallbackType(int id) {
    if (id >= 1 && id <= 7) return 0;                                              // blocos básicos
    if (id == 8 || id == 39 || id == 103 || id == 392 || ad::isSawId(id)) return 2;  // espinhos e serras
    if (id == 289 || id == 291 || id == 1743 || id == 1744) return 25;             // rampas
    return 7;                                                                      // decoração
}

template <class G = GameObject>
ad::IdInfo queryIdImpl(int id) {
    ad::IdInfo info;
    info.type = fallbackType(id);
    if (id <= 0) return info;
    if constexpr (requires { G::createWithKey(id); }) {
        G* o = G::createWithKey(id);
        if (o) {
            auto cs = o->getContentSize();
            if (cs.width > 1.f && cs.height > 1.f) { info.w = cs.width; info.h = cs.height; }
            if constexpr (requires { static_cast<int>(o->m_objectType); }) info.type = static_cast<int>(o->m_objectType);
        }
    }
    return info;
}

inline ad::IdInfo idInfo(int id) {
    static std::unordered_map<int, ad::IdInfo> cache;
    auto it = cache.find(id);
    if (it != cache.end()) return it->second;
    ad::IdInfo v = queryIdImpl<>(id);
    cache[id] = v;
    return v;
}

// ---------------- Leitura da seleção / do nível aberto ----------------
struct Scene {
    std::vector<ad::LayoutObj> layout;   // peças de layout próximas (contexto + selecionadas)
    std::vector<int> sel;                // índices (em layout) das peças selecionadas
    int selectedTotal = 0;               // total de objetos selecionados (inclui os que não são layout)
};

inline std::unordered_set<void*>& generatedSet() { static std::unordered_set<void*> s; return s; }

template <class G = GameObject>
ad::Obj toObjImpl(G* g) {
    ad::Obj o;
    if constexpr (requires { g->m_objectID; }) o.id = int(g->m_objectID);
    auto p = g->getPosition();
    o.x = p.x; o.y = p.y;
    o.rot = g->getRotation();
    o.sx = std::fabs(g->getScaleX()); o.sy = std::fabs(g->getScaleY());
    if constexpr (requires { g->m_isFlipX; g->m_isFlipY; }) { o.flipX = g->m_isFlipX; o.flipY = g->m_isFlipY; }
    return o;
}

template <class E, class L>
Scene readSceneImpl(E* ui, L* lel) {
    static void* lastLel = nullptr;
    if (lastLel != static_cast<void*>(lel)) { generatedSet().clear(); lastLel = static_cast<void*>(lel); }

    Scene S;
    std::vector<GameObject*> selected;
    CCArray* arr = nullptr;
    if constexpr (requires { ui->getSelectedObjects(); }) arr = ui->getSelectedObjects();
    else if constexpr (requires { ui->m_selectedObjects; }) arr = ui->m_selectedObjects;
    if (arr) for (unsigned i = 0; i < arr->count(); ++i)
        if (auto g = typeinfo_cast<GameObject*>(arr->objectAtIndex(i))) selected.push_back(g);
    S.selectedTotal = int(selected.size());
    if (selected.empty()) return S;

    std::unordered_set<GameObject*> selSet(selected.begin(), selected.end());
    double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
    for (auto g : selected) {
        auto p = g->getPosition();
        x0 = std::min<double>(x0, p.x); x1 = std::max<double>(x1, p.x);
        y0 = std::min<double>(y0, p.y); y1 = std::max<double>(y1, p.y);
    }
    auto consider = [&](GameObject* g, bool onlyNear) {
        if (!g || generatedSet().count(static_cast<void*>(g))) return;
        auto p = g->getPosition();
        bool isSel = selSet.count(g) > 0;
        if (onlyNear && !isSel && (p.x < x0 - 400 || p.x > x1 + 400 || p.y < y0 - 400 || p.y > y1 + 400)) return;
        ad::Obj o = toObjImpl(g);
        ad::IdInfo inf = idInfo(o.id);
        ad::Kind k = ad::Kind::Block;
        if (!ad::classify(o, inf, k)) return;
        S.layout.push_back(ad::makeLayout(o, inf, k));
        if (isSel) S.sel.push_back(int(S.layout.size()) - 1);
    };
    bool all = false;
    if constexpr (requires { lel->m_objects->count(); }) {
        auto objs = lel->m_objects;
        if (objs) {
            all = true;
            for (unsigned i = 0; i < objs->count(); ++i)
                if (auto g = typeinfo_cast<GameObject*>(objs->objectAtIndex(i))) consider(g, true);
        }
    }
    if (!all) for (auto g : selected) consider(g, false);
    return S;
}

inline Scene readScene(EditorUI* ui, LevelEditorLayer* lel) { return readSceneImpl(ui, lel); }

// ---------------- Criação dos objetos no editor ----------------
// Retorna: número de objetos criados, -1 = criou mas não sei quantos, -2 = função não disponível nesta versão.
template <class L>
int createImpl(L* lel, std::string const& text) {
    if constexpr (requires { lel->createObjectsFromString(std::string(text), true, true); }) {
        unsigned before = 0;
        if constexpr (requires { lel->m_objects->count(); }) before = lel->m_objects->count();
        lel->createObjectsFromString(std::string(text), true, true);
        if constexpr (requires { lel->m_objects->count(); }) {
            unsigned after = lel->m_objects->count();
            for (unsigned i = before; i < after; ++i) generatedSet().insert(static_cast<void*>(lel->m_objects->objectAtIndex(i)));
            return int(after - before);
        } else return -1;
    } else return -2;
}
inline int createFromString(LevelEditorLayer* lel, std::string const& text) { return createImpl(lel, text); }

// ---------------- Níveis para aprender ----------------
struct LevelSrc { std::string name; Ref<GJGameLevel> level; };

inline void addLevel(std::vector<LevelSrc>& out, GJGameLevel* lvl, std::string const& prefix) {
    if (!lvl || lvl->m_levelString.empty()) return;
    std::string nm = lvl->m_levelName.c_str();
    if (nm.empty()) nm = "(sem nome)";
    out.push_back({prefix + nm, Ref<GJGameLevel>(lvl)});
}

template <class M>
void collectLocal(M* mgr, std::vector<LevelSrc>& out) {
    if constexpr (requires { mgr->m_localLevels; }) {
        CCArray* arr = mgr->m_localLevels;
        if (arr) for (unsigned i = 0; i < arr->count(); ++i) addLevel(out, typeinfo_cast<GJGameLevel*>(arr->objectAtIndex(i)), "Meu: ");
    }
}
template <class M>
void collectOnline(M* mgr, std::vector<LevelSrc>& out) {
    if constexpr (requires { mgr->m_onlineLevels; }) {
        CCDictionary* d = mgr->m_onlineLevels;
        if (d) {
            CCArray* keys = d->allKeys();
            if (keys) for (unsigned i = 0; i < keys->count(); ++i)
                if (auto k = typeinfo_cast<CCString*>(keys->objectAtIndex(i)))
                    addLevel(out, typeinfo_cast<GJGameLevel*>(d->objectForKey(k->getCString())), "Baixado: ");
        }
    }
}

template <class L>
std::vector<LevelSrc> listLevelsImpl(L* lel) {
    std::vector<LevelSrc> out;
    if constexpr (requires { lel->m_level; }) { if (lel && lel->m_level) addLevel(out, lel->m_level, "Aberto no editor: "); }
    collectLocal(LocalLevelManager::sharedState(), out);
    collectOnline(GameLevelManager::sharedState(), out);
    return out;
}
inline std::vector<LevelSrc> listLevels(LevelEditorLayer* lel) { return listLevelsImpl(lel); }

// Descomprime o texto do nivel. Escrito como template para nao quebrar a compilacao se a assinatura mudar.
template <class Z = ZipUtils>
std::string decompressImpl(std::string const& raw) {
    if constexpr (requires { Z::decompressString(raw, false, 11); }) {
        auto dec = Z::decompressString(raw, false, 11);
        return std::string(dec.c_str());
    } else {
        return {};
    }
}

// Texto do nível (descomprimido), pronto para o núcleo.
inline std::string levelText(GJGameLevel* lvl) {
    if (!lvl) return {};
    std::string raw = lvl->m_levelString.c_str();
    if (raw.empty()) return {};
    if (raw.rfind("H4sI", 0) == 0 || raw.find(';') == std::string::npos) return decompressImpl<>(raw);
    return raw;
}

// ---------------- Estilos salvos ----------------
// O Geode v5 devolve std::filesystem::path; o v6 devolve asp::fs::Path, e o toStdPath() dele devolve um
// Result<std::filesystem::path> (nao o caminho direto). Esta funcao entende todos esses casos.
template <class P>
std::filesystem::path toStdPath(P const& p) {
    if constexpr (std::is_same_v<std::decay_t<P>, std::filesystem::path>) {
        return p;
    } else {
        if constexpr (requires { p.toStdPath(); }) {
            auto r = p.toStdPath();
            using R = decltype(r);
            if constexpr (std::is_convertible_v<R, std::filesystem::path>) {
                return std::filesystem::path(std::move(r));          // devolveu o caminho direto
            } else if constexpr (requires { r.isOk(); std::move(r).unwrap(); }) {
                if (r.isOk()) return std::filesystem::path(std::move(r).unwrap());   // devolveu Result<caminho>
            }
        }
        if constexpr (requires { std::string(p.string()); }) {
            std::string s(p.string());   // texto UTF-8 (acentos no nome de usuario do Windows)
            return std::filesystem::path(std::u8string(reinterpret_cast<char8_t const*>(s.data()), s.size()));
        } else {
            return std::filesystem::path();
        }
    }
}

inline std::filesystem::path tplDir() {
    auto d = toStdPath(Mod::get()->getSaveDir()) / "templates";
    std::error_code ec;
    std::filesystem::create_directories(d, ec);
    return d;
}
inline std::vector<ad::Template> loadTemplates() {
    std::vector<ad::Template> out = ad::builtinTemplates(), mine;
    std::error_code ec;
    for (auto const& e : std::filesystem::directory_iterator(tplDir(), ec)) {
        if (e.path().extension() != ".adtpl") continue;
        std::ifstream f(e.path(), std::ios::binary);
        std::stringstream ss; ss << f.rdbuf();
        ad::Template t;
        if (ad::parseTemplate(ss.str(), t)) mine.push_back(std::move(t));
    }
    std::sort(mine.begin(), mine.end(), [](auto const& a, auto const& b) { return a.name < b.name; });
    for (auto& t : mine) out.push_back(std::move(t));
    return out;
}
inline bool saveTemplate(ad::Template const& t) {
    std::string fn;
    for (char c : t.name) fn += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
    if (fn.empty()) fn = "estilo";
    std::ofstream f(tplDir() / (fn + ".adtpl"), std::ios::binary);
    if (!f) return false;
    f << ad::serialize(t);
    return bool(f);
}

} // namespace bridge
