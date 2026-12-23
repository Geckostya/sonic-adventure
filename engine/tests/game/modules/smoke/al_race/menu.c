/* modules/al_race/menu.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/menu.c"

#include "src/smoke/smoke.h"

TEST(menu_slots_create_runs)
{
    smoke_boot();
    menu_slots_create();
    smoke_frames(60);
}

TEST(menu_slots_free_runs)
{
    smoke_boot();
    menu_slots_free();
    smoke_frames(60);
}

TEST(menu_slots_empty_runs)
{
    smoke_boot();
    menu_slots_empty();
    smoke_frames(60);
}

TEST(menu_slots_clear_runs)
{
    smoke_boot();
    menu_slots_clear();
    smoke_frames(60);
}

TEST(menu_slot_look_runs)
{
    smoke_boot();
    menu_slot_look(0, 0);
    smoke_frames(60);
}

TEST(menu_show_modes_runs)
{
    smoke_boot();
    menu_show_modes();
    smoke_frames(60);
}

TEST(menu_show_courses_runs)
{
    smoke_boot();
    menu_show_courses(0);
    smoke_frames(60);
}

TEST(menu_show_gardens_runs)
{
    smoke_boot();
    menu_show_gardens();
    smoke_frames(60);
}

TEST(menu_show_entry_runs)
{
    smoke_boot();
    menu_show_entry();
    smoke_frames(60);
}

TEST(menu_draw_course_runs)
{
    smoke_boot();
    menu_draw_course(0);
    smoke_frames(60);
}

TEST(menu_draw_message_runs)
{
    smoke_boot();
    menu_draw_message();
    smoke_frames(60);
}

TEST(menu_draw_drives_runs)
{
    smoke_boot();
    menu_draw_drives();
    smoke_frames(60);
}

TEST(menu_garden_before_runs)
{
    smoke_boot();
    menu_garden_before(0);
    smoke_frames(60);
}

TEST(menu_garden_after_runs)
{
    smoke_boot();
    menu_garden_after(0);
    smoke_frames(60);
}

TEST(menu_draw_gardens_runs)
{
    smoke_boot();
    menu_draw_gardens(0);
    smoke_frames(60);
}

TEST(menu_panel_open_runs)
{
    smoke_boot();
    menu_panel_open();
    smoke_frames(60);
}

TEST(menu_panel_close_runs)
{
    smoke_boot();
    menu_panel_close();
    smoke_frames(60);
}

TEST(menu_show_start_runs)
{
    smoke_boot();
    menu_show_start();
    smoke_frames(60);
}

TEST(menu_show_goal_runs)
{
    smoke_boot();
    menu_show_goal();
    smoke_frames(60);
}

TEST(menu_show_cool_runs)
{
    smoke_boot();
    menu_show_cool();
    smoke_frames(60);
}

TEST(menu_show_get_runs)
{
    smoke_boot();
    menu_show_get();
    smoke_frames(60);
}

TEST(menu_draw_sprite_at_runs)
{
    smoke_boot();
    menu_draw_sprite_at(1.0F, 1.0F, 1.0F, 0);
    smoke_frames(60);
}

TEST(menu_spin_create_runs)
{
    smoke_boot();
    menu_spin_create(0, (void *)&smoke_zeros);
    smoke_frames(60);
}
