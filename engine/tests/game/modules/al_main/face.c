/* modules/al_main/face.c: a Chao's eyes and mouth */
#include "dice.h"

#include "check.h"

#define rand() dice()
#include "al_main/face.c"
#undef rand

#define alife_face_set_eyes pet_set_eyes
#define alife_face_set_mouth pet_set_mouth
#define alife_face_look pet_look
#include "pet.h"
#undef alife_face_set_eyes
#undef alife_face_set_mouth
#undef alife_face_look

static NJS_OBJECT nodes[CHAO_NODES];
static NJS_MODEL models[CHAO_NODES];
static NJS_MATERIAL mats[CHAO_NODES][2];

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return way > step ? from + step : way < -step ? from - step : to;
}

static void begin(int agres, int kind, int curio)
{
    int i;

    pet_begin();
    memset(&pet.face, 0, sizeof pet.face);
    for (i = 0; i < CHAO_NODES; i++) {
        nodes[i].model = &models[i];
        models[i].mats = mats[i];
        pet.shape.objects[i] = &nodes[i];
    }
    pet_record.type = CHAO_STANDARD;
    pet_record.agres = agres;
    pet_record.kind = kind;
    pet_record.curio = curio;
    DICE(0.5);
    alife_face_init(PET, &pet);
}

static void step(int steps)
{
    while (steps--) {
        alife_face_step(PET, &pet);
    }
}

TEST(each_trait_has_three_levels)
{
    begin(-36, -36, -36);
    CHECK_INT(pet.face.mouth_0, 180); /* mouth 5 */
    CHECK_INT((Uint16)pet.face.rest_z, 0xf000);
    begin(-35, -35, -35);
    CHECK_INT(pet.face.mouth_0, 174); /* mouth 0 */
    CHECK_INT(pet.face.eyes, 164);
    CHECK_INT((Uint16)pet.face.open_x, 0xc000);
    begin(34, 34, 34);
    CHECK_INT(pet.face.eyes, 164);
    begin(34, 34, 35);
    CHECK_INT(pet.face.eyes, 166);
    begin(35, 35, 35);
    CHECK_INT(pet.face.mouth_1, 175); /* mouth 1 */
    begin(-36, 0, 35); /* the tables go by agres, then kind, then curio */
    CHECK_INT(pet.face.mouth_1, 178); /* mouth 2 */
    begin(0, -36, 35);
    CHECK_INT(pet.face.mouth_1, 177); /* mouth 4 */
}

TEST(other_eyes_and_mouths_last_their_steps)
{
    begin(0, 0, 0);
    alife_face_set_eyes(&pet, 4, 2);
    alife_face_set_mouth(&pet, 3, 1);
    step(1);
    CHECK_INT(mats[NODE_EYE_0][0].attr_texId, 168);
    CHECK_INT(mats[NODE_EYE_1][0].attr_texId, 168);
    CHECK_INT(mats[NODE_MOUTH][0].attr_texId, 174);
    CHECK_INT(mats[NODE_MOUTH][1].attr_texId, 179);
    step(1);
    CHECK_INT(mats[NODE_MOUTH][1].attr_texId, 179);
    step(1); /* a step longer than asked */
    CHECK_INT(mats[NODE_EYE_0][0].attr_texId, 168);
    CHECK_INT(mats[NODE_MOUTH][1].attr_texId, 174);
    step(1);
    CHECK_INT(mats[NODE_EYE_0][0].attr_texId, 164);
}

TEST(the_lids_shut_over_other_eyes)
{
    begin(0, 0, -36);
    CHECK_INT(pet.face.open_x, 0);
    alife_face_set_eyes(&pet, 1, 1);
    step(1);
    CHECK_INT((Uint16)nodes[NODE_EYE_0_TURN].ang[0], EYE_SHUT);
    step(1); /* but for the last step */
    CHECK_INT(nodes[NODE_EYE_0_TURN].ang[0], 0);
}

/* a known @bug: the look lasts as long as another mouth does */
TEST(it_looks_only_with_another_mouth)
{
    begin(0, 0, -36);
    alife_face_look(&pet, 0x1000, 0x100, 5);
    step(10);
    CHECK_INT(pet.face.look_steps, 5);
    CHECK_INT(nodes[NODE_EYE_0_TURN].ang[0], 0);
    alife_face_set_mouth(&pet, 1, 20);
    step(1);
    CHECK_INT(nodes[NODE_EYE_0_TURN].ang[0], EYE_TURN_X);
    CHECK_INT(nodes[NODE_EYE_0_TURN].ang[2], EYE_TURN_Z);
    CHECK_INT(nodes[NODE_EYE_1_TURN].ang[2], -EYE_TURN_Z);
    step(16);
    CHECK_INT(nodes[NODE_EYE_1_TURN].ang[0], 0x1000);
    CHECK_INT(nodes[NODE_EYE_0_TURN].ang[2], 0x100);
    CHECK_INT(pet.face.look_steps, 5 - 17); /* past its end */
    step(100);
    CHECK_INT(nodes[NODE_EYE_1_TURN].ang[0], 0);
    CHECK_INT(nodes[NODE_EYE_0_TURN].ang[2], 0);
}

TEST(a_blink_swings_the_lid_and_waits_anew)
{
    int i;

    begin(0, 0, 0);
    pet.face.blink_wait = 3;
    step(4);
    CHECK_INT(pet.face.lid, 0);
    for (i = 0; !(pet.face.flags & FACE_OPENING); i++) {
        CHECK(i < 20);
        step(1);
    }
    CHECK_INT(i, 6);
    CHECK_INT(pet.face.flags & FACE_CLOSING, 0);
    for (i = 0; pet.face.flags & FACE_OPENING; i++) {
        CHECK(i < 20);
        step(1);
    }
    CHECK_INT((Uint16)pet.face.lid, 0xc000);
    CHECK_INT(pet.face.blink_wait, 50);
    CHECK_INT(pet.face.blink_steps, 1);
    step(50);
    CHECK_INT(pet.face.flags & FACE_CLOSING, 0);
    step(1);
    CHECK_INT(pet.face.flags & FACE_CLOSING, FACE_CLOSING);
}

TEST(a_chaos_chao_keeps_one_face)
{
    begin(-36, -36, -36);
    pet_record.type = CHAO_CHAOS;
    alife_face_set_eyes(&pet, 1, 100);
    step(1);
    CHECK_INT(mats[NODE_EYE_0][0].attr_texId, CHAOS_EYES);
    CHECK_INT(mats[NODE_MOUTH][1].attr_texId, CHAOS_MOUTH);
    CHECK_INT((Uint16)nodes[NODE_EYE_1_TURN].ang[0], EYE_SHUT);
    /* its slant is the other way round */
    CHECK_INT((Uint16)nodes[NODE_EYE_1_TURN].ang[2], 0xf000);
    CHECK_INT((Uint16)nodes[NODE_EYE_0_TURN].ang[2], 0x1000);
}
