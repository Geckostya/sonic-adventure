/* modules/b_egm2/eggman.c: Eggman in his seat */
#include "check.h"

#include <ninja.h>

#include "b_egm2/eggman.c"

static NJS_MATRIX stack[16];
static NJS_POINT3 seat;
static int trees;

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &egm2_common_texlist);
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(object, &egm2_eggman_object);
    njCalcPoint(NULL, &origin, &seat);
    trees++;
}

TEST(he_sits_in_the_turret)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, after;

    njInitMatrix(stack, 16, 0);
    njTranslate(NULL, 100.0F, 200.0F, 300.0F);
    egg_walker_eggman_draw(NULL);
    CHECK_INT(trees, 1);
    CHECK_FLOAT(seat.x, 100.0F);
    CHECK_NEAR(seat.y, 206.59F, 1e-3F);
    CHECK_NEAR(seat.z, 312.2F, 1e-3F);
    njCalcPoint(NULL, &origin, &after);
    CHECK_FLOAT(after.z, 300.0F);
}
