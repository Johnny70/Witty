// MODULE: layout/split_layout_arrange
// RESPONSIBILITY: Rebuilding the split tree as one of the ready-made LayoutKind arrangements.
// DEPENDS ON: layout/split_node.h
// EXPOSES: see split_layout.h (arrange, next_layout_kind)
#include <cmath>
#include <memory>
#include <vector>

#include "layout/split_node.h"

namespace witty {

namespace {

using Node = SplitLayout::Node;
using NodePtr = std::unique_ptr<Node>;

NodePtr make_leaf(int pane_id) {
    NodePtr leaf = std::make_unique<Node>();
    leaf->pane_id = pane_id;
    return leaf;
}

NodePtr make_split(SplitDirection direction, float first_share, NodePtr first, NodePtr second) {
    NodePtr split = std::make_unique<Node>();
    split->direction = direction;
    split->ratio = first_share;
    split->first = std::move(first);
    split->second = std::move(second);
    return split;
}

// `nodes` side by side (Right) or stacked (Down), all of equal size.
NodePtr equal_chain(SplitDirection direction, std::vector<NodePtr>& nodes, size_t start) {
    if (start + 1 == nodes.size()) {
        return std::move(nodes[start]);
    }
    float first_share = 1.0f / static_cast<float>(nodes.size() - start);
    NodePtr first = std::move(nodes[start]);
    return make_split(direction, first_share, std::move(first), equal_chain(direction, nodes, start + 1));
}

std::vector<NodePtr> leaves_of(const std::vector<int>& pane_ids, size_t start, size_t end) {
    std::vector<NodePtr> leaves;
    for (size_t index = start; index < end; ++index) {
        leaves.push_back(make_leaf(pane_ids[index]));
    }
    return leaves;
}

NodePtr chain_of_panes(SplitDirection direction, const std::vector<int>& pane_ids, size_t start, size_t end) {
    std::vector<NodePtr> leaves = leaves_of(pane_ids, start, end);
    return equal_chain(direction, leaves, 0);
}

// The first pane takes half; the others share the other half along the cross axis.
NodePtr main_pane_and_rest(SplitDirection main_direction, SplitDirection rest_direction,
                           const std::vector<int>& pane_ids) {
    NodePtr rest = chain_of_panes(rest_direction, pane_ids, 1, pane_ids.size());
    return make_split(main_direction, 0.5f, make_leaf(pane_ids[0]), std::move(rest));
}

NodePtr grid_of_panes(const std::vector<int>& pane_ids) {
    size_t columns = static_cast<size_t>(std::ceil(std::sqrt(static_cast<double>(pane_ids.size()))));
    std::vector<NodePtr> rows;
    for (size_t start = 0; start < pane_ids.size(); start += columns) {
        size_t end = start + columns < pane_ids.size() ? start + columns : pane_ids.size();
        rows.push_back(chain_of_panes(SplitDirection::Right, pane_ids, start, end));
    }
    return equal_chain(SplitDirection::Down, rows, 0);
}

}  // namespace

LayoutKind next_layout_kind(LayoutKind kind) {
    switch (kind) {
        case LayoutKind::Tall: return LayoutKind::Fat;
        case LayoutKind::Fat: return LayoutKind::Grid;
        case LayoutKind::Grid: return LayoutKind::Horizontal;
        case LayoutKind::Horizontal: return LayoutKind::Vertical;
        case LayoutKind::Vertical: return LayoutKind::Tall;
    }
    return LayoutKind::Tall;
}

void SplitLayout::arrange(LayoutKind kind) {
    std::vector<int> ids = pane_ids();
    if (ids.size() < 2) {
        return;
    }
    switch (kind) {
        case LayoutKind::Tall: root_ = main_pane_and_rest(SplitDirection::Right, SplitDirection::Down, ids); break;
        case LayoutKind::Fat: root_ = main_pane_and_rest(SplitDirection::Down, SplitDirection::Right, ids); break;
        case LayoutKind::Grid: root_ = grid_of_panes(ids); break;
        case LayoutKind::Horizontal: root_ = chain_of_panes(SplitDirection::Right, ids, 0, ids.size()); break;
        case LayoutKind::Vertical: root_ = chain_of_panes(SplitDirection::Down, ids, 0, ids.size()); break;
    }
}

}  // namespace witty
