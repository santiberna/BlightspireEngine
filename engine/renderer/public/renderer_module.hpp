#pragma once

#include "module_interface.hpp"
#include "resources/model.hpp"
#include "multicast_delegate.hpp"
#include "application_module.hpp"

#include <memory>

class Renderer;
class ImGuiBackend;
class GraphicsContext;

struct SceneDescription;

class RendererModule final : public ModuleInterface
{
    ModuleTickOrder Init(Engine& engine) final;
    void Shutdown(Engine& engine) final;
    void Tick(Engine& engine) final;

public:
    RendererModule();
    ~RendererModule() override = default;

    NON_COPYABLE(RendererModule);
    NON_MOVABLE(RendererModule);

    std::vector<ResourceHandle<GPUModel>> LoadModels(const std::vector<CPUModel>& cpuModels);

    std::shared_ptr<Renderer> GetRenderer() { return _renderer; }
    std::shared_ptr<GraphicsContext> GetGraphicsContext() { return _context; }

    void OnViewportResized(const ApplicationModule::ViewportResize& resize);
    MulticastDelegate<const ApplicationModule::ViewportResize&>::Connection _onViewportResizedSubscription;


private:
    std::shared_ptr<GraphicsContext> _context;
    std::shared_ptr<Renderer> _renderer;
};
