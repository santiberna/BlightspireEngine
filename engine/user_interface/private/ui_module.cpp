#include "ui_module.hpp"
#include "application_module.hpp"
#include "canvas.hpp"
#include "input/input_device_manager.hpp"
#include "renderer.hpp"
#include "renderer_module.hpp"
#include "time_module.hpp"

/////////////////////////////////////////
#include "graphics_context.hpp"
#include "graphics_resources.hpp"
#include "new_api.hpp"
#include "resource_management/image_resource_manager.hpp"
#include "resources/texture.hpp"

using namespace bb;
static bb::UIContext context {};

struct TestElement : public bb::UINode
{
    ResourceHandle<GPUImage> texture {};

    // Return whether input has been consumed or not.
    bool processInput(
        UIContext& context,
        const UITransform& canvas_transform,
        const UIInput& input) override
    {
        return false;
    }

    // Not const to allow animations and interpolations.
    virtual void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override
    {
        UINodeDraw draw {};
        draw.texture_index = texture.getIndex();
        draw.canvas_transform = canvas_transform;

        out.push_back(draw);
    }
};

TestElement element {};
TestElement element2 {};
TestElement element3 {};

/////////////////////////////////////////////////

ModuleTickOrder UIModule::Init(Engine& engine)
{
    const glm::vec2 extend = engine.GetModule<ApplicationModule>().DisplaySize();
    _viewport = std::make_unique<Viewport>(extend);
    Viewport::SetScaleMultiplier(Viewport::CalculateScaleMultiplierFromVerticalResolution(extend.y));
    _graphicsContext = engine.GetModule<RendererModule>().GetGraphicsContext();

    auto& images = engine.GetModule<RendererModule>().GetGraphicsContext()->Resources()->GetImageResourceManager();

    bb::Image2D image = bb::Image2D::fromFile("assets/test_ui.png").value();
    auto handle = images.Create(image, bb::TextureFlags::COMMON_FLAGS, "TestUI");

    element.texture = handle;
    element.transform.size = { 0.5f, 0.5f };
    element.transform.pivot = { -1, -1 };

    element2.texture = handle;
    element2.transform.size = { 0.5, 0.5 };
    element2.transform.position = { -1, -1 };
    element2.transform.pivot = { 1, 1 };

    element3.texture = handle;
    element3.transform.size = { 0.5, 0.5 };
    element3.transform.position = { -1, -1 };
    element3.transform.pivot = { 1, 1 };

    element2.setParent(&element);
    element3.setParent(&element2);

    context.pushMenu(element);
    engine.GetModule<RendererModule>().GetGraphicsContext()->UpdateBindlessSet();

    return ModuleTickOrder::ePostTick;
}

void UIModule::Tick(Engine& engine)
{
    uiInputContext._gamepadHasFocus = engine.GetModule<ApplicationModule>().GetInputDeviceManager().IsGamepadAvailable();
    uiInputContext.deltatime = engine.GetModule<TimeModule>().GetRealDeltatime();

    InputManagers inputManagers {
        .inputDeviceManager = engine.GetModule<ApplicationModule>().GetInputDeviceManager(),
        .actionManager = engine.GetModule<ApplicationModule>().GetActionManager()
    };

    _viewport->Update(inputManagers, uiInputContext);
    uiInputContext._hasInputBeenConsumed = false;
}

void UIModule::SubmitDrawInfo(std::vector<QuadDrawInfo>& out)
{
    // Hardcoded screen size and ratio
    constexpr float WIDTH = 1920.0f;
    constexpr float HEIGHT = 1080.0f;

    UIFrameInfo info {};
    info.screen_size = { WIDTH, HEIGHT };

    std::vector<UINodeDraw> draws {};
    context.draw(draws, info);

    out.reserve(out.size() + draws.size());
    for (auto& draw : draws)
    {
        QuadDrawInfo info {};
        info.color = draw.color;
        info.textureIndex = draw.texture_index;
        info.useRedAsAlpha = draw.red_as_alpha;
        info.uvMin = draw.uv_min;
        info.uvMax = draw.uv_max;

        glm::vec2 top_left = draw.canvas_transform.position - draw.canvas_transform.size * (draw.canvas_transform.pivot + 1.0f);
        glm::vec2 translation = top_left * 0.5f * glm::vec2(WIDTH, HEIGHT) + 0.5f * glm::vec2(WIDTH, HEIGHT);
        glm::vec2 size = draw.canvas_transform.size * glm::vec2(WIDTH, HEIGHT);

        glm::mat4 matrix {};
        matrix[0][0] = size.x;
        matrix[1][1] = size.y;
        matrix[3][0] = translation.x;
        matrix[3][1] = translation.y;
        matrix[3][3] = 1.0f;

        info.matrix = matrix;
        out.push_back(info);
    }
}