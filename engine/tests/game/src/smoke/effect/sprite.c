/* src/effect/sprite.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): sprite_play_seek */
#include "check.h"

#include "effect/sprite.c"

#include "src/smoke/smoke.h"

TEST(sprite_bind_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sprite_bind((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(sprite_play_init_runs)
{
    smoke_boot();
    sprite_play_init((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_set_runs)
{
    smoke_boot();
    sprite_set((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(sprite_play_step_runs)
{
    smoke_boot();
    sprite_play_step((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sprite_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_render_runs)
{
    smoke_boot();
    sprite_render((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_draw_at_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sprite_draw_at((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sprite_create((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}
