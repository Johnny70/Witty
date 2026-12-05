// MODULE: layout/split_layout
// RESPONSIBILITY: Implementation of SplitLayout.
// DEPENDS ON: layout/split_layout.h
// EXPOSES: see split_layout.h
#include "layout/split_layout.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "layout/split_node.h"

namespace witty {

namespace {

using Node = SplitLayout::Node;

Node* find_leaf(Node* node, int pane_id) {
    if (node->is_leaf()) {
        return node->pane_id == pane_id ? node : nullptr;
    }
    Node* found = find_leaf(node->first.get(), pane_id);
    return found != nullptr ? found : find_leaf(node->second.get(), pane_id);
}

bool remove_leaf(std::unique_ptr<Node>& slot, int pane_id) {
    if (slot->is_leaf()) {
        return false;
    }
    bool first_is_target = slot->first->is_leaf() && slot->first->pane_id == pane_id;
    bool second_is_target = slot->second->is_leaf() && slot->second->pane_id == pane_id;
    if (first_is_target || second_is_target) {
        std::unique_ptr<Node> sibling =
            std::move(first_is_target ? slot->second : slot->first);
        slot = std::move(sibling);
        return true;
    }
    return remove_leaf(slot->first, pane_id) || remove_leaf(slot->second, pane_id);
}

void collect_ids(const Node* node, std::vector<int>& ids) {
    if (node->is_leaf()) {
        ids.push_back(node->pane_id);
        return;
    }
    collect_ids(node->first.get(), ids);
    collect_ids(node->second.get(), ids);
}

void compute_rects(const Node* node, const Rect& area, int gap, std::vector<PaneRect>& out) {
    if (node->is_leaf()) {
        out.push_back({node->pane_id, area});
        return;
    }
    Rect first = area;
    Rect second = area;
    if (node->direction == SplitDirection::Right) {
        first.width = std::max(1, static_cast<int>(static_cast<float>(area.width - gap) * node->ratio));
        second.x = area.x + first.width + gap;
        second.width = std::max(1, area.width - gap - first.width);
    } else {
        first.height = std::max(1, static_cast<int>(static_cast<float>(area.height - gap) * node->ratio));
        second.y = area.y + first.height + gap;
        second.height = std::max(1, area.height - gap - first.height);
    }
    compute_rects(node->first.get(), first, gap, out);
    compute_rects(node->second.get(), second, gap, out);
}

}  // namespace

SplitLayout::SplitLayout(int first_pane_id) : root_(std::make_unique<Node>()) {
    root_->pane_id = first_pane_id;
}

SplitLayout::~SplitLayout() = default;
SplitLayout::SplitLayout(SplitLayout&&) noexcept = default;
SplitLayout& SplitLayout::operator=(SplitLayout&&) noexcept = default;

bool SplitLayout::contains(int pane_id) const { return find_leaf(root_.get(), pane_id) != nullptr; }

void SplitLayout::split(int pane_id, SplitDirection direction, int new_pane_id) {
    Node* leaf = find_leaf(root_.get(), pane_id);
    if (leaf == nullptr) {
        throw std::invalid_argument("split: unknown pane id");
    }
    if (contains(new_pane_id)) {
        throw std::invalid_argument("split: new pane id already in use");
    }
    auto old_leaf = std::make_unique<Node>();
    old_leaf->pane_id = leaf->pane_id;
    auto new_leaf = std::make_unique<Node>();
    new_leaf->pane_id = new_pane_id;
    leaf->direction = direction;
    leaf->first = std::move(old_leaf);
    leaf->second = std::move(new_leaf);
}

bool SplitLayout::remove(int pane_id) { return remove_leaf(root_, pane_id); }

std::vector<int> SplitLayout::pane_ids() const {
    std::vector<int> ids;
    collect_ids(root_.get(), ids);
    return ids;
}

std::vector<PaneRect> SplitLayout::compute(const Rect& area, int gap) const {
    std::vector<PaneRect> rects;
    compute_rects(root_.get(), area, gap, rects);
    return rects;
}

}  // namespace witty
