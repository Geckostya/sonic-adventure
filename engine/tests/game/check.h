/* the game's functional tests: a test of one of the game's sources includes
 * the source whole, as engine/tests/animal.c includes animal.c, and this
 * header, which gives it named cases and checks. tools/game_tests.py
 * compiles each test for the host, links it with check.c, the SDK's C and
 * play math, and gives each name the link still lacks a stub: a function
 * that returns 0 and counts its calls, or 64 KB of zeros for data. each
 * case runs in a process of its own, so no case sees another's state.
 *
 * a case:
 *
 *     TEST(lap_counts_from_the_mark)
 *     {
 *         timer_mark();
 *         CHECK_FLOAT(timer_lap(), 0.0F);
 *     }
 *
 * a failed check prints its file, line and both values, and ends the case.
 * a case that crashes, or that calls abort, fails too */
#ifndef ENGINE_TESTS_GAME_CHECK_H
#define ENGINE_TESTS_GAME_CHECK_H

#include <stddef.h>

struct game_test {
    const char *name;
    const char *file;
    int line;
    void (*run)(void);
    struct game_test *next;
};

void game_test_register(struct game_test *test);
/* a failed check: prints the message and ends the case */
void game_test_fail(const char *file, int line, const char *format, ...)
    __attribute__((noreturn, format(printf, 3, 4)));

#define GAME_TEST_JOIN2(a, b) a##b
#define GAME_TEST_JOIN(a, b) GAME_TEST_JOIN2(a, b)

/* a case, registered as the program starts */
#define TEST(name)                                                             \
    static void GAME_TEST_JOIN(game_case_, name)(void);                       \
    static struct game_test GAME_TEST_JOIN(game_record_, name) = {             \
        #name, __FILE__, __LINE__, GAME_TEST_JOIN(game_case_, name), 0};       \
    __attribute__((constructor)) static void GAME_TEST_JOIN(game_add_,         \
                                                            name)(void)        \
    {                                                                          \
        game_test_register(&GAME_TEST_JOIN(game_record_, name));               \
    }                                                                          \
    static void GAME_TEST_JOIN(game_case_, name)(void)

#define CHECK(test)                                                            \
    do {                                                                       \
        if (!(test)) {                                                         \
            game_test_fail(__FILE__, __LINE__, "%s", #test);                   \
        }                                                                      \
    } while (0)

/* integers, compared as long long */
#define CHECK_INT(actual, expected)                                            \
    do {                                                                       \
        long long game_a_ = (long long)(actual);                               \
        long long game_e_ = (long long)(expected);                             \
        if (game_a_ != game_e_) {                                              \
            game_test_fail(__FILE__, __LINE__,                                 \
                           "%s is %lld (0x%llx), expected %s, %lld (0x%llx)",  \
                           #actual, game_a_, (unsigned long long)game_a_,      \
                           #expected, game_e_, (unsigned long long)game_e_);   \
        }                                                                      \
    } while (0)

/* floats, bit for bit: -0.0F isn't 0.0F, and a NaN equals its own bits */
#define CHECK_FLOAT(actual, expected)                                          \
    game_check_float((actual), (expected), #actual, #expected, __FILE__,       \
                     __LINE__)
void game_check_float(float actual, float expected, const char *actual_text,
                      const char *expected_text, const char *file, int line);

/* floats within tolerance of each other */
#define CHECK_NEAR(actual, expected, tolerance)                                \
    game_check_near((actual), (expected), (tolerance), #actual, #expected,     \
                    __FILE__, __LINE__)
void game_check_near(double actual, double expected, double tolerance,
                     const char *actual_text, const char *expected_text,
                     const char *file, int line);

#define CHECK_PTR(actual, expected)                                            \
    do {                                                                       \
        const void *game_a_ = (const void *)(actual);                          \
        const void *game_e_ = (const void *)(expected);                        \
        if (game_a_ != game_e_) {                                              \
            game_test_fail(__FILE__, __LINE__, "%s is %p, expected %s, %p",    \
                           #actual, game_a_, #expected, game_e_);              \
        }                                                                      \
    } while (0)

#define CHECK_STR(actual, expected)                                            \
    game_check_str((actual), (expected), #actual, #expected, __FILE__,         \
                   __LINE__)
void game_check_str(const char *actual, const char *expected,
                    const char *actual_text, const char *expected_text,
                    const char *file, int line);

#define CHECK_MEM(actual, expected, size)                                      \
    game_check_mem((actual), (expected), (size), #actual, #expected,           \
                   __FILE__, __LINE__)
void game_check_mem(const void *actual, const void *expected, size_t size,
                    const char *actual_text, const char *expected_text,
                    const char *file, int line);

/* the calls a stub has taken since the case began, or -1 where the link
 * gave the name no stub: the test or the SDK defines it */
long long stub_calls(const char *name);
/* every stub's count back to 0 */
void stub_reset(void);

/* host memory at a console address, such as a hardware register's, which
 * the game reads and writes by its number. zeroed. it stays for the case */
void *host_map(unsigned long address, size_t size);

/* bit patterns, which -ffast-math can't hide */
unsigned int float_bits_of(float value);
float float_of_bits(unsigned int bits);
/* the game's floating-point mode, as play's runner sets it: round toward
 * zero and flush a denormal result. game_fpu_round_zero sets it and
 * game_fpu_nearest puts back the host's, rounding to nearest. a case runs in
 * its own process, so one that sets it need not put it back */
void game_fpu_round_zero(void);
void game_fpu_nearest(void);

#endif
