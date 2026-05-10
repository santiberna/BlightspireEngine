#pragma once

#include "callback.hpp"
#include "resource_manager.hpp"
#include "ui/core.hpp"

namespace bb
{

struct UIButtonStyle
{
    ResourceHandle<GPUImage> normal;
    ResourceHandle<GPUImage> hovered;
    ResourceHandle<GPUImage> pressed;
};

struct UIButton : public UINode
{
    UIButton();

    bool processInput(
        UIContext& context,
        const UITransform& canvas_transform,
        const UIInput& input) override;

    void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override;

    UIButtonStyle style;
    Callback on_press;

private:
    enum class State : u8
    {
        NORMAL,
        HOVERED,
        PRESSED,
    } state;
};

struct UISprite : public UINode
{
    UISprite();

    bool processInput(
        UIContext& context,
        const UITransform& canvas_transform,
        const UIInput& input) override { };

    void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override;

    ResourceHandle<GPUImage> image;
    glm::vec4 colour { 1.0f };
    std::optional<glm::vec2> ratio;
};

}