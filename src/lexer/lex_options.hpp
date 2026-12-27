#pragma once

namespace lxr {
struct LexOptions {
    static LexOptions quiet() {
        return LexOptions{.m_keep_comments = false, .m_keep_whitespace = false};
    }
    static LexOptions keep_comments() {
        return LexOptions{.m_keep_comments = true, .m_keep_whitespace = false};
    }

    bool m_keep_comments{false};
    bool m_keep_whitespace{false};
};
}  // namespace lxr
