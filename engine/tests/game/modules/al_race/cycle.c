/* modules/al_race/cycle.c: materials that show textures in turn */
#include "check.h"

#include "al_race/cycle.c"

#include "things.h"

static NJS_MATERIAL material;

/* the texture shown after steps, of three shown for each two steps */
static int shown(int each, int steps)
{
    static const Sint16 textures[3] = {7, 9, 8};
    struct cycle_kind kind = {&material, textures, 3, 0};

    kind.steps = each;
    world_begin();
    added = 0;
    scenery_add(&cycle_desc, &kind);
    while (steps--) {
        cycle_step(thing(0));
    }
    return material.attr_texId;
}

TEST(a_cycle_shows_each_texture_in_turn)
{
    CHECK_INT(shown(2, 0), 7);
    CHECK_INT(shown(2, 1), 7);
    CHECK_INT(shown(2, 2), 9);
    CHECK_INT(shown(2, 3), 9);
    CHECK_INT(shown(2, 4), 8);
    CHECK_INT(shown(2, 5), 8);
    CHECK_INT(shown(2, 6), 7);
    CHECK_INT(shown(2, 10), 8);
    /* no time counts as one step */
    CHECK_INT(shown(0, 1), 9);
}
