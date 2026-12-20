#pragma once
#include <map>
#include <string>

#include "scene_object.hpp"

class Decoration {
    inline static std::map<std::string, Decoration> _loaded;
    SceneObject _object;
    glm::vec2 _footprint;
    bool _allowCutout;

public:
    Decoration(SceneObject object, glm::vec2 footprint, bool allowCutout): _object(object), _footprint(footprint), _allowCutout(allowCutout) {};
    Decoration() = default;
    ~Decoration() = default;

    SceneObject GetSceneObject() {return _object;}
    glm::vec2 GetFootprint() const {return _footprint;}
    static Decoration GetDecorationByName(std::string name);
    static void LoadDecorations();
    static void ListLoadedDecorations();
};