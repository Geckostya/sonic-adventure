/* modules/stg05/spider.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/spider.c"

#include "src/smoke/smoke.h"

TEST(mountain_spider_a_step_runs)
{
    smoke_run(mountain_spider_a_step, 60);
}

TEST(mountain_spider_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(mountain_spider_b_step, 60);
}
