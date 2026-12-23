/* modules/movie/sdk/cmpint64.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/cmpint64.c"

#include "src/smoke/smoke.h"

TEST(UTY_CmpEqUint64_runs)
{
    smoke_boot();
    UTY_CmpEqUint64((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(UTY_CmpEqSint64_runs)
{
    smoke_boot();
    UTY_CmpEqSint64((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(UTY_CmpLeUint64_runs)
{
    smoke_boot();
    UTY_CmpLeUint64((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(UTY_CmpLeSint64_runs)
{
    smoke_boot();
    UTY_CmpLeSint64((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(UTY_CmpLtUint64_runs)
{
    smoke_boot();
    UTY_CmpLtUint64((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(UTY_CmpLtSint64_runs)
{
    smoke_boot();
    UTY_CmpLtSint64((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(UTY_CmpPlSint64_runs)
{
    smoke_boot();
    UTY_CmpPlSint64((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(UTY_CmpPzSint64_runs)
{
    smoke_boot();
    UTY_CmpPzSint64((void *)&smoke_zeros);
    smoke_frames(60);
}
