/* modules/b_egm1/camera.c: the places and speeds the Egg Hornet's fight
 * gives the boss camera */
#include "check.h"

#include <ninja.h>

#include "b_egm1/camera.c"

#include "modules/b_egm1/hornet.h"

static NJS_POINT3 aimed, offset;
static NJS_VECTOR limit;
static int aims, limits;

void camera_set_boss_offsets(NJS_POINT3 *target, NJS_POINT3 *place)
{
    aimed = *target;
    offset = *place;
    aims++;
}

void camera_set_boss_limits(struct angles *step, struct angles *spin,
                            NJS_VECTOR *move)
{
    CHECK_PTR(step, NULL);
    CHECK_PTR(spin, NULL);
    limit = *move;
    limits++;
    CHECK_INT(limits, aims); /* the offsets would undo them after */
}

TEST(it_looks_halfway_from_each_place)
{
    static const struct {
        void (*place)(void);
        Float up, back, speed;
    } cases[] = {{egg_hornet_camera_turn, 10.0F, 40.0F, 4.0F},
                 {egg_hornet_camera_wide, 40.0F, 100.0F, 1.0F},
                 {egg_hornet_camera_near, 10.0F, 40.0F, 1.0F},
                 {egg_hornet_camera_snap, 10.0F, 40.0F, 100.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        hornet_begin(FLIGHT_START);
        hero.pos.x = 800.0F;
        cases[i].place();
        egg_hornet_camera_follow(&boss);
        CHECK_INT(aims, i + 1);
        CHECK_AT(aimed, -16.0F, -42.5F, 50.0F); /* from him */
        CHECK_AT(offset, 0.0F, cases[i].up, cases[i].back);
        CHECK_AT(limit, cases[i].speed * 2.5F, cases[i].speed * 1.5F, 0.0F);
    }
}
