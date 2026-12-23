/* modules/stg09/casino.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): casino_set_texture */
#include "check.h"

#include "stg09/casino.c"

#include "src/smoke/smoke.h"

TEST(casino_step_runs)
{
    smoke_run(casino_step, 60);
}
