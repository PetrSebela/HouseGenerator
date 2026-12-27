#include "editor.hpp"
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <imgui.h>
#include <iostream>
#include <numeric>

#include "../../external/imgui/backends/imgui_impl_sdl3.h"
#include "../../external/imgui/backends/imgui_impl_opengl3.h"

#include "renderer/shader.hpp"
#include "texture.hpp"
#include "renderer/mesh.hpp"
#include "scene_object.hpp"
#include "event_system.hpp"
#include "gizmos.hpp"
#include "utils.hpp"
#include "generator/generator.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "roof/gabled_roof.hpp"

void Editor::RegisterCallbacks() {
    _eventSystem->RegisterEvent(SDL_EVENT_QUIT, [this](auto &&) { _running = false; return false; });

    _eventSystem->RegisterEvent(SDL_EVENT_KEY_DOWN, [this](const SDL_Event *event) {
        if (event->key.key == SDLK_ESCAPE)
            _running = false;
        return false;
    });

    _eventSystem->RegisterEvent(SDL_EVENT_KEY_DOWN, [this](const SDL_Event *event) {
        if (event->key.key == SDLK_R)
            _wireframe = !_wireframe;

        if (event->key.key == SDLK_G)
            _showGizmos = !_showGizmos;

        if (event->key.key == SDLK_U)
            _forceUpdates = !_forceUpdates;

        if (event->key.key == SDLK_C) {
            _cameraControlMode = _cameraControlMode == ORBIT ? FIRST_PERSON : ORBIT;

            if (_cameraControlMode == FIRST_PERSON) {
                _wishDirection = glm::vec3(0);
                _cameraPosition = PolarToWorld(_cameraOrbitPosition) + _cameraCenter;
                _cameraRotation = glm::vec2(_cameraOrbitPosition.x + 180, _cameraOrbitPosition.y);
            }

            SDL_SetWindowRelativeMouseMode(_window, _cameraControlMode == FIRST_PERSON);
        }

        // First person camera direction controls
        if (event->key.repeat == true)
            return false;

        if (event->key.key == SDLK_W) {
            _wishDirection.z += 1;
        }
        if (event->key.key == SDLK_S) {
            _wishDirection.z -= 1;
        }
        if (event->key.key == SDLK_D) {
            _wishDirection.x -= 1;
        }
        if (event->key.key == SDLK_A) {
            _wishDirection.x += 1;
        }
        if (event->key.key == SDLK_SPACE) {
            _wishDirection.y += 1;
        }
        if (event->key.key == SDLK_LSHIFT) {
            _wishDirection.y -= 1;
        }

        return false;
    });

    _eventSystem->RegisterEvent(SDL_EVENT_KEY_UP, [this](const SDL_Event *event) {
        // First person camera direction controls
        if (event->key.repeat == true)
            return false;

        if (event->key.key == SDLK_W) {
            _wishDirection.z += -1;
        }
        if (event->key.key == SDLK_S) {
            _wishDirection.z -= -1;
        }
        if (event->key.key == SDLK_D) {
            _wishDirection.x -= -1;
        }
        if (event->key.key == SDLK_A) {
            _wishDirection.x += -1;
        }
        if (event->key.key == SDLK_SPACE) {
            _wishDirection.y += -1;
        }
        if (event->key.key == SDLK_LSHIFT) {
            _wishDirection.y -= -1;
        }
        return false;
    });

    // Camera panning
    _eventSystem->RegisterEvent(SDL_EVENT_MOUSE_BUTTON_DOWN, [this](const SDL_Event *event) {
        if (event->button.button == SDL_BUTTON_LEFT)
            _cameraPan = true;
        return false;
    });

    _eventSystem->RegisterEvent(SDL_EVENT_MOUSE_BUTTON_UP, [this](const SDL_Event *event) {
        if (event->button.button == SDL_BUTTON_LEFT)
            _cameraPan = false;
        return false;
    });

    _eventSystem->RegisterEvent(SDL_EVENT_MOUSE_WHEEL, [this](const SDL_Event *event) {
        _cameraOrbitPosition -= glm::vec3(0, 0, event->wheel.y);
        _cameraOrbitPosition.z = glm::clamp(_cameraOrbitPosition.z, 1.f, 75.f);
        return false;
    });

    _eventSystem->RegisterEvent(SDL_EVENT_WINDOW_RESIZED, [this](const SDL_Event *event) {
        SDL_GetWindowSize(_window, &_windowWidth, &_windowHeight);
        _camera->SetAspectRatio((float) _windowWidth / (float) _windowHeight);
        return false;
    });


    _eventSystem->RegisterEvent(SDL_EVENT_MOUSE_MOTION, [this](const SDL_Event *event) {
        if (_cameraControlMode == FIRST_PERSON) {
            _cameraRotation -= glm::vec2(event->motion.xrel, event->motion.yrel) / 15.0f;
            _cameraRotation.y = glm::clamp(_cameraRotation.y, -90.f + 1, 90 - 0.1f);
        }
        else {
            if (!_cameraPan)
                return false;

            _cameraOrbitPosition -= glm::vec3(event->motion.xrel / 10.0, event->motion.yrel / 10.0, 0);
            _cameraOrbitPosition.y = glm::clamp(_cameraOrbitPosition.y, -90.f + 1, -0.1f);
        }
        return false;
    });
}

