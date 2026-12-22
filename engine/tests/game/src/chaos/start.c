/* src/chaos/start.c: the flags that hand Chaos to his fight */
#include "check.h"

#include "chaos/start.c"

TEST(chaos_waits_until_his_event_ends)
{
    boss_waiting = 0;
    chaos_handed_over = 1;
    chaos_start();
    CHECK_INT(boss_waiting, 1);
    CHECK_INT(chaos_handed_over, 0);
    chaos_end_event();
    CHECK_INT(chaos_handed_over, 1);
    CHECK_INT(boss_waiting, 1);
}
