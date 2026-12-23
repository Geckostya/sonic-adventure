/* modules/stg04/news_box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/news_box.c"

#include "src/smoke/smoke.h"

TEST(news_box_1_step_runs)
{
    smoke_run(news_box_1_step, 60);
}

TEST(news_box_2_step_runs)
{
    smoke_run(news_box_2_step, 60);
}

TEST(news_box_3_step_runs)
{
    smoke_run(news_box_3_step, 60);
}

TEST(news_box_4_step_runs)
{
    smoke_run(news_box_4_step, 60);
}
