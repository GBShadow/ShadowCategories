#include <string.h>
#include "test_runner.h"

int main(int argc, char **argv)
{
    TestState st = {0, 0};

    if (argc > 1 && strcmp(argv[1], "--fail-control") == 0) {
        TEST_ASSERT(&st, 0, "negative control assertion must fail");
        return test_finish("runner-neg", &st);
    }

    TEST_ASSERT(&st, 1, "positive control assertion must pass");
    return test_finish("runner", &st);
}
