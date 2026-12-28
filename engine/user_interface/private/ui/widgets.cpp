#include "ui/widgets.hpp"

bb::UIButton::UIButton()
{
    flags
        .set(UINodeFlags::ACTIVE)
        .set(UINodeFlags::INTERACTABLE)
        .set(UINodeFlags::GENERATE_NAVIGATION);
}

bool bb::UIButton::processInput(
    UIContext& context,
    const UITransform& canvas_transform,
    const UIInput& input)
{
    if (const auto* cursor = std::get_if<UICursorInput>(&input))
    {
        glm::vec2 top_left = canvas_transform.position - canvas_transform.size * (canvas_transform.pivot + 1.0f);
        glm::vec2 bottom_right = top_left + canvas_transform.size * 2.0f;

        bool in_x = cursor->cursor_location.x > top_left.x && cursor->cursor_location.x < bottom_right.x;
        bool in_y = cursor->cursor_location.y > top_left.y && cursor->cursor_location.y < bottom_right.y;

        if (in_x && in_y)
        {
            if (state != State::PRESSED)
            {
                state = State::HOVERED;
            }

            if (cursor->input == UIInputType::PRESS)
            {
                state = State::PRESSED;
            }

            if (cursor->input == UIInputType::RELEASE)
            {
                state = State::HOVERED;
                on_press();
                return true;
            }
        }
        else
        {
            if (cursor->input == UIInputType::RELEASE)
                state = State::NORMAL;
        }
    }
    else if (const auto* directional = std::get_if<UINavigationInput>(&input))
    {
        // santi-todo: directional input for buttons (just press and release)
    }
    return false;
}

void bb::UIButton::emitDrawInfo(
    std::vector<UINodeDraw>& out,
    const UITransform& canvas_transform,
    const UIFrameInfo& info)
{
    UINodeDraw draw {};
    draw.position = canvas_transform.position;
    draw.size = canvas_transform.size;
    draw.red_as_alpha = false;

    switch (state)
    {
    case State::NORMAL:
        draw.texture_index = style.normal.getIndex();
        break;
    case State::HOVERED:
        draw.texture_index = style.hovered.getIndex();
        break;
    case State::PRESSED:
        draw.texture_index = style.pressed.getIndex();
        break;
    }

    out.emplace_back(draw);
}

bb::UISprite::UISprite()
{
    flags.set(UINodeFlags::ACTIVE);
}

void bb::UISprite::emitDrawInfo(
    std::vector<UINodeDraw>& out,
    const UITransform& canvas_transform,
    const UIFrameInfo& info)
{
    UINodeDraw draw {};
    draw.position = canvas_transform.position;
    draw.size = canvas_transform.size;
    draw.red_as_alpha = false;
    draw.texture_index = image.getIndex();

    if (ratio.has_value())
    {
        float original_aspect = (ratio->x / ratio->y) / (info.screen_size.x / info.screen_size.y);

        float scaled_height = canvas_transform.size.x / original_aspect;
        float scaled_width = canvas_transform.size.y * original_aspect;

        if (scaled_width <= canvas_transform.size.x)
        {
            draw.size.x = scaled_width;
            draw.size.y = canvas_transform.size.y;
        }
        else
        {
            draw.size.x = canvas_transform.size.x;
            draw.size.y = scaled_height;
        }
    }

    out.push_back(draw);
}

bb::UISlider::UISlider()
{
    flags.set(UINodeFlags::ACTIVE)
        .set(UINodeFlags::INTERACTABLE)
        .set(UINodeFlags::GENERATE_NAVIGATION);
}

bool bb::UISlider::processInput(
    UIContext& context,
    const UITransform& canvas_transform,
    const UIInput& input)
{
    if (const auto* cursor = std::get_if<UICursorInput>(&input))
    {
        glm::vec2 top_left = canvas_transform.position - canvas_transform.size * (canvas_transform.pivot + 1.0f);
        glm::vec2 bottom_right = top_left + canvas_transform.size * 2.0f;

        bool in_x = cursor->cursor_location.x > top_left.x && cursor->cursor_location.x < bottom_right.x;
        bool in_y = cursor->cursor_location.y > top_left.y && cursor->cursor_location.y < bottom_right.y;

        if (in_x && in_y)
        {
            if (cursor->input == UIInputType::PRESS)
            {
                selected = true;
            }
        }

        if (cursor->input == UIInputType::RELEASE)
        {
            selected = false;
        }

        if (selected)
        {
            float width = bottom_right.x - top_left.x;
            float cursor_percentage = (cursor->cursor_location.x - top_left.x) / width;
            setVal(cursor_percentage);
            return true;
        }
    }
    else if (const auto* directional = std::get_if<UINavigationInput>(&input))
    {
    }
    return false;
}

void bb::UISlider::emitDrawInfo(
    std::vector<UINodeDraw>& out,
    const UITransform& canvas_transform,
    const UIFrameInfo& info)
{
    constexpr glm::vec4 SELECTED = { 0.7f, 0.7f, 0.7f, 1.0f };
    constexpr glm::vec4 NORMAL = { 1.0f, 1.0f, 1.0f, 1.0f };

    UINodeDraw draw {};
    draw.position = canvas_transform.position;
    draw.size = canvas_transform.size;
    draw.red_as_alpha = false;
    draw.colour = canvas_transform.color * (selected ? SELECTED : NORMAL);
    draw.texture_index = style.empty.getIndex();
    out.push_back(draw);

    UINodeDraw draw2 {};
    draw2.position = canvas_transform.position - glm::vec2(canvas_transform.size.x * (1.0f - style.margin), 0.0f);
    draw2.size = canvas_transform.size * glm::vec2 { val * (1.0f - style.margin), 1.0f };
    draw2.pivot = { -1.0f, 0.0f };
    draw2.red_as_alpha = false;
    draw2.colour = canvas_transform.color * (selected ? SELECTED : NORMAL);
    draw2.texture_index = style.filled.getIndex();
    out.push_back(draw2);

    UINodeDraw draw3 {};

    draw3.position = canvas_transform.position
        - glm::vec2(canvas_transform.size.x * (1.0f - style.margin), 0.0f)
        + glm::vec2(canvas_transform.size.x * (1.0f - style.margin) * val * 2.0f, 0.0f);

    draw3.size = canvas_transform.size * style.knobSize;
    draw3.red_as_alpha = false;
    draw3.colour = canvas_transform.color * (selected ? SELECTED : NORMAL);
    draw3.texture_index = style.knob.getIndex();
    out.push_back(draw3);
}

void bb::UISlider::setVal(float v)
{
    val = std::clamp(v, 0.0f, 1.0f);
    if (on_slide)
    {
        on_slide(val);
    }
}