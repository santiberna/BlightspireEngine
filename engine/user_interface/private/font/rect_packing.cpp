#include "font/rect_packing.hpp"

#include <stb_rect_pack.h>

std::optional<bb::PackResult> bb::PackRectangles(const std::vector<glm::uvec2>& rectangles, const glm::uvec2& packing_area, uint32_t margin)
{
    std::vector<stbrp_rect> stb_rects {};
    stb_rects.resize(rectangles.size());

    for (size_t i = 0; i < rectangles.size(); i++)
    {
        stb_rects[i].id = (int)i;
        stb_rects[i].w = rectangles[i].x + (margin * 2);
        stb_rects[i].h = rectangles[i].y + (margin * 2);
    }

    std::vector<stbrp_node> packing_nodes;
    packing_nodes.resize(packing_area.x);

    stbrp_context pack_context {};
    stbrp_init_target(&pack_context, packing_area.x, packing_area.y, packing_nodes.data(), packing_nodes.size());

    if (stbrp_pack_rects(&pack_context, stb_rects.data(), stb_rects.size()) != 0)
    {
        std::vector<Rect> out {};
        out.resize(stb_rects.size());

        for (size_t i = 0; i < out.size(); i++)
        {
            auto& rect = stb_rects[i];
            out[i] = { rect.x + margin, rect.y + margin, rect.w - (margin * 2), rect.h - (margin * 2) };
        }

        return PackResult { out, packing_area };
    }

    return std::nullopt;
}

bb::PackResult bb::PackRectanglesUntilSuccess(const std::vector<glm::uvec2>& rectangles, const glm::uvec2& packing_area, uint32_t margin)
{
    glm::uvec2 size = packing_area;
    auto out = PackRectangles(rectangles, size, margin);

    while (!out.has_value())
    {
        size *= 2;
        out = PackRectangles(rectangles, size, margin);
    }

    return out.value();
}