/* modules/summary/picture.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "summary/picture.c"

#include "src/smoke/smoke.h"

TEST(picture_load_runs)
{
    smoke_boot();
    picture_load(0);
    smoke_frames(60);
}

TEST(picture_release_runs)
{
    smoke_boot();
    picture_release();
    smoke_frames(60);
}

TEST(picture_draw_runs)
{
    smoke_boot();
    picture_draw(1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(picture_create_runs)
{
    smoke_boot();
    picture_create(0, 0);
    smoke_frames(60);
}
