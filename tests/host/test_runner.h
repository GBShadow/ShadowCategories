#ifndef SHADOWCATEGORIES_TEST_RUNNER_H
#define SHADOWCATEGORIES_TEST_RUNNER_H

#include <stdio.h>
#include <string.h>

typedef struct {
    int total;
    int failed;
} TestState;

#define TEST_ASSERT(state, cond, msg)                                         \
    do {                                                                      \
        (state)->total++;                                                     \
        if (!(cond)) {                                                        \
            (state)->failed++;                                                \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, (msg));   \
        }                                                                     \
    } while (0)

#define TEST_ASSERT_EQ_INT(state, actual, expected, msg)                      \
    do {                                                                      \
        int __a = (actual);                                                   \
        int __e = (expected);                                                 \
        (state)->total++;                                                     \
        if (__a != __e) {                                                     \
            (state)->failed++;                                                \
            fprintf(stderr, "FAIL %s:%d: %s (expected %d, got %d)\n",         \
                    __FILE__, __LINE__, (msg), __e, __a);                     \
        }                                                                     \
    } while (0)

#define TEST_ASSERT_EQ_STR(state, actual, expected, msg)                      \
    do {                                                                      \
        const char *__a = (actual);                                           \
        const char *__e = (expected);                                         \
        (state)->total++;                                                     \
        if (!__a || !__e || strcmp(__a, __e) != 0) {                          \
            (state)->failed++;                                                \
            fprintf(stderr, "FAIL %s:%d: %s (expected \"%s\", got \"%s\")\n", \
                    __FILE__, __LINE__, (msg), __e ? __e : "(null)",          \
                    __a ? __a : "(null)");                                    \
        }                                                                     \
    } while (0)

static inline int test_finish(const char *suite, const TestState *state)
{
    printf("%s: %d passed, %d failed\n",
           suite, state->total - state->failed, state->failed);
    return state->failed == 0 ? 0 : 1;
}

#endif
