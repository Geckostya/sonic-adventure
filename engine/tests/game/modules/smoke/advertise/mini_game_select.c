/* modules/advertise/mini_game_select.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/mini_game_select.c"

#include "src/smoke/smoke.h"

TEST(mini_game_menu_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mini_game_menu_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mini_game_select_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mini_game_select_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mini_game_select_destroy_runs)
{
    smoke_boot();
    mini_game_select_destroy();
    smoke_frames(60);
}
