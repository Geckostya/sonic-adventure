/* src/enemy/uni.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): uni_a_start,
 * uni_b_start */
#include "check.h"

#include "enemy/uni.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(uni_c_start_runs)
{
    smoke_run(uni_c_start, 60);
}
