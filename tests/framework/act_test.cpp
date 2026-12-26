#include "act_test.hpp"

std::vector<act_test::TestCase>& act_test::cases() {
    static std::vector<TestCase> cases{};
    return cases;
}

std::int32_t& act_test::current_failures() {
    static std::int32_t fails = 0;
    return fails;
}

std::int32_t act_test::run_all() {
    std::int32_t passed = 0;
    std::int32_t failed = 0;

    for (auto& [case_name, test_function] : cases()) {
        current_failures() = 0;
        test_function();

        if (current_failures() == 0) {
            fmt::println(std::cout, "[ PASS ] {}", case_name);
            passed++;
        } else {
            fmt::println(std::cout, "[ FAIL ] {}", case_name);
            failed++;
        }
    }

    fmt::println(std::cout, "");
    fmt::println(std::cout, "Summary: {} passed, {} failed.", passed, failed);
    return failed > 0 ? ERROR_CODE : SUCCESS_CODE;
}

void act_test::register_test(std::string name, std::function<void()> function) {
    auto& cases = act_test::cases();
    cases.emplace_back(std::move(name), std::move(function));
}