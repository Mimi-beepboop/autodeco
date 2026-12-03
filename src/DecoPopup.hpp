#pragma once
// Pop-up principal: escolher estilo e cores, ver a prévia, gerar de novo e aplicar no editor.
#include "LearnPopup.hpp"

class DecoPopup : public AdPopup {
protected:
    static constexpr float BX = 15.f, BY = 95.f, BW = 200.f, BH = 140.f;   // caixa da prévia

    bridge::Scene m_scene;
    LevelEditorLayer* m_lel = nullptr;
    std::vector<ad::Template> m_tpls;
    int m_ti = 0;
    int m_pi = -1;                       // -1 = cores do estilo, -2 = personalizada, 0.. = paleta pronta
    uint64_t m_seed = 1;
    double m_density = 1.0, m_scale = 1.0;
    bool m_front = false;
    ad::Rng m_rng{98765};
    ad::Rgb m_cols[4];
    TextInput* m_hex[4] = {nullptr, nullptr, nullptr, nullptr};
    TextInput* m_bpm = nullptr;
    CCLabelBMFont* m_tplLabel = nullptr;
    CCLabelBMFont* m_palLabel = nullptr;
    CCLabelBMFont* m_denLabel = nullptr;
    CCLabelBMFont* m_sclLabel = nullptr;
    CCLabelBMFont* m_info = nullptr;
    CCDrawNode* m_draw = nullptr;
    ad::GenResult m_res;
    ad::GenParams m_par;

    bool init(bridge::Scene scene, LevelEditorLayer* lel) {
        if (!Popup::init(450.f, 290.f)) return false;
        this->setTitle("Auto Decorador");
        m_scene = std::move(scene);
        m_lel = lel;
        m_tpls = bridge::loadTemplates();

        m_draw = CCDrawNode::create();
        m_mainLayer->addChildAtPosition(m_draw, Anchor::BottomLeft, {0.f, 0.f});

        // estilo
        label("Estilo", 250, 262, 0.35f, {170, 170, 170});
        arrow(250, 242, false, menu_selector(DecoPopup::onTplPrev));
        arrow(430, 242, true, menu_selector(DecoPopup::onTplNext));
        m_tplLabel = label("", 340, 242, 0.4f);
        // paleta
        arrow(250, 216, false, menu_selector(DecoPopup::onPalPrev));
        arrow(430, 216, true, menu_selector(DecoPopup::onPalNext));
        m_palLabel = label("", 340, 216, 0.4f);
        button("Sortear cores", 340, 192, 0.4f, menu_selector(DecoPopup::onPalRand));
        // cores em hexadecimal (4 cores)
        static const float hx[4] = {292.f, 402.f, 292.f, 402.f}, hy[4] = {170.f, 170.f, 146.f, 146.f};
        for (int i = 0; i < 4; ++i) m_hex[i] = input(70.f, "RRGGBB", hx[i], hy[i], 7, "FFFFFF");
        // densidade e tamanho
        label("Densidade", 262, 120, 0.3f, {170, 170, 170});
        arrow(300, 120, false, menu_selector(DecoPopup::onDenMinus), 0.4f);
        arrow(430, 120, true, menu_selector(DecoPopup::onDenPlus), 0.4f);
        m_denLabel = label("100%", 365, 120, 0.4f);
        label("Tamanho", 262, 96, 0.3f, {170, 170, 170});
        arrow(300, 96, false, menu_selector(DecoPopup::onSclMinus), 0.4f);
        arrow(430, 96, true, menu_selector(DecoPopup::onSclPlus), 0.4f);
        m_sclLabel = label("100%", 365, 96, 0.4f);
        // na frente + BPM
        auto tg = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(DecoPopup::onFront), 0.55f);
        m_buttonMenu->addChildAtPosition(tg, Anchor::BottomLeft, {255.f, 70.f});
        label("Na frente", 303, 70, 0.3f);
        label("BPM", 365, 70, 0.3f);
        m_bpm = input(50.f, "0", 410, 70, 3);
        // prévia
        m_info = label("", BX + BW / 2, 82, 0.3f, {200, 200, 200});
        button("Atualizar previa", BX + BW / 2, 58, 0.4f, menu_selector(DecoPopup::onRefresh));
        // ações
        button("Gerar de novo", 70, 24, 0.45f, menu_selector(DecoPopup::onRegen));
        button("Aprender estilo", 185, 24, 0.45f, menu_selector(DecoPopup::onLearn));
        button("Aplicar", 305, 24, 0.6f, menu_selector(DecoPopup::onApply));
        button("Cancelar", 395, 24, 0.45f, menu_selector(DecoPopup::onCancel));

