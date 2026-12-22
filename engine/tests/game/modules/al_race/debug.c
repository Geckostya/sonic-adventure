/* modules/al_race/debug.c: the race's debug buttons */
#include "check.h"

#include "al_race/debug.c"

PDS_PERIPHERAL pad_records[8];
static int on;

Bool cracker_on(void)
{
    return on;
}

TEST(the_second_pad_s_buttons)
{
    pad_records[0].press = ~0U;
    race_debug_step(NULL);
    CHECK_INT(stub_calls("cracker_start"), 0);
    CHECK_INT(stub_calls("race_set_camera_mode"), 0);
    pad_records[1].press = PDD_DGT_TA;
    race_debug_step(NULL);
    CHECK_INT(stub_calls("cracker_start"), 1);
    on = 1;
    race_debug_step(NULL);
    CHECK_INT(stub_calls("cracker_start"), 1);
    CHECK_INT(stub_calls("cracker_stop"), 1);
    CHECK_INT(stub_calls("race_set_camera_mode"), 0);
    pad_records[1].press = PDD_DGT_TL;
    race_debug_step(NULL);
    CHECK_INT(stub_calls("cracker_stop"), 1);
    CHECK_INT(stub_calls("race_set_camera_mode"), 1);
}
