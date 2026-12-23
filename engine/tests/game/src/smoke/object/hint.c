/* src/object/hint.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/hint.c"

#include "src/smoke/smoke.h"

TEST(hint_init_runs)
{
    smoke_run(hint_init, 60);
}
