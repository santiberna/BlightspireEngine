#include "ui/core.hpp"

namespace
{

struct MenuEntry
{
    bb::UIMenu* node {};
    bb::UIMenuSetup setup;
};

bb::UITransform applyTransform(const bb::UITransform& parent, const bb::UITransform& local)
{
    bb::UITransform out {};
    out.size = parent.size * local.size;
    out.pivot = local.pivot;
    out.position = parent.position - parent.pivot * parent.size + local.position * parent.size;
    out.color = parent.color * local.color;
    return out;
}

void recursiveDrawNode(
    std::vector<bb::UINodeDraw>& out,
    const bb::UITransform& parent,
    const bb::UIFrameInfo& info,
    bb::UINode& node)
{
    auto flags = node.flags;

    if (flags.has(bb::UINodeFlags::ACTIVE))
    {
        auto world = applyTransform(parent, node.transform);
        node.emitDrawInfo(out, world, info);

        for (auto it = node.childrenBegin(); it != node.childrenEnd(); ++it)
        {
            recursiveDrawNode(
                out, world, info, **it);
        }
    }
}

bool recursiveCursorInput(
    bb::UIContext& context,
    const bb::UITransform& parent,
    const bb::UICursorInput& input,
    bb::UINode& node)
{
    auto flags = node.flags;
    if (flags.has(bb::UINodeFlags::ACTIVE))
    {
        auto world = applyTransform(parent, node.transform);

        if (flags.has(bb::UINodeFlags::INTERACTABLE))
        {
            bool consumed = node.processInput(context, world, input);
            if (consumed)
            {
                return true;
            }
        }

        for (auto it = node.childrenBegin(); it != node.childrenEnd(); ++it)
        {
            bool consumed = recursiveCursorInput(
                context, world, input, **it);

            if (consumed)
            {
                return true;
            }
        }
    }
    return false;
}

}

struct bb::UIContext::Impl
{
    std::vector<MenuEntry> menu_stack;
    UINode* selected_elem {};
};

bb::UIContext::UIContext()
{
    m_impl = std::make_unique<Impl>();
}

bb::UIContext::~UIContext() = default;

bool bb::UIContext::handleInput(const bb::UIInput& input)
{
    if (m_impl->menu_stack.empty())
    {
        assert(m_impl->selected_elem == nullptr);
        return false;
    }

    MenuEntry& current_menu = m_impl->menu_stack.back();

    // If cursor input, iterate depth first the hierarchy until input is consumed by an element
    if (const auto* cursor = std::get_if<UICursorInput>(&input))
    {
        assert(current_menu.node);
        return recursiveCursorInput(
            *this,
            {},
            *cursor,
            *current_menu.node);
    }
    // If directional input, call the selected element
    else if (const auto* navigation = std::get_if<UINavigationInput>(&input))
    {
        if (m_impl->selected_elem == nullptr)
        {
            return false;
        }

        bool consumed = false;

        auto flags = m_impl->selected_elem->flags;
        if (flags.has(UINodeFlags::ACTIVE) && flags.has(UINodeFlags::INTERACTABLE))
        {
            UITransform node_transform = m_impl->selected_elem->transform;
            const auto* current_node = m_impl->selected_elem;
            while ((current_node = current_node->getParent()) != nullptr)
            {
                node_transform = applyTransform(current_node->transform, node_transform);
            }

            consumed |= m_impl->selected_elem->processInput(
                *this,
                node_transform,
                *navigation);
        }

        if (!consumed)
        {
            if (auto* nav = current_menu.setup.navigation)
            {
                UINode* new_selected = nav->process(m_impl->selected_elem, *navigation);
                if (new_selected != nullptr)
                {
                    m_impl->selected_elem = new_selected;
                    consumed = true;
                }
            }
        }

        if (!consumed)
        {
            if (navigation->back && current_menu.setup.flags.has(bb::UIConfigFlags::POP_ON_BACK_INPUT))
            {
                consumed = true;
                popMenu();
            }
        }

        return consumed;
    }
    return false;
}

void bb::UIContext::setSelectedNode(bb::UINode* node)
{
    m_impl->selected_elem = node;
}

void bb::UIContext::draw(std::vector<UINodeDraw>& out, const UIFrameInfo& info) const
{
    if (m_impl->menu_stack.empty())
    {
        return;
    }

    usize first_draw = 0;
    for (usize i = 0; i < m_impl->menu_stack.size(); i++)
    {
        if (m_impl->menu_stack[i].setup.flags.has(UIConfigFlags::NO_RENDER_PREVIOUS))
        {
            first_draw = i;
        }
    }

    for (usize i = first_draw; i < m_impl->menu_stack.size(); i++)
    {
        assert(m_impl->menu_stack[i].node);
        recursiveDrawNode(out, {}, info, *m_impl->menu_stack[i].node);
    }
}

void bb::UINode::setParent(bb::UINode* new_parent)
{
    if (parent == new_parent)
    {
        return;
    }

    if (parent != nullptr)
    {
        auto find_it = std::ranges::find(parent->child_nodes, this);
        parent->child_nodes.erase(find_it);
    }

    if (new_parent != nullptr)
    {
        new_parent->child_nodes.push_back(this);
    }

    parent = new_parent;
}

void bb::UIContext::popMenu()
{
    if (!m_impl->menu_stack.empty())
    {
        return;
    }

    m_impl->menu_stack.pop_back();

    if (m_impl->menu_stack.empty())
    {
        m_impl->selected_elem = nullptr;
    }
}

void bb::UIContext::pushMenu(UIMenu& root)
{
    auto info = root.setup();

    MenuEntry entry {};
    entry.node = &root;
    entry.setup = root.setup();

    m_impl->menu_stack.push_back(entry);
    m_impl->selected_elem = info.selected_element;
}

void bb::UIContext::clearMenuStack()
{
    m_impl->menu_stack.clear();
}