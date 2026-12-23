/* the runner of the game's functional tests, check.h's cases. with no
 * argument it runs every case in order, in this one process. with --list it
 * prints each case's name, and with a name it runs that case alone, as
 * tools/game_tests.py runs each. it returns 0 where every case it ran
 * passed, 1 where a check failed, and 3 where a case crashed */
#include <signal.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

#include "check.h"

/* the stubs' table, which the link's generated stubs.c defines */
extern const char *const game_stub_names[];
extern long long game_stub_counts[];
extern const int game_stub_total;

static struct game_test *first;
static struct game_test **last = &first;
static const struct game_test *running;

void game_test_register(struct game_test *test)
{
    *last = test;
    last = &test->next;
}

void game_test_fail(const char *file, int line, const char *format, ...)
{
    va_list args;

    fprintf(stderr, "%s:%d: %s: ", file, line,
            running ? running->name : "(no case)");
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
    fflush(stderr);
    exit(1);
}

unsigned int float_bits_of(float value)
{
    unsigned int bits;

    memcpy(&bits, &value, sizeof bits);
    return bits;
}

float float_of_bits(unsigned int bits)
{
    float value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

void game_check_float(float actual, float expected, const char *actual_text,
                      const char *expected_text, const char *file, int line)
{
    if (float_bits_of(actual) != float_bits_of(expected)) {
        game_test_fail(file, line, "%s is %.9g (0x%08x), expected %s, %.9g (0x%08x)",
                       actual_text, actual, float_bits_of(actual),
                       expected_text, expected, float_bits_of(expected));
    }
}

void game_check_near(double actual, double expected, double tolerance,
                     const char *actual_text, const char *expected_text,
                     const char *file, int line)
{
    double difference = actual - expected;

    if (difference < 0) {
        difference = -difference;
    }
    /* a NaN fails each compare, so it fails here too */
    if (!(difference <= tolerance)) {
        game_test_fail(file, line, "%s is %.9g, expected %s, %.9g, within %g",
                       actual_text, actual, expected_text, expected,
                       tolerance);
    }
}

void game_check_str(const char *actual, const char *expected,
                    const char *actual_text, const char *expected_text,
                    const char *file, int line)
{
    if (actual == NULL || expected == NULL ? actual != expected
                                           : strcmp(actual, expected) != 0) {
        game_test_fail(file, line, "%s is \"%s\", expected %s, \"%s\"",
                       actual_text, actual ? actual : "(null)", expected_text,
                       expected ? expected : "(null)");
    }
}

void game_check_mem(const void *actual, const void *expected, size_t size,
                    const char *actual_text, const char *expected_text,
                    const char *file, int line)
{
    const unsigned char *a = actual;
    const unsigned char *e = expected;
    size_t i;

    for (i = 0; i < size; i++) {
        if (a[i] != e[i]) {
            game_test_fail(file, line,
                           "%s differs from %s at byte %zu: 0x%02x, expected 0x%02x",
                           actual_text, expected_text, i, a[i], e[i]);
        }
    }
}

long long stub_calls(const char *name)
{
    int i;

    for (i = 0; i < game_stub_total; i++) {
        if (strcmp(game_stub_names[i], name) == 0) {
            return game_stub_counts[i];
        }
    }
    return -1;
}

void stub_reset(void)
{
    int i;

    for (i = 0; i < game_stub_total; i++) {
        game_stub_counts[i] = 0;
    }
}

#ifndef _WIN32
/* present only where the test links AddressSanitizer */
extern void __asan_report_load1(void *address) __attribute__((weak));
#endif

void *host_map(unsigned long address, size_t size)
{
    unsigned long page = address & ~0xfffUL;
    size_t length = (size + (address - page) + 0xfff) & ~(size_t)0xfff;
    void *memory;

#ifndef _WIN32
    /* Linux's AddressSanitizer keeps its shadow from 0x7fff8000 on: see
     * fakes/dreamcast_memory.h */
    if (__asan_report_load1 != NULL && address + size > 0x7fff8000UL) {
        printf("can't run under AddressSanitizer on Linux: %08lx lies in "
               "its shadow\n",
               address);
        exit(77);
    }
#endif
#ifdef _WIN32
    memory = VirtualAlloc((void *)(uintptr_t)page, length,
                          MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
    memory = mmap((void *)page, length, PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (memory == MAP_FAILED) {
        memory = NULL;
    }
#endif
    if (memory != (void *)page) {
        game_test_fail(__FILE__, __LINE__, "can't map 0x%lx", address);
    }
    return (void *)(uintptr_t)address;
}

static void crashed(int signal_number)
{
    static const char prefix[] = "crashed: ";
    const char *name = running ? running->name : "(no case)";

    /* only what a signal handler may call */
    fflush(stdout);
    fputs(prefix, stderr);
    fputs(name, stderr);
    fprintf(stderr, " (signal %d)\n", signal_number);
    fflush(stderr);
    _Exit(3);
}

#ifndef _WIN32
/* AddressSanitizer's options where a test builds with it. on Linux it checks
 * for leaks at exit, which Windows' doesn't: the game leaks by design in
 * places, and the tests leave their blocks to the process's end */
const char *__asan_default_options(void)
{
    return "detect_leaks=0";
}

/* fakes/fault.h's handler, where a test includes it: TRUE where it saw to a
 * fault and the code may go on */
int (*game_fault_hook)(void *info, void *context);

static void faulted(int signal_number, siginfo_t *info, void *context)
{
    if (game_fault_hook && game_fault_hook(info, context)) {
        return;
    }
    crashed(signal_number);
}
#endif

static void run(const struct game_test *test)
{
    running = test;
    stub_reset();
    test->run();
    running = NULL;
}

int main(int argc, char **argv)
{
    const struct game_test *test;
    int count = 0;

#ifdef _WIN32
    signal(SIGSEGV, crashed);
#else
    {
        struct sigaction action;

        memset(&action, 0, sizeof action);
        action.sa_sigaction = faulted;
        action.sa_flags = SA_SIGINFO;
        sigemptyset(&action.sa_mask);
        sigaction(SIGSEGV, &action, NULL);
        sigaction(SIGBUS, &action, NULL);
    }
#endif
    signal(SIGILL, crashed);
    signal(SIGFPE, crashed);
    signal(SIGABRT, crashed);
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc > 1 && strcmp(argv[1], "--list") == 0) {
        for (test = first; test; test = test->next) {
            printf("%s\n", test->name);
        }
        return 0;
    }
    for (test = first; test; test = test->next) {
        if (argc > 1 && strcmp(argv[1], test->name) != 0) {
            continue;
        }
        run(test);
        count++;
    }
    if (argc > 1 && count == 0) {
        fprintf(stderr, "no case %s\n", argv[1]);
        return 2;
    }
    printf("%d passed\n", count);
    return 0;
}

void game_fpu_round_zero(void)
{
    unsigned int csr = __builtin_ia32_stmxcsr();
    csr |= (3U << 13) | (1U << 15);
    csr &= ~(1U << 6);
    __builtin_ia32_ldmxcsr(csr);
}

void game_fpu_nearest(void)
{
    __builtin_ia32_ldmxcsr(0x1f80U);
}