        for (auto& c : m_cols) c = ad::Rgb{255, 255, 255};
        this->loadTemplatePalette();
        this->updateLabels();
        this->refresh();
        return true;
    }

    // ---------- estado ----------
    void setCols(ad::Rgb const* c) {
        for (int i = 0; i < 4; ++i) { m_cols[i] = c[i]; setText(m_hex[i], ad::rgbToHex(c[i])); }
    }
    void loadTemplatePalette() {
        auto const& p = m_tpls[size_t(m_ti)].palette;
        ad::Rgb c[4];
        for (size_t i = 0; i < 4; ++i) c[i] = i < p.size() ? p[i] : ad::Rgb{255, 255, 255};
        setCols(c);
    }
    void applyPreset(int pi) {
        auto const& pr = ad::palettePresets()[size_t(pi)];
        ad::Rgb c[4];
        for (int i = 0; i < 4; ++i) c[i] = ad::hexToRgb(pr.c[i]);
        setCols(c);
    }
    void updateLabels() {
        m_tplLabel->setString(m_tpls[size_t(m_ti)].name.c_str());
        m_tplLabel->limitLabelWidth(150.f, 0.4f, 0.15f);
        std::string pn = m_pi == -1 ? "Cores do estilo" : (m_pi == -2 ? "Personalizada" : ad::palettePresets()[size_t(m_pi)].name);
        m_palLabel->setString(pn.c_str());
        m_palLabel->limitLabelWidth(150.f, 0.4f, 0.15f);
        m_denLabel->setString((std::to_string(int(std::lround(m_density * 100))) + "%").c_str());
        m_sclLabel->setString((std::to_string(int(std::lround(m_scale * 100))) + "%").c_str());
    }
    void readParams() {
        bool changed = false;
        for (int i = 0; i < 4; ++i) {
            bool ok = false;
            ad::Rgb c = ad::hexToRgb(std::string(m_hex[i]->getString()), &ok);
            if (!ok) { setText(m_hex[i], ad::rgbToHex(m_cols[i])); continue; }
            if (c.r != m_cols[i].r || c.g != m_cols[i].g || c.b != m_cols[i].b) { m_cols[i] = c; changed = true; }
        }
        if (changed && m_pi != -2) { m_pi = -2; this->updateLabels(); }
        m_par = ad::GenParams{};
        m_par.seed = m_seed; m_par.density = m_density; m_par.scale = m_scale; m_par.front = m_front;
        for (int i = 0; i < 4; ++i) m_par.colors[i] = m_cols[i];
        std::string b = std::string(m_bpm->getString());
        m_par.bpm = b.empty() ? 0.0 : std::atof(b.c_str());
    }
    void refresh() {
        this->readParams();
        m_res = ad::generate(m_tpls[size_t(m_ti)], m_scene.layout, m_scene.sel, m_par);
        std::string s = std::to_string(m_res.structures) + " estrutura(s), " + std::to_string(m_res.singles) + " isolada(s)\n" +
                        std::to_string(m_res.objs.size()) + " objetos" + (m_res.truncated ? " (limite)" : "");
        m_info->setString(s.c_str());
        this->drawPreview();
    }

    // ---------- prévia esquemática ----------
    void drawPreview() {
        auto c4 = [](double r, double g, double b, double a) { return ccColor4F{float(r), float(g), float(b), float(a)}; };
        auto poly = [&](std::vector<CCPoint>& pts, ccColor4F fill, ccColor4F border, float bw) {
            m_draw->drawPolygon(pts.data(), static_cast<unsigned>(pts.size()), fill, bw, border);
        };
        m_draw->clear();
        std::vector<CCPoint> fr = {{BX, BY}, {BX + BW, BY}, {BX + BW, BY + BH}, {BX, BY + BH}};
        poly(fr, c4(0.04, 0.04, 0.09, 1), c4(0.45, 0.45, 0.6, 1), 1.f);
        // quadradinhos das cores
        static const float sx[4] = {248.f, 358.f, 248.f, 358.f}, sy[4] = {170.f, 170.f, 146.f, 146.f};
        for (int i = 0; i < 4; ++i) {
            std::vector<CCPoint> q = {{sx[i] - 7, sy[i] - 7}, {sx[i] + 7, sy[i] - 7}, {sx[i] + 7, sy[i] + 7}, {sx[i] - 7, sy[i] + 7}};
            poly(q, c4(m_cols[i].r / 255.0, m_cols[i].g / 255.0, m_cols[i].b / 255.0, 1), c4(1, 1, 1, 1), 1.f);
        }
        if (m_scene.sel.empty()) return;

        double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
        auto grow = [&](double x, double y) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); };
        for (int i : m_scene.sel) { auto const& P = m_scene.layout[size_t(i)].poly; grow(P.lo.x, P.lo.y); grow(P.hi.x, P.hi.y); }
        for (auto const& g : m_res.objs) { grow(g.x - 8, g.y - 8); grow(g.x + 8, g.y + 8); }
        double w = std::max(1.0, x1 - x0), h = std::max(1.0, y1 - y0);
        double s = std::min((BW - 12.0) / w, (BH - 12.0) / h), cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        auto T = [&](double x, double y) { return CCPoint(float(BX + BW / 2 + (x - cx) * s), float(BY + BH / 2 + (y - cy) * s)); };
        std::vector<char> isSel(m_scene.layout.size(), 0);
        for (int i : m_scene.sel) isSel[size_t(i)] = 1;
        auto drawLayout = [&](size_t i, ccColor4F fill, ccColor4F border) {
            std::vector<CCPoint> pts;
            for (auto const& v : m_scene.layout[i].poly.p) pts.push_back(T(v.x, v.y));
            poly(pts, fill, border, 0.6f);
        };
        for (size_t i = 0; i < m_scene.layout.size(); ++i) {      // peças ao redor (contexto)
            auto const& P = m_scene.layout[i].poly;
            if (isSel[i] || P.lo.x < x0 || P.hi.x > x1 || P.lo.y < y0 || P.hi.y > y1) continue;
            drawLayout(i, c4(0.12, 0.12, 0.16, 1), c4(0.25, 0.25, 0.3, 1));
        }
        for (int i : m_scene.sel) drawLayout(size_t(i), c4(0.4, 0.4, 0.48, 1), c4(0.75, 0.75, 0.85, 1));
        for (auto const& g : m_res.objs) {                          // decoração gerada
            auto inf = bridge::idInfo(g.id);
            double ww = std::max(1.5 / s, inf.w * g.sx), hh = std::max(1.5 / s, inf.h * g.sy);
            ad::Rgb cc = (g.slotMain >= 0 && g.slotMain < 4) ? m_cols[g.slotMain] : ad::Rgb{200, 200, 200};
            std::vector<CCPoint> pts;
            for (auto lv : {ad::V2{-ww / 2, -hh / 2}, ad::V2{ww / 2, -hh / 2}, ad::V2{ww / 2, hh / 2}, ad::V2{-ww / 2, hh / 2}}) {
                ad::V2 r = ad::rotCW(lv, g.rot);
                pts.push_back(T(g.x + r.x, g.y + r.y));
            }
            poly(pts, c4(cc.r / 510.0, cc.g / 510.0, cc.b / 510.0, 0.9), c4(cc.r / 255.0, cc.g / 255.0, cc.b / 255.0, 1), 0.6f);
        }
    }

    // ---------- botões ----------
    void onTplPrev(CCObject*) { m_ti = (m_ti + int(m_tpls.size()) - 1) % int(m_tpls.size()); this->afterTemplateChange(); }
    void onTplNext(CCObject*) { m_ti = (m_ti + 1) % int(m_tpls.size()); this->afterTemplateChange(); }
    void afterTemplateChange() {
        if (m_pi == -1) this->loadTemplatePalette();
        this->updateLabels();
        this->refresh();
    }
    void setPalette(int pi) {
        m_pi = pi;
        if (pi == -1) this->loadTemplatePalette(); else if (pi >= 0) this->applyPreset(pi);
        this->updateLabels();
        this->refresh();
    }
    void onPalPrev(CCObject*) {
        int n = int(ad::palettePresets().size()), p = m_pi < -1 ? -1 : m_pi;
        this->setPalette(p <= -1 ? n - 1 : p - 1);
    }
    void onPalNext(CCObject*) {
        int n = int(ad::palettePresets().size()), p = m_pi < -1 ? -1 : m_pi;
        this->setPalette(p + 1 >= n ? -1 : p + 1);
    }
    void onPalRand(CCObject*) {
        auto v = ad::randomPalette(m_rng);
        this->setCols(v.data());
        m_pi = -2;
        this->updateLabels();
        this->refresh();
    }
    void onDenMinus(CCObject*) { m_density = std::max(0.25, m_density / 1.25); this->updateLabels(); this->refresh(); }
    void onDenPlus(CCObject*) { m_density = std::min(3.0, m_density * 1.25); this->updateLabels(); this->refresh(); }
    void onSclMinus(CCObject*) { m_scale = std::max(0.4, m_scale - 0.1); this->updateLabels(); this->refresh(); }
    void onSclPlus(CCObject*) { m_scale = std::min(2.5, m_scale + 0.1); this->updateLabels(); this->refresh(); }
    void onFront(CCObject*) { m_front = !m_front; }
    void onRefresh(CCObject*) { this->refresh(); }
    void onRegen(CCObject*) { ++m_seed; this->refresh(); }
    void onCancel(CCObject*) { this->onClose(nullptr); }

    void onLearn(CCObject*) {
        LearnPopup::create(m_lel, [this](std::string const& name) { this->onLearned(name); })->show();
    }
    void onLearned(std::string const& name) {
        m_tpls = bridge::loadTemplates();
        for (int i = int(m_tpls.size()) - 1; i >= 0; --i)
            if (m_tpls[size_t(i)].name == name) { m_ti = i; break; }
        m_pi = -1;
        this->loadTemplatePalette();
        this->updateLabels();
        this->refresh();
    }

    void onApply(CCObject*) {
        this->refresh();
        if (m_res.objs.empty()) {
            alert("Auto Decorador", "Nao deu para decorar essa selecao com esse estilo.\nTente outro estilo ou aumente a densidade.");
            return;
        }
        int n = bridge::createFromString(m_lel, m_res.text);
        if (n == -2) {
            alert("Auto Decorador", "Esta versao do Geode/GD nao tem a funcao que o mod usa para criar objetos.\nAtualize o Geode ou avise quem fez o mod.");
            return;
        }
        std::string msg = "Criei " + std::to_string(m_res.objs.size()) + " objetos de decoracao na camada " +
                          std::to_string(m_par.editorLayer) + " do editor, todos com No Touch (sem colisao).\n" +
                          "Cores nos canais " + std::to_string(m_par.channelBase) + " a " + std::to_string(m_par.channelBase + 3) +
                          ", definidas por Color Triggers antes da estrutura. Teste o nivel (Play) para ver as cores.\n" +
                          "Para apagar: mostre so a camada " + std::to_string(m_par.editorLayer) + ", selecione tudo e delete.";
        this->onClose(nullptr);
        alert("Auto Decorador", msg);
    }

public:
    static DecoPopup* create(bridge::Scene scene, LevelEditorLayer* lel) {
        auto ret = new DecoPopup();
        if (ret->init(std::move(scene), lel)) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};
