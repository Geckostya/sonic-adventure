/* modules/al_race/race_chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): race_chao_step */
#include "check.h"

#include "al_race/race_chao.c"

#include "src/smoke/smoke.h"

TEST(race_chao_stop_runs)
{
    smoke_boot();
    race_chao_stop(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0cb83ec0_runs)
{
    smoke_boot();
    fun_0cb83ec0(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_chao_dance_moves_runs)
{
    smoke_boot();
    race_chao_dance_moves(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_chao_init_runs)
{
    smoke_boot();
    race_chao_init(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(race_chao_draw_runs)
{
    smoke_run(race_chao_draw, 60);
}

TEST(race_chao_destroy_runs)
{
    smoke_run(race_chao_destroy, 60);
}

TEST(race_chao_reset_runs)
{
    smoke_run(race_chao_reset, 60);
}

TEST(race_chao_node_pos_runs)
{
    fault_zeros = 1;
    smoke_boot();
    race_chao_node_pos((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}
