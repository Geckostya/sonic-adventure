/* modules/advertise/menus.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/menus.c"

#include "src/smoke/smoke.h"

TEST(advertise_menu_popup_default_runs)
{
    smoke_boot();
    advertise_menu_popup_default(0);
    smoke_frames(60);
}

TEST(advertise_menu_show_runs)
{
    smoke_boot();
    advertise_menu_show(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}
