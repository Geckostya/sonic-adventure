/* src/effect/particle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): particle_free_all */
#include "check.h"

#include "effect/particle.c"

#include "src/smoke/smoke.h"

TEST(particle_init_runs)
{
    fault_zeros = 1;
    smoke_boot();
    particle_init((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(particle_alloc_runs)
{
    smoke_boot();
    particle_alloc((void *)&smoke_zeros, (void *)smoke_noop);
    smoke_frames(60);
}

TEST(particle_kill_runs)
{
    smoke_boot();
    particle_kill((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(particle_pool_create_runs)
{
    smoke_boot();
    particle_pool_create((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(particle_pool_step_runs)
{
    smoke_boot();
    particle_pool_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(particle_pool_kill_runs)
{
    smoke_boot();
    particle_pool_kill((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(particle_pool_release_runs)
{
    smoke_boot();
    particle_pool_release((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(particle_pool_pause_runs)
{
    smoke_boot();
    particle_pool_pause((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(particle_pool_resume_runs)
{
    smoke_boot();
    particle_pool_resume((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(particle_run_runs)
{
    smoke_boot();
    particle_run();
    smoke_frames(60);
}

TEST(particle_draw_all_runs)
{
    smoke_boot();
    particle_draw_all();
    smoke_frames(60);
}

TEST(particle_release_all_runs)
{
    smoke_boot();
    particle_release_all();
    smoke_frames(60);
}

TEST(particle_set_depth_runs)
{
    smoke_boot();
    particle_set_depth(1.0F);
    smoke_frames(60);
}
