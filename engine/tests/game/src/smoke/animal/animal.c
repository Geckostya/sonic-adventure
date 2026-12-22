/* src/animal/animal.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * animal_start_goma, animal_start_pen, animal_start_tuba, animal_start_kuja,
 * animal_start_oum, animal_start_koar, animal_start_wara, animal_start_banb,
 * animal_start_usa, animal_start_mogu, animal_start_zou, animal_start_lion,
 * animal_start_gori, animal_start_suka, animal_start_rako */
#include "check.h"

#include "animal/animal.c"

#include "src/smoke/smoke.h"

TEST(animal_create_runs)
{
    smoke_boot();
    animal_create(1.0F, 1.0F, 1.0F, (void *)smoke_noop);
    smoke_frames(60);
}

TEST(animal_create_staying_runs)
{
    smoke_boot();
    animal_create_staying(1.0F, 1.0F, 1.0F, (void *)smoke_noop);
    smoke_frames(60);
}

TEST(animal_create_custom_runs)
{
    smoke_boot();
    animal_create_custom((void *)&smoke_zeros, (void *)smoke_noop);
    smoke_frames(60);
}
