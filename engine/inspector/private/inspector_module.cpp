#define IMGUI_DEFINE_MATH_OPERATORS

#include "inspector_module.hpp"

#include "editor.hpp"
#include "game_module.hpp"
#include "gpu_scene.hpp"
#include "graphics_context.hpp"
#include "imgui_backend.hpp"
#include "imgui_internal.h"
#include "implot.h"
#include "magic_enum.hpp"
#include "main_script.hpp"
#include "menus/particle_editor.hpp"
#include "menus/performance_tracker.hpp"
#include "passes/debug_pass.hpp"
#include "passes/shadow_pass.hpp"
#include "pathfinding_module.hpp"
#include "physics/collision.hpp"
#include "physics_module.hpp"
#include "renderer.hpp"
#include "renderer_module.hpp"
#include "scripting_context.hpp"
#include "scripting_module.hpp"
#include "settings.hpp"
#include "tonemapping_functions.hpp"
#include "tracy/Tracy.hpp"
#include "vulkan_context.hpp"
#include "input/input_device_manager.hpp"

#include "components/static_mesh_component.hpp"
#include "components/wants_shadows_updated.hpp"

#include "imgui_sdl_include.hpp"
#include "vma_include.hpp"

#include <spdlog/spdlog.h>
#include <misc/cpp/imgui_stdlib.h>
#include <filesystem>

#include "graphics_resources.hpp"
#include "resource_management/image_resource_manager.hpp"

InspectorModule::InspectorModule() = default;

InspectorModule::~InspectorModule()
{
}

void DumpVMAStats(Engine& engine);
void DrawRenderStats(Engine& engine);
void DrawBloomSettings(Settings& settings);
void DrawSSAOSettings(Settings& settings);
void DrawFXAASettings(Settings& settings);
void DrawFogSettings(Settings& settings);
void DrawTonemappingSettings(Settings& settings);
void DrawLightingSettings(Settings& settings);
void DrawSettingsFileDialog(Engine& engine, DataStore<Settings>& settings);
void DrawShadowMapInspect(Engine& engine, ImGuiBackend& imguiBackend);

inline void SetupImGuiStyle();

bb::Flags<InputCaptureBits> InspectorModule::ProcessInput(const SDL_Event& event)
{
    ImGui_ImplSDL3_ProcessEvent(&event);

    auto& io = ImGui::GetIO();
    bb::Flags<InputCaptureBits> capture {};

    if (io.WantCaptureKeyboard && !_viewportOwnsKeyboard)
    {
        capture.set(InputCaptureBits::KEYBOARD);
    }

    if (io.WantCaptureMouse && !_viewportOwnsMouse)
    {
        capture.set(InputCaptureBits::MOUSE);
    }

    return capture;
}

ModuleTickOrder InspectorModule::Init(Engine& engine)
{
    ImGui::CreateContext();
    ImPlot::CreateContext();

    SetupImGuiStyle();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad; // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigWindowsMoveFromTitleBarOnly = true;

    io.Fonts->AddFontFromFileTTF("assets/fonts/Roboto-Medium.ttf", 16.0f);

    auto& ecs = engine.GetModule<ECSModule>();
    auto& renderer = engine.GetModule<RendererModule>();
    auto& window = engine.GetModule<ApplicationModule>();

    _imguiBackend = std::make_shared<ImGuiBackend>(
        renderer.GetRenderer()->GetContext(),
        window, renderer.GetRenderer()->GetSwapChain(),
        renderer.GetRenderer()->GetGBuffers());

    if (RendererModule* rendererModule = engine.TryGetModule<RendererModule>())
        RefreshViewportResources(rendererModule);

    _editor = std::make_unique<Editor>(ecs);
    _performanceTracker = std::make_unique<PerformanceTracker>();
    _particleEditor = std::make_unique<ParticleEditor>(engine.GetModule<ParticleModule>(), ecs);

    // Load imgui template layout if none exists
    const std::string templateLayoutPath = "imgui_template_layout.ini";
    const std::string userPath = io.IniFilename;

    if (!std::filesystem::exists(userPath))
    {
        ImGui::LoadIniSettingsFromDisk(templateLayoutPath.c_str());
        ImGui::SaveIniSettingsToDisk(userPath.c_str());
    }

    return ModuleTickOrder::ePostTick;
}

