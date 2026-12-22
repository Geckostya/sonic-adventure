/* modules/al_main/status.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/status.c"

#include "src/smoke/smoke.h"

TEST(status_likes_print_runs)
{
    smoke_boot();
    status_likes_print();
    smoke_frames(60);
}

TEST(status_page_step_runs)
{
    smoke_boot();
    status_page_step();
    smoke_frames(60);
}

TEST(fun_0c90d634_runs)
{
    smoke_boot();
    fun_0c90d634(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(status_raise_like_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_raise_like(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_hurt_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_hurt(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_timers_step_runs)
{
    smoke_boot();
    status_timers_step();
    smoke_frames(60);
}

TEST(status_step_runs)
{
    smoke_boot();
    status_step();
    smoke_frames(60);
}

TEST(status_evolve_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_evolve(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(status_evolve_record_runs)
{
    smoke_boot();
    status_evolve_record((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(status_clamp_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_clamp(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(status_give_parts_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_give_parts(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_give_skills_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_give_skills(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_add_minimal_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_add_minimal(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_eat_fruit_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_eat_fruit(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_lean_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_lean(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_require_minimal_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_require_minimal((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(status_in_minimal_runs)
{
    fault_zeros = 1;
    smoke_boot();
    status_in_minimal((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