void Editor::DrawUI() {
    _settingsChanged = false;

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    // Rendering settings
    auto viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10, viewport->WorkPos.y + 10),
        ImGuiCond_Always,
        ImVec2(1.0f, 0.0f)
    );

    ImGui::Begin("Rendering", &_running, flags);
    ImGui::Text("Rendering");

    auto deltaMilis = (SDL_GetTicksNS() - _lastFrameTime) / 1000000.0f;
    _frametimes.push_back(deltaMilis);
    if (_frametimes.size() > 100)
        _frametimes.erase(_frametimes.begin());
    _lastFrameTime = SDL_GetTicksNS();

    auto avg = std::accumulate(_frametimes.begin(), _frametimes.end(), 0.0f) / _frametimes.size();
    ImGui::Text("Frametime (last 100 avg): %lf ms", avg);
    ImGui::PlotLines("Frametimes", _frametimes.data(), _frametimes.size());

    const char* items[] = {"Composite", "Albedo", "Position", "Normal", "Depth", "Shadow", "PP Target"};
    ImGui::Combo("Buffer view", (int*)&_bufferView, items, 7);
    ImGui::End();

    ImVec2 previousSize(0,0);
    ImVec2 previousPosition(0,0);

    // Generator config
    ImGui::Begin("Editor", &_running, flags);
    ImGui::Text("Editor");
    ImGui::SetWindowPos({10, 10});
    ImGui::Checkbox("Use wireframe", &_wireframe);
    ImGui::Checkbox("Relax selected", &_footprint->Relax);
    ImGui::Checkbox("Snap to grid", &_footprint->SnapToGrid);
    ImGui::SliderFloat("Grid size", &_footprint->GridSize, 0.01, 1.0f);
    previousSize = ImGui::GetWindowSize();
    previousPosition = ImGui::GetWindowPos();
    ImGui::End();

    ImGui::Begin("Facade", &_running, flags);
    ImGui::Text("Facade");
    ImGui::SetWindowPos({previousPosition.x + previousSize.x + 20, 10});

    _settingsChanged |= ImGui::InputInt("Story count", &_generator->LevelCount,1,1);
    _generator->LevelCount = glm::max(_generator->LevelCount, 1);

    previousSize = ImGui::GetWindowSize();
    previousPosition = ImGui::GetWindowPos();
    ImGui::End();

    ImGui::Begin("Roofs", &_running, flags);
    ImGui::SetWindowPos({previousPosition.x + previousSize.x + 20, 10});
    ImGui::Text("Roof settings");


    auto roofType = static_cast<int>(_generator->RoofGenerator->GetRoofType());
    const char* roofTypes[] = {"Flat", "Gabled"};
    if (ImGui::Combo("Roof type", &roofType, roofTypes, 2)) {
        _generator->SetRoofType(static_cast<RoofType>(roofType));
        _settingsChanged |= true;
    }

    if (auto generator = std::dynamic_pointer_cast<GabledRoof>(_generator->RoofGenerator)) {
        _settingsChanged |= ImGui::Checkbox("Show high quality", &generator->HighQuality);
        _settingsChanged |= ImGui::DragFloat("RidgeOffset", &generator->RidgeOffset, 0.05, -100, 100);
        _settingsChanged |= ImGui::InputFloat("Ridge azimuth", &generator->RidgeAzimuth, 5, 5);
        generator->RidgeAzimuth = Utils::Mod(generator->RidgeAzimuth, 360);

        _settingsChanged |= ImGui::Checkbox("Match left-right ridge line", &generator->MatchLeftRightRidge);
        if (generator->MatchLeftRightRidge) {
            _settingsChanged |= ImGui::SliderFloat("Min roof ridge height", &generator->LeftDescriptor.minRidgeHeight, 0.01, 25);
            generator->RightDescriptor.minRidgeHeight = generator->LeftDescriptor.minRidgeHeight;
        }
        else {
            _settingsChanged |= ImGui::SliderFloat("Min left roof ridge height", &generator->LeftDescriptor.minRidgeHeight, 0.01, 25);
            _settingsChanged |= ImGui::SliderFloat("Min right roof ridge height", &generator->RightDescriptor.minRidgeHeight, 0.01, 25);
        }

        _settingsChanged |= ImGui::Checkbox("Match left-right roof angle", &_matchLeftRightRoofAngle);
        if (_matchLeftRightRoofAngle) {
            _settingsChanged |= ImGui::SliderFloat("Roof angle", &generator->LeftDescriptor.angle, -45, 45);
            generator->RightDescriptor.angle = generator->LeftDescriptor.angle;
        }
        else {
            _settingsChanged |= ImGui::SliderFloat("Left roof angle", &generator->LeftDescriptor.angle, -45, 45);
            _settingsChanged |= ImGui::SliderFloat("Right roof angle", &generator->RightDescriptor.angle, -45, 45);
        }
    }
    previousSize = ImGui::GetWindowSize();
    previousPosition = ImGui::GetWindowPos();
    ImGui::End();

    // Roof generator config
    ImGui::Begin("Decorations", &_running, flags);
    ImGui::SetWindowPos({previousPosition.x + previousSize.x + 20, 10});
    ImGui::Text("Decoration settings");
    _settingsChanged |= ImGui::InputInt("Seed", &_generator->Seed);
    _settingsChanged |= ImGui::SliderFloat("Window fill [%]", &_generator->WindowFillPercentage, 0, 1);
    _settingsChanged |= ImGui::SliderFloat("Aircon prob [%]", &_generator->AirconProbability, 0, 1);
    _settingsChanged |= ImGui::InputInt("Door wall", &_generator->EntranceIndex);
    ImGui::End();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Editor::SetupBuffers() {
    glGenFramebuffers(1, &_gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, _gBuffer);

    _albedoTexture = Texture::GenTexture(4096, 2160);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _albedoTexture, 0);

    _normalTexture = Texture::GenTexture(4096, 2160);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, _normalTexture, 0);

    _positionTexture = Texture::GenTexture(4096, 2160);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, _positionTexture, 0);

    _postProcessMask = Texture::GenTexture(4096, 2160);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT3, GL_TEXTURE_2D, _postProcessMask, 0);

    GLenum buffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3};
    glDrawBuffers(4, buffers);

    glGenTextures(1, &_depthBuffer);
    glBindTexture(GL_TEXTURE_2D, _depthBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, 4096, 2160, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, _depthBuffer, 0);

    // Shadows
    glGenFramebuffers(1, &_shadowMapFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, _shadowMapFBO);

    glGenTextures(1, &_shadowMapTexture);
    glBindTexture(GL_TEXTURE_2D, _shadowMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, SHADOW_MAP_RESOLUTION, SHADOW_MAP_RESOLUTION, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, _shadowMapTexture, 0);
}

