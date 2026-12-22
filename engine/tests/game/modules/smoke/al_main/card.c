/* modules/al_main/card.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/card.c"

#include "src/smoke/smoke.h"

TEST(card_drives_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    card_drives_start();
    smoke_frames(60);
}

TEST(card_drives_end_runs)
{
    smoke_boot();
    card_drives_end();
    smoke_frames(60);
}

TEST(card_get_save_drive_runs)
{
    smoke_boot();
    card_get_save_drive();
    smoke_frames(60);
}

TEST(alife_load_runs)
{
    smoke_boot();
    alife_load();
    smoke_frames(60);
}

TEST(alife_save_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_save();
    smoke_frames(60);
}

TEST(alife_save_wait_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_save_wait();
    smoke_frames(60);
}

TEST(card_read_chao_runs)
{
    smoke_boot();
    card_read_chao(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(card_delete_exec_runs)
{
    smoke_boot();
    card_delete_exec(0);
    smoke_frames(60);
}

TEST(fun_0c9023ac_runs)
{
    smoke_boot();
    fun_0c9023ac(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(card_write_chao_runs)
{
    smoke_boot();
    card_write_chao(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(card_clear_chao_runs)
{
    smoke_boot();
    card_clear_chao(0);
    smoke_frames(60);
}

TEST(card_write_egg_runs)
{
    smoke_boot();
    card_write_egg(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c902760_runs)
{
    smoke_boot();
    fun_0c902760(0);
    smoke_frames(60);
}

TEST(fun_0c90288c_runs)
{
    smoke_boot();
    fun_0c90288c();
    smoke_frames(60);
}

TEST(card_drives_refresh_runs)
{
    smoke_boot();
    card_drives_refresh();
    smoke_frames(60);
}

TEST(card_drives_take_changes_runs)
{
    smoke_boot();
    card_drives_take_changes();
    smoke_frames(60);
}
