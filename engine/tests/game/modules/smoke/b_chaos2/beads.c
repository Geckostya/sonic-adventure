/* modules/b_chaos2/beads.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/beads.c"

#include "src/smoke/smoke.h"

TEST(chaos2_beads_create_runs)
{
    smoke_boot();
    chaos2_beads_create(smoke_placed(smoke_idle), 1, 1.0F);
    smoke_frames(60);
}
