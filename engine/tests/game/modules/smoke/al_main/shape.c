/* modules/al_main/shape.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/shape.c"

#include "src/smoke/smoke.h"

TEST(alife_shape_set_parts_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_shape_set_parts(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_shape_init_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_shape_init(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_shape_free_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_shape_free(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_shape_blend_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_shape_blend(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_shape_set_wins_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_shape_set_wins(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_squash_step_runs)
{
    smoke_boot();
    alife_squash_step(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_grow_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_grow_step(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_chao_show_runs)
{
    smoke_boot();
    alife_chao_show(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_chao_draw_runs)
{
    smoke_run(alife_chao_draw, 60);
}
