#pragma once
// Pequenos ajudantes de interface (rótulos, botões, setas, campos de texto) para os pop-ups.
#include "Bridge.hpp"

class AdPopup : public Popup {
protected:
    // Coordenadas sempre medidas a partir do canto inferior esquerdo do pop-up.
    CCLabelBMFont* label(std::string const& text, float x, float y, float scale, ccColor3B col = {255, 255, 255}) {
        auto l = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        l->setScale(scale);
        l->setColor(col);
        m_mainLayer->addChildAtPosition(l, Anchor::BottomLeft, {x, y});
        return l;
    }
    CCMenuItemSpriteExtra* button(char const* text, float x, float y, float scale, SEL_MenuHandler cb) {
        auto spr = ButtonSprite::create(text);
        spr->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
        m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {x, y});
        return btn;
    }
    CCMenuItemSpriteExtra* arrow(float x, float y, bool right, SEL_MenuHandler cb, float scale = 0.5f) {
        auto spr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        spr->setScale(scale);
        if (right) spr->setFlipX(true);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
        m_buttonMenu->addChildAtPosition(btn, Anchor::BottomLeft, {x, y});
        return btn;
    }
    TextInput* input(float width, char const* placeholder, float x, float y, int maxChars, std::string const& text = "") {
        auto in = TextInput::create(width, placeholder, "chatFont.fnt");
        in->setMaxCharCount(maxChars);
        if (!text.empty()) setText(in, text);
        m_mainLayer->addChildAtPosition(in, Anchor::BottomLeft, {x, y});
        return in;
    }
    // Sempre com os 2 argumentos: no Geode v6 o 2o argumento do setString pode ser obrigatorio.
    static void setText(TextInput* in, std::string const& s) {
        if (in) in->setString(s, false);
    }
    static std::string lower(std::string s) {
        for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }
    static void alert(char const* title, std::string const& text) {
        FLAlertLayer::create(title, text.c_str(), "OK")->show();
    }
};
