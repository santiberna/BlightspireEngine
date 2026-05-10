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
#include "resource_management/image_resource_manager.hpp"
#include "resources/texture.hpp"

#include "spdlog/spdlog.h"
#include "ui/core.hpp"
#include "ui/resources.hpp"
#include "ui/widgets/button.hpp"

using namespace bb;
static bb::UIContext context {};

struct TestElement : public bb::UIMenu
{
    ResourceHandle<GPUImage> texture {};

    TestElement()
        : bb::UIMenu()
    {
        flags.set(UINodeFlags::INTERACTABLE);
    }

    // Return whether input has been consumed or not.
    bool processInput(
        UIContext& context,
        const UITransform& canvas_transform,
        const UIInput& input) override
    {
        if (const auto* cursor = std::get_if<UICursorInput>(&input))
        {
            if (cursor->input == UIInputType::HELD)
                transform.position = cursor->cursor_location;

            return true;
        }
        else if (const auto* navigation = std::get_if<UINavigationInput>(&input))
        {
            return false;
        }
        return false;
    }

    // Not const to allow animations and interpolations.
    void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override
    {
        UINodeDraw draw {};
        draw.texture_index = texture.getIndex();
        draw.canvas_transform = canvas_transform;

        out.push_back(draw);
    }

    bb::UIMenuSetup setup() override
    {
        bb::UIMenuSetup setup {};
        setup.flags = { UIConfigFlags::GENERATE_AUTO_NAVIGATION, UIConfigFlags::POP_ON_BACK_INPUT, UIConfigFlags::NO_RENDER_PREVIOUS };
        setup.selected_element = this;

        return setup;
    }
};

TestElement element {};
UIMenu test_menu {};
bb::UIButton button {};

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

    context.pushMenu(element);
    engine.GetModule<RendererModule>().GetGraphicsContext()->UpdateBindlessSet();

    UIResources resources = UIResources::Load(*engine.GetModule<RendererModule>().GetGraphicsContext());

    button.style.normal = resources.button_style.normalImage;
    button.style.hovered = resources.button_style.hoveredImage;
    button.style.pressed = resources.button_style.pressedImage;

    test_menu.transform.size = { 0.15f, 0.1f };
    button.on_press = Callback([]()
        { spdlog::info("Hello World!"); });
    button.setParent(&test_menu);
    context.pushMenu(test_menu);

    return ModuleTickOrder::ePostTick;
}

void UIModule::Tick(Engine& engine)
{
    auto& input = engine.GetModule<ApplicationModule>();

    i32 x {};
    i32 y {};
    input.GetInputDeviceManager().GetMousePosition(x, y);

    glm::vec2 float_pos = { x, y };
    glm::vec2 screen_size = input.DisplaySize();

    UICursorInput cursor {};
    cursor.cursor_location = (float_pos / screen_size) * 2.0f - 1.0f;

    if (input.GetInputDeviceManager().IsMouseButtonPressed(MouseButton::eBUTTON_LEFT))
    {
        cursor.input = UIInputType::PRESS;
    }
    else if (input.GetInputDeviceManager().IsMouseButtonReleased(MouseButton::eBUTTON_LEFT))
    {
        cursor.input = UIInputType::RELEASE;
    }
    else if (input.GetInputDeviceManager().IsMouseButtonHeld(MouseButton::eBUTTON_LEFT))
    {
        cursor.input = UIInputType::HELD;
    }

    context.handleInput(cursor);

    // _viewport->Update(inputManagers, uiInputContext);
    // uiInputContext._hasInputBeenConsumed = false;
}

void UIModule::SubmitDrawInfo(std::vector<QuadDrawInfo>& out, const glm::vec2& screen_size, bb::MillisecondsF32 dt)
{
    UIFrameInfo info {};
    info.screen_size = screen_size;
    info.dt = dt;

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
        glm::vec2 translation = top_left * 0.5f * screen_size + 0.5f * screen_size;
        glm::vec2 size = draw.canvas_transform.size * screen_size;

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