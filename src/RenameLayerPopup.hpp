#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

// Small window to type the name of one layer
class RenameLayerPopup : public geode::Popup {
protected:
    TextInput* m_input = nullptr;
    int m_layer = 0;

    bool init(int layer);
    void onSave(CCObject*);

public:
    static RenameLayerPopup* create(int layer);
};
