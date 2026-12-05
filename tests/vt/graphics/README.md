# tests/vt/graphics

**Responsibility:** Tests for `src/vt/graphics`.

**Contents:**
- `codec_test.cpp`: base64, zlib, command parsing
- `inflate_dynamic_test.cpp`: zlib stream with a dynamic Huffman block, output limit, truncated data
- `graphics_state_test.cpp`: image/placement limits, eviction, delete helpers, prune, error list
- `graphics_decoder_test.cpp`: RGB/RGBA/zlib/PNG header payloads and error codes
- `graphics_placement_test.cpp`: size in cells, aspect ratio, crop validation, cursor movement
- `visible_placements_test.cpp`: viewport selection, scrollback, partly visible, order
- `graphics_region_test.cpp`: images follow their text through scroll regions, reverse index, alternate screen, insert/delete line
- `graphics_handler_test.cpp`: commands end to end through `Parser` (APC and OSC 7777, chunks, delete, query, errors, scrolling)

**Allowed dependencies:** `src/vt`, `tests/check.h`.
