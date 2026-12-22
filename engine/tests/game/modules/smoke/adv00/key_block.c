/* modules/adv00/key_block.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/key_block.c"

#include "src/smoke/smoke.h"

TEST(key_block_init_runs)
{
    smoke_run(key_block_init, 60);
}
