/* modules/b_egm2/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/camera.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_camera_start_runs)
{
    smoke_boot();
    egg_walker_camera_start((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_walker_camera_look_past_runs)
{
    smoke_boot();
    egg_walker_camera_look_past();
    smoke_frames(60);
}

TEST(egg_walker_camera_face_boss_runs)
{
    smoke_boot();
    egg_walker_camera_face_boss();
    smoke_frames(60);
}

TEST(egg_walker_sky_draw_runs)
{
    smoke_boot();
    egg_walker_sky_draw();
    smoke_frames(60);
}

TEST(egg_walker_camera_shake_runs)
{
    smoke_boot();
    egg_walker_camera_shake(0);
    smoke_frames(60);
}

TEST(egg_walker_camera_pos_runs)
{
    smoke_boot();
    egg_walker_camera_pos();
    smoke_frames(60);
}

TEST(egg_walker_camera_target_create_runs)
{
    smoke_boot();
    egg_walker_camera_target_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_walker_camera_beyond_boss_runs)
{
    smoke_boot();
    egg_walker_camera_beyond_boss();
    smoke_frames(60);
}
