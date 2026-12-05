# src/layout

**Responsibility:** Pure geometry: how panes split a tab and where the tab bar and its tabs are.

**Contents:** `rect.h` (pixel rectangle), `split_layout.*` (binary split tree: split, remove, compute rectangles), `split_layout_edit.cpp` (resize a pane's share, dividers for dragging, swap panes; shares stay within 10%-90%), `split_layout_shape.cpp` (the tree as plain data and back: `shape()`, `from_shape()`), `split_layout_arrange.cpp` (`arrange(LayoutKind)`: tall, fat, grid, horizontal, vertical), `split_node.h` (tree node), `tab_bar_geometry.h` (tab bar height, tab width, close button, hit test shared by painting and mouse).

**Allowed dependencies:** standard library only.
