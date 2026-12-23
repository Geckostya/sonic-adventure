/* modules/shooting/reticle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): lock_release */
#include "check.h"

#include "shooting/reticle.c"

#include "src/smoke/smoke.h"

TEST(reticle_step_runs)
{
    smoke_run(reticle_step, 60);
}

TEST(locks_clear_runs)
{
    smoke_boot();
    locks_clear();
    smoke_frames(60);
}

TEST(lock_holds_runs)
{
    smoke_boot();
    lock_holds(smoke_placed(smoke_idle));
    smoke_frames(60);
}
