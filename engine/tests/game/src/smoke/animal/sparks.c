/* src/animal/sparks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "animal/sparks.c"

#include "src/smoke/smoke.h"

TEST(animal_sparks_create_runs)
{
    smoke_boot();
    animal_sparks_create((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(animal_flash_create_runs)
{
    smoke_boot();
    animal_flash_create((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
