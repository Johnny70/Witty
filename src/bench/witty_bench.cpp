// MODULE: bench/witty_bench
// RESPONSIBILITY: Measure how fast the terminal core swallows a large amount of output (no window).
// DEPENDS ON: vt/parser.h, vt/screen.h
// EXPOSES: main (prints megabytes per second; argument 1 = megabytes, default 100)
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>

#include "vt/parser.h"
#include "vt/screen.h"

namespace {

constexpr size_t kChunkBytes = 64 * 1024;
constexpr int kColumns = 120;
constexpr int kRows = 40;

// Lines of plain text, colored text and a wide character, like the output of a build or `cat`.
std::string make_chunk() {
    std::string chunk;
    int line = 0;
    while (chunk.size() < kChunkBytes) {
        chunk += "line " + std::to_string(line) + " the quick brown fox jumps over the lazy dog 0123456789\r\n";
        chunk += "\x1b[1;32mgreen bold\x1b[0m and \x1b[38;2;10;120;200mtruecolor\x1b[0m \xE2\x82\xAC end\r\n";
        ++line;
    }
    return chunk;
}

}  // namespace

int main(int argc, char** argv) {
    int megabytes = argc > 1 ? std::atoi(argv[1]) : 100;
    if (megabytes < 1 || megabytes > 4096) {
        std::cerr << "usage: witty_bench [megabytes 1-4096]\n";
        return 2;
    }
    witty::Screen screen(kColumns, kRows);
    witty::Parser parser(screen, [](const std::string&) {});
    std::string chunk = make_chunk();
    size_t total_bytes = static_cast<size_t>(megabytes) * 1024 * 1024;
    size_t fed = 0;
    auto start = std::chrono::steady_clock::now();
    while (fed < total_bytes) {
        parser.feed(chunk);
        fed += chunk.size();
    }
    std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - start;
    std::cout << fed / (1024 * 1024) << " MB in " << seconds.count() << " s = "
              << (static_cast<double>(fed) / (1024.0 * 1024.0)) / seconds.count() << " MB/s, scrollback "
              << screen.scrollback_lines() << " lines\n";
    return 0;
}
