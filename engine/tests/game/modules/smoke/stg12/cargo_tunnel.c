/* modules/stg12/cargo_tunnel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_tunnel.c"

#include "src/smoke/smoke.h"

TEST(cargo_tunnel_start_runs)
{
    smoke_run(cargo_tunnel_start, 60);
}
