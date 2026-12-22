/* modules/al_race/butterfly.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): butterfly_init */
#include "check.h"

#include "al_race/butterfly.c"

#include "src/smoke/smoke.h"

TEST(butterflies_init_runs)
{
    smoke_boot();
    butterflies_init();
    smoke_frames(60);
}
