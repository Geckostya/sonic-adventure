/* src/debug/editor.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "debug/editor.c"

#include "src/smoke/smoke.h"

TEST(placement_editing_runs)
{
    smoke_boot();
    placement_editing(smoke_placed(smoke_idle));
    smoke_frames(60);
}
