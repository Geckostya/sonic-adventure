/* modules/stg06/cannon_s2.c: the turret that opens from afar and never rests */
#include "check.h"

#include <ninja.h>

#include "stg06/cannon_s2.c"

static int fire_sounds;

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates);

#define TURRET_WORK cannon_s2_work
#define turret_step cannon_s2_step
#define turret_object cannon_s2_object
#define turret_motion cannon_s2_motion
#define turret_debris cannon_s2_debris
#define TURNS 45
#define SWEEPS 90
#define REST_MODE CANNON_WAIT
#define MUZZLE_X (-3.3F)
#define MUZZLE_Y 15.62F
#define MUZZLE_Z 10.6F
#define MARK_LIFT 1.0F
#include "modules/stg06/turret_cases.h"

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, 172);
    CHECK_INT(id, (int)(size_t)&children[0].task);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 32);
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    CHECK_INT(updates, 8);
    fire_sounds++;
    sounds++;
    return 0;
}

TEST(each_pair_of_shots_sounds_for_a_while)
{
    begin();
    below.found = TRUE;
    sweep_through_the_middle();
    CHECK_INT(fire_sounds, 1);
}

TEST(open_it_draws_its_parts)
{
    draw_open();
    CHECK_INT(tree_count, 1);
    CHECK_AT(tree_at, 100.0F, 0.0F, 0.0F);
    CHECK_AT(model_at[1], 100.0F, 20.0F, 0.0F);
    CHECK_AT(model_side[1], 100.0F, 20.0F, -1.0F);
    /* 5 out along z, turned half round */
    CHECK_AT(model_at[2], 100.0F, 20.0F, -5.0F);
    CHECK_AT(model_side[2], 99.0F, 20.0F, -5.0F);
}
