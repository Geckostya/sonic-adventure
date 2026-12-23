/* src/object/piece.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/piece.c"

#include "src/smoke/smoke.h"

TEST(piece_start_runs)
{
    smoke_run(piece_start, 60);
}

TEST(piece_taken_step_runs)
{
    smoke_run(piece_taken_step, 60);
}

TEST(target_blink_start_runs)
{
    smoke_run(target_blink_start, 60);
}
