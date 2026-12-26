#include "source_file.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace fs = std::filesystem;

using lib::option::Option;

Option<SourceFile> SourceFile::from_path(const fs::path& path) {
    using namespace lib::option;

    auto storage = SourceFile::load_file(path);
    if (!storage.buffer) { return None; }
    auto lines = SourceFile::get_lines(storage);

    return Option{SourceFile{std::move(storage), std::move(lines)}};
}

Option<SourceFile> SourceFile::from_string(const std::string_view string) {
    using namespace lib::option;

    if (string.empty()) { return None; }
    auto storage = SourceFile::load_string(string);
    auto lines = SourceFile::get_lines(storage);

    return Option{SourceFile{std::move(storage), std::move(lines)}};
}

std::span<const std::byte> SourceFile::bytes() const {
    return std::span<const std::byte>{this->storage.buffer.get(), this->storage.size};
}

Option<std::string> SourceFile::get_string(const SourceSpan span) const {
    using namespace lib::option;

    const auto bytes = this->bytes();
    if (span.size == 0 || span.start > this->size() - span.size) { return None; }
    return some(
        std::string{reinterpret_cast<const char*>(&bytes[span.start]), span.size}
    );
}

Option<std::string_view> SourceFile::get_string_view(const SourceSpan span) const {
    using namespace lib::option;
    const auto bytes = this->bytes();

    if (span.start == 0 || span.start > this->size() - span.size) { return None; }
    return some<std::string_view>(
        reinterpret_cast<const char*>(&bytes[span.start]), span.size
    );
}

SourceSpan SourceFile::enclosing_line(const SourceSpan span) const {
    if (this->lines.empty()) { return SourceSpan{.start = 0, .size = 0}; }

    const auto it =
        std::ranges::upper_bound(this->lines, span.start, {}, &SourceSpan::start);
    lib::assert(it != this->lines.begin(), "Expect first line to have start index 0");
    return *std::prev(it);
}

SourceFile::SourceFile(Slice<std::byte> buffer, std::vector<SourceSpan> lines)
    : storage(std::move(buffer)), lines(std::move(lines)) {}

Slice<std::byte> SourceFile::load_file(const fs::path& path) {
    std::ifstream file{path, std::ios::binary | std::ios::ate};
    if (!file.is_open()) { return {.buffer = nullptr, .size = 0ull}; }

    const auto file_size = file.tellg();
    if (file_size < 0) { return {.buffer = nullptr, .size = 0ull}; }

    const auto size = static_cast<std::size_t>(file_size);
    auto buffer = std::make_unique<std::byte[]>(size);
    file.seekg(0, std::ios::beg);
    if (!file.read(
            reinterpret_cast<std::istream::char_type*>(buffer.get()),
            static_cast<std::streamsize>(size)
        )) {
        return {.buffer = nullptr, .size = 0ull};
    }

    return {.buffer = std::move(buffer), .size = size};
}

Slice<std::byte> SourceFile::load_string(const std::string_view string) {
    const auto size = string.size();
    auto buffer = std::make_unique<std::byte[]>(size);

    std::memcpy(buffer.get(), string.data(), size);

    return {.buffer = std::move(buffer), .size = size};
}

std::vector<SourceSpan> SourceFile::get_lines(const Slice<std::byte>& buffer) {
    std::vector<SourceSpan> lines;
    const std::string_view file{
        reinterpret_cast<const char*>(buffer.buffer.get()), buffer.size
    };
    std::size_t current = 0;

    while (current < buffer.size) {
        const auto line_end = file.find('\n', current);

        // Last line without a trailing newline
        if (line_end == std::string_view::npos) {
            lines.emplace_back(current, buffer.size - current);
            break;
        }

        // Add a span [start, end] span and advance to end + 1
        lines.emplace_back(current, line_end - current);
        current = line_end + 1;
        if (current >= buffer.size) { break; }
    }

    return lines;
}