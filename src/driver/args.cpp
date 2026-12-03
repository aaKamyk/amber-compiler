#include "args.hpp"

#include <fstream>
#include <memory>

#include "fmt/core.h"
#include "lib/panic.hpp"

using lib::result::Result;

Result<args::Arguments, args::ArgumentParseError> args::parse_arguments(
    const std::span<const std::string_view> args
) {
    using Result = Result<Arguments, ArgumentParseError>;
    if (args.size() < 2) {
        return Result::Err(
            {.kind = ArgumentParseErrorKind::INVALID_USAGE,
             .message = "Usage: act <input_path>"}
        );
    }

    Arguments parsed_args = {
        .input_path = fs::path(args[1]),
        .output_path = fs::path(args[1]).replace_extension("ll")
    };

    if (!fs::exists(parsed_args.input_path)) {
        auto message = fmt::format(
            "[Arguments Parser] Input path: {} does not exist",
            parsed_args.input_path.string()
        );

        return Result::Err(
            {.kind = ArgumentParseErrorKind::PATH_NOT_FOUND,
             .message = std::move(message)}
        );
    }

    if (args.size() > 2) {
        if (args[2] != "-o") {
            return Result::Err(
                {.kind = ArgumentParseErrorKind::UNKNOWN_OPTION,
                 .message = "Unknown option: expected \'-o\'"}
            );
        }
        if (args.size() < 4) {
            return Result::Err(
                {.kind = ArgumentParseErrorKind::MISSING_ARGUMENT,
                 .message = "Must provide output path after \'-o\'"}
            );
        }
        parsed_args.output_path = fs::path(args[3]);
    }

    return Result::Ok(std::move(parsed_args));
}

Result<std::unique_ptr<std::istream>, std::string> args::get_input_from_file(
    const args::Arguments& args
) {
    using Result = Result<std::unique_ptr<std::istream>, std::string>;

    auto file =
        std::make_unique<std::ifstream>(args.input_path, std::ios::in | std::ios::binary);
    if (!file->is_open()) {
        return Result::Err(
            fmt::format(
                "[Arguments Parser] Could not open input file: {}",
                args.input_path.string()
            )
        );
    }
    return Result::Ok(std::move(file));
}

lib::result::Result<std::unique_ptr<std::ostream>, std::string>
args::get_output_from_file(const args::Arguments& args) {
    using Result = Result<std::unique_ptr<std::ostream>, std::string>;

    auto file = std::make_unique<std::ofstream>(args.output_path);

    if (!file->is_open()) {
        return Result::Err(
            fmt::format(
                "[Arguments Parser] Could not open output file: {}",
                args.output_path.string()
            )
        );
    }

    return Result::Ok(std::move(file));
}