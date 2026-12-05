// MODULE: layout/split_layout
// RESPONSIBILITY: Binary tree of panes inside one tab: split, remove, and compute pixel rectangles.
// DEPENDS ON: layout/rect.h
// EXPOSES: SplitDirection, LayoutKind, next_layout_kind, PaneRect, Divider, LayoutShape, SplitLayout
#pragma once

#include <memory>
#include <vector>

#include "layout/rect.h"

namespace witty {

enum class SplitDirection { Right, Down };  // Right = side by side, Down = stacked

// Ready-made arrangements of all panes of a tab (Kitty's layouts; its "stack" is the zoom).
enum class LayoutKind {
    Tall,        // the first pane on the left, the others stacked on the right
    Fat,         // the first pane on top, the others side by side below
    Grid,        // rows and columns of equal size
    Horizontal,  // all side by side
    Vertical     // all stacked
};

// The layout that follows `kind` when cycling (Vertical is followed by Tall).
LayoutKind next_layout_kind(LayoutKind kind);

struct PaneRect {
    int pane_id = 0;
    Rect rect;
};

// The strip between the two halves of one split.
struct Divider {
    int id = 0;  // valid until the layout changes shape (split or remove)
    SplitDirection direction = SplitDirection::Right;
    Rect strip;   // the gap itself
    Rect parent;  // the whole area of the split: dragging maps a position inside it to a share
};

// The split tree as plain data. A leaf has a pane_id and no parts; a split has two parts (first,
// second), its direction and the share `ratio` that the first part gets.
struct LayoutShape {
    int pane_id = 0;
    SplitDirection direction = SplitDirection::Right;
    float ratio = 0.5f;
    std::vector<LayoutShape> parts;
};

class SplitLayout {
public:
    explicit SplitLayout(int first_pane_id);
    ~SplitLayout();
    SplitLayout(SplitLayout&&) noexcept;
    SplitLayout& operator=(SplitLayout&&) noexcept;

    // Splits `pane_id` in half; the new pane goes right of / below it.
    // Throws std::invalid_argument when `pane_id` is unknown or `new_pane_id` is in use.
    void split(int pane_id, SplitDirection direction, int new_pane_id);
    // Returns false and changes nothing when `pane_id` is unknown or the only pane.
    bool remove(int pane_id);
    bool contains(int pane_id) const;
    // Left-to-right, top-to-bottom order.
    std::vector<int> pane_ids() const;
    // `gap` pixels are left between two panes of a split.
    std::vector<PaneRect> compute(const Rect& area, int gap) const;

    // Implemented in split_layout_edit.cpp.
    // Makes `pane_id` wider (axis Right) or taller (axis Down) by `delta` (a share of its split,
    // negative = narrower/shorter), using the nearest enclosing split of that axis. The share
    // stays between 10% and 90%. Returns false when there is no such split or the pane is unknown.
    bool resize(int pane_id, SplitDirection axis, float delta);
    std::vector<Divider> dividers(const Rect& area, int gap) const;
    // `first_share` is the share of the split that the first half gets (clamped to 10%..90%).
    // Returns false when `divider_id` is unknown.
    bool set_divider_share(int divider_id, float first_share);
    // The two panes trade places in the layout. Returns false when either is unknown or they are the same.
    bool swap_panes(int first_pane_id, int second_pane_id);

    // Implemented in split_layout_arrange.cpp.
    // Rebuilds the tree so that all panes (same ids, same left-to-right, top-to-bottom order) follow `kind`.
    // Every pane gets an equal share; with one pane nothing changes.
    void arrange(LayoutKind kind);

    // Implemented in split_layout_shape.cpp.
    LayoutShape shape() const;
    // The reverse of shape(): shares are kept within 10%..90%. Throws std::invalid_argument when a
    // split does not have exactly two parts or a pane id is used twice.
    static SplitLayout from_shape(const LayoutShape& shape);

    struct Node;  // public only so split_layout.cpp helpers can name it

private:
    std::unique_ptr<Node> root_;
};

}  // namespace witty
