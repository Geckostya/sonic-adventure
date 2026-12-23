/* src/object/knuckles_hint.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/knuckles_hint.c"

#include "src/smoke/smoke.h"

TEST(knuckles_hint_init_runs)
{
    smoke_run(knuckles_hint_init, 60);
}
