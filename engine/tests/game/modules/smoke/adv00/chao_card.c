/* modules/adv00/chao_card.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/chao_card.c"

#include "src/smoke/smoke.h"

TEST(chao_card_init_runs)
{
    smoke_run(chao_card_init, 60);
}
