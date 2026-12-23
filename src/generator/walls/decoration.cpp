#include "decoration.hpp"

#include <iostream>

Decoration Decoration::GetDecorationByName(std::string name) {
    return _loaded[name];
}

void Decoration::LoadDecorations() {
    _loaded["aircon"] = Decoration(
        DETAIL,
        SceneObject(
           Mesh::Load("assets/models/aircon/aircon.obj"),
           Shader::GetShaderByName("aircon")
        ),
        glm::vec2(0.807448, 0.5),
        glm::vec2(0.0),
        glm::vec2(0.0),
        false
    );

    _loaded["window"] = Decoration(
        WINDOW,
        Mesh::LoadModel("assets/models/window_large/window.obj", {Shader::GetShaderByName("wood_light"), Shader::GetShaderByName("window")}),
        glm::vec2(1.75, 1.2),
        glm::vec2(0.0),
        glm::vec2(0.2),
        true
    );

    _loaded["door"] = Decoration(
        DOOR,
        Mesh::LoadModel("assets/models/door/door.obj", {Shader::GetShaderByName("wood_light"), Shader::GetShaderByName("wood_light"), Shader::GetShaderByName("basalt"),  Shader::GetShaderByName("window")}),
        glm::vec2(0.9, 2.05),
        glm::vec2(0.45, 1.0251),
        glm::vec2(0.0),
        true
    );

    _loaded["vent"] = Decoration(
        DETAIL,
        SceneObject({
            SceneObject(
                Mesh::Load("assets/models/vent/vent.obj"),
                Shader::GetShaderByName("vent")),
        }),
        glm::vec2(0.25,0.25),
        glm::vec2(0.0),
        glm::vec2(0.0),
        false
    );
}

void Decoration::ListLoadedDecorations() {
    std::cout << std::endl << "Total asset count: " << _loaded.size() << std::endl;
    for (const auto& [name, asset] : _loaded) {
        std::printf("%s \t (%.2f, %.2f)\n",
            name.c_str(),
            asset._footprint.x,
            asset._footprint.y
        );
    }
}
