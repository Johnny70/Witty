# src/find

**Responsibility:** Looking for things in the text of a screen and its scrollback: search, URLs, words and lines. No drawing, no input handling.

**Contents:** `line_chars.*` (a row as characters with their columns; wrapped-row helpers), `text_search.*` (case-insensitive search that wraps around), `url_finder.*` (plain-text http/https URLs, also over wrapped rows), `word_bounds.*` (word and whole-line extent for double and triple click).

**Allowed dependencies:** `vt/` (Screen, Selection) and the standard library.

**Limits:** a search match must lie inside one row; wide characters are one character in a query (not two cells).
