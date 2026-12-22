/* modules/al_main/chao_name.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/chao_name.c"

#include "src/smoke/smoke.h"

TEST(chao_name_draw_at_runs)
{
    smoke_boot();
    chao_name_draw_at((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_name_step_runs)
{
    smoke_boot();
    chao_name_step(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_name_draw_runs)
{
    smoke_boot();
    chao_name_draw(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
