/* modules/al_race/entrant.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/entrant.c"

#include "src/smoke/smoke.h"

TEST(entrant_init_runs)
{
    smoke_boot();
    entrant_init((void *)&smoke_zeros, (void *)&smoke_zeros.bytes[0x2000]);
    smoke_frames(60);
}

TEST(entrant_set_chao_runs)
{
    smoke_boot();
    entrant_set_chao((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_ready_runs)
{
    smoke_boot();
    entrant_ready((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_clear_runs)
{
    smoke_boot();
    entrant_clear((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_remove_runs)
{
    smoke_boot();
    entrant_remove((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_reset_runs)
{
    smoke_boot();
    entrant_reset((void *)&smoke_zeros, (void *)&smoke_zeros.bytes[0x2000]);
    smoke_frames(60);
}

TEST(entrant_step_runs)
{
    smoke_boot();
    entrant_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_entered_runs)
{
    smoke_boot();
    entrant_entered((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_at_cursor_runs)
{
    smoke_boot();
    entrant_at_cursor((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_shows_egg_runs)
{
    smoke_boot();
    entrant_shows_egg((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(entrant_take_command_runs)
{
    smoke_boot();
    entrant_take_command((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(entrant_screen_pos_runs)
{
    smoke_boot();
    entrant_screen_pos((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
