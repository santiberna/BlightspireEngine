#include "viewport.hpp"
#include "ui_element.hpp"
#include <algorithm>
#include <ranges>

float Viewport::_uiScaleMultiplier = 0.5f;

void Viewport::Resize(const glm::uvec2& extent)
{
    if (extent.x == 0 || extent.y == 0)
        return;

    _extend = extent;
    _layout.extent = glm::vec2(extent);
    _layout.scale = CalculateScaleMultiplierFromVerticalResolution(static_cast<float>(extent.y));
    _uiScaleMultiplier = _layout.scale;

    for (const auto& root : _baseElements)
    {
        root->SetAbsoluteTransform(root->GetAbsoluteLocation(), glm::vec2(extent));
    }
}

void Viewport::Update(const InputManagers& inputManagers, UIInputContext& inputContext)
{
    for (bb::i32 i = _baseElements.size() - 1; i >= 0; --i)
    {
        _baseElements[i]->Update(inputManagers, inputContext);
    }

    if (_clearAtEndOfFrame)
    {
        _baseElements.clear();
        _clearAtEndOfFrame = false;
    }
}

void Viewport::SubmitDrawInfo(std::vector<QuadDrawInfo>& drawList) const
{
    for (const auto& element : _baseElements)
    {
        element->SubmitDrawInfo(drawList);
    }
}