glm::vec3 Editor::GetCursorWorldPosition() {
    auto mousePos = GetCursorNDC();
    auto cursorDirection = _camera->ScreenToDirection(mousePos);
    auto t = _camera->GetPosition().y / cursorDirection.y;
    return _camera->GetPosition() - cursorDirection * t;
}


Editor::Editor(SDL_Window *window, SDL_GLContext context) {
    _window = window;
    _context = context;

    _camera = std::make_shared<Camera>();
    _shadowCamera = std::make_shared<Camera>(true);
    _eventSystem = std::make_shared<EventSystem>();
    _footprint = std::make_shared<Footprint>(this);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplSDL3_InitForOpenGL(_window, _context);
    ImGui_ImplOpenGL3_Init();

    RegisterCallbacks();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);

    glLineWidth(2.0f);

    SetupBuffers();
}

std::shared_ptr<Editor> Editor::InitSingleton(SDL_Window *window, SDL_GLContext context) {
    if (_instance != nullptr) {
        throw std::runtime_error("Editor singleton is already initialized");
    }
    _instance = std::make_shared<Editor>(window, context);
    return _instance;
}

std::shared_ptr<Editor> Editor::GetInstance() {
    return _instance;
}

RenderPass Editor::GetRenderPass() {
    return _renderPass;
}

