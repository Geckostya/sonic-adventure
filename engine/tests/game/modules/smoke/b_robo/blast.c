/* modules/b_robo/blast.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/blast.c"

#include "src/smoke/smoke.h"

TEST(erobo_blast_create_runs)
{
    smoke_boot();
    erobo_blast_create((void *)&smoke_zeros);
    smoke_frames(60);
}
