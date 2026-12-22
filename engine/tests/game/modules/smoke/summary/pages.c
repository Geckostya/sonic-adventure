/* modules/summary/pages.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "summary/pages.c"

#include "src/smoke/smoke.h"

TEST(summary_find_page_runs)
{
    smoke_boot();
    summary_find_page(0);
    smoke_frames(60);
}
