/* modules/al_main/express.c: a Chao's mark for its favorite character, its
 * voices and its prop */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/express.c"
#undef rand

#include "pet.h"

#include "props.h"

static Float material;
static int sprite_frame, sprites;
static int fog; /* 1 while it is off */

Float ground_below(Float x, Float y, Float z, struct angles *ang)
{
    CHECK_FLOAT(y, 5.0F);
    ang->x = 0x111;
    ang->y = 0x222;
    ang->z = 0x333;
    return -7.0F;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    material = alpha;
}

void njFogDisable(void)
{
    fog++;
}

void njFogEnable(void)
{
    fog--;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &alife_favorite_sprite);
    CHECK_FLOAT(sp->sx, 0.08F);
    CHECK_INT(fog, 1);
    sprite_frame = n;
    sprites++;
    note_draw(sp);
}

static void begin_mark(void)
{
    begin(alife_mark_favorite, 14);
    memset(pet_record.likes, 0, sizeof pet_record.likes);
    alife_mark_count = 0;
    pet_record.curio = 0;
    PET->tick = 0;
    PET->ang.y = 0;
}

TEST(nothing_starts_untaught)
{
    static pet_behavior *const behaviors[] = {alife_mark_favorite, fun_0c912ba0,
                                              fun_0c912daa, fun_0c9130c6};
    static const int kinds[] = {14, 10, 12, 8};
    int i;

    untaught = TRUE;
    for (i = 0; i < 4; i++) {
        begin(behaviors[i], kinds[i]);
        pet_step(behaviors[i], 3);
        CHECK_INT(minimal_asked, 3);
        CHECK_INT(PET->submode, 0);
        CHECK_INT(pet.motion.flags, 0);
        CHECK_INT(eyes_shown, -1);
        CHECK_INT(made, 1);
    }
}

TEST(a_mark_is_made_by_chance_and_a_count)
{
    begin_mark();
    pet_record.curio = -5;
    DICE(0.51);
    pet_step(alife_mark_favorite, 1);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(eyes_shown, -1);
    DICE(0.4);
    alife_mark_count = 101;
    pet_step(alife_mark_favorite, 1);
    CHECK_INT(PET->submode, 0);
    alife_mark_count = 100;
    DICE(0.49, 0.5);
    pet_step(alife_mark_favorite, 1);
    CHECK_INT(PET->submode, 1);
    CHECK_INT(alife_mark_count, 101);
    CHECK_INT(pet.limit, 650);
    CHECK_INT(pet.motion.id, 101);
    CHECK_INT(eyes_shown, 0);
    CHECK_INT(mouth_shown, 0);
    CHECK_FLOAT(dragged, 0.3F);
}

static struct task_work *mark(void)
{
    return VARS(PET)->mark;
}

TEST(a_mark_lies_before_it)
{
    begin_mark();
    PET->ang.y = 0x4000;
    DICE(0.0, 0.0, 0.5);
    pet_step(alife_mark_favorite, 1);
    CHECK_VEC(mark()->pos, 1.0F, -7.0F + 0.005F, 1.0F, 1e-5F);
    CHECK_INT(mark()->ang.x, 0x111);
    CHECK_INT(mark()->ang.y, 0);
    CHECK_INT(mark()->ang.z, 0x333);
    CHECK_FLOAT(mark()->scl.z, 0.0F);
    CHECK_INT(mark()->submode, 6); /* it likes no one */
}

TEST(a_mark_is_for_the_one_it_likes_most)
{
    static const struct {
        Sint8 likes[6];
        int most;
    } of[] = {{{-100, -5, 0, 0, -1, -1}, 6},
              {{1, 0, 0, 0, 0, 0}, 0},
              {{5, 9, 9, 3, -100, 8}, 1},
              {{5, 9, 9, 3, 0, 100}, 5}};
    int i, j;

    for (i = 0; i < 4; i++) {
        begin_mark();
        for (j = 0; j < 6; j++) {
            pet_record.likes[j].like = of[i].likes[j];
        }
        DICE(0.0);
        pet_step(alife_mark_favorite, 1);
        CHECK_INT(mark()->submode, of[i].most);
    }
}