void InspectorModule::Shutdown(Engine& engine)
{
    engine.GetModule<RendererModule>().GetRenderer()->FlushCommands();
    _imguiBackend.reset();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
}

void InspectorModule::Tick([[maybe_unused]] Engine& engine)
{
    if (ApplicationModule* appModule = engine.TryGetModule<ApplicationModule>())
    {
        ImGuiIO& io = ImGui::GetIO();
        if (appModule->GetMouseHidden())
            io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
        else
            io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    }

    _imguiBackend->NewFrame();
    ImGui::NewFrame();
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    _performanceTracker->Update();

    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::Button("Reload Game"))
        {
            spdlog::info("Hot reloaded environment!");
            auto& game = engine.GetModule<GameModule>();
            game.SetNextScene(engine.GetModule<ScriptingModule>().GetMainScriptPath());
        }

        if (ImGui::BeginMenu("Renderer"))
        {
            ImGui::MenuItem("Settings file dialog", nullptr, &_openWindows["Settings File Dialog"]);
            ImGui::MenuItem("Performance Tracker", nullptr, &_openWindows["Performance"]);
            ImGui::MenuItem("Draw Stats", nullptr, &_openWindows["RenderStats"]);
            ImGui::MenuItem("Shadow map visualisation", nullptr, &_openWindows["Shadow Map"]);
            ImGui::MenuItem("Bloom Settings", nullptr, &_openWindows["Bloom"]);
            ImGui::MenuItem("SSAO Settings", nullptr, &_openWindows["SSAO"]);
            ImGui::MenuItem("FXAA Settings", nullptr, &_openWindows["FXAA"]);
            ImGui::MenuItem("Fog Settings", nullptr, &_openWindows["Fog"]);
            ImGui::MenuItem("Tonemapping Settings", nullptr, &_openWindows["Tonemapping"]);
            ImGui::MenuItem("Lighting Settings", nullptr, &_openWindows["Lighting"]);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Editor"))
        {
            ImGui::MenuItem("Hierarchy", nullptr, &_openWindows["Hierarchy"]);

            ImGui::MenuItem("Entity editor", nullptr, &_openWindows["EntityEditor"]);

            ImGui::MenuItem("Particle editor", nullptr, &_openWindows["ParticleEditor"]);

            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Systems"))
        {
            for (const auto& system : engine.GetModule<ECSModule>().GetSystems())
            {
                ImGui::MenuItem(system->GetName().data(), nullptr, &_openWindows[system->GetName().data()]);
            }

            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Save Settings"))
        {
            engine.GetModule<RendererModule>().GetRenderer()->GetSettings().Write();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Debug Drawing"))
        {
            auto& physicsModule = engine.GetModule<PhysicsModule>();

            ImGui::SeparatorText("Physics");

            auto displayLayerToggle = [&physicsModule](JPH::ObjectLayer layer, const char* name)
            {
                bool state = physicsModule._debugLayersToRender.contains(layer);
                ImGui::Checkbox(name, &state);

                if (state)
                    physicsModule._debugLayersToRender.emplace(layer);
                else
                    physicsModule._debugLayersToRender.erase(layer);
            };

            displayLayerToggle(PhysicsObjectLayer::ePLAYER, "Player");
            displayLayerToggle(PhysicsObjectLayer::eINTERACTABLE, "Interactables");
            displayLayerToggle(PhysicsObjectLayer::eENEMY, "Enemies");
            displayLayerToggle(PhysicsObjectLayer::ePROJECTILE, "Projectiles");
            displayLayerToggle(PhysicsObjectLayer::eSTATIC, "Static Geometry (SLOW)");

            if (ImGui::TreeNodeEx("Raycasts", 0))
            {
                ImGui::Checkbox("Enable", &physicsModule._drawRays);
                if (ImGui::Checkbox("Clear per frame", &physicsModule._clearDrawnRaysPerFrame))
                {
                    if (physicsModule._clearDrawnRaysPerFrame)
                        physicsModule.ResetPersistentDebugLines(); // we have to do this to remove all lines
                }

                if (!physicsModule._drawRays)
                    physicsModule.ResetPersistentDebugLines();

                ImGui::TreePop();
            }

            ImGui::SeparatorText("Pathfinding");

            auto& pathfindingModule = engine.GetModule<PathfindingModule>();

            bool enabled = pathfindingModule.GetDebugDrawState();
            ImGui::Checkbox("Paths", &enabled);
            pathfindingModule.SetDebugDrawState(enabled);

            ImGui::EndMenu();
        }

        if(ImGui::Button("Dump VMA stats"))
        {
            DumpVMAStats(engine);
        }

        // This should be at the end of the menu bar
        if (ImGui::Button("Exit Program"))
        {
            engine.RequestShutdown(0);
        }

        ImGui::EndMainMenuBar();
    }

    DrawViewport(engine);

    if (_openWindows["Hierarchy"])
    {
        _editor->DrawHierarchy();
    }

    if (_openWindows["EntityEditor"])
    {
        _editor->DrawEntityEditor();
    }

    if (_openWindows["ParticleEditor"])
    {
        _particleEditor->Render();
    }

    if (_openWindows["RenderStats"])
    {
        DrawRenderStats(engine);
    }

    if (_openWindows["Performance"])
    {
        _performanceTracker->Render();
    }

    if (_openWindows["Shadow Map"])
    {
        DrawShadowMapInspect(engine, *_imguiBackend);
    }

    Settings& settings = engine.GetModule<RendererModule>().GetRenderer()->GetSettingsData();

    if (_openWindows["Bloom"])
    {
        DrawBloomSettings(settings);
    }

    if (_openWindows["SSAO"])
    {
        DrawSSAOSettings(settings);
    }

    if (_openWindows["FXAA"])
    {
        DrawFXAASettings(settings);
    }

    if (_openWindows["Fog"])
    {
        DrawFogSettings(settings);
    }

    if (_openWindows["Tonemapping"])
    {
        DrawTonemappingSettings(settings);
    }

    if (_openWindows["Lighting"])
    {
        DrawLightingSettings(settings);
    }
    if(_openWindows["Settings File Dialog"])
    {
        DrawSettingsFileDialog(engine, engine.GetModule<RendererModule>().GetRenderer()->GetSettings());
    }

    {
        ZoneNamedN(zz, "System inspect", true);
        for (const auto& system : engine.GetModule<ECSModule>().GetSystems())
        {
            if (_openWindows[system->GetName().data()])
            {
                system->Inspect();
            }
        }
    }

    {
        ZoneNamedN(zz, "ImGui Render", true);
        ImGui::Render();
    }
}

void InspectorModule::DrawViewport(Engine& engine)
{
    ApplicationModule* appModule = engine.TryGetModule<ApplicationModule>();

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0, 0 });
    const bool visible = ImGui::Begin("Viewport", nullptr,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoNavInputs);


    if (visible)
    {
        const ImVec2 availableRegion = ImGui::GetContentRegionAvail();
        const glm::vec2 targetSize = _rendererOutputSize;
        const float scale = std::min(availableRegion.x / targetSize.x, availableRegion.y / targetSize.y);
        const ImVec2 size{ targetSize.x * scale, targetSize.y * scale };

        glm::uvec2 viewportSize = {
            glm::max(glm::uvec2{ 0, 0 }, glm::uvec2{ size.x, size.y })
        };

        UpdateViewportSize(engine, viewportSize);

        // Centre it
        //ImGui::SetCursorPos(ImGui::GetCursorPos() +
        //    ImVec2{ (availableRegion.x - size.x) * 0.5f, (availableRegion.y - size.y) * 0.5f });

        ImGui::Image(_rendererOutputTextureId, size);

        const ImVec2 imageMin = ImGui::GetItemRectMin();
        const ImVec2 imageSize = ImGui::GetItemRectSize();

        const bool hovered = ImGui::IsItemHovered();
        const bool anyClick = ImGui::IsMouseClicked(ImGuiMouseButton_Left)
            || ImGui::IsMouseClicked(ImGuiMouseButton_Right)
            || ImGui::IsMouseClicked(ImGuiMouseButton_Middle);

        if (hovered && anyClick)
            _viewportDragging = true;

        if (!ImGui::IsAnyMouseDown())
            _viewportDragging = false;

        _viewportOwnsMouse = _viewportDragging || (hovered && !ImGui::IsAnyItemActive());
        _viewportOwnsKeyboard = ImGui::IsWindowFocused();

        if (imageSize.x > 0.0f && imageSize.y > 0.0f)
        {
            if (appModule)
            {
                appModule->GetInputDeviceManager().SetMouseRemap(
                    {
                        .active = true,
                        .origin = { imageMin.x, imageMin.y },
                        .scale = glm::vec2{ 1.0f }
                    });
            }
        }
    }
    else
    {
        _viewportOwnsMouse = false;
        _viewportOwnsKeyboard = false;
        _viewportDragging = false;
        if (appModule)
            appModule->GetInputDeviceManager().SetMouseRemap({});

    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void InspectorModule::UpdateViewportSize(Engine& engine, glm::uvec2 size)
{
    if (size.x == 0 || size.y == 0)
        return;

    if (size != _candidateViewportRegionSize)
    {
        _candidateViewportRegionSize = size;
        _resizeTimeout = 0.2f;
    }
    else
        _resizeTimeout -= ImGui::GetIO().DeltaTime;

    const bool settled = _resizeTimeout <= 0.0f && !ImGui::IsMouseDown(ImGuiMouseButton_Left);
    if (settled && _lastBroadcastedViewportRegionSize != _candidateViewportRegionSize)
    {
        if (ApplicationModule* applicationModule = engine.TryGetModule<ApplicationModule>())
        {
            _lastBroadcastedViewportRegionSize = _candidateViewportRegionSize;

            glm::uvec2 topLeftPosition = glm::uvec2(ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y);

            ApplicationModule::ViewportResize viewportResizeArg{
                .topLeft = topLeftPosition,
                .size = _lastBroadcastedViewportRegionSize
            };

            applicationModule->_onViewportResized.Broadcast(viewportResizeArg);
            RefreshViewportResources(engine.TryGetModule<RendererModule>());
        }
    }
}

void InspectorModule::RefreshViewportResources(RendererModule* rendererModule)
{
    if (_imguiBackend && rendererModule)
    {
        const GPUImage* outputImage = rendererModule->GetRenderer()->GetContext()->Resources()->GetImageResourceManager().Access(rendererModule->GetRenderer()->GetOutputImage());

        _rendererOutputTextureId = _imguiBackend->GetTexture(rendererModule->GetRenderer()->GetOutputImage());

        _rendererOutputSize = glm::vec2{
            outputImage->width,
            outputImage->height
        };
    }
}


void DrawRenderStats(Engine& engine)
{
    const auto stats = engine.GetModule<RendererModule>().GetRenderer()->GetContext()->GetDrawStats();

    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("Renderer Stats", nullptr, ImGuiWindowFlags_NoResize);

    ImGui::LabelText("Draw calls", "%i", stats.DrawCalls());
    ImGui::LabelText("Triangles", "%i", stats.IndexCount() / 3);
    ImGui::LabelText("Direct draw commands", "%i", stats.DirectDrawCommands());
    ImGui::LabelText("Indirect draw commands", "%i", stats.IndirectDrawCommands());
    ImGui::LabelText("Particles after simulation", "%i", stats.GetParticleCount());
    ImGui::LabelText("Emitters", "%i", stats.GetEmitterCount());

    ImGui::End();
}

void DumpVMAStats(Engine& engine)
{
    char* statsJson {};
    vmaBuildStatsString(engine.GetModule<RendererModule>().GetRenderer()->GetContext()->GetVulkanContext()->MemoryAllocator(), &statsJson, true);

    const char* outputFilePath = "vma_stats.json";
    auto stream = fileIO::OpenWriteStream(outputFilePath);
    if (stream)
    {
        auto& file = stream.value();
        file << statsJson;
    }
    else
    {
        spdlog::error("Failed writing VMA stats to file!");
    }
    vmaFreeStatsString(engine.GetModule<RendererModule>().GetRenderer()->GetContext()->GetVulkanContext()->MemoryAllocator(), statsJson);
}

void DrawBloomSettings(Settings& settings)
{
    auto& bloom = settings.bloom;

    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("Bloom Settings", nullptr, ImGuiWindowFlags_NoResize);
    ImGui::InputFloat("Strength", &bloom.strength, 0.5f, 2.0f);
    ImGui::InputFloat("Gradient strength", &bloom.gradientStrength, 0.05f, 0.1f, "%.00005f");
    ImGui::InputFloat("Filter radius", &bloom.filterRadius, 0.005f, 0.02f, "%.0005f");
    ImGui::InputFloat("Max brightness extraction", &bloom.maxBrightnessExtraction, 1.0f, 5.0f);
    ImGui::InputFloat3("Color weights", &bloom.colorWeights[0], "%.00005f");
    ImGui::End();
}

void DrawSSAOSettings(Settings& settings)
{
    auto& ssao = settings.ssao;

    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("SSAO Settings", nullptr, ImGuiWindowFlags_NoResize);
    ImGui::DragFloat("AO strength", &ssao.strength, 0.1f, 0.0f, 16.0f);
    ImGui::DragFloat("Bias", &ssao.bias, 0.001f, 0.0f, 0.1f);
    ImGui::DragFloat("Radius", &ssao.radius, 0.05f, 0.0f, 2.0f);
    ImGui::DragFloat("Minimum AO distance", &ssao.minDistance, 0.05f, 0.0f, 1.0f);
    ImGui::DragFloat("Maximum AO distance", &ssao.maxDistance, 0.05f, 0.0f, 1.0f);
    ImGui::End();
}

void DrawFXAASettings(Settings& settings)
{
    auto& fxaa = settings.fxaa;

    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("FXAA Settings", nullptr, ImGuiWindowFlags_NoResize);
    ImGui::Checkbox("Enable FXAA", &fxaa.enableFXAA);
    ImGui::DragFloat("Edge treshold min", &fxaa.edgeThresholdMin, 0.001f, 0.0f, 1.0f);
    ImGui::DragFloat("Edge treshold max", &fxaa.edgeThresholdMax, 0.001f, 0.0f, 1.0f);
    ImGui::DragFloat("Subpixel quality", &fxaa.subPixelQuality, 0.01f, 0.0f, 1.0f);
    ImGui::DragInt("Iterations", &fxaa.iterations, 1, 1, 128);
    ImGui::End();
}

void DrawFogSettings(Settings& settings)
{
    auto& fog = settings.fog;

    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("Fog Settings", nullptr, ImGuiWindowFlags_NoResize);
    ImGui::ColorPicker3("Color", &fog.color.x);
    ImGui::DragFloat("Density", &fog.density, 0.01f);
    ImGui::End();
}

void DrawTonemappingSettings(Settings& settings)
{
    auto& tonemapping = settings.tonemapping;

    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("Tonemapping Settings", nullptr, ImGuiWindowFlags_NoResize);
    ImGui::SeparatorText("Tonemapping");
    ImGui::SliderFloat("Exposure", &tonemapping.exposure, 0.0f, 2.0f);

    bb::i32 value = static_cast<bb::i32>(tonemapping.tonemappingFunction);
    bb::i32 i { 0 };
    for (const auto& name : magic_enum::enum_names<TonemappingFunctions>())
    {
        ImGui::RadioButton(name.data(), &value, i++);
    }
    tonemapping.tonemappingFunction = static_cast<TonemappingFunctions>(value);

    ImGui::Checkbox("##V", &tonemapping.enableVignette);
    ImGui::SameLine();
    ImGui::SeparatorText("Vignette");
    ImGui::BeginDisabled(!tonemapping.enableVignette);
    ImGui::SliderFloat("Intensity##V", &tonemapping.vignetteIntensity, 0.0f, 2.0f);
    ImGui::EndDisabled();

    ImGui::Checkbox("##LD", &tonemapping.enableLensDistortion);
    ImGui::SameLine();
    ImGui::SeparatorText("Lens Distortion");
    ImGui::BeginDisabled(!tonemapping.enableLensDistortion);
    ImGui::SliderFloat("Intensity##LD", &tonemapping.lensDistortionIntensity, -2.0f, 2.0f);
    ImGui::SliderFloat("Cubic Intensity", &tonemapping.lensDistortionCubicIntensity, -2.0f, 2.0f);
    ImGui::SliderFloat("Screen Scale", &tonemapping.screenScale, 0.0f, 2.0f);
    ImGui::EndDisabled();

    ImGui::Checkbox("##Tone", &tonemapping.enableToneAdjustments);
    ImGui::SameLine();
    ImGui::SeparatorText("Tone");
    ImGui::BeginDisabled(!tonemapping.enableToneAdjustments);
    ImGui::DragFloat("Brightness", &tonemapping.brightness, 0.005f);
    ImGui::DragFloat("Contrast", &tonemapping.contrast, 0.005f);
    ImGui::DragFloat("Saturation", &tonemapping.saturation, 0.005f);
    ImGui::DragFloat("Vibrance", &tonemapping.vibrance, 0.005f);
    ImGui::SliderFloat("Hue", &tonemapping.hue, 0.0f, 1.0f);
    ImGui::EndDisabled();

    // Pixelization
    ImGui::Checkbox("##Pixelization", &tonemapping.enablePixelization);
    ImGui::SameLine();
    ImGui::SeparatorText("Pixelization");
    ImGui::BeginDisabled(!tonemapping.enablePixelization);
    ImGui::DragFloat("Min Pixel Size", &tonemapping.minPixelSize, 0.01f);
    ImGui::DragFloat("Max Pixel Size", &tonemapping.maxPixelSize, 0.01f);
    ImGui::DragFloat("Pixelization Levels", &tonemapping.pixelizationLevels, 0.01f);
    ImGui::DragFloat("Pixelization Depth Bias", &tonemapping.pixelizationDepthBias, 1.0f);
    ImGui::EndDisabled();

    // Fixed palette
    ImGui::Checkbox("##Color Palette", &tonemapping.enablePalette);
    ImGui::SameLine();
    ImGui::SeparatorText("Color Palette");
    ImGui::BeginDisabled(!tonemapping.enablePalette);
    ImGui::DragFloat("Dither Amount", &tonemapping.ditherAmount, 0.01f);
    ImGui::DragFloat("Palette Amount", &tonemapping.paletteAmount, 0.01f);

    // Iterate over the palette vector
    for (bb::usize i = 0; i < tonemapping.palette.size();)
    {
        // Push a unique ID so that ImGui can differentiate each item
        ImGui::PushID(static_cast<int>(i));

        // Display a color editor for the current palette color
        // Casting the glm::vec4 pointer to a float pointer is safe if glm::vec4 is 4 floats.
        ImGui::ColorEdit4("Color", &tonemapping.palette[i].x, ImGuiColorEditFlags_NoInputs);

        ImGui::SameLine();

        // "X" button for removal
        if (ImGui::Button("X"))
        {
            // Erase the element at the current index and continue without incrementing i,
            // since the next element shifts into the current index.
            tonemapping.palette.erase(tonemapping.palette.begin() + i);
            ImGui::PopID();
            continue;
        }

        ImGui::PopID();
        i++; // Only increment when no deletion occurs
    }

    // A separator for clarity
    ImGui::Separator();

    // Button to add the new color to the palette
    if (ImGui::Button("Add Color"))
    {
        tonemapping.palette.push_back(glm::vec4(1.0f));
    }
    ImGui::EndDisabled();

    ImGui::SeparatorText("Procedural Sky");
    ImGui::ColorEdit3("Sky Color", &tonemapping.skyColor.x);
    ImGui::ColorEdit3("Sun Color", &tonemapping.sunColor.x);
    ImGui::ColorEdit3("Clouds Color", &tonemapping.cloudsColor.x);
    ImGui::ColorEdit3("Void Color", &tonemapping.voidColor.x);
    ImGui::DragFloat("Clouds Speed", &tonemapping.cloudsSpeed);
    ImGui::ColorEdit3("Water Color", &tonemapping.waterColor.x);
    ImGui::DragFloat("Water Color intensity", &tonemapping.waterColor.w, 0.01f, 0.0f, 100.0f);

    ImGui::End();
}

void DrawLightingSettings(Settings& settings)
{
    auto& lighting = settings.lighting;

    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("Lighting Settings", nullptr, ImGuiWindowFlags_NoResize);
    ImGui::DragFloat("Ambient Strength", &lighting.ambientStrength, 0.01f, 0.0f, 16.0f);
    ImGui::DragFloat("Ambient Shadow Strength", &lighting.ambientShadowStrength, 0.01f, 0.0f, 1.0f);
    ImGui::DragFloat("Decals Normal Wrap Threshold", &lighting.decalNormalThreshold, 0.1f, 0.0f, 180.0f);

    ImGui::End();
}

void DrawSettingsFileDialog(Engine& engine, DataStore<Settings>& settings)
{
    ImGui::Begin("Renderer settings file dialog", nullptr);

    bool settingsHasCurrent = !settings.GetCurrentPath().empty();

    if(!settingsHasCurrent)
    {
        ImGui::BeginDisabled();
    }

    if(ImGui::Button("Save changes"))
    {
        engine.GetModule<RendererModule>().GetRenderer()->GetSettings().Write();
    }

    if(!settingsHasCurrent)
    {
        ImGui::EndDisabled();
    }

    static std::string buf;
    ImGui::InputText("Name", &buf);

    ImGui::SameLine();

    bool canCreatenew =
        !buf.empty() &&
        !settings.GetCurrentPath().empty();

    if(!canCreatenew)
    {
        ImGui::BeginDisabled();
    }

    if(ImGui::Button("Create & Copy current"))
    {
        std::string path = std::string("game/config/renderer/") + buf + ".json";
        auto wStream = fileIO::OpenWriteStream(path);

        auto rStream = fileIO::OpenReadStream(settings.GetCurrentPath());
        if(rStream && wStream)
        {
            wStream.value() << rStream.value().rdbuf();
        }

        buf.clear();
    }

    if(!canCreatenew)
    {
        ImGui::EndDisabled();
    }

    std::vector<std::string> files = fileIO::ListFilesInDirectory("game/config/renderer");

    for(const auto& file : files)
    {
        size_t index = file.find(".json");
        ImGui::Text("%s", index != std::string::npos ? file.substr(0, index).c_str() : file.c_str());

        ImGui::SameLine();

        std::string str = "game/config/renderer/";
        str.append(file);
        if(str == settings.GetCurrentPath())
        {
            ImGui::Text("Current");
        }
        else
        {
            ImGui::PushID(str.c_str());
            if(ImGui::Button("Set as path"))
            {
                engine.GetModule<RendererModule>().GetRenderer()->FlushCommands();
                settings.SetPathAndReimport(str);
            }
            ImGui::PopID();
        }
    }

    ImGui::End();
}

void DrawShadowMapInspect(Engine& engine, ImGuiBackend& imguiBackend)
{
    static ImTextureID textureID = imguiBackend.GetTexture(engine.GetModule<RendererModule>().GetRenderer()->GetGPUScene().StaticShadow());
    static ImTextureID textureID2 = imguiBackend.GetTexture(engine.GetModule<RendererModule>().GetRenderer()->GetGPUScene().DynamicShadow());
    ImGui::SetNextWindowSize({ 0.f, 0.f });
    ImGui::Begin("Directional Light Shadow Map View", nullptr, ImGuiWindowFlags_NoResize);
    ImGui::Image(textureID, ImVec2(512, 512));
    ImGui::Image(textureID2, ImVec2(512, 512));
    if (ImGui::Button("Force recalculate shadow map"))
    {
        auto view = engine.GetModule<ECSModule>().GetRegistry().view<StaticMeshComponent>();
        for (auto entity : view)
        {
            engine.GetModule<ECSModule>().GetRegistry().emplace_or_replace<WantsShadowsUpdated>(entity);
        }
    }
    ImGui::End();
}

void SetupImGuiStyle()
{
    // Everforest style by DestroyerDarkNess from ImThemes
    ImGuiStyle& style = ImGui::GetStyle();

    style.Alpha = 1.0f;
    style.DisabledAlpha = 0.6000000238418579f;
    style.WindowPadding = ImVec2(6.0f, 3.0f);
    style.WindowRounding = 6.0f;
    style.WindowBorderSize = 1.0f;
    style.WindowMinSize = ImVec2(32.0f, 32.0f);
    style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    style.WindowMenuButtonPosition = ImGuiDir_Left;
    style.ChildRounding = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupRounding = 0.0f;
    style.PopupBorderSize = 1.0f;
    style.FramePadding = ImVec2(5.0f, 1.0f);
    style.FrameRounding = 3.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(8.0f, 4.0f);
    style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
    style.CellPadding = ImVec2(4.0f, 2.0f);
    style.IndentSpacing = 21.0f;
    style.ColumnsMinSpacing = 6.0f;
    style.ScrollbarSize = 13.0f;
    style.ScrollbarRounding = 16.0f;
    style.GrabMinSize = 20.0f;
    style.GrabRounding = 2.0f;
    style.TabRounding = 4.0f;
    style.TabBorderSize = 1.0f;
    style.TabMinWidthForCloseButton = 0.0f;
    style.ColorButtonPosition = ImGuiDir_Right;
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.SelectableTextAlign = ImVec2(0.0f, 0.0f);

    style.Colors[ImGuiCol_Text] = ImVec4(0.8745098114013672f, 0.8705882430076599f, 0.8392156958580017f, 1.0f);
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.5843137502670288f, 0.572549045085907f, 0.5215686559677124f, 1.0f);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 1.0f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 1.0f);
    style.Colors[ImGuiCol_PopupBg] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 1.0f);
    style.Colors[ImGuiCol_Border] = ImVec4(0.3137255012989044f, 0.2862745225429535f, 0.2705882489681244f, 1.0f);
    style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 0.0f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.3137255012989044f, 0.2862745225429535f, 0.2705882489681244f, 1.0f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.4000000059604645f, 0.3607843220233917f, 0.3294117748737335f, 1.0f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.4862745106220245f, 0.43529412150383f, 0.3921568691730499f, 1.0f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.3137255012989044f, 0.2862745225429535f, 0.2705882489681244f, 1.0f);
    style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 1.0f);
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.3137255012989044f, 0.2862745225429535f, 0.2705882489681244f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.4862745106220245f, 0.43529412150383f, 0.3921568691730499f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.4000000059604645f, 0.3607843220233917f, 0.3294117748737335f, 1.0f);
    style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.3137255012989044f, 0.2862745225429535f, 0.2705882489681244f, 1.0f);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.5960784554481506f, 0.5921568870544434f, 0.1019607856869698f, 1.0f);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.5960784554481506f, 0.5921568870544434f, 0.1019607856869698f, 1.0f);
    style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.4000000059604645f, 0.3607843220233917f, 0.3294117748737335f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.4862745106220245f, 0.43529412150383f, 0.3921568691730499f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.4000000059604645f, 0.3607843220233917f, 0.3294117748737335f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.4862745106220245f, 0.43529412150383f, 0.3921568691730499f, 1.0f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_Separator] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.4862745106220245f, 0.43529412150383f, 0.3921568691730499f, 1.0f);
    style.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.4000000059604645f, 0.3607843220233917f, 0.3294117748737335f, 1.0f);
    style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.4862745106220245f, 0.43529412150383f, 0.3921568691730499f, 1.0f);
    style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.3137255012989044f, 0.2862745225429535f, 0.2705882489681244f, 1.0f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.4000000059604645f, 0.3607843220233917f, 0.3294117748737335f, 1.0f);
    style.Colors[ImGuiCol_TabActive] = ImVec4(0.4862745106220245f, 0.43529412150383f, 0.3921568691730499f, 1.0f);
    style.Colors[ImGuiCol_TabUnfocused] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 0.9725490212440491f);
    style.Colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.3137255012989044f, 0.2862745225429535f, 0.2705882489681244f, 1.0f);
    style.Colors[ImGuiCol_PlotLines] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.8392156958580017f, 0.7490196228027344f, 0.4000000059604645f, 1.0f);
    style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.7411764860153198f, 0.7176470756530762f, 0.4196078479290009f, 1.0f);
    style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.8392156958580017f, 0.7490196228027344f, 0.4000000059604645f, 1.0f);
    style.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.8392156958580017f, 0.7490196228027344f, 0.4000000059604645f, 0.6094420552253723f);
    style.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.3098039329051971f, 0.3098039329051971f, 0.3490196168422699f, 1.0f);
    style.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.2274509817361832f, 0.2274509817361832f, 0.2470588237047195f, 1.0f);
    style.Colors[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    style.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.05999999865889549f);
    style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.8392156958580017f, 0.7490196228027344f, 0.4000000059604645f, 0.4313725531101227f);
    style.Colors[ImGuiCol_DragDropTarget] = ImVec4(0.8392156958580017f, 0.7490196228027344f, 0.4000000059604645f, 0.9019607901573181f);
    style.Colors[ImGuiCol_NavHighlight] = ImVec4(0.2352941185235977f, 0.2196078449487686f, 0.2117647081613541f, 1.0f);
    style.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.0f, 1.0f, 1.0f, 0.699999988079071f);
    style.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.800000011920929f, 0.800000011920929f, 0.800000011920929f, 0.2000000029802322f);
    style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.800000011920929f, 0.800000011920929f, 0.800000011920929f, 0.3499999940395355f);
}
