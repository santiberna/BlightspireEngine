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

// TODO: improvements
// - UINodeDraw only requires a rect to draw, not the full transform with pivot
struct UITransform
{
    glm::vec2 position { 0.0f, 0.0f };
    glm::vec2 pivot { 0.0f, 0.0f };
    glm::vec2 size { 1.0f, 1.0f };
    glm::vec4 color { 1.0f };
};

struct UINodeDraw
{
    glm::vec2 position { 0.0f, 0.0f };
    glm::vec2 size { 1.0f, 1.0f };
    glm::vec2 pivot { 0.0f, 0.0f };
    glm::vec2 uv_min = { 0.0f, 0.0f };
    glm::vec2 uv_max = { 1.0f, 1.0f };
    glm::vec4 colour = { 1.0f, 1.0f, 1.0f, 1.0f };
    bb::u32 texture_index { 0 }; // TODO: should be resource handle to texture
    bb::u32 red_as_alpha = 0;
};

enum class UIInputType : u8
{
    NONE,
    PRESS,
    RELEASE,
    HELD,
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

using UIInput = std::variant<UICursorInput, UINavigationInput>;

enum class UINodeFlags : u8
{
    ACTIVE = 1 << 0, // Inactive nodes will NOT call drawing on their children (except for layout draws)
    INTERACTABLE = 1 << 1, // Will skip cursor or directional input if unset
    GENERATE_NAVIGATION = 1 << 2, // Will generate navigation for this element when menu is added
};

struct UIFrameInfo
{
    glm::vec2 screen_size {};
    MillisecondsF32 dt {};
};

struct UINode
{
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
    [[nodiscard]] UINode* getParent() const { return parent; };

    [[nodiscard]] auto childrenBegin() { return child_nodes.begin(); }
    [[nodiscard]] auto childrenEnd() { return child_nodes.end(); }

    Flags<UINodeFlags> flags = UINodeFlags::ACTIVE;
    UITransform transform;

private:
    std::vector<UINode*> child_nodes;
    UINode* parent;
};

enum class UIConfigFlags : u8
{
    // Stops previous menus in the stack from rendering
    NO_RENDER_PREVIOUS = 1 << 0,

    // When input is not consumed, a back action will implicitly pop the menu stack
    POP_ON_BACK_INPUT = 1 << 1,
};

struct UINavigation
{
    // returns a node to navigate to after input is processed
    virtual UINode* process(UINode* current, const UINavigationInput& input) = 0;
};

struct UIMenuSetup
{
    Flags<UIConfigFlags> flags {};
    UINavigation* navigation {};
    UINode* selected_element {};
};

struct UIMenu : public UINode
{
    virtual UIMenuSetup setup() { return {}; }
};

struct UIContext
{
    UIContext();
    ~UIContext();

    // In case of cursor input, it only interacts with topmost menu
    // In case of directional input, it directly calls the currently selected node
    // Cursor input is processed depth-first (the UI system is currently not suited for overlapping input areas)
    // Returns whether the input was consumed
    bool handleInput(const UIInput& input);

    // Draws the menu stack from bottom to top or just the top, depending on ONLY_RENDER_TOP flag
    // The order of draws is depth first and dependent on child order
    // (the UI system is currently not suited for overlapping UI textures / elements)
    void draw(std::vector<UINodeDraw>& out, const UIFrameInfo& info) const;

    // Safe to pop if the menu stack is empty.
    // The new top (if any) will be selected as the new navigation target
    void popMenu();

    // Pushes the node as a new menu. It will also be implicitly selected for navigation input.
    void pushMenu(UIMenu& root);

    // Clears all menus in the stack. Selected element will be false
    void clearMenuStack();

    // Explicitly set the next selected node
    void setSelectedNode(UINode* node);

    struct Impl;

private:
    std::unique_ptr<Impl> m_impl;
};

};