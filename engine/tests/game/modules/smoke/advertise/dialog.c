/* modules/advertise/dialog.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/dialog.c"

#include "src/smoke/smoke.h"

TEST(dialog_create_runs)
{
    smoke_boot();
    dialog_create(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(dialog_close_runs)
{
    smoke_boot();
    dialog_close(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(dialog_pixels_size_runs)
{
    smoke_boot();
    dialog_pixels_size(0, 0);
    smoke_frames(60);
}
