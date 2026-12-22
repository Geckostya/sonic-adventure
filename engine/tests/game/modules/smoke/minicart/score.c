/* modules/minicart/score.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/score.c"

#include "src/smoke/smoke.h"

TEST(cart_score_start_runs)
{
    smoke_boot();
    cart_score_start();
    smoke_frames(60);
}

TEST(cart_score_done_runs)
{
    smoke_boot();
    cart_score_done();
    smoke_frames(60);
}
