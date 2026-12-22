/* src/debug/host.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * host_load_file, host_save_file, fun_8c010a9e, fun_8c010ae4 */
#include "check.h"

#include "debug/host.c"

#include "src/smoke/smoke.h"

TEST(host_snapshot_each_step_runs)
{
    smoke_run(host_snapshot_each_step, 60);
}

TEST(host_serve_request_runs)
{
    smoke_boot();
    host_serve_request();
    smoke_frames(60);
}

TEST(host_init_runs)
{
    smoke_boot();
    host_init();
    smoke_frames(60);
}
