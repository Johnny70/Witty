// MODULE: layout/split_node
// RESPONSIBILITY: The tree node of SplitLayout, shared by the files that implement it.
// DEPENDS ON: layout/split_layout.h
// EXPOSES: SplitLayout::Node, kMinSplitRatio, kMaxSplitRatio
#pragma once

#include <memory>

#include "layout/split_layout.h"

namespace witty {

constexpr float kMinSplitRatio = 0.1f;
constexpr float kMaxSplitRatio = 0.9f;

struct SplitLayout::Node {
    int pane_id = 0;  // leaf only
    SplitDirection direction = SplitDirection::Right;
    float ratio = 0.5f;  // share of the area (minus the gap) that `first` gets
    std::unique_ptr<Node> first;
    std::unique_ptr<Node> second;

    bool is_leaf() const { return first == nullptr; }
};

}  // namespace witty
