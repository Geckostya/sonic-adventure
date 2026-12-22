/* modules/adv02/flags.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/flags.c"

#include "src/smoke/smoke.h"

TEST(flags_print_runs)
{
    smoke_boot();
    flags_print();
    smoke_frames(60);
}

TEST(flags_name_runs)
{
    smoke_boot();
    flags_name(0);
    smoke_frames(60);
}
