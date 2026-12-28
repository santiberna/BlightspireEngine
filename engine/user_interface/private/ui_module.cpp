#include "ui_module.hpp"
#include "application_module.hpp"
#include "canvas.hpp"
#include "input/input_device_manager.hpp"
#include "renderer.hpp"
#include "renderer_module.hpp"
#include "time_module.hpp"

/////////////////////////////////////////
#include "fonts.hpp"
#include "graphics_context.hpp"
#include "graphics_resources.hpp"
#include "resource_management/image_resource_manager.hpp"
#include "resources/texture.hpp"

#include "spdlog/spdlog.h"
#include "ui/resources.hpp"

#include "font/font.hpp"
#include "ui/core.hpp"
#include "ui/text.hpp"
#include "ui/widgets.hpp"

using namespace bb;
static bb::UIContext context {};

UIMenu test_menu {};
bb::UIButton button {};
bb::UISprite image {};
bb::UISprite image2 {};
bb::UIText text;
bb::UISlider slider;

/////////////////////////////////////////////////

ModuleTickOrder UIModule::Init(Engine& engine)
{
    const glm::vec2 extend = engine.GetModule<ApplicationModule>().DisplaySize();
    _viewport = std::make_unique<Viewport>(extend);
    Viewport::SetScaleMultiplier(Viewport::CalculateScaleMultiplierFromVerticalResolution(extend.y));
    _graphicsContext = engine.GetModule<RendererModule>().GetGraphicsContext();

    UIResources resources = UIResources::Load(*_graphicsContext);

    button.style.normal = resources.button_style.normalImage;
    button.style.hovered = resources.button_style.hoveredImage;
    button.style.pressed = resources.button_style.pressedImage;

    slider.style.empty = resources.slider_style.empty;
    slider.style.filled = resources.slider_style.filled;
    slider.style.knob = resources.slider_style.knob;
    slider.style.margin = 0.05f;
    slider.style.knobSize = { 0.1f, 1.0f };

    test_menu.transform.size = { 1.0f, 1.0f };

    button.transform.position = { 0.0f, 0.5f };
    button.transform.size = { 0.5, 0.1f };
    slider.transform.position = { 0.0f, 0.0f };
    slider.transform.size = { 0.5, 0.1f };
    slider.setParent(&test_menu);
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
        info.color = draw.colour;
        info.textureIndex = draw.texture_index;
        info.useRedAsAlpha = draw.red_as_alpha;
        info.uvMin = draw.uv_min;
        info.uvMax = draw.uv_max;

        glm::vec2 top_left = draw.position - draw.size * (draw.pivot + 1.0f);
        glm::vec2 translation = top_left * 0.5f * screen_size + 0.5f * screen_size;
        glm::vec2 size = draw.size * screen_size;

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