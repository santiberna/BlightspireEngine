#pragma once

#include "common.hpp"
#include "math.hpp"
#include "resource_manager.hpp"

#include <font/text.hpp>
#include <glm/glm.hpp>
#include <memory>
#include <optional>
#include <unordered_map>

class GraphicsContext;
struct GPUImage;

namespace bb
{

struct FontMetrics
{
    f32 resolution {}, ascent {}, descent {}, line_gap {};
};

struct CodepointInfo
{
    glm::vec2 offset {};
    glm::vec2 size {};
    u32 rect_index {};
    f32 advance {};
    f32 left_bearing {};
};

struct FontLoadInfo
{
    std::vector<bb::unicode::CodepointPair> codepoint_ranges {};
    glm::uvec2 initial_atlas_packing_area { 128, 128 };
    f32 resolutionY = 12.0f;
    u32 atlas_margin = 1;
};

struct Font
{
    static std::optional<Font> fromFile(GraphicsContext& context, const std::string& font_file, const FontLoadInfo& load_params);

    static std::shared_ptr<Font> sharedFromFile(GraphicsContext& context, const std::string& font_file, const FontLoadInfo& load_params)
    {
        if (auto font = fromFile(context, font_file, load_params))
            return std::make_shared<Font>(std::move(font.value()));
        return nullptr;
    }

    FontMetrics getMetrics() const { return font_metrics; }

    ResourceHandle<GPUImage> getAtlas() const
    {
        return font_atlas;
    }

    CodepointInfo getCodepointInfo(unicode::Codepoint codepoint) const;
    float getKerning(unicode::Codepoint first, unicode::Codepoint next) const;
    FRect getUVRect(u32 index) const { return codepoint_rects.at(index); }

private:
    // Font metrics
    FontMetrics font_metrics {};
    std::unordered_map<unicode::Codepoint, CodepointInfo> codepoint_data {};
    std::unordered_map<unicode::CodepointPair, float> kerning_table {};

    // Atlas
    ResourceHandle<GPUImage> font_atlas {};
    std::vector<FRect> codepoint_rects;
};

}