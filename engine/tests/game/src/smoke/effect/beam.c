/* src/effect/beam.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/beam.c"

#include "src/smoke/smoke.h"

TEST(beam_create_runs)
{
    smoke_boot();
    beam_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(beam_draw_ray_runs)
{
    smoke_boot();
    beam_draw_ray((void *)&smoke_zeros, (void *)&smoke_zeros,
                  (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(beam_draw_line_runs)
{
    smoke_boot();
    beam_draw_line((void *)&smoke_zeros, (void *)&smoke_zeros,
                   (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(beam_draw_ray_textured_runs)
{
    smoke_boot();
    beam_draw_ray_textured((void *)&smoke_zeros, (void *)&smoke_zeros,
                           (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(beam_draw_line_textured_runs)
{
    smoke_boot();
    beam_draw_line_textured((void *)&smoke_zeros, (void *)&smoke_zeros,
                            (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
