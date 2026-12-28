#pragma once

#include "font/text.hpp"
#include "ui/core.hpp"

namespace bb
{

struct Font;

struct UIText : public UINode
{
    UIText() = default;

    void emitDrawInfo(
        std::vector<UINodeDraw>& out,
        const UITransform& canvas_transform,
        const UIFrameInfo& info) override;

    bb::unicode::String text;
    std::shared_ptr<Font> font;
    glm::bvec2 centering { true, true };
    f32 scale = 1.0f;
};

}