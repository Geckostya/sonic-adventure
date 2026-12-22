/* src/chaos/emeralds.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * chaos_emerald_create */
#include "check.h"

#include "chaos/emeralds.c"

#include "src/smoke/smoke.h"

TEST(chaos_emerald_clear_runs)
{
    smoke_boot();
    chaos_emerald_clear();
    smoke_frames(60);
}

TEST(chaos_emerald_return_all_runs)
{
    smoke_boot();
    chaos_emerald_return_all();
    smoke_frames(60);
}
