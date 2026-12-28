#include "ui/text.hpp"

#include "font/font.hpp"

namespace
{
struct LayoutParams
{
    glm::vec2 rect {};
    float scale = 1.0f;
    glm::bvec2 center;
};

struct CodepointDraw
{
    glm::vec2 offset {};
    bb::u32 atlas_index {};
    bb::unicode::Codepoint codepoint {};
};

float calcKerning(const bb::Font& font, const bb::unicode::String& text, size_t index)
{
    float out {};
    if (index == text.size() - 1)
    {
        out = 0.0f;
    }
    else
    {
        out = font.getKerning(text[index], text[index + 1]);
    }

    return out;
}

std::vector<bb::unicode::String> splitIntoWords(const bb::unicode::String& text)
{
    std::vector<bb::unicode::String> out {};

    for (auto c : text)
    {
        if (c == bb::unicode::SPACE_CODEPOINT)
        {
            out.emplace_back();
            out.back().push_back(bb::unicode::SPACE_CODEPOINT);
        }
        else if (c == bb::unicode::LINEBREAK_CODEPOINT)
        {
            out.emplace_back();
            out.back().push_back(c);
        }
        else
        {
            if (out.empty() || out.back().front() == bb::unicode::SPACE_CODEPOINT || out.back().front() == bb::unicode::LINEBREAK_CODEPOINT)
                out.emplace_back();

            out.back().push_back(c);
        }
    }

    return out;
}

std::vector<CodepointDraw> layoutText(const bb::Font& font, const bb::unicode::String& text, const LayoutParams& params)
{
    std::vector<CodepointDraw> out {};

    const auto& font_metrics = font.getMetrics();
    float line_offset = (font_metrics.line_gap - font_metrics.descent + font_metrics.ascent) * params.scale;

    if (text.empty())
    {
        glm::vec2 none {};

        if (params.center.x)
        {
            none.x = params.rect.x * 0.5f;
        }
        if (params.center.y)
        {
            none.y = params.rect.y * 0.5f - line_offset * 0.5f;
        }

        out.emplace_back(none);
        return out;
    }

    if (!text.empty())
    {
        auto words = splitIntoWords(text);

        // First pass, organize into lines

        struct Line
        {
            bb::unicode::String text;
            float length {};
        };

        std::vector<Line> lines {};
        lines.emplace_back();

        float line_size = 0.0f;
        for (auto& word : words)
        {
            if (word.front() == bb::unicode::LINEBREAK_CODEPOINT)
            {
                lines.emplace_back();
                line_size = 0.0f;
                continue;
            }

            float word_length {};

            for (size_t i = 0; i < word.length(); i++)
            {
                auto glyph = font.getCodepointInfo(word[i]);
                float kerning = calcKerning(font, word, i);
                word_length += (glyph.advance + kerning) * params.scale;
            }

            if (line_size + word_length > params.rect.x)
            {
                lines.emplace_back();
                line_size = 0.0f;
            }

            line_size += word_length;
            lines.back().text += word;
            lines.back().length = line_size;
        }

        // Second pass, draw stuff

        float vertical_center = (params.rect.y - (line_offset * lines.size())) * 0.5f;

        glm::vec2 pen_position = { 0.0f, -line_offset };

        if (params.center.y)
        {
            pen_position.y += vertical_center;
        }

        for (auto& line : lines)
        {
            float horizontal_center = (params.rect.x - line.length) * 0.5f;

            pen_position.y += line_offset;
            pen_position.x = 0.0f;

            if (params.center.x)
            {
                pen_position.x += horizontal_center;
            }

            for (size_t i = 0; i < line.text.size(); i++)
            {
                auto glyph = font.getCodepointInfo(line.text[i]);
                float kerning = calcKerning(font, line.text, i);

                glm::vec2 glyph_draw_offset = glm::vec2 {
                    glyph.left_bearing,
                    (glyph.offset.y + font_metrics.ascent)
                } * params.scale;

                out.emplace_back(pen_position + glyph_draw_offset, glyph.rect_index, line.text[i]);
                pen_position.x += (glyph.advance + kerning) * params.scale;
            }
        }
        out.emplace_back(pen_position);
    }
    return out;
}

}

void bb::UIText::emitDrawInfo(
    std::vector<UINodeDraw>& out,
    const UITransform& canvas_transform,
    const UIFrameInfo& info)
{
    if (!font || text.empty())
    {
        return;
    }
    glm::vec2 top_left = canvas_transform.position - canvas_transform.size * (canvas_transform.pivot + 1.0f);
    top_left = (top_left + 1.0f) * (info.screen_size * 0.5f);

    glm::vec2 size = canvas_transform.size * info.screen_size;

    LayoutParams params;
    params.center = centering;
    params.rect = size;
    params.scale = scale;

    auto layout = layoutText(*font, text, params);
    for (const auto& character : layout)
    {
        auto rect = font->getUVRect(character.atlas_index);
        auto codepoint = font->getCodepointInfo(character.codepoint);

        glm::vec2 pixel_offset = character.offset;
        glm::vec2 absolute_offset = top_left + pixel_offset;
        glm::vec2 pixel_size = codepoint.size * scale;

        UINodeDraw draw;
        draw.red_as_alpha = true;
        draw.pivot = { -1.0f, -1.0f };
        draw.colour = { 1.0f, 1.0f, 1.0f, 1.0f };

        draw.uv_min = { rect.x, rect.y };
        draw.uv_max = draw.uv_min + glm::vec2 { rect.w, rect.h };

        draw.texture_index = font->getAtlas().getIndex();

        draw.position = absolute_offset / info.screen_size * 2.0f - 1.0f;
        draw.size = pixel_size / info.screen_size;

        out.emplace_back(draw);
    }
}