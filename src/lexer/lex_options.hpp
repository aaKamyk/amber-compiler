#pragma once

namespace lxr {
struct LexOptions {
    static LexOptions quiet() {
        return LexOptions{.keep_comments = false, .keep_whitespace = false};
    }

    bool keep_comments{false};
    bool keep_whitespace{false};
};
}  // namespace lxr
