# src/text

**Responsibility:** Text encoding conversions (UTF-16, UTF-8, codepoints).

**Contents:** `text_encoding.*`, `percent_codec.*` (%HH encoding for paths in session files and remote requests; `vt/osc_handler.cpp` keeps its own copy because `vt/` may use only the standard library)

**Allowed dependencies:** standard library, `log`.
