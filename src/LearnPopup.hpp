#pragma once
// Pop-up "Aprender estilo": importa um nível de exemplo e salva o estilo dele como template.
#include <functional>

#include "UiBase.hpp"

class LearnPopup : public AdPopup {
protected:
    LevelEditorLayer* m_lel = nullptr;
    std::vector<bridge::LevelSrc> m_all, m_list;
    int m_idx = 0;
    std::function<void(std::string const&)> m_onDone;
    CCLabelBMFont* m_name = nullptr;
    CCLabelBMFont* m_count = nullptr;
    CCLabelBMFont* m_status = nullptr;
    TextInput* m_search = nullptr;
    TextInput* m_tplName = nullptr;

    bool init(LevelEditorLayer* lel, std::function<void(std::string const&)> onDone) {
        if (!Popup::init(430.f, 270.f)) return false;
        this->setTitle("Aprender estilo de um nivel");
        m_lel = lel;
        m_onDone = std::move(onDone);
        m_all = bridge::listLevels(lel);
        m_list = m_all;

        label("O nivel de exemplo precisa estar copiado, baixado ou aberto no editor.", 215, 228, 0.3f);
        m_search = input(170.f, "Buscar pelo nome (ex: Limbo)", 130, 200, 30);
        button("Buscar", 275, 200, 0.5f, menu_selector(LearnPopup::onSearch));

        arrow(30, 160, false, menu_selector(LearnPopup::onPrev));
        arrow(400, 160, true, menu_selector(LearnPopup::onNext));
        m_name = label("", 215, 160, 0.45f);
        m_count = label("", 215, 138, 0.35f, {170, 170, 170});

        label("Nome do estilo:", 85, 108, 0.4f);
        m_tplName = input(200.f, "Nome do estilo", 270, 108, 24);
        m_status = label("", 215, 70, 0.32f, {255, 220, 120});

        button("Aprender", 135, 30, 0.6f, menu_selector(LearnPopup::onLearn));
        button("Fechar", 295, 30, 0.6f, menu_selector(LearnPopup::onCloseBtn));
        this->showCurrent();
        if (m_all.empty())
            m_status->setString("Nenhum nivel com dados encontrado.\nCopie/baixe o nivel, ou abra ele no editor.");
        return true;
    }

    void showCurrent() {
        if (m_list.empty()) {
            m_name->setString("(nenhum nivel)");
            m_count->setString("");
            return;
        }
        m_idx = std::clamp(m_idx, 0, int(m_list.size()) - 1);
        auto const& s = m_list[size_t(m_idx)];
        m_name->setString(s.name.c_str());
        m_name->limitLabelWidth(320.f, 0.45f, 0.15f);
        m_count->setString((std::to_string(m_idx + 1) + " / " + std::to_string(m_list.size())).c_str());
        std::string n = s.name;
        auto p = n.find(": ");
        if (p != std::string::npos) n = n.substr(p + 2);
        setText(m_tplName, n);
    }

    void onSearch(CCObject*) {
        std::string q = lower(std::string(m_search->getString()));
        m_list.clear();
        for (auto const& s : m_all) if (q.empty() || lower(s.name).find(q) != std::string::npos) m_list.push_back(s);
        m_idx = 0;
        m_status->setString(m_list.empty() ? "Nada encontrado com esse nome." : "");
        this->showCurrent();
    }
    void onPrev(CCObject*) { if (!m_list.empty()) { m_idx = (m_idx + int(m_list.size()) - 1) % int(m_list.size()); showCurrent(); } }
    void onNext(CCObject*) { if (!m_list.empty()) { m_idx = (m_idx + 1) % int(m_list.size()); showCurrent(); } }
    void onCloseBtn(CCObject*) { this->onClose(nullptr); }

    void onLearn(CCObject*) {
        if (m_list.empty()) { m_status->setString("Escolha um nivel primeiro."); return; }
        std::string name = std::string(m_tplName->getString());
        if (name.empty()) name = "Estilo";
        std::string txt = bridge::levelText(m_list[size_t(m_idx)].level);
        if (txt.empty()) { m_status->setString("Esse nivel nao tem dados.\nAbra/baixe ele antes."); return; }
        auto parsed = ad::parseLevel(txt);
        ad::LearnStats st;
        ad::Template T = ad::learn(parsed, [](int id) { return bridge::idInfo(id); }, name, &st);
        if (T.motifs.empty()) {
            m_status->setString(("Nao achei decoracao ao redor das pecas.\nPecas de layout: " + std::to_string(st.layout) +
                                 ", objetos de decoracao: " + std::to_string(st.deco)).c_str());
            return;
        }
        if (!bridge::saveTemplate(T)) { m_status->setString("Nao consegui salvar o estilo."); return; }
        m_status->setString(("Pronto! Aprendi " + std::to_string(T.motifs.size()) + " motivos (de " + std::to_string(st.used) +
                             " encontrados). Estilo salvo como '" + name + "'.").c_str());
        if (m_onDone) m_onDone(name);
    }

public:
    static LearnPopup* create(LevelEditorLayer* lel, std::function<void(std::string const&)> onDone) {
        auto ret = new LearnPopup();
        if (ret->init(lel, std::move(onDone))) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};
