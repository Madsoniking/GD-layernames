#include "LayerNamesPopup.hpp"
#include "Storage.hpp"

#include <algorithm>
#include <cctype>

using namespace geode::prelude;

namespace {
    constexpr int MAX_LAYER = 9999;
    // size of the Go / Edit buttons in the list rows (rows are 27 units apart)
    constexpr float ROW_BTN_SCALE = 0.6f;

    std::string lowerAscii(std::string s) {
        // only ASCII letters are lowered, UTF-8 bytes are kept untouched
        for (auto& c : s) {
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        }
        return s;
    }

    std::string trim(std::string const& s) {
        size_t start = 0;
        size_t end = s.size();
        while (start < end && std::isspace(static_cast<unsigned char>(s[start]))) start++;
        while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) end--;
        return s.substr(start, end - start);
    }

    CCMenuItemSpriteExtra* makeTextButton(
        char const* text, float scale, CCObject* target, SEL_MenuHandler selector,
        float buttonScale = 1.f
    ) {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_01.png", scale);
        spr->setScale(buttonScale);
        return CCMenuItemSpriteExtra::create(spr, nullptr, target, selector);
    }
}

LayerNamesPopup* LayerNamesPopup::create() {
    auto ret = new LayerNamesPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

GJGameLevel* LayerNamesPopup::getLevel() {
    auto ui = EditorUI::get();
    if (ui && ui->m_editorLayer) {
        return ui->m_editorLayer->m_level;
    }
    return nullptr;
}

int LayerNamesPopup::getCurrentLayer() {
    auto ui = EditorUI::get();
    if (ui && ui->m_editorLayer) {
        return ui->m_editorLayer->m_currentLayer;
    }
    return -1;
}

int LayerNamesPopup::typedLayer() {
    auto text = trim(m_layerInput->getString());
    if (text.empty()) {
        return getCurrentLayer();
    }
    try {
        return std::clamp(std::stoi(text), 0, MAX_LAYER);
    } catch (...) {
        return getCurrentLayer();
    }
}

bool LayerNamesPopup::init() {
    if (!Popup::init(380.f, 290.f)) {
        return false;
    }
    this->setTitle("Layer Names");

    auto current = this->getCurrentLayer();

    // --- Row 1: layer number, name, Set, Go ---
    m_layerInput = TextInput::create(50.f, "Layer");
    m_layerInput->setCommonFilter(CommonFilter::Uint);
    m_layerInput->setMaxCharCount(4);
    if (current >= 0) {
        m_layerInput->setString(std::to_string(current));
    }
    m_mainLayer->addChildAtPosition(m_layerInput, Anchor::Center, {-150.f, 95.f});

    m_nameInput = TextInput::create(150.f, "Layer name", "chatFont.fnt");
    m_nameInput->setMaxCharCount(40);
    if (current >= 0) {
        m_nameInput->setString(layernames::getName(this->getLevel(), current));
    }
    m_mainLayer->addChildAtPosition(m_nameInput, Anchor::Center, {-35.f, 95.f});

    auto setBtn = makeTextButton("Set", 0.4f, this, menu_selector(LayerNamesPopup::onSet));
    m_buttonMenu->addChildAtPosition(setBtn, Anchor::Center, {90.f, 95.f});

    auto goBtn = makeTextButton("Go", 0.4f, this, menu_selector(LayerNamesPopup::onGoTyped));
    m_buttonMenu->addChildAtPosition(goBtn, Anchor::Center, {132.f, 95.f});

    // --- Row 2: search ---
    m_searchInput = TextInput::create(300.f, "Search by name or number", "chatFont.fnt");
    m_searchInput->setCallback([this](std::string const& value) {
        m_filter = value;
        m_page = 0;
        this->rebuild();
    });
    m_mainLayer->addChildAtPosition(m_searchInput, Anchor::Center, {-30.f, 62.f});

    // --- Pager ---
    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    prevSpr->setScale(0.6f);
    auto prevBtn = CCMenuItemSpriteExtra::create(
        prevSpr, nullptr, this, menu_selector(LayerNamesPopup::onPrevPage)
    );
    m_buttonMenu->addChildAtPosition(prevBtn, Anchor::Center, {-90.f, -128.f});

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setScale(0.6f);
    nextSpr->setFlipX(true);
    auto nextBtn = CCMenuItemSpriteExtra::create(
        nextSpr, nullptr, this, menu_selector(LayerNamesPopup::onNextPage)
    );
    m_buttonMenu->addChildAtPosition(nextBtn, Anchor::Center, {90.f, -128.f});

    m_pageLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_pageLabel->setScale(0.5f);
    m_mainLayer->addChildAtPosition(m_pageLabel, Anchor::Center, {0.f, -128.f});

    this->rebuild();
    return true;
}

void LayerNamesPopup::rebuild() {
    for (auto node : m_rowNodes) {
        node->removeFromParent();
    }
    m_rowNodes.clear();

    auto level = this->getLevel();
    auto current = this->getCurrentLayer();
    auto all = layernames::getAll(level);

    // filter
    std::vector<std::pair<int, std::string>> items;
    auto filter = lowerAscii(trim(m_filter));
    for (auto const& [layer, name] : all) {
        if (!filter.empty()) {
            bool inName = lowerAscii(name).find(filter) != std::string::npos;
            bool inNumber = std::to_string(layer).find(filter) != std::string::npos;
            if (!inName && !inNumber) continue;
        }
        items.emplace_back(layer, name);
    }

    int total = static_cast<int>(items.size());
    int pages = std::max(1, (total + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
    m_page = std::clamp(m_page, 0, pages - 1);

    if (total == 0) {
        auto text = all.empty() ? "No named layers yet" : "Nothing found";
        auto label = CCLabelBMFont::create(text, "chatFont.fnt");
        label->setScale(0.8f);
        label->setOpacity(160);
        m_mainLayer->addChildAtPosition(label, Anchor::Center, {0.f, 5.f});
        m_rowNodes.push_back(label);
    }

    for (int i = 0; i < ROWS_PER_PAGE; i++) {
        int index = m_page * ROWS_PER_PAGE + i;
        if (index >= total) break;

        int layer = items[index].first;
        auto const& name = items[index].second;
        float y = 30.f - static_cast<float>(i) * 27.f;

        auto label = CCLabelBMFont::create(fmt::format("{}: {}", layer, name).c_str(), "chatFont.fnt");
        label->limitLabelWidth(215.f, 0.7f, 0.2f);
        if (layer == current) {
            label->setColor({255, 220, 90});
        }
        m_mainLayer->addChildAtPosition(label, Anchor::Center, {-175.f, y}, {0.f, 0.5f});
        m_rowNodes.push_back(label);

        auto goBtn = makeTextButton("Go", 0.35f, this, menu_selector(LayerNamesPopup::onRowGo), ROW_BTN_SCALE);
        goBtn->setTag(layer);
        m_buttonMenu->addChildAtPosition(goBtn, Anchor::Center, {80.f, y});
        m_rowNodes.push_back(goBtn);

        auto editBtn = makeTextButton("Edit", 0.35f, this, menu_selector(LayerNamesPopup::onRowEdit), ROW_BTN_SCALE);
        editBtn->setTag(layer);
        m_buttonMenu->addChildAtPosition(editBtn, Anchor::Center, {118.f, y});
        m_rowNodes.push_back(editBtn);

        auto trashSpr = CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png");
        trashSpr->setScale(0.4f);
        auto delBtn = CCMenuItemSpriteExtra::create(
            trashSpr, nullptr, this, menu_selector(LayerNamesPopup::onRowDelete)
        );
        delBtn->setTag(layer);
        m_buttonMenu->addChildAtPosition(delBtn, Anchor::Center, {155.f, y});
        m_rowNodes.push_back(delBtn);
    }

    m_pageLabel->setString(fmt::format("Page {}/{}  ({} named)", m_page + 1, pages, total).c_str());
}

void LayerNamesPopup::refreshEditor() {
    // updateButtons is hooked: it refreshes the name label in the editor
    if (auto ui = EditorUI::get()) {
        ui->updateButtons();
    }
}

void LayerNamesPopup::goToLayer(int layer) {
    auto ui = EditorUI::get();
    if (!ui || !ui->m_editorLayer) return;

    layer = std::clamp(layer, 0, MAX_LAYER);

    // Use the game's own "next layer" handler so that everything the editor
    // does when the layer changes is done (layer - 1, then one step up).
    ui->m_editorLayer->m_currentLayer = static_cast<short>(layer - 1);
    ui->onGroupUp(ui->m_layerNextBtn);

    // Fallback in case the handler did something different
    if (ui->m_editorLayer->m_currentLayer != layer) {
        ui->m_editorLayer->m_currentLayer = static_cast<short>(layer);
        ui->updateButtons();
    }
}

void LayerNamesPopup::onSet(CCObject*) {
    int layer = this->typedLayer();
    if (layer < 0) {
        FLAlertLayer::create("Layer Names", "Type a layer number first.", "OK")->show();
        return;
    }
    auto name = trim(m_nameInput->getString());
    layernames::setName(this->getLevel(), layer, name);
    m_layerInput->setString(std::to_string(layer));
    this->rebuild();
    this->refreshEditor();
}

void LayerNamesPopup::onGoTyped(CCObject*) {
    int layer = this->typedLayer();
    if (layer < 0) {
        FLAlertLayer::create("Layer Names", "Type a layer number first.", "OK")->show();
        return;
    }
    this->goToLayer(layer);
    this->onClose(nullptr);
}

void LayerNamesPopup::onPrevPage(CCObject*) {
    m_page--;
    this->rebuild();
}

void LayerNamesPopup::onNextPage(CCObject*) {
    m_page++;
    this->rebuild();
}

void LayerNamesPopup::onRowGo(CCObject* sender) {
    this->goToLayer(static_cast<CCNode*>(sender)->getTag());
    this->onClose(nullptr);
}

void LayerNamesPopup::onRowEdit(CCObject* sender) {
    int layer = static_cast<CCNode*>(sender)->getTag();
    m_layerInput->setString(std::to_string(layer));
    m_nameInput->setString(layernames::getName(this->getLevel(), layer));
}

void LayerNamesPopup::onRowDelete(CCObject* sender) {
    int layer = static_cast<CCNode*>(sender)->getTag();
    layernames::setName(this->getLevel(), layer, "");
    this->rebuild();
    this->refreshEditor();
}
