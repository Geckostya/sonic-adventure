/* modules/b_egm3/egg_viper_event.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm3/egg_viper_event.c"

#include "src/smoke/smoke.h"

TEST(egg_viper_event_create_runs)
{
    smoke_boot();
    egg_viper_event_create(1.0F, 1.0F, 1.0F, 0);
    smoke_frames(60);
}

TEST(egg_viper_event_kill_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_viper_event_kill();
    smoke_frames(60);
}

TEST(egg_viper_event_open_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_viper_event_open();
    smoke_frames(60);
}

TEST(egg_viper_event_talk_runs)
{
    smoke_boot();
    egg_viper_event_talk();
    smoke_frames(60);
}

TEST(egg_viper_event_hush_runs)
{
    smoke_boot();
    egg_viper_event_hush();
    smoke_frames(60);
}

TEST(egg_viper_event_shut_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_viper_event_shut();
    smoke_frames(60);
}

TEST(egg_viper_event_fly_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_viper_event_fly();
    smoke_frames(60);
}
