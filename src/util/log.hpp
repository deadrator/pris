#pragma once
#include <cstdarg>
#include <cstdio>

namespace bnrl {

// printf-style logging. Not used inside audio callbacks (keep those lock-free
// and allocation-free per WASM portability notes in tech.md §6).
inline void logInfo(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vfprintf(stdout, fmt, args);
    va_end(args);
    std::fputc('\n', stdout);
}

inline void logError(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vfprintf(stderr, fmt, args);
    va_end(args);
    std::fputc('\n', stderr);
}

}  // namespace bnrl
