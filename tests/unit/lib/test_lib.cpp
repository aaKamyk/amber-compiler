#include "test_lib.hpp"

#include "act_test.hpp"
#include "lib/format.hpp"
#include "lib/option.hpp"
#include "lib/parse.hpp"

static void test_parse() {
    using namespace lib::option;

    act_test::expect_eq(lib::parse<std::int32_t>("0"), some<std::int32_t>(0));
    act_test::expect_eq(lib::parse<std::int32_t>("-12"), some<std::int32_t>(-12));

    act_test::expect_eq(lib::parse<std::int32_t>("12.3"), None);
    act_test::expect_eq(lib::parse<std::int32_t>("-1234a"), None);

    act_test::expect_eq(lib::parse<float>("-12.3"), some<float>(-12.3f));
    act_test::expect_eq(lib::parse<float>("0.01"), some<float>(0.01f));
}

void register_lib_tests() {
    act_test::register_test("lib::parse", test_parse);
}
