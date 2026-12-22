/* modules/al_main/face.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/face.c"

#include "src/smoke/smoke.h"

TEST(alife_face_set_eyes_runs)
{
    smoke_boot();
    alife_face_set_eyes((void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(alife_face_set_mouth_runs)
{
    smoke_boot();
    alife_face_set_mouth((void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(alife_face_look_runs)
{
    smoke_boot();
    alife_face_look((void *)&smoke_zeros, 0, 0, 1);
    smoke_frames(60);
}

TEST(alife_face_init_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_face_init(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_face_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_face_step(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
