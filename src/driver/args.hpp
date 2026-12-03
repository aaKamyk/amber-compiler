#pragma once

#include <filesystem>
#include <span>

#include "lib/result.hpp"

namespace fs = std::filesystem;

namespace args {

enum class ArgumentParseErrorKind {
    INVALID_USAGE,
    PATH_NOT_FOUND,
    UNKNOWN_OPTION,
    MISSING_ARGUMENT,
};

struct ArgumentParseError {
    using ErrorKind = ArgumentParseErrorKind;

    ErrorKind kind;
    std::string message;
};

struct Arguments {
    fs::path input_path;
    fs::path output_path{fs::current_path() / "a.out"};
};

lib::result::Result<Arguments, ArgumentParseError> parse_arguments(
    std::span<const std::string_view> args
);
lib::result::Result<std::unique_ptr<std::istream>, std::string> get_input_from_file(
    const Arguments& args
);
lib::result::Result<std::unique_ptr<std::ostream>, std::string> get_output_from_file(
    const Arguments& args
);

}  // namespace args
