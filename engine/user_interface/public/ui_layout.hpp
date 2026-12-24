#pragma once

#include <glm/vec2.hpp>

struct UILayoutContext
{
	glm::vec2 extent = { 2560.f, 1440.f }; // Size of the UI renderer surface in pixels
	float scale = 1.f; // Pixels per authored unit
};