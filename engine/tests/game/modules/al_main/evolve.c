/* modules/al_main/evolve.c: the cocoon a child grows up in */
#include "check.h"

#include "al_main/evolve.c"

#include "modules/al_main/pet.h"

static int evolved, dressed;

void status_evolve(struct task_work *work, struct alife_chao *chao)
{
    CHECK_FLOAT(chao->cocoon_alpha, 1.0F); /* no one sees it */
    evolved++;
}

void alife_shape_free(struct task_work *work, struct alife_chao *chao)
{
    CHECK_INT(dressed++, 0);
}

void alife_shape_init(struct task_work *work, struct alife_chao *chao)
{
    CHECK_INT(dressed++, 1);
}

void alife_shape_blend(struct task_work *work, struct alife_chao *chao)
{
    CHECK_INT(dressed++, 2);
}

void alife_shape_set_parts(struct task_work *work, struct alife_chao *chao)
{
    CHECK_INT(dressed++, 3);
}

void alife_shape_set_wins(struct task_work *work, struct alife_chao *chao)
{
    CHECK_INT(dressed++, 4);
}

/* steps until the submode passes phase */
static int pass(int phase)
{
    int steps = 0;

    while (PET->submode == phase) {
        CHECK(steps++ < 5000);
        pet_step(alife_evolve, 1);
    }
    return steps;
}

static void begin(void)
{
    pet_begin();
    PET->flags = CARRY_HOLDABLE | CARRY_HELD;
    pet_shapes[0].levels = pet_shapes[1].levels = 0x31;
    pet_shapes[2].flags = SHAPE_OFF;
}

TEST(a_cocoon_closes_round_it_and_can_t_be_picked_up)
{
    begin();
    CHECK_INT(pass(0), 1);
    CHECK_INT(pet.motion.id, 7);
    CHECK(pet.motion.flags & MOTION_NEW);
    CHECK(PET->flags & CARRY_HOLDABLE);
    CHECK_INT(pass(1), 301);
    CHECK_INT(PET->flags & (CARRY_HOLDABLE | CARRY_HELD), 0);
    CHECK(pet.flags & CHAO_IN_COCOON);
    CHECK(pet_shapes[0].flags & SHAPE_OFF);
    CHECK(pet_shapes[1].flags & SHAPE_OFF);
    CHECK_INT(pet_shapes[2].flags & SHAPE_OFF, 0);
    CHECK_INT(pet_shapes[0].levels, 0x3d);
    CHECK_INT(pet_shapes[1].levels, 0x3d);
    CHECK_FLOAT(pet.cocoon_alpha, 0.2F);
    CHECK_INT(pass(2), 14); /* 0.8 to the 14th is under 0.05 */
    CHECK_FLOAT(pet.cocoon_scale, 1.0F);
}

TEST(it_grows_up_once_unseen_and_comes_out_free)
{
    begin();
    pet.handling = 3;
    pass(0);
    pass(1);
    pass(2);
    CHECK_INT(evolved, 0);
    CHECK_NEAR(pass(3), 1440, 2);
    CHECK_INT(evolved, 1);
    CHECK_INT(dressed, 0);
    CHECK_INT(pass(4), 301);
    CHECK_INT(dressed, 5);
    CHECK_NEAR(pass(5), 2880, 4);
    CHECK_FLOAT(pet.cocoon_alpha, 0.2F);
    CHECK_NEAR(pass(6), 11, 1);
    CHECK_FLOAT(pet.cocoon_scale, 0.0F);
    CHECK_INT(PET->flags, CARRY_HOLDABLE);
    CHECK_INT(pet_shapes[0].flags & SHAPE_OFF, 0);
    CHECK_INT(pet_shapes[1].flags & SHAPE_OFF, 0);
    CHECK(pet_shapes[2].flags & SHAPE_OFF);
    CHECK_INT(pet_shapes[0].levels, 0x31);
    CHECK_INT(pet.flags & CHAO_IN_COCOON, 0);
    pet_step(alife_evolve, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(pet.handling, HANDLING_FREE);
    CHECK_INT(evolved, 1);
}

TEST(it_slides_to_a_stop_on_the_ground_and_drops_every_lock)
{
    begin();
    pet.speed.x = 2.0F;
    pet.speed.z = -1.0F;
    pet_step(alife_evolve, 1);
    CHECK_FLOAT(pet.accel.x, 0.0F);
    PET->flags |= CHAO_ON_GROUND;
    pet_step(alife_evolve, 1);
    CHECK_NEAR(pet.accel.x, -0.6F, 1e-6F);
    CHECK_NEAR(pet.accel.z, 0.3F, 1e-6F);
    CHECK_INT(releases, 2);
}
