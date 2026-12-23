/* modules/b_chaos4/column.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/column.c"

#include "src/smoke/smoke.h"

TEST(column_create_runs)
{
    smoke_boot();
    column_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos4_player_flying_runs)
{
    smoke_boot();
    chaos4_player_flying();
    smoke_frames(60);
}

TEST(wake_create_runs)
{
    smoke_boot();
    wake_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
