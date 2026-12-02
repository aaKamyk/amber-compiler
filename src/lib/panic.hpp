#pragma once

#include <cstdio>
#include <cstdlib>

namespace lib {

[[noreturn]] inline void panic(const char* message) {
    std::fputs(message, stderr);
    std::fputc('\n', stderr);
    std::abort();
}

}  // namespace lib