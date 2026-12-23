/* src/enemy/snake.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/snake.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(snake_step_runs)
{
    smoke_run(snake_step, 60);
}
