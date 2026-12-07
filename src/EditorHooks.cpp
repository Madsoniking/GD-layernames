#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

#include "LayerNamesPopup.hpp"
#include "RenameLayerPopup.hpp"
#include "Storage.hpp"

using namespace geode::prelude;

namespace {
    // true if the node and all its parents up to `stop` are visible
    bool chainVisible(CCNode* node, CCNode* stop) {
        for (; node && node != stop; node = node->getParent()) {
            if (!node->isVisible()) return false;
        }
        return true;
    }

    constexpr float FIELD_HEIGHT = 12.f;
    constexpr float TEXT_SCALE = 0.45f;
    constexpr float CORNER_RADIUS = 4.f;

    // draws a rounded rectangle (w x h, origin at 0,0) with a plain black fill
    // and the given opacity (0-255). Only this one shape is drawn, so there is
    // no extra square behind it.
    void drawRoundedBg(CCDrawNode* node, float w, float h, int opacity) {
        node->clear();
        float r = std::min(CORNER_RADIUS, std::min(w, h) / 2.f);
        constexpr int SEGS = 6;
        constexpr float PI = 3.14159265f;

        std::vector<CCPoint> pts;
        auto corner = [&](float cx, float cy, float startAngle) {
            for (int i = 0; i <= SEGS; ++i) {
                float a = startAngle + (PI / 2.f) * (static_cast<float>(i) / SEGS);
                pts.push_back({cx + r * std::cos(a), cy + r * std::sin(a)});
            }
        };
        corner(w - r, h - r, 0.f);          // top right
        corner(r, h - r, PI / 2.f);         // top left
        corner(r, r, PI);                   // bottom left
        corner(w - r, r, 3.f * PI / 2.f);   // bottom right

        float a = static_cast<float>(std::clamp(opacity, 0, 255)) / 255.f;
        ccColor4F fill = {0.f, 0.f, 0.f, a};
        ccColor4F border = {0.f, 0.f, 0.f, 0.f};
        node->drawPolygon(pts.data(), static_cast<unsigned int>(pts.size()), fill, 0.f, border);
    }
}

class $modify(LNEditorUI, EditorUI) {
    struct Fields {
        CCMenu* m_menu = nullptr;
        CCMenuItemSpriteExtra* m_fieldBtn = nullptr;
        CCMenuItemSpriteExtra* m_openBtn = nullptr;
        CCNode* m_fieldNode = nullptr;
        CCDrawNode* m_bg = nullptr;
        CCLabelBMFont* m_text = nullptr;

        bool m_uiShown = true;
        float m_width = 0.f;
        int m_opacity = -1;
        float m_plusScale = 0.f;

