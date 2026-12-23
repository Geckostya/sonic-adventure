/* modules/al_main/alife.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/alife.c"

#include "src/smoke/smoke.h"

TEST(alife_get_chao_list_runs)
{
    smoke_boot();
    alife_get_chao_list();
    smoke_frames(60);
}

TEST(alife_get_animal_list_runs)
{
    smoke_boot();
    alife_get_animal_list();
    smoke_frames(60);
}

TEST(alife_get_place_list_runs)
{
    smoke_boot();
    alife_get_place_list();
    smoke_frames(60);
}

TEST(alife_get_call_list_runs)
{
    smoke_boot();
    alife_get_call_list();
    smoke_frames(60);
}

TEST(alife_get_chao_count_runs)
{
    smoke_boot();
    alife_get_chao_count();
    smoke_frames(60);
}

TEST(alife_get_animal_count_runs)
{
    smoke_boot();
    alife_get_animal_count();
    smoke_frames(60);
}

TEST(alife_get_place_count_runs)
{
    smoke_boot();
    alife_get_place_count();
    smoke_frames(60);
}

TEST(alife_get_call_count_runs)
{
    smoke_boot();
    alife_get_call_count();
    smoke_frames(60);
}

TEST(alife_entry_remove_runs)
{
    smoke_boot();
    alife_entry_remove((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_entry_add_runs)
{
    smoke_boot();
    alife_entry_add(smoke_placed(smoke_idle), 0, 0, 1.0F);
    smoke_frames(60);
}

TEST(alife_create_runs)
{
    smoke_boot();
    alife_create();
    smoke_frames(60);
}

TEST(alife_entry_touching_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_entry_touching(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}
