/* modules/b_egm1/shapes.c: which of the Egg Hornet's seven spheres are on */
#include "check.h"

#include <ninja.h>

#include "b_egm1/shapes.c"

#include "modules/b_egm1/hornet.h"

#define SPHERE(i) (&children[0].shapes[i])

static void begin(void)
{
    hornet_begin(FLIGHT_START);
    egg_hornet_shapes_init(task_create(TASK_WORK, 1, task_kill));
}

TEST(each_row_turns_its_spheres_on)
{
    static const char *const rows[] = {"0000000", "0001100", "1110111"};
    static const int order[] = {SHAPES_FLYING, SHAPES_LANDED, SHAPES_FLYING,
                                SHAPES_NONE};
    int i, j;

    begin();
    CHECK_INT(children[0].collision.count, 7);
    CHECK_INT(children[0].collision.kind, COLLISION_ITEM);
    for (j = 0; j < 7; j++) {
        CHECK((SPHERE(j)->flags & SHAPE_OFF) != 0);
    }
    for (i = 0; i < 4; i++) {
        egg_hornet_shapes_enable(CHILD(0), order[i]);
        for (j = 0; j < 7; j++) {
            CHECK_INT((SPHERE(j)->flags & SHAPE_OFF) == 0,
                      rows[order[i]][j] == '1');
        }
    }
}

TEST(their_turn_is_set_without_touching_the_rest)
{
    int i;

    begin();
    egg_hornet_shapes_enable(CHILD(0), SHAPES_LANDED);
    egg_hornet_shapes_turn_yzx(CHILD(0), 5);
    for (i = 0; i < 7; i++) {
        CHECK((SPHERE(i)->flags & SHAPE_TURN_YZX) != 0);
        CHECK_INT((SPHERE(i)->flags & SHAPE_OFF) != 0, i == 3);
    }
    egg_hornet_shapes_turn_yzx(CHILD(0), 0);
    for (i = 0; i < 7; i++) {
        CHECK_INT((int)(SPHERE(i)->flags & SHAPE_TURN_YZX), 0);
        CHECK_INT((SPHERE(i)->flags & SHAPE_OFF) != 0, i == 3);
    }
}
