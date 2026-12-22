/* modules/stg01/arch_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/arch_rock.c"

#include "src/smoke/smoke.h"

TEST(arch_rock_init_runs)
{
    smoke_run(arch_rock_init, 60);
}
