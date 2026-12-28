#pragma once

#include "callback.hpp"
#include "resource_manager.hpp"
#include "ui/core.hpp"

namespace bb
{

struct Font;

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

    struct Style
    {
        ResourceHandle<GPUImage> normal;
        ResourceHandle<GPUImage> hovered;
        ResourceHandle<GPUImage> pressed;
    };

    Style style;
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

    void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override;

    ResourceHandle<GPUImage> image;
    std::optional<glm::vec2> ratio;
};

struct UISlider : public UINode
{
    UISlider();

    struct Style
    {
        float margin {};
        ResourceHandle<GPUImage> empty {};
        ResourceHandle<GPUImage> filled {};
        ResourceHandle<GPUImage> knob {};
        glm::vec2 knobSize {};
    };

    Style style {};
    std::function<void(float)> on_slide {};

    bool processInput(
        UIContext& context,
        const UITransform& canvas_transform,
        const UIInput& input) override;

    void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override;

    void setVal(float v);

private:
    bool selected = false;
    float val = 0.0f;
};

struct UIToggle : public UINode
{
    UIToggle();

    bool processInput(
        UIContext& context,
        const UITransform& canvas_transform,
        const UIInput& input) override;

    void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override;
};

}