glm::vec3 Editor::PolarToWorld(glm::vec3 polar) {
    auto horizontal = glm::angleAxis(glm::radians(polar.x), glm::vec3(0, 1, 0));
    auto vertical = glm::angleAxis(glm::radians(polar.y), glm::vec3(1, 0, 0));
    return horizontal * vertical * glm::vec3(0, 0, polar.z);
}

glm::vec2 Editor::GetCursorNDC() {
    int screenWidth, screenHeight;
    SDL_GetWindowSize(_window, &screenWidth, &screenHeight);
    float mouseX, mouseY;
    SDL_GetMouseState(&mouseX, &mouseY);

    return {
        mouseX / static_cast<float>(screenWidth) * 2 - 1,
        1 - mouseY / static_cast<float>(screenHeight) * 2
    };
}

void Editor::RenderScreeQuad(std::shared_ptr<Mesh> quad, std::shared_ptr<Shader> postProcessShader) {
    _renderPass = PostProcess;
    glEnable(GL_FRAMEBUFFER_SRGB);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, _windowWidth, _windowHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    postProcessShader->Bind();
    postProcessShader->SetInt("bufferView", _bufferView);
    quad->Draw();
    glDisable(GL_FRAMEBUFFER_SRGB);
}

void Editor::RenderScene(std::shared_ptr<Mesh> skybox, std::shared_ptr<Shader> skyboxShader, SceneObject grid) {
    _renderPass = Geometry;
    glBindFramebuffer(GL_FRAMEBUFFER, _gBuffer);
    glViewport(0, 0, 4096, 2160);
    glEnable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Render skybox
    glDepthMask(GL_FALSE);
    skyboxShader->Bind();
    skyboxShader->SetMatrix4x4("view", _camera->GetProjectionMatrix());
    skybox->Draw();
    glDepthMask(GL_TRUE);

    grid.Draw();

    glPolygonMode(GL_FRONT_AND_BACK, _wireframe ? GL_LINE : GL_FILL);
    _generator->Draw();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    _footprint->Draw();

    if (_showGizmos)
        Gizmos::GetInstance()->DrawGizmos(_camera);
}

