/* modules/adv02/west_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/west_rock.c"

#include "src/smoke/smoke.h"

TEST(west_rock_step_runs)
{
    smoke_run(west_rock_step, 60);
}
