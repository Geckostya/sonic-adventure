/* modules/adv03/pyramid_snake.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/pyramid_snake.c"

#include "src/smoke/smoke.h"

TEST(pyramid_snake_step_runs)
{
    smoke_run(pyramid_snake_step, 60);
}