TEST(a_mark_shows_as_it_is_drawn)
{
    begin_mark();
    pet_record.curio = 1;
    DICE(0.0, 0.0, 0.5);
    pet_step(alife_mark_favorite, 1);
    PET->tick = 60;
    pet_step(alife_mark_favorite, 1);
    CHECK_FLOAT(mark()->scl.z, 0.0F);
    PET->tick = 61;
    pet_step(alife_mark_favorite, 1);
    CHECK_NEAR(mark()->scl.z, 0.1F, 1e-6F);
    CHECK_INT(PET->tick, 0);
    CHECK_INT(eyes_shown, 2);
    CHECK_INT(mouth_shown, 1);
    PET->timer = 500;
    pet_step(alife_mark_favorite, 1);
    CHECK_INT(PET->mode, 21);
    pet_step(alife_mark_favorite, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(pet.last_mode, 21);
    CHECK_INT(pet.mode_timer, 0);
}

TEST(a_mark_calls_now_and_then)
{
    begin_mark();
    DICE(0.0);
    pet_step(alife_mark_favorite, 1);
    pet_step(alife_mark_favorite, 151);
    CHECK_INT(voices, 0);
    DICE(0.02);
    pet_step(alife_mark_favorite, 1);
    CHECK_INT(voices, 0);
    DICE(0.005);
    pet_step(alife_mark_favorite, 1);
    CHECK_INT(voice, SE_VOICE);
    CHECK_INT(pet.sound_timer, 0);
}

TEST(a_mark_is_drawn_flat_on_a_frame_s_first_step)
{
    struct task_work *work;

    world_begin();
    work = SELF->work;
    work->submode = 3;
    work->scl.z = 0.4F;
    memset(&work->ang, 0, sizeof work->ang);
    frame_step = 1;
    favorite_draw(SELF);
    CHECK_INT(sprites, 0);
    frame_step = 0;
    favorite_draw(SELF);
    CHECK_INT(sprites, 1);
    CHECK_INT(sprite_frame, 3);
    CHECK_VEC(drawn[0].at, 10.0F, 20.01F, 30.0F, 1e-5F);
    CHECK_VEC(drawn[0].x, 1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].z, 0.0F, 1.0F, 0.0F, 1e-5F); /* it faces up */
    CHECK_FLOAT(material, 0.0F);
    CHECK_INT(fog, 0);
    CHECK_POPPED();
    work->ang.y = 0x4000;
    draws = 0;
    favorite_draw(SELF);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    CHECK_VEC(drawn[0].z, 0.0F, 1.0F, 0.0F, 1e-5F);
    work->ang.y = 0;
    work->ang.x = 0x4000;
    draws = 0;
    favorite_draw(SELF);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, 1.0F, 1e-5F);
    work->ang.x = 0;
    work->ang.z = 0x4000;
    draws = 0;
    favorite_draw(SELF);
    CHECK_VEC(drawn[0].z, -1.0F, 0.0F, 0.0F, 1e-5F);
}

/* it goes back to idle, with the mode it leaves kept */
#define ENDS()                                                                 \
    do {                                                                       \
        CHECK_INT(PET->mode, MODE_IDLE);                                       \
        CHECK_INT(PET->submode, 0);                                            \
        CHECK_INT(pet.last_mode, 21);                                          \
        CHECK_INT(pet.mode_timer, 0);                                          \
    } while (0)

TEST(a_look_up_with_one_voice)
{
    begin(fun_0c912ba0, 10);
    DICE(0.5);
    pet_step(fun_0c912ba0, 451);
    CHECK_INT(voices, 1);
    CHECK_INT(voice, 0x36e);
    CHECK_INT(pet.motion.id, 90);
    CHECK_INT(look_x, 0x4000);
    CHECK_FLOAT(dragged, 0.3F);
    CHECK_INT(PET->mode, 21);
    pet_step(fun_0c912ba0, 1);
    ENDS();
}

