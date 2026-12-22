/* src/object/download.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/download.c"

#include "src/smoke/smoke.h"

TEST(download_reset_runs)
{
    smoke_boot();
    download_reset();
    smoke_frames(60);
}

TEST(download_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    download_start();
    smoke_frames(60);
}

TEST(download_end_runs)
{
    smoke_boot();
    download_end();
    smoke_frames(60);
}
