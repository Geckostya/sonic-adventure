/* modules/al_race/race_path.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/race_path.c"

#include "src/smoke/smoke.h"

TEST(race_path_init_runs)
{
    smoke_boot();
    race_path_init((void *)&smoke_zeros, (void *)&smoke_zeros, 1, 1.0F);
    smoke_frames(60);
}

TEST(race_path_locate_runs)
{
    fault_zeros = 1;
    smoke_boot();
    race_path_locate((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_path_distance_runs)
{
    smoke_boot();
    race_path_distance((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_path_get_target_runs)
{
    smoke_boot();
    race_path_get_target((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_path_course_runs)
{
    smoke_boot();
    race_path_course((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_path_at_target_runs)
{
    smoke_boot();
    race_path_at_target((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_path_free_runs)
{
    smoke_boot();
    race_path_free((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_path_set_target_runs)
{
    smoke_boot();
    race_path_set_target((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
