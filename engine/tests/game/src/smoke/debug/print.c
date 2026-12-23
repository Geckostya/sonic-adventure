/* src/debug/print.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "debug/print.c"

#include "src/smoke/smoke.h"

TEST(debug_print_runs)
{
    smoke_boot();
    debug_print(0, (void *)&smoke_zeros);
    smoke_frames(60);
}
