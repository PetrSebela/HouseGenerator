#include "decoration.hpp"

#include <iostream>

Decoration Decoration::GetDecorationByName(std::string name) {
    return _loaded[name];
}

void Decoration::LoadDecorations() {
    _loaded["aircon"] = Decoration(
        SceneObject(
           Mesh::Load("assets/models/aircon/aircon.obj"),
           Shader::GetShaderByName("aircon")
        ),
        glm::vec2(0.807448, 0.76356),
        false
    );

    _loaded["window"] = Decoration(
        SceneObject({
            SceneObject(
                Mesh::Load("assets/models/window_large/window_frame.obj"),
                Shader::GetShaderByName("wall")),
            SceneObject(
                Mesh::Load("assets/models/window_large/window_glass.obj"),
                Shader::GetShaderByName("window")),
        }),
        glm::vec2(1.75, 1.2),
        true
    );

    _loaded["vent"] = Decoration(
        SceneObject({
            SceneObject(
                Mesh::Load("assets/models/vent/vent.obj"),
                Shader::GetShaderByName("vent")),
        }),
        glm::vec2(0.25,0.25),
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
