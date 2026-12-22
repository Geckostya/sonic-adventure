/* modules/stg09/transfer_gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/transfer_gate.c"

#include "src/smoke/smoke.h"

TEST(transfer_gate_slot_step_runs)
{
    smoke_run(transfer_gate_slot_step, 60);
}

TEST(transfer_gate_card_step_runs)
{
    smoke_run(transfer_gate_card_step, 60);
}
