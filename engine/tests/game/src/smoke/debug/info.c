/* src/debug/info.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "debug/info.c"

#include "src/smoke/smoke.h"

TEST(debug_info_on_runs)
{
    smoke_boot();
    debug_info_on();
    smoke_frames(60);
}
