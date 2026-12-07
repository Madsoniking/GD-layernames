#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>
#include <vector>

using namespace geode::prelude;

// Window with the list of named layers: add / rename / delete / jump to a layer
class LayerNamesPopup : public geode::Popup {
protected:
    static constexpr int ROWS_PER_PAGE = 6;

    TextInput* m_layerInput = nullptr;
    TextInput* m_nameInput = nullptr;
    TextInput* m_searchInput = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    std::vector<CCNode*> m_rowNodes;
    std::string m_filter;
    int m_page = 0;

    bool init();
    void rebuild();
    GJGameLevel* getLevel();
    int getCurrentLayer();
    int typedLayer();

    void goToLayer(int layer);
    void refreshEditor();

    void onSet(CCObject*);
    void onGoTyped(CCObject*);
    void onPrevPage(CCObject*);
    void onNextPage(CCObject*);
    void onRowGo(CCObject* sender);
    void onRowEdit(CCObject* sender);
    void onRowDelete(CCObject* sender);

public:
    static LayerNamesPopup* create();
};
