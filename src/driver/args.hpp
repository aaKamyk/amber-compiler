#pragma once

#include <filesystem>
#include <span>

#include "lib/result.hpp"
#include "utils/util.hpp"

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

lib::Result<Arguments, ArgumentParseError> parse_arguments(
    std::span<const std::string_view> args
);
std::unique_ptr<std::istream> get_input_from_file(const Arguments& args);
std::unique_ptr<std::ostream> get_output_from_file(const Arguments& args);

}  // namespace args
