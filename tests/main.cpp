#include "act_test.hpp"

static void good_function();
static void bad_function();

int main() {
    act_test::register_test("Good function", good_function);
    act_test::register_test("Bad function", bad_function);

    return act_test::run_all();
}

static void good_function() {
    act_test::expect_eq(1, 1);
}

void bad_function() {
    act_test::expect_eq(1, 2, "This should fail");
}