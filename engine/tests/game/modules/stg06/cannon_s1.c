/* modules/stg06/cannon_s1.c: the turret that rests, whose pivot faces back */
#include "check.h"

#include <ninja.h>

#include "stg06/cannon_s1.c"

#define TURRET_WORK cannon_s1_work
#define turret_step cannon_s1_step
#define turret_object cannon_s1_object
#define turret_motion cannon_s1_motion
#define turret_debris cannon_s1_debris
#define TURNS 37
#define SWEEPS 74
#define REST_MODE CANNON_REST
#define MUZZLE_X 3.43F
#define MUZZLE_Y 10.0F
#define MUZZLE_Z 11.5F
#define MARK_LIFT 0.0F
#include "modules/stg06/turret_cases.h"

TEST(its_shots_sound_as_it_does_opening)
{
    begin();
    below.found = TRUE;
    sweep_through_the_middle();
    CHECK_INT(last_sound, SE_TURRET);
    CHECK_INT(last_volume, 0);
}

TEST(open_it_draws_its_parts)
{
    draw_open();
    CHECK_INT(tree_count, 0);
    CHECK_AT(model_at[1], 100.0F, 8.0F, 0.0F); /* not at the node's 20 */
    CHECK_AT(model_side[1], 100.0F, 8.0F, 1.0F);
    /* 3 back along z, turned a quarter, half and a quarter */
    CHECK_AT(model_at[2], 100.0F, 8.0F, -3.0F);
    CHECK_AT(model_side[2], 101.0F, 8.0F, -3.0F);
}
