/* modules/advertise/story_progress.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/story_progress.c"

#include "src/smoke/smoke.h"

TEST(story_progress_runs)
{
    smoke_boot();
    story_progress(0);
    smoke_frames(60);
}
