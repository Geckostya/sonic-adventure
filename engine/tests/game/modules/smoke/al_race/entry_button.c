/* modules/al_race/entry_button.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/entry_button.c"

#include "src/smoke/smoke.h"

TEST(entry_button_init_runs)
{
    smoke_run(entry_button_init, 60);
}
