#pragma once

#include <Geode/Geode.hpp>
#include <map>
#include <string>

namespace layernames {
    // Unique key of a level (names are stored per level)
    std::string levelKey(GJGameLevel* level);

    // All named layers of a level: layer number -> name
    std::map<int, std::string> getAll(GJGameLevel* level);

    // Name of one layer (empty string if it has no name)
    std::string getName(GJGameLevel* level, int layer);

    // Sets the name of a layer. An empty name removes it.
    void setName(GJGameLevel* level, int layer, std::string const& name);

    // Increases every time any name changes (used to refresh the editor label)
    unsigned int version();
}
