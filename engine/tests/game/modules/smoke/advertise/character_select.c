/* modules/advertise/character_select.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/character_select.c"

#include "src/smoke/smoke.h"

TEST(character_select_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    character_select_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(character_select_destroy_runs)
{
    smoke_boot();
    character_select_destroy();
    smoke_frames(60);
}

TEST(character_select_set_next_runs)
{
    fault_zeros = 1;
    smoke_boot();
    character_select_set_next(0);
    smoke_frames(60);
}
