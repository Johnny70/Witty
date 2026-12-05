// MODULE: tests/check
// RESPONSIBILITY: Minimal assertion macro for test functions that return 0 (pass) or 1 (fail).
// DEPENDS ON: standard library
// EXPOSES: CHECK
#pragma once

#include <cstdio>

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            std::fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #condition); \
            return 1;                                                             \
        }                                                                         \
    } while (0)
