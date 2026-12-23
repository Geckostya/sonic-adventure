/* modules/stg08/splash.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/splash.c"

#include "src/smoke/smoke.h"

TEST(icecap_splash_create_runs)
{
    smoke_boot();
    icecap_splash_create((void *)&smoke_zeros, 0, 1.0F);
    smoke_frames(60);
}
