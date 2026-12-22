/* src/effect/sprite.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): sprite_bind,
 * sprite_step, sprite_draw_at, sprite_create */
#include "check.h"

#include "effect/sprite.c"

#include "src/smoke/smoke.h"

TEST(sprite_play_seek_runs)
{
    smoke_boot();
    sprite_play_seek((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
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
    sprite_set((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros,
               0);
    smoke_frames(60);
}

TEST(sprite_play_step_runs)
{
    smoke_boot();
    sprite_play_step((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sprite_render_runs)
{
    smoke_boot();
    sprite_render((void *)&smoke_zeros, (void *)&smoke_zeros,
                  (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
