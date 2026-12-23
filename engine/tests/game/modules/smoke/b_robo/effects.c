/* modules/b_robo/effects.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/effects.c"

#include "src/smoke/smoke.h"

TEST(erobo_explosion_start_runs)
{
    smoke_boot();
    erobo_explosion_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_beams_create_runs)
{
    smoke_boot();
    erobo_beams_create((void *)&smoke_zeros, 1.0F, 0);
    smoke_frames(60);
}

TEST(erobo_dust_create_runs)
{
    smoke_boot();
    erobo_dust_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(erobo_lightning_create_runs)
{
    smoke_boot();
    erobo_lightning_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(erobo_bomb_create_runs)
{
    smoke_boot();
    erobo_bomb_create((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(erobo_glow_set_mode_runs)
{
    smoke_boot();
    erobo_glow_set_mode(0);
    smoke_frames(60);
}

TEST(erobo_zap_create_runs)
{
    smoke_boot();
    erobo_zap_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(erobo_sparkles_set_mode_runs)
{
    smoke_boot();
    erobo_sparkles_set_mode(0);
    smoke_frames(60);
}

TEST(erobo_sparkles_set_points_runs)
{
    smoke_boot();
    erobo_sparkles_set_points((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_chain_draw_runs)
{
    smoke_boot();
    erobo_chain_draw((void *)&smoke_zeros, (void *)&smoke_zeros, 0, 1, 1.0F);
    smoke_frames(60);
}

TEST(erobo_spark_set_runs)
{
    smoke_boot();
    erobo_spark_set((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 0);
    smoke_frames(60);
}

TEST(erobo_effects_start_runs)
{
    fault_zeros = 1;
    smoke_run(erobo_effects_start, 60);
}

TEST(erobo_effects_end_runs)
{
    smoke_boot();
    erobo_effects_end();
    smoke_frames(60);
}
