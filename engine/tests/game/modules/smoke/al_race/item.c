/* modules/al_race/item.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/item.c"

#include "src/smoke/smoke.h"

TEST(item_hit_chao_runs)
{
    smoke_boot();
    item_hit_chao((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(item_tell_chao_runs)
{
    smoke_boot();
    item_tell_chao(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0, 0);
    smoke_frames(60);
}

TEST(item_tell_runs)
{
    smoke_boot();
    item_tell(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0, 0);
    smoke_frames(60);
}

TEST(item_distance_squared_runs)
{
    smoke_boot();
    item_distance_squared(smoke_placed(smoke_idle), smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(zone_get_work_runs)
{
    smoke_boot();
    zone_get_work((void *)&smoke_zeros);
    smoke_frames(60);
}
