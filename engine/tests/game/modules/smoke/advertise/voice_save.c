/* modules/advertise/voice_save.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/voice_save.c"

#include "src/smoke/smoke.h"

TEST(voices_save_runs)
{
    smoke_boot();
    voices_save();
    smoke_frames(60);
}
