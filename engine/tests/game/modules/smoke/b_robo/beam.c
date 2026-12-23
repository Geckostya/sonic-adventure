/* modules/b_robo/beam.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/beam.c"

#include "src/smoke/smoke.h"

TEST(erobo_beam_init_runs)
{
    smoke_boot();
    erobo_beam_init((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_beam_detach_runs)
{
    smoke_boot();
    erobo_beam_detach();
    smoke_frames(60);
}

TEST(erobo_beam_set_mode_runs)
{
    smoke_boot();
    erobo_beam_set_mode(0);
    smoke_frames(60);
}

TEST(erobo_beam_reached_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_beam_reached();
    smoke_frames(60);
}

TEST(erobo_beam_block_runs)
{
    smoke_boot();
    erobo_beam_block();
    smoke_frames(60);
}

TEST(erobo_beam_step_runs)
{
    smoke_boot();
    erobo_beam_step();
    smoke_frames(60);
}

TEST(erobo_beam_draw_runs)
{
    smoke_boot();
    erobo_beam_draw();
    smoke_frames(60);
}
