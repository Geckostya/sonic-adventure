/* src/chao/chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "chao/chao.c"

#include "src/smoke/smoke.h"

TEST(chao_get_records_runs)
{
    smoke_boot();
    chao_get_records();
    smoke_frames(60);
}

TEST(chao_get_file_data_runs)
{
    smoke_boot();
    chao_get_file_data();
    smoke_frames(60);
}

TEST(fun_8c02616c_runs)
{
    smoke_boot();
    fun_8c02616c();
    smoke_frames(60);
}

TEST(chao_set_carried_runs)
{
    smoke_boot();
    chao_set_carried((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_get_carried_runs)
{
    smoke_boot();
    chao_get_carried();
    smoke_frames(60);
}

TEST(chao_set_carried_to_runs)
{
    smoke_boot();
    chao_set_carried_to(0);
    smoke_frames(60);
}

TEST(chao_clear_carried_runs)
{
    smoke_boot();
    chao_clear_carried();
    smoke_frames(60);
}

TEST(chao_get_carried_to_runs)
{
    smoke_boot();
    chao_get_carried_to();
    smoke_frames(60);
}

TEST(chao_get_list_runs)
{
    smoke_boot();
    chao_get_list(0);
    smoke_frames(60);
}

TEST(chao_count_runs)
{
    smoke_boot();
    chao_count(0);
    smoke_frames(60);
}

TEST(chao_set_id_runs)
{
    smoke_boot();
    chao_set_id((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(chao_init_egg_runs)
{
    smoke_boot();
    chao_init_egg((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_reborn_runs)
{
    smoke_boot();
    chao_reborn((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_breed_runs)
{
    smoke_boot();
    chao_breed((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_find_empty_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chao_find_empty();
    smoke_frames(60);
}

TEST(chao_list_add_runs)
{
    smoke_boot();
    chao_list_add(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_list_remove_runs)
{
    smoke_boot();
    chao_list_remove((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chao_move_runs)
{
    smoke_boot();
    chao_move((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(chao_gardens_init_runs)
{
    smoke_boot();
    chao_gardens_init();
    smoke_frames(60);
}

TEST(chao_reset_runs)
{
    smoke_boot();
    chao_reset();
    smoke_frames(60);
}

TEST(animal_icon_add_runs)
{
    smoke_boot();
    animal_icon_add(0);
    smoke_frames(60);
}

TEST(animal_icons_create_runs)
{
    smoke_boot();
    animal_icons_create();
    smoke_frames(60);
}
