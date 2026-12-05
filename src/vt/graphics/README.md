# src/vt/graphics

**Responsibility:** Kitty graphics protocol: parse commands, decode and store images, keep placements anchored to text rows.

**Contents:**
- `graphics_command.*`: parse the `key=value,...;payload` control data
- `base64.*`, `inflate*.{h,cpp}`: strict base64 and zlib decoding with size limits (`inflate_bit_reader` = bit input, `inflate_huffman` = tables, `inflate_raw` = deflate blocks, `inflate` = zlib wrapper)
- `graphics_decoder.*`: payload to `Image` (RGB/RGBA raw, PNG header checked, zlib optional)
- `image.h`, `graphics_state.*`: images, placements, limits (64 MiB/image, 256 MiB total, 4096 placements)
- `graphics_placement.*`: size in cells/pixels, cursor movement
- `graphics_handler.*`: execute transmit, put, query and chunking
- `file_reader.h`: the type of the host hook that reads `t=f`/`t=t` files
- `graphics_reply.*`: replies and error recording; `graphics_delete.*`: the delete action
- `visible_placements.*`: placements inside the viewport (used by the renderer)

**Allowed dependencies:** `vt/` and the standard library. No Win32, no `log` (errors are collected with `GraphicsState::take_errors`).

**Transport:** `ESC _ G <control>;<base64> ESC \` (APC) and, because ConPTY deletes APC strings, `ESC ] 7777 ; <control>;<base64> BEL`. The OSC form never moves the cursor (ConPTY owns it); the client prints the newlines.

**File media:** `t=f` and `t=t` are read through the host hook `Screen::set_graphics_file_reader` (`file_reader.h`; the real one is `app/graphics_file_reader`). Without a hook they are refused. File media cannot be sent in chunks. Delete targets `p`, `x`, `y` use 1-based cell coordinates from the `x` and `y` keys.

**Known limits:** no shared memory (`t=s`), no file offset/size keys, no animation, no unicode placeholders. Images move with their text when a scroll region, the alternate screen, insert/delete line or reverse index moves rows, and are deleted when they leave the region.
