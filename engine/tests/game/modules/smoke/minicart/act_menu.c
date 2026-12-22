/* modules/minicart/act_menu.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/act_menu.c"

#include "src/smoke/smoke.h"

TEST(act_menu_create_runs)
{
    smoke_boot();
    act_menu_create();
    smoke_frames(60);
}

TEST(act_menu_clear_runs)
{
    smoke_boot();
    act_menu_clear();
    smoke_frames(60);
}

TEST(act_menu_choice_runs)
{
    smoke_boot();
    act_menu_choice();
    smoke_frames(60);
}
