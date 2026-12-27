#include "act_test.hpp"
#include "unit/lexer/test_lexer.hpp"
#include "unit/lib/test_lib.hpp"

int main() {
    register_lib_tests();
    register_lexer_tests();

    return act_test::run_all();
}
