/* src/animal/kinds.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "animal/kinds.c"

#include "src/smoke/smoke.h"

TEST(animal_create_random_runs)
{
    smoke_boot();
    animal_create_random(0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(animal_create_rare_runs)
{
    smoke_boot();
    animal_create_rare(1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
