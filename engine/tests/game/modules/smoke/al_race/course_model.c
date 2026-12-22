/* modules/al_race/course_model.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/course_model.c"

#include "src/smoke/smoke.h"

TEST(course_model_create_runs)
{
    smoke_boot();
    course_model_create();
    smoke_frames(60);
}
