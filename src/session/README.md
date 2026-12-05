# src/session

**Responsibility:** What is saved of a window between runs (tabs, splits, shell folders) and the text file format for it. No file access here, only text.

**Contents:** `session_file.h` (types, limits), `session_file_writer.cpp` (`write_session_text`), `session_file_reader.cpp` (`parse_session_text`, strict: a bad line makes the whole file unusable and nothing is guessed), `osc7_path.*` (a folder from the OSC 7 path a shell reports).

**Allowed dependencies:** `layout/split_layout.h`, `text/percent_codec.h`, the standard library.
