/* src/chaos/effect.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * chaos_spot_step, chaos_light_create */
#include "check.h"

#include "chaos/effect.c"

#include "src/smoke/smoke.h"

TEST(chaos_effect_init_runs)
{
    smoke_boot();
    chaos_effect_init();
    smoke_frames(60);
}

TEST(chaos_effect_splash_runs)
{
    smoke_boot();
    chaos_effect_splash(smoke_task(smoke_idle)->work, 0, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(chaos_effect_gather_runs)
{
    smoke_boot();
    chaos_effect_gather((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(chaos_effect_flash_runs)
{
    smoke_boot();
    chaos_effect_flash((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_light_follow_runs)
{
    smoke_boot();
    chaos_light_follow(smoke_task(smoke_idle)->work);
    smoke_frames(60);
}

TEST(chaos_light_place_runs)
{
    smoke_boot();
    chaos_light_place((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(chaos_light_delete_runs)
{
    smoke_boot();
    chaos_light_delete();
    smoke_frames(60);
}

TEST(chaos_effect_pulse_runs)
{
    smoke_boot();
    chaos_effect_pulse((void *)&smoke_zeros, smoke_task(smoke_idle));
    smoke_frames(60);
}

TEST(chaos_effect_trail_runs)
{
    smoke_boot();
    chaos_effect_trail((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(chaos_set_alpha_runs)
{
    smoke_boot();
    chaos_set_alpha((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(chaos_fade_alpha_runs)
{
    smoke_boot();
    chaos_fade_alpha(smoke_task(smoke_idle), (void *)&smoke_zeros, 1.0F, 1.0F,
                     0);
    smoke_frames(60);
}

TEST(chaos_effect_set_sizes_runs)
{
    smoke_boot();
    chaos_effect_set_sizes(1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
