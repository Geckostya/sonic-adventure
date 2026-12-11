/* jsr.c's bridge, as the tests' programs on Windows link it in jsr.c's
 * place. asm2c.py's C names the bridge for a JSR to the game's C, which no
 * program of the tests' makes, so a JSR that reaches it ends the run */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

uint32_t native_jsr_windows(uint32_t target, const uint32_t *r, const float *fr,
                            float *fr0)
{
    (void)r, (void)fr, (void)fr0;
    fprintf(stderr,
            "a test's JSR reached %#x, the game's C, which no test gives\n",
            (unsigned)target);
    abort();
}
