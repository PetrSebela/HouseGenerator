#pragma once
#include <map>
#include <string>

#include "scene_object.hpp"

enum DecorationType {
    DOOR,
    WINDOW,
    DETAIL
};

class Decoration {
    inline static std::map<std::string, Decoration> _loaded;
    DecorationType _type;
    SceneObject _object;
    glm::vec2 _footprint;
    glm::vec2 _offset;
    bool _allowCutout;

public:
    Decoration(DecorationType type, SceneObject object, glm::vec2 footprint, glm::vec2 offset, bool allowCutout) {
        _type = type;
        _object = object;
        _footprint = footprint;
        _offset = offset;
        _allowCutout = allowCutout;
    };
    Decoration() = default;
    ~Decoration() = default;

    SceneObject GetSceneObject() {return _object;}
    glm::vec2 GetFootprint() const {return _footprint;}

    glm::vec2 GetOffset() const {return _offset;}

    static Decoration GetDecorationByName(std::string name);
    static void LoadDecorations();
    static void ListLoadedDecorations();
};
