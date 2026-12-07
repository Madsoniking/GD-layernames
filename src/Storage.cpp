#include "Storage.hpp"

using namespace geode::prelude;

namespace layernames {
    using NameMap = std::map<std::string, std::string>;

    // Primary key of a level (the most specific identity we have)
    std::string levelKey(GJGameLevel* level) {
        if (!level) {
            return "none";
        }
        // Local (editor) levels are identified by their local ID
        if (level->m_levelType == GJLevelType::Editor && level->m_M_ID != 0) {
            return fmt::format("editor-{}", level->m_M_ID);
        }
        // Levels with a server ID
        auto id = level->m_levelID.value();
        if (id != 0) {
            return fmt::format("online-{}", id);
        }
        // Fallback: by name
        return fmt::format("name-{}", std::string(level->m_levelName));
    }

    // All keys under which the names of this level are kept, most specific first.
    // Names are mirrored under all of them, so they are still found when the game
    // gives the same level another kind of ID (for example when leaving the editor)
    // and so a copy of a level (new ID, same name) can pick them up.
    static std::vector<std::string> allKeys(GJGameLevel* level) {
        std::vector<std::string> keys;
        if (!level) {
            keys.push_back("names/none");
            return keys;
        }
        if (level->m_levelType == GJLevelType::Editor && level->m_M_ID != 0) {
            keys.push_back(fmt::format("names/editor-{}", level->m_M_ID));
        }
        auto id = level->m_levelID.value();
        if (id != 0) {
            keys.push_back(fmt::format("names/online-{}", id));
        }
        keys.push_back(fmt::format("names/name-{}", std::string(level->m_levelName)));
        return keys;
    }

    static bool hasLevelContent(GJGameLevel* level) {
        // A brand new level has an empty level string, a copied level does not
        return level && !std::string(level->m_levelString).empty();
    }

    static void persist() {
        // Write saved.json right away, so names survive crashes and closing the game
        auto res = Mod::get()->saveData();
        (void)res;
    }

    static NameMap cleaned(NameMap raw) {
        for (auto it = raw.begin(); it != raw.end();) {
            if (it->second.empty()) it = raw.erase(it);
            else ++it;
        }
        return raw;
    }

    // Loads the names of a level. If the level has no record yet but a record exists
    // under another of its keys (a copy of a level, or the ID changed), that record is
    // taken over, so the names are never lost.
    static NameMap load(GJGameLevel* level) {
        auto keys = allKeys(level);
        auto mod = Mod::get();

        // 1) the first key that has a record at all wins (even an empty one:
        //    then the user removed all names on purpose)
        for (size_t i = 0; i < keys.size(); i++) {
            // a brand new (empty) level must not take over names of another level
            // that just has the same name; only a level with content can be a copy
            bool isNameKey = keys[i].rfind("names/name-", 0) == 0;
            if (isNameKey && i > 0 && !hasLevelContent(level)) {
                continue;
            }
            if (mod->hasSavedValue(keys[i])) {
                auto raw = cleaned(mod->getSavedValue<NameMap>(keys[i]));
                // fill the more specific keys that are still missing
                if (!raw.empty()) {
                    bool changed = false;
                    for (size_t j = 0; j < i; j++) {
                        mod->setSavedValue<NameMap>(keys[j], raw);
                        changed = true;
                    }
                    if (changed) persist();
                }
                return raw;
            }
        }
        return {};
    }

    static void store(GJGameLevel* level, NameMap const& raw) {
        for (auto const& key : allKeys(level)) {
            Mod::get()->setSavedValue<NameMap>(key, raw);
        }
        persist();
    }

    std::map<int, std::string> getAll(GJGameLevel* level) {
        std::map<int, std::string> result;
        for (auto const& [key, name] : load(level)) {
            if (name.empty()) continue;
            try {
                result[std::stoi(key)] = name;
            } catch (...) {
                // ignore broken keys
            }
        }
        return result;
    }

    std::string getName(GJGameLevel* level, int layer) {
        auto raw = load(level);
        auto it = raw.find(std::to_string(layer));
        if (it == raw.end()) {
            return "";
        }
        return it->second;
    }

    static unsigned int s_version = 0;

    unsigned int version() {
        return s_version;
    }

    void setName(GJGameLevel* level, int layer, std::string const& name) {
        s_version++;
        auto raw = load(level);
        if (name.empty()) {
            raw.erase(std::to_string(layer));
        } else {
            raw[std::to_string(layer)] = name;
        }
        store(level, raw);
    }
}