TEST(one_voice_as_it_starts_and_ends)
{
    begin(fun_0c912ca8, 0);
    DICE(0.5);
    pet_step(fun_0c912ca8, 901);
    CHECK_INT(minimal_asked, 0);
    CHECK_INT(voices, 1);
    CHECK_INT(voice, 0x388);
    CHECK_INT(pet.motion.id, 5);
    pet.motion.flags = 0;
    pet_step(fun_0c912ca8, 1);
    CHECK_INT(voices, 2);
    CHECK_INT(pet.motion.flags, MOTION_NEW);
    pet_step(fun_0c912ca8, 5);
    CHECK_INT(PET->mode, 21);
    pet.motion.flags = MOTION_DONE;
    pet_step(fun_0c912ca8, 1);
    ENDS();
    CHECK_FLOAT(dragged, 0.3F);
}

TEST(a_prop_is_played_for_its_steps)
{
    begin(fun_0c912daa, 12);
    pet_record.curio = 100;
    DICE(0.99, 0.5);
    pet_step(fun_0c912daa, 1);
    CHECK_INT(pet.motion.id, 76);
    CHECK_INT(draws, 0);
    CHECK_INT(eyes_shown, 2);
    CHECK_INT(mouth_shown, 1);
    pet_step(fun_0c912daa, 650);
    CHECK_INT(draws, 650);
    CHECK_INT(posed_node, 7);
    CHECK_PTR(drawn[0].what, &dat_0ca50650);
    CHECK_VEC(drawn[0].at, 0.5F, 3.5F, 3.0F, 1e-5F);
    CHECK_POPPED();
    CHECK_INT(PET->mode, 21);
    CHECK_INT(voices, 0);
    pet_step(fun_0c912daa, 1);
    ENDS();
    begin(fun_0c912daa, 12);
    pet_record.curio = -5;
    DICE(0.51);
    pet_step(fun_0c912daa, 1);
    CHECK_INT(PET->submode, 0);
}

TEST(a_prop_s_flourish_and_voice)
{
    begin(fun_0c912daa, 12);
    pet_record.curio = 0;
    DICE(0.0, 0.5);
    pet_step(fun_0c912daa, 1);
    CHECK_INT(mouth_shown, 0);
    DICE(0.005);
    PET->timer = 60;
    pet_step(fun_0c912daa, 1);
    CHECK_INT(voices, 0);
    pet_step(fun_0c912daa, 1); /* 61 */
    CHECK_INT(voice, 0x371);
    CHECK_INT(pet.motion.id, 77);
    CHECK_INT(PET->timer, 1);
    pet.sound_timer = 150;
    pet_step(fun_0c912daa, 1);
    CHECK_INT(voices, 1);
    pet_step(fun_0c912daa, 1);
    CHECK_INT(voice, SE_VOICE);
    CHECK_INT(pet.sound_timer, 0);
    pet.sound_timer = 151;
    PET->timer = 61;
    DICE(0.02);
    pet_step(fun_0c912daa, 1);
    CHECK_INT(voices, 2);
}

TEST(a_chatter_stops_with_its_motion)
{
    begin(fun_0c9130c6, 8);
    DICE(0.5);
    pet_step(fun_0c9130c6, 31);
    CHECK_INT(voices, 0);
    CHECK_INT(pet.motion.id, 142);
    CHECK_INT(pet.limit, 280);
    pet_step(fun_0c9130c6, 1);
    CHECK_INT(voice, SE_CHATTER_2);
    DICE(0.6);
    pet_step(fun_0c9130c6, 32);
    CHECK_INT(voices, 2);
    CHECK_INT(voice, SE_CHATTER);
    CHECK_INT(mouth_shown, 2);
    pet.motion.flags = MOTION_DONE;
    pet_step(fun_0c9130c6, 281 - 64);
    CHECK_INT(PET->mode, 21);
    pet.motion.flags = 0;
    pet_step(fun_0c9130c6, 5);
    CHECK_INT(PET->mode, 21);
    pet.motion.flags = MOTION_DONE;
    pet_step(fun_0c9130c6, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(PET->submode, 0);
}
