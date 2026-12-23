/* src/effect/spark.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/spark.c"

#include "src/smoke/smoke.h"

TEST(spark_create_runs)
{
    smoke_boot();
    spark_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
