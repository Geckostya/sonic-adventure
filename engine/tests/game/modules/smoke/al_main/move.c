/* modules/al_main/move.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/move.c"

#include "src/smoke/smoke.h"

TEST(fun_0c915b00_runs)
{
    fault_zeros = 1;
    smoke_boot();
    fun_0c915b00(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c915be0_runs)
{
    smoke_boot();
    fun_0c915be0();
    smoke_frames(60);
}

TEST(alife_go_to_player_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_go_to_player(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_go_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_go(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_join_court_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_join_court(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c9170c0_runs)
{
    fault_zeros = 1;
    smoke_boot();
    fun_0c9170c0(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c917140_runs)
{
    fault_zeros = 1;
    smoke_boot();
    fun_0c917140(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c917240_runs)
{
    fault_zeros = 1;
    smoke_boot();
    fun_0c917240(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
