/* src/enemy/charger.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/charger.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(charger_start_runs)
{
    smoke_run(charger_start, 60);
}
