/* modules/al_main/chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): alife_chao_remove */
#include "check.h"

#include "al_main/chao.c"

#include "src/smoke/smoke.h"

TEST(alife_chao_alloc_runs)
{
    smoke_boot();
    alife_chao_alloc(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_chao_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_chao_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0c9002ac_runs)
{
    smoke_boot();
    fun_0c9002ac(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_chao_create_garden_runs)
{
    smoke_boot();
    alife_chao_create_garden(0);
    smoke_frames(60);
}
