/* modules/sboard/gate_combo.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/gate_combo.c"

#include "src/smoke/smoke.h"

TEST(gate_combo_create_runs)
{
    smoke_boot();
    gate_combo_create();
    smoke_frames(60);
}

TEST(gate_combo_add_runs)
{
    smoke_boot();
    gate_combo_add();
    smoke_frames(60);
}
