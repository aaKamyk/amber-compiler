#pragma once

#include <filesystem>
#include <span>

#include "lib/assert.hpp"
#include "lib/option.hpp"

template <typename T>
struct Slice {
    std::unique_ptr<T[]> buffer;
    std::size_t size{0ull};
};

struct SourceSpan {
    struct EndSentinel {};
    constexpr static EndSentinel until_end{};

    std::size_t start;
    std::size_t size;

    [[nodiscard]] constexpr bool operator==(const SourceSpan&) const = default;

    [[nodiscard]] constexpr SourceSpan subspan(
        const std::size_t offset, const std::size_t len
    ) const {
        lib::assert(
            offset <= this->size && len <= this->size - offset,
            "offset + len goes past the end of span"
        );
        return SourceSpan{.start = this->start + offset, .size = len};
    }
    [[nodiscard]] constexpr SourceSpan subspan(
        const std::size_t offset, EndSentinel
    ) const {
        lib::assert(offset <= this->size, "offset goes past the end of span");
        return SourceSpan{.start = this->start + offset, .size = this->size - offset};
    }
};

class SourceFile {
public:
    static lib::option::Option<SourceFile> from_path(const std::filesystem::path& path);
    static lib::option::Option<SourceFile> from_string(std::string_view string);

    SourceFile(SourceFile&& other) = default;
    SourceFile(const SourceFile&) = delete;
    SourceFile() = delete;

    [[nodiscard]] std::span<const std::byte> bytes() const;
    [[nodiscard]] std::size_t size() const { return storage.size; }
    [[nodiscard]] lib::option::Option<std::string> get_string(SourceSpan span) const;
    [[nodiscard]] lib::option::Option<std::string_view> get_string_view(
        SourceSpan span
    ) const;
    [[nodiscard]] SourceSpan enclosing_line(SourceSpan span) const;

private:
    explicit SourceFile(Slice<std::byte> buffer, std::vector<SourceSpan> lines);

    static Slice<std::byte> load_file(const std::filesystem::path& path);
    static Slice<std::byte> load_string(std::string_view string);
    static std::vector<SourceSpan> get_lines(const Slice<std::byte>& buffer);

    Slice<std::byte> storage;
    std::vector<SourceSpan> lines;
};
