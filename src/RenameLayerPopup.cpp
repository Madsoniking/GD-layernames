#include "RenameLayerPopup.hpp"
#include "Storage.hpp"

using namespace geode::prelude;

RenameLayerPopup* RenameLayerPopup::create(int layer) {
    auto ret = new RenameLayerPopup();
    if (ret->init(layer)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool RenameLayerPopup::init(int layer) {
    if (!Popup::init(260.f, 120.f)) {
        return false;
    }
    m_layer = layer;
    this->setTitle(fmt::format("Layer {}", layer));

    auto ui = EditorUI::get();
    GJGameLevel* level = (ui && ui->m_editorLayer) ? ui->m_editorLayer->m_level : nullptr;

    m_input = TextInput::create(210.f, "Unnamed", "chatFont.fnt");
    m_input->setMaxCharCount(40);
    m_input->setString(layernames::getName(level, layer));
    m_mainLayer->addChildAtPosition(m_input, Anchor::Center, {0.f, 5.f});

    auto spr = ButtonSprite::create("Save", "bigFont.fnt", "GJ_button_01.png", 0.5f);
    auto btn = CCMenuItemSpriteExtra::create(
        spr, nullptr, this, menu_selector(RenameLayerPopup::onSave)
    );
    m_buttonMenu->addChildAtPosition(btn, Anchor::Center, {0.f, -35.f});

    return true;
}

void RenameLayerPopup::onSave(CCObject*) {
    auto ui = EditorUI::get();
    GJGameLevel* level = (ui && ui->m_editorLayer) ? ui->m_editorLayer->m_level : nullptr;

    // spaces around the name are removed; an empty name removes the name
    std::string name = m_input->getString();
    size_t start = name.find_first_not_of(" \t");
    size_t end = name.find_last_not_of(" \t");
    name = (start == std::string::npos) ? "" : name.substr(start, end - start + 1);

    layernames::setName(level, m_layer, name);
    this->onClose(nullptr);
}
