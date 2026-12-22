/* src/enemy/saru.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/saru.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(saru_start_runs)
{
    smoke_run(saru_start, 60);
}
