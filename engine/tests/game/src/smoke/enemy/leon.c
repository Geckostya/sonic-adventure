/* src/enemy/leon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): leon_start */
#include "check.h"

#include "enemy/leon.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(leon_collide_runs)
{
    smoke_boot();
    leon_collide(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
