/* modules/al_main/area.c: a garden's areas, each an entry of its kind */
#include "check.h"

#include "al_main/area.c"

#include "src/object/objects.h"

Bool alife_entry_add(struct task *task, Uint16 category, Uint16 kind,
                     Float radius)
{
    say("add %d %d %.1f;", category, kind, radius);
    return TRUE;
}

TEST(each_area_reaches_past_its_size)
{
    static void (*const inits[])(struct task *) = {
        garden_ground_init, garden_water_init, garden_road_init,
        garden_fly_init, garden_cliff_init};
    static const int kinds[] = {ALIFE_GROUND, ALIFE_WATER, ALIFE_ROAD,
                                ALIFE_FLY, ALIFE_CLIFF};
    int i;

    for (i = 0; i < 5; i++) {
        world_begin();
        WORK->scl.x = 5.0F * i;
        inits[i](SELF);
        CHECK_LOG("add %d %d %.1f;", ALIFE_PLACES, kinds[i], 10.0F + 5.0F * i);
        CHECK_INT(WORK->submode, kinds[i]);
        SELF->step(SELF);
        CHECK_LOG("%s", "");
        SELF->destructor(SELF);
        CHECK_INT(stub_calls("alife_entry_remove"), i + 1);
    }
}
