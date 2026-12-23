/* modules/advertise/sound_test.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/sound_test.c"

#include "src/smoke/smoke.h"

TEST(sound_test_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    sound_test_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sound_test_destroy_runs)
{
    smoke_boot();
    sound_test_destroy();
    smoke_frames(60);
}
