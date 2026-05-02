#pragma once

#include "common.hpp"
#include "enum_utils.hpp"
#include "time.hpp"

#include <glm/matrix.hpp>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <memory>
#include <variant>
#include <vector>

namespace bb
{

struct UINode;
struct UIContext;

struct UITransform
{
    glm::vec2 position { 0.0f, 0.0f };
    glm::vec2 pivot { 0.0f, 0.0f };
    glm::vec2 size { 1.0f, 1.0f };
};

struct UINodeDraw
{
    UITransform canvas_transform {}; // TODO: can be optimized to just two vec2
    glm::vec4 color = { 1.f, 1.f, 1.f, 1.f };
    glm::vec2 uv_min = { 0.f, 0.f };
    glm::vec2 uv_max = { 1.f, 1.f };
    bb::u32 texture_index { 0 }; // TODO: should be resource handle to texture
    bb::u32 red_as_alpha = 0;
};

enum class UIInputType : u8
{
    NONE,
    DOWN,
    UP,
    PRESS,
    RELEASE
};

struct UICursorInput
{
    UIInputType input;
    glm::vec2 cursor_location;
};

struct UINavigationInput
{
    UIInputType input;
    glm::ivec2 direction;
    bool back {};
};

using UIInput = std::variant<std::monostate, UICursorInput, UINavigationInput>;

enum class UINodeFlags : u8
{
    ACTIVE = 1 << 0, // Inactive nodes will NOT call drawing on their children (except for layout draws)
    INTERACTABLE = 1 << 1, // processInput will not be called on non-interactables OR inactive nodes
};

struct UIFrameInfo
{
    glm::vec2 screen_size {};
    MillisecondsF32 dt {};
};

struct UINode
{
public:
    // Return whether input has been consumed or not.
    virtual bool processInput(
        [[maybe_unused]] UIContext& context,
        [[maybe_unused]] const UITransform& canvas_transform,
        [[maybe_unused]] const UIInput& input)
    {
        return false;
    }

    // Not const to allow animations and interpolations.
    virtual void emitDrawInfo(
        [[maybe_unused]] std::vector<UINodeDraw>& out,
        [[maybe_unused]] const UITransform& canvas_transform,
        [[maybe_unused]] const UIFrameInfo& info) { }

    // Can be null to remove parent, but prefer setting inactive flag for turning on/off
    void setParent(UINode* parent);

    [[nodiscard]] auto childrenBegin() { return child_nodes.begin(); }
    [[nodiscard]] auto childrenEnd() { return child_nodes.end(); }

    Flags<UINodeFlags> flags = UINodeFlags::ACTIVE;
    UITransform transform;

private:
    std::vector<UINode*> child_nodes;
    UINode* parent;
};

enum class UIContextFlags : u8
{
    // Otherwise, renders entire menu stack from bottom to top
    ONLY_RENDER_TOP = 1 << 0,

    // Generate navigation graph when a menu is pushed
    GENERATE_AUTO_NAVIGATION = 1 << 1,

    // Enables auto-navigation if the selected node does not consume its directional input
    ENABLE_AUTO_NAVIGATION = 1 << 2,

    // When input is not consumed, a back action will implicitly pop the menu stack
    ENABLE_BACK_INPUT_MENU_POP = 1 << 3,
};

struct UIContext
{
public:
    struct Impl;

    UIContext();
    ~UIContext();

    // In case of cursor input, it only interacts with topmost node
    // In case of directional input, it directly calls the currently selected node
    // Cursor input is processed depth-first (the UI system is currently not suited for overlapping input areas)
    // Returns whether the input was consumed
    bool handleInput(const UIInput& input);

    // Draws the menu stack from bottom to top or just the top, depending on ONLY_RENDER_TOP flag
    // The order of draws is depth first and dependent on child order
    // (the UI system is currently not suited for overlapping UI textures / elements)
    void draw(std::vector<UINodeDraw>& out, const UIFrameInfo& info) const;

    // Safe to pop if the menu stack is empty (you might get a warning though)
    // The new top (if any) will be selected as the new navigation target
    void popMenu();

    // Pushes the node as a new menu. It will also be implicitly selected for navigation input.
    void pushMenu(UINode& root);

    // Clears all menus in the stack. Selected element will be false
    void clearMenuStack();

    // Explicitly set the next selected node
    void setSelectedNode(UINode* node);

    [[nodiscard]] Flags<UIContextFlags>& getFlags();
    [[nodiscard]] const Flags<UIContextFlags>& getFlags() const;

private:
    std::unique_ptr<Impl> m_impl;
};

};