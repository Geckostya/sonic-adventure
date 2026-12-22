/* src/enemy/sai.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): sai_step */
#include "check.h"

#include "enemy/sai.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(sai_sees_runs)
{
    smoke_boot();
    sai_sees(smoke_task(smoke_idle)->work, smoke_task(smoke_idle)->work,
             (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sai_aim_home_runs)
{
    smoke_boot();
    sai_aim_home(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sai_collide_runs)
{
    smoke_boot();
    sai_collide(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
