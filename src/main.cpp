// Auto Decorador - ponto de entrada do mod (Geode v5).
#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include "DecoPopup.hpp"

using namespace geode::prelude;

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;

        // Botão "Deco" no lado esquerdo do editor.
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto spr = ButtonSprite::create("Deco");
        spr->setScale(0.55f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecoEditorUI::onAutoDeco));
        btn->setPosition({40.f, win.height * 0.58f});
        menu->addChild(btn);
        this->addChild(menu, 100);
        return true;
    }

    void onAutoDeco(CCObject*) {
        auto scene = bridge::readScene(this, m_editorLayer);
        if (scene.selectedTotal == 0) {
            FLAlertLayer::create("Auto Decorador",
                                 "Primeiro SELECIONE (ferramenta Select) o bloco, rampa, espinho ou serra - ou a estrutura inteira - que voce quer decorar.",
                                 "OK")->show();
            return;
        }
        if (scene.sel.empty()) {
            FLAlertLayer::create("Auto Decorador",
                                 "Nenhum dos objetos selecionados e um bloco, rampa, espinho ou serra. Selecione pecas do layout.",
                                 "OK")->show();
            return;
        }
        if (auto popup = DecoPopup::create(std::move(scene), m_editorLayer)) popup->show();
    }
};