void Editor::RenderLightmap(SceneObject grid, std::shared_ptr<Shader> lightShader) {
    _renderPass = Light;
    glBindFramebuffer(GL_FRAMEBUFFER, _shadowMapFBO);
    glViewport(0, 0, SHADOW_MAP_RESOLUTION, SHADOW_MAP_RESOLUTION);
    glClear(GL_DEPTH_BUFFER_BIT);

    lightShader->Bind();
    lightShader->SetMatrix4x4("model", glm::identity<glm::mat4>());
    if (!_wireframe)
        _generator->Draw();
    grid.Draw();
}

void Editor::Run() {

    // Skybox setup
    auto skybox = Mesh::Cube();
    auto skyboxShader = Shader::GetShaderByName("skybox");

    // Grid setup
    auto floor = Mesh::Plane(150.0f);
    auto floorShader = Shader::GetShaderByName("floor");
    auto grid = SceneObject(floor, floorShader);
    _shadowCamera->SetPosition(glm::vec3(9,12,15));
    _shadowCamera->LookAt(glm::vec3(0,0,0));

    SDL_GetWindowSize(_window, &_windowWidth, &_windowHeight);

    auto quad = Mesh::Quad();
    auto lightShader = Shader::LoadShader("assets/shaders/shadow.vert", "assets/shaders/empty.frag", "light");
    auto postProcessShader = Shader::LoadShader("assets/shaders/post_process.vert", "assets/shaders/post_process.frag", "postprocess");
    postProcessShader->SetTexture2D(GL_TEXTURE0, _albedoTexture);
    postProcessShader->SetTexture2D(GL_TEXTURE1, _normalTexture);
    postProcessShader->SetTexture2D(GL_TEXTURE2, _positionTexture);
    postProcessShader->SetTexture2D(GL_TEXTURE3, _depthBuffer);
    postProcessShader->SetTexture2D(GL_TEXTURE4, _shadowMapTexture);
    postProcessShader->SetTexture2D(GL_TEXTURE5, _postProcessMask);
    _generator = Generator::GetInstance();

    _running = true;
    while (_running) {
        _eventSystem->ProcessEvents();

        if (_settingsChanged || _footprint->WasModified() || _forceUpdates) {
            _generator->SetFootprint(_footprint->GetOutline());
            _generator->RefreshModel();
        }

        if (_cameraControlMode == ORBIT) {
            auto position = PolarToWorld(_cameraOrbitPosition) + _cameraCenter;
            _camera->SetPosition(position);
            _camera->LookAt(_cameraCenter);
        }
        else {
            auto yaw = glm::rotate(glm::identity<glm::mat4>(), glm::radians(_cameraRotation.x), glm::vec3(0.0f, 1.0f, 0.0f));
            auto pitch = glm::rotate(glm::identity<glm::mat4>(), glm::radians(_cameraRotation.y), glm::vec3(-1.0f, 0.0f, 0.0f));
            auto rotation = yaw * pitch;

             _cameraPosition += yaw * glm::vec4(_wishDirection, 1) * 0.025f;
            _camera->SetPosition(_cameraPosition);
            _camera->LookAt(_cameraPosition + glm::vec3(rotation * glm::vec4(0, 0, 1, 1)));
        }

        Shader::SetGlobalMatrix4x4("light", _shadowCamera->GetMatrix());
        Shader::SetGlobalMatrix4x4("view", _camera->GetMatrix());
        Shader::SetGlobalVec3("camera_pos", _camera->GetPosition());

        RenderLightmap(grid, lightShader);
        RenderScene(skybox, skyboxShader, grid);
        RenderScreeQuad(quad, postProcessShader);

        DrawUI();
        SDL_GL_SwapWindow(_window);

        // Limit framerate so my poor GPU does not explode
        // SDL_Delay(10);
    }

    SDL_GL_DestroyContext(_context);
    SDL_DestroyWindow(_window);
    SDL_Quit();
}

void Editor::RegisterEvent(Uint32 event, std::function<bool(SDL_Event *)> callback) {
    _eventSystem->RegisterEvent(event, callback);
}