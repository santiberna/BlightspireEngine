#include "new_api.hpp"

namespace
{

struct NavigationGraph
{
};

struct MenuEntry
{
    bb::UINode* node {};
    NavigationGraph navigation {};
};

bb::UITransform applyTransform(const bb::UITransform& parent, const bb::UITransform& local)
{
    bb::UITransform out {};
    out.size = parent.size * local.size;
    out.pivot = local.pivot;
    out.position = parent.position - parent.pivot * parent.size + local.position * parent.size;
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

}

struct bb::UIContext::Impl
{
    std::vector<MenuEntry> menu_stack;
    bb::Flags<bb::UIContextFlags> flags;
    UINode* selected_elem {};
};

bb::UIContext::UIContext()
{
    m_impl = std::make_unique<Impl>();
    m_impl->flags.set(UIContextFlags::ENABLE_AUTO_NAVIGATION);
}

bb::UIContext::~UIContext() = default;

bool bb::UIContext::handleInput(const bb::UIInput& input)
{
}

void bb::UIContext::draw(std::vector<UINodeDraw>& out, const UIFrameInfo& info) const
{
    // Reserve some space upfront, could be configurable in future
    out.reserve(32);

    if (m_impl->flags.has(UIContextFlags::ONLY_RENDER_TOP))
    {
        if (!m_impl->menu_stack.empty())
        {
            assert(m_impl->menu_stack.back().node);
            recursiveDrawNode(out, {}, info, *m_impl->menu_stack.back().node);
        }
    }
    else
    {
        for (auto& entry : m_impl->menu_stack)
        {
            assert(entry.node);
            recursiveDrawNode(out, {}, info, *entry.node);
        }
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
    else
    {
        m_impl->selected_elem = m_impl->menu_stack.back().node;
    }
}

void bb::UIContext::pushMenu(UINode& root)
{
    MenuEntry entry {};
    entry.node = &root;

    m_impl->flags = {};
    root.processInput(*this, root.transform, std::monostate());

    if (m_impl->flags.has(UIContextFlags::GENERATE_AUTO_NAVIGATION))
    {
        // Generate auto navigation graph
    }

    m_impl->menu_stack.push_back(std::move(entry));
    m_impl->selected_elem = &root;
}

void bb::UIContext::clearMenuStack()
{
    m_impl->menu_stack.clear();
}

bb::Flags<bb::UIContextFlags>& bb::UIContext::getFlags()
{
    return m_impl->flags;
}

const bb::Flags<bb::UIContextFlags>& bb::UIContext::getFlags() const
{
    return m_impl->flags;
}