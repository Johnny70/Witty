// MODULE: layout/split_layout_edit
// RESPONSIBILITY: Changing the proportions and the order of panes in a SplitLayout.
// DEPENDS ON: layout/split_node.h
// EXPOSES: see split_layout.h (resize, dividers, set_divider_share, swap_panes)
#include <algorithm>
#include <utility>

#include "layout/split_node.h"

namespace witty {

namespace {

using Node = SplitLayout::Node;

float clamped_share(float share) { return std::clamp(share, kMinSplitRatio, kMaxSplitRatio); }

enum class Found { No, Yes, Applied };

// Looks for `pane_id` below `node`; the deepest split of `axis` above it gets the change.
Found resize_in(Node* node, int pane_id, SplitDirection axis, float delta) {
    if (node->is_leaf()) {
        return node->pane_id == pane_id ? Found::Yes : Found::No;
    }
    for (bool in_first : {true, false}) {
        Node* child = in_first ? node->first.get() : node->second.get();
        Found result = resize_in(child, pane_id, axis, delta);
        if (result == Found::No) {
            continue;
        }
        if (result == Found::Yes && node->direction == axis) {
            node->ratio = clamped_share(node->ratio + (in_first ? delta : -delta));
            return Found::Applied;
        }
        return result;
    }
    return Found::No;
}

Rect first_area(const Node& node, const Rect& area, int gap) {
    Rect first = area;
    if (node.direction == SplitDirection::Right) {
        first.width = std::max(1, static_cast<int>(static_cast<float>(area.width - gap) * node.ratio));
    } else {
        first.height = std::max(1, static_cast<int>(static_cast<float>(area.height - gap) * node.ratio));
    }
    return first;
}

void collect_dividers(const Node* node, const Rect& area, int gap, int& next_id,
                      std::vector<Divider>& out) {
    if (node->is_leaf()) {
        return;
    }
    Rect first = first_area(*node, area, gap);
    Rect second = area;
    Divider divider;
    divider.id = next_id++;
    divider.direction = node->direction;
    divider.parent = area;
    divider.strip = area;
    if (node->direction == SplitDirection::Right) {
        divider.strip.x = area.x + first.width;
        divider.strip.width = gap;
        second.x = divider.strip.x + gap;
        second.width = std::max(1, area.width - gap - first.width);
    } else {
        divider.strip.y = area.y + first.height;
        divider.strip.height = gap;
        second.y = divider.strip.y + gap;
        second.height = std::max(1, area.height - gap - first.height);
    }
    out.push_back(divider);
    collect_dividers(node->first.get(), first, gap, next_id, out);
    collect_dividers(node->second.get(), second, gap, next_id, out);
}

Node* node_with_id(Node* node, int wanted_id, int& next_id) {
    if (node->is_leaf()) {
        return nullptr;
    }
    if (next_id++ == wanted_id) {
        return node;
    }
    Node* found = node_with_id(node->first.get(), wanted_id, next_id);
    return found != nullptr ? found : node_with_id(node->second.get(), wanted_id, next_id);
}

Node* leaf_with_pane(Node* node, int pane_id) {
    if (node->is_leaf()) {
        return node->pane_id == pane_id ? node : nullptr;
    }
    Node* found = leaf_with_pane(node->first.get(), pane_id);
    return found != nullptr ? found : leaf_with_pane(node->second.get(), pane_id);
}

}  // namespace

bool SplitLayout::resize(int pane_id, SplitDirection axis, float delta) {
    return resize_in(root_.get(), pane_id, axis, delta) == Found::Applied;
}

std::vector<Divider> SplitLayout::dividers(const Rect& area, int gap) const {
    std::vector<Divider> result;
    int next_id = 0;
    collect_dividers(root_.get(), area, gap, next_id, result);
    return result;
}

bool SplitLayout::set_divider_share(int divider_id, float first_share) {
    int next_id = 0;
    Node* node = node_with_id(root_.get(), divider_id, next_id);
    if (node == nullptr) {
        return false;
    }
    node->ratio = clamped_share(first_share);
    return true;
}

bool SplitLayout::swap_panes(int first_pane_id, int second_pane_id) {
    Node* first = leaf_with_pane(root_.get(), first_pane_id);
    Node* second = leaf_with_pane(root_.get(), second_pane_id);
    if (first == nullptr || second == nullptr || first == second) {
        return false;
    }
    std::swap(first->pane_id, second->pane_id);
    return true;
}

}  // namespace witty
