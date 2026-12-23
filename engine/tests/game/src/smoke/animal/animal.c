/* src/animal/animal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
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

TEST(animal_start_goma_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_goma, 60);
}

TEST(animal_start_pen_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_pen, 60);
}

TEST(animal_start_tuba_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_tuba, 60);
}

TEST(animal_start_kuja_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_kuja, 60);
}

TEST(animal_start_oum_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_oum, 60);
}

TEST(animal_start_koar_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_koar, 60);
}

TEST(animal_start_wara_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_wara, 60);
}

TEST(animal_start_banb_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_banb, 60);
}

TEST(animal_start_usa_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_usa, 60);
}

TEST(animal_start_mogu_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_mogu, 60);
}

TEST(animal_start_zou_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_zou, 60);
}

TEST(animal_start_lion_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_lion, 60);
}

TEST(animal_start_gori_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_gori, 60);
}

TEST(animal_start_suka_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_suka, 60);
}

TEST(animal_start_rako_runs)
{
    fault_zeros = 1;
    smoke_run(animal_start_rako, 60);
}

TEST(animal_create_custom_runs)
{
    smoke_boot();
    animal_create_custom((void *)&smoke_zeros, (void *)smoke_noop);
    smoke_frames(60);
}