        // cache: the text is only rebuilt when something changed
        int m_lastLayer = -2;
        unsigned int m_lastVersion = 0xFFFFFFFF;
        GJGameLevel* m_lastLevel = nullptr;
    };

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) {
            return false;
        }
        this->lnSetup();
        return true;
    }

    // ---- hooks: refresh instantly whenever the layer can change ----

    void updateButtons() {
        EditorUI::updateButtons();
        this->lnRefresh();
    }

    void onGroupUp(CCObject* sender) {
        EditorUI::onGroupUp(sender);
        this->lnRefresh();
    }

    void onGroupDown(CCObject* sender) {
        EditorUI::onGroupDown(sender);
        this->lnRefresh();
    }

    void onGoToBaseLayer(CCObject* sender) {
        EditorUI::onGoToBaseLayer(sender);
        this->lnRefresh();
    }

    void onGoToFreeLayer(CCObject* sender) {
        EditorUI::onGoToFreeLayer(sender);
        this->lnRefresh();
    }

    void setIDPopupClosed(SetIDPopup* popup, int value) {
        EditorUI::setIDPopupClosed(popup, value);
        this->lnRefresh();
    }

    // the editor UI is shown / hidden (TAB, playtest, other mods)
    void showUI(bool show) {
        EditorUI::showUI(show);
        m_fields->m_uiShown = show;
        this->lnRefresh();
    }

    // ---- our own code ----

    void lnSetup() {
        if (!m_currentLayerLabel) {
            return;
        }
        auto f = m_fields.self();

        // the dark field with the name
        f->m_width = 60.f;
        f->m_fieldNode = CCNode::create();
        f->m_fieldNode->setContentSize({f->m_width, FIELD_HEIGHT});

        f->m_bg = CCDrawNode::create();
        f->m_bg->setPosition({0.f, 0.f});
        f->m_fieldNode->addChild(f->m_bg, 0);
        drawRoundedBg(f->m_bg, f->m_width, FIELD_HEIGHT, 115);

        f->m_text = CCLabelBMFont::create("Unnamed", "chatFont.fnt");
        f->m_text->setScale(TEXT_SCALE);
        f->m_text->setPosition({f->m_width / 2, FIELD_HEIGHT / 2});
        f->m_fieldNode->addChild(f->m_text, 1);

        f->m_fieldBtn = CCMenuItemSpriteExtra::create(
            f->m_fieldNode, nullptr, this, menu_selector(LNEditorUI::onEditName)
        );
        f->m_fieldBtn->setID("layer-name-field"_spr);

        // the small + button
        auto plus = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        f->m_openBtn = CCMenuItemSpriteExtra::create(
            plus, nullptr, this, menu_selector(LNEditorUI::onOpenLayerNames)
        );
        f->m_openBtn->setID("layer-names-button"_spr);

        f->m_menu = CCMenu::create();
        f->m_menu->setID("layer-names-menu"_spr);
        f->m_menu->setPosition({0.f, 0.f});
        f->m_menu->addChild(f->m_fieldBtn);
        f->m_menu->addChild(f->m_openBtn);
        this->addChild(f->m_menu, 50);

        // every frame: layer changes show up without any delay
        this->schedule(schedule_selector(LNEditorUI::lnTick), 0.f);
        this->lnRefresh();
    }

    void lnTick(float) {
        this->lnRefresh();
    }

    void lnRefresh() {
        auto f = m_fields.self();
        if (!f->m_menu || !m_currentLayerLabel || !m_editorLayer) {
            return;
        }
        auto parent = m_currentLayerLabel->getParent();
        if (!parent) {
            return;
        }

        auto mod = Mod::get();
        bool showField = mod->getSettingValue<bool>("show-label");
        float width = static_cast<float>(mod->getSettingValue<int64_t>("field-width-v2"));
        int opacity = static_cast<int>(mod->getSettingValue<int64_t>("field-opacity"));
        float plusScale = static_cast<float>(mod->getSettingValue<int64_t>("plus-scale")) / 100.f;
        CCPoint fieldOffset = {
            static_cast<float>(mod->getSettingValue<int64_t>("field-offset-x")),
            static_cast<float>(mod->getSettingValue<int64_t>("field-offset-y-v2"))
        };
        CCPoint plusOffset = {
            static_cast<float>(mod->getSettingValue<int64_t>("plus-offset-x")),
            static_cast<float>(mod->getSettingValue<int64_t>("plus-offset-y"))
        };

        // ---- visibility: follows the editor UI (TAB, other mods, playtest) ----
        bool visible = showField
            && f->m_uiShown
            && !m_uiHidden
            && m_editorLayer->m_playbackMode == PlaybackMode::Not
            && chainVisible(m_currentLayerLabel, this)
            && (!m_layerNextBtn || chainVisible(m_layerNextBtn, this));
        f->m_menu->setVisible(visible);
        if (!visible) {
            return;
        }

        // ---- size / look (only when the settings changed) ----
        if (width != f->m_width) {
            f->m_width = width;
            f->m_fieldNode->setContentSize({width, FIELD_HEIGHT});
            f->m_opacity = -1; // redraw the background
            f->m_text->setPosition({width / 2, FIELD_HEIGHT / 2});
            f->m_fieldBtn->setContentSize({width, FIELD_HEIGHT});
            f->m_fieldNode->setPosition({width / 2, FIELD_HEIGHT / 2});
            f->m_lastLayer = -2; // rebuild text
        }
        if (opacity != f->m_opacity) {
            f->m_opacity = opacity;
            drawRoundedBg(f->m_bg, f->m_width, FIELD_HEIGHT, opacity);
        }
        if (plusScale != f->m_plusScale) {
            f->m_plusScale = plusScale;
            f->m_openBtn->setScale(plusScale);
            f->m_openBtn->m_baseScale = plusScale;
        }

        // ---- text ----
        int layer = m_editorLayer->m_currentLayer;
        auto level = m_editorLayer->m_level;
        auto version = layernames::version();
        if (layer != f->m_lastLayer || version != f->m_lastVersion || level != f->m_lastLevel) {
            f->m_lastLayer = layer;
            f->m_lastVersion = version;
            f->m_lastLevel = level;

            std::string text;
            bool named = false;
            if (layer >= 0) {
                text = layernames::getName(level, layer);
                named = !text.empty();
                if (!named) {
                    text = "Unnamed";
                }
            } else {
                text = "All layers";
            }

            f->m_text->setString(text.c_str());
            f->m_text->setScale(TEXT_SCALE);
            f->m_text->limitLabelWidth(f->m_width - 10.f, TEXT_SCALE, 0.1f);
            if (named) {
                f->m_text->setColor({255, 255, 255});
                f->m_text->setOpacity(255);
            } else {
                f->m_text->setColor({170, 170, 170});
                f->m_text->setOpacity(150);
            }
            // "All layers" has nothing to rename
            f->m_fieldBtn->setEnabled(layer >= 0);
        }

        // ---- positions ----
        auto base = this->convertToNodeSpace(
            parent->convertToWorldSpace(m_currentLayerLabel->getPosition())
        );
        CCPoint fieldPos = base + fieldOffset;
        f->m_fieldBtn->setPosition(fieldPos);
        // + button: to the left of the field
        f->m_openBtn->setPosition({
            fieldPos.x - f->m_width / 2 + plusOffset.x,
            fieldPos.y + plusOffset.y
        });
    }

    // click on the field: rename the current layer
    void onEditName(CCObject*) {
        if (!m_editorLayer || m_editorLayer->m_currentLayer < 0) {
            return;
        }
        if (auto popup = RenameLayerPopup::create(m_editorLayer->m_currentLayer)) {
            popup->show();
        }
    }

    // click on +: list of all named layers
    void onOpenLayerNames(CCObject*) {
        if (auto popup = LayerNamesPopup::create()) {
            popup->show();
        }
    }
};
