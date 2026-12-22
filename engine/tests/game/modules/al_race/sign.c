/* modules/al_race/sign.c: the hall's sign of two sides */
#include "check.h"

#include "al_race/sign.c"

#include "things.h"

void scenery_place(struct task_work *work, NJS_OBJECT *object)
{
    CHECK_PTR(object, &dat_0cbc8994);
}

TEST(the_sign_turns_every_36_steps)
{
    int i;

    world_begin();
    sign_create();
    CHECK_INT(dat_0cbc8570.attr_texId, 34);
    for (i = 0; i < 35; i++) {
        sign_step(thing(0));
    }
    CHECK_INT(dat_0cbc8570.attr_texId, 34);
    sign_step(thing(0));
    CHECK_INT(dat_0cbc8570.attr_texId, 35);
    for (i = 0; i < 36; i++) {
        sign_step(thing(0));
    }
    CHECK_INT(dat_0cbc8570.attr_texId, 34);
    CHECK_INT(draws > 0, 1);
    draws = 0;
    far_away = TRUE;
    sign_step(thing(0));
    far_away = FALSE;
    frame_step = 1;
    sign_step(thing(0));
    CHECK_INT(draws, 0);
}
