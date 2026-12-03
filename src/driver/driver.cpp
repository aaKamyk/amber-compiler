#include "driver/driver.hpp"

#include "args.hpp"
#include "hir/hir.hpp"
#include "lexer/lexer.hpp"
#include "lir/lir.hpp"
#include "parser/parser.hpp"
#include "source-prep/source_map.hpp"

using lib::result::Result;

Result<ReturnCode, Error> run_compiler(const int argc, const char** argv) {
    using Result = Result<ReturnCode, Error>;

    try {
        const auto args_arr = std::vector<std::string_view>{argv, argv + argc};
        auto args_res = args::parse_arguments(std::span{args_arr});
        if (!args_res.is_ok()) {
            return Result::Err({.message = std::move(args_res.unwrap_err().message)});
        }
        const auto args{std::move(args_res.unwrap())};

        CompilationContext ctx;

        auto source_map = SourceMap::from_args(args);
        if (!source_map.has_some()) {
            return Result::Err({"Could not initialize source map"});
        }
        ctx.source_map = std::move(source_map).unwrap();
        auto output_result = args::get_output_from_file(args);
        if (!output_result.is_ok()) {
            return Result::Err({.message = output_result.unwrap_err()});
        }
        const auto output = std::move(output_result.unwrap());

        auto tokens = lxr::lex(ctx.source_map.get_root_file(), ctx);
        auto ast = ast::parse(std::move(tokens), ctx);
        auto hir = hir::translate(std::move(ast), ctx);
        const auto lir = lir::translate(std::move(hir), ctx);

        lir::print_program(lir, *output);
        fmt::println("Output written to: {}", args.output_path.string());

    } catch (const std::exception& ex) { return Result::Err({ex.what()}); }

    return Result::Ok(SUCCESS_CODE);
}