/* modules/adv00/shop2_blue_robot.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shop2_blue_robot.c"

#include "src/smoke/smoke.h"

TEST(shop2_blue_robot_init_runs)
{
    smoke_run(shop2_blue_robot_init, 60);
}
