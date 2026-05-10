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
            }

            return true;
        }
        else
        {
            state = State::NORMAL;
        }
    }
    else if (const auto* directional = std::get_if<UINavigationInput>(&input))
    {
    }
    return false;
}

void bb::UIButton::emitDrawInfo(
    std::vector<UINodeDraw>& out,
    const UITransform& canvas_transform,
    const UIFrameInfo& info)
{
    UINodeDraw draw {};
    draw.canvas_transform = canvas_transform;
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

    out.emplace_back(std::move(draw));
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
    draw.canvas_transform = canvas_transform;
    draw.color = colour;
    draw.red_as_alpha = false;
    draw.texture_index = image.getIndex();

    if (ratio.has_value())
    {
        float original_aspect = (ratio->x / ratio->y) / (info.screen_size.x / info.screen_size.y);

        float scaled_height = canvas_transform.size.x / original_aspect;
        float scaled_width = canvas_transform.size.y * original_aspect;

        if (scaled_width <= canvas_transform.size.x)
        {
            draw.canvas_transform.size.x = scaled_width;
            draw.canvas_transform.size.y = canvas_transform.size.y;
        }
        else
        {
            draw.canvas_transform.size.x = canvas_transform.size.x;
            draw.canvas_transform.size.y = scaled_height;
        }
    }

    out.push_back(std::move(draw));
}