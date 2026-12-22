/* modules/al_main/card_menu.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/card_menu.c"

#include "src/smoke/smoke.h"

TEST(card_menu_put_create_runs)
{
    smoke_boot();
    card_menu_put_create();
    smoke_frames(60);
}

TEST(card_menu_take_create_runs)
{
    smoke_boot();
    card_menu_take_create();
    smoke_frames(60);
}

TEST(card_menu_notice_create_runs)
{
    smoke_boot();
    card_menu_notice_create(0);
    smoke_frames(60);
}
