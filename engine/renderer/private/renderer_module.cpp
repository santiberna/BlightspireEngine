#include "renderer_module.hpp"

#include "animation_system.hpp"
#include "application_module.hpp"
#include "ecs_module.hpp"
#include "engine.hpp"
#include "graphics_context.hpp"
#include "particle_module.hpp"
#include "renderer.hpp"
#include "ui_module.hpp"
#include "vulkan_context.hpp"

#include <imgui.h>
#include <implot.h>
#include <memory>
#include <time_module.hpp>

RendererModule::RendererModule()
{
}

ModuleTickOrder RendererModule::Init(Engine& engine)
{
    auto& ecs = engine.GetModule<ECSModule>();
    auto& app = engine.GetModule<ApplicationModule>();

    _context = std::make_shared<GraphicsContext>(app.GetWindowHandle());
    _renderer = std::make_shared<Renderer>(engine.GetModule<ApplicationModule>(),
        engine.GetModule<UIModule>().GetViewport(), _context, ecs);

    ecs.AddSystem<AnimationSystem>();

    if (ApplicationModule* applicationModule = engine.TryGetModule<ApplicationModule>())
        _onViewportResizedSubscription = applicationModule->_onViewportResized.Add(this, &RendererModule::OnViewportResized);

    return ModuleTickOrder::eRender;
}

void RendererModule::Shutdown([[maybe_unused]] Engine& engine)
{
    vk::Device device = _context->GetVulkanContext()->Device();
    device.waitIdle();
    _renderer.reset();
    _context.reset();
}

void RendererModule::Tick([[maybe_unused]] Engine& engine)
{
    auto dt = engine.GetModule<TimeModule>().GetDeltatime();
    _renderer->Render(dt.value);
}

std::vector<ResourceHandle<GPUModel>> RendererModule::LoadModels(const std::vector<CPUModel>& cpuModels)
{
    ZoneScopedN("Loading models into Renderer");
    auto result = _renderer->LoadModels(cpuModels);
    _renderer->UpdateBindless();

    return result;
}

void RendererModule::OnViewportResized(const ApplicationModule::ViewportResize& resize)
{
    if (_renderer)
        _renderer->ResizeViewport(resize.size);
}