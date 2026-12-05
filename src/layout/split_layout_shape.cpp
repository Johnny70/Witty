// MODULE: layout/split_layout_shape
// RESPONSIBILITY: Reading the split tree of a SplitLayout as plain data.
// DEPENDS ON: layout/split_node.h
// EXPOSES: see split_layout.h (shape)
#include <algorithm>
#include <set>
#include <stdexcept>

#include "layout/split_node.h"

namespace witty {

namespace {

LayoutShape shape_of(const SplitLayout::Node& node) {
    LayoutShape shape;
    if (node.is_leaf()) {
        shape.pane_id = node.pane_id;
        return shape;
    }
    shape.direction = node.direction;
    shape.ratio = node.ratio;
    shape.parts.push_back(shape_of(*node.first));
    shape.parts.push_back(shape_of(*node.second));
    return shape;
}

std::unique_ptr<SplitLayout::Node> node_from(const LayoutShape& shape, std::set<int>& used_ids) {
    auto node = std::make_unique<SplitLayout::Node>();
    if (shape.parts.empty()) {
        if (!used_ids.insert(shape.pane_id).second) {
            throw std::invalid_argument("pane id used twice in a layout shape");
        }
        node->pane_id = shape.pane_id;
        return node;
    }
    if (shape.parts.size() != 2) {
        throw std::invalid_argument("a split in a layout shape needs exactly two parts");
    }
    node->direction = shape.direction;
    node->ratio = std::min(kMaxSplitRatio, std::max(kMinSplitRatio, shape.ratio));
    node->first = node_from(shape.parts[0], used_ids);
    node->second = node_from(shape.parts[1], used_ids);
    return node;
}

}  // namespace

SplitLayout SplitLayout::from_shape(const LayoutShape& shape) {
    std::set<int> used_ids;
    std::unique_ptr<Node> root = node_from(shape, used_ids);
    SplitLayout layout(*used_ids.begin());
    layout.root_ = std::move(root);
    return layout;
}

LayoutShape SplitLayout::shape() const { return shape_of(*root_); }

}  // namespace witty
