/* modules/b_chaos4/counts.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/counts.c"

#include "src/smoke/smoke.h"

TEST(effect_counts_clear_runs)
{
    smoke_boot();
    effect_counts_clear();
    smoke_frames(60);
}

TEST(column_count_add_runs)
{
    smoke_boot();
    column_count_add();
    smoke_frames(60);
}

TEST(column_count_remove_runs)
{
    smoke_boot();
    column_count_remove();
    smoke_frames(60);
}

TEST(column_count_runs)
{
    smoke_boot();
    column_count();
    smoke_frames(60);
}

TEST(wake_count_add_runs)
{
    smoke_boot();
    wake_count_add();
    smoke_frames(60);
}

TEST(wake_count_remove_runs)
{
    smoke_boot();
    wake_count_remove();
    smoke_frames(60);
}

TEST(wake_count_runs)
{
    smoke_boot();
    wake_count();
    smoke_frames(60);
}
