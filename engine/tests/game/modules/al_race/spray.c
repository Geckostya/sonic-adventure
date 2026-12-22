/* modules/al_race/spray.c: the drops a Chao splashes up */
#include "check.h"

#include "al_race/spray.c"

static struct spray spray;
static int shown;

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    shown++;
}

void njColorBlendingMode(Int target, Int mode)
{
}

static int moves, looped;

static void note_move(struct spray_drop *drop, NJS_POINT3 *pos,
                      NJS_VECTOR *speed)
{
    moves++;
    looped += drop->flags & DROP_LOOPED;
}

static void to_flying(struct spray_drop *drop)
{
    drop->mode = DROP_FLYING;
}

static void begin(int count, int frames)
{
    struct spray_kind kind = {0};

    kind.count = count;
    kind.frames = frames;
    kind.scale = 0.5F;
    spray_init(&spray, &kind, to_flying, note_move);
}

TEST(a_spray_holds_five_at_most)
{
    begin(9, 4);
    CHECK_INT(spray.count, 5);
    CHECK_INT(spray.drops[4].mode, DROP_FLYING);
    begin(2, 4);
    CHECK_INT(spray.count, 2);
    spray_step(&spray, NULL, NULL);
    CHECK_INT(moves, 2);
    CHECK_FLOAT(spray.scale, 0.5F);
}

/* a kind's own steps to a frame are never copied, so a spray in zeroed
 * memory shows each frame a step */
TEST(a_kind_s_frame_steps_are_not_read)
{
    spray_init_splash(&spray);
    CHECK_INT(spray.frame_steps, 0);
    CHECK_INT(spray.count, 3);
    CHECK_INT(spray.frames, 8);
}

TEST(frames_turn_at_their_pace)
{
    int i;

    begin(1, 3);
    spray.frame_steps = 2;
    for (i = 1; i <= 12; i++) {
        spray_step(&spray, NULL, NULL);
        CHECK_INT(spray.drops[0].frame, i / 2 % 3);
        CHECK_INT(looped, i / 6);
        CHECK_INT(spray.drops[0].timer, i);
    }
    spray.drops[0].mode = DROP_SHOWN;
    spray_step(&spray, NULL, NULL);
    spray_step(&spray, NULL, NULL);
    CHECK_INT(spray.drops[0].frame, 0);
}

TEST(only_the_kept_flags_outlast_a_step)
{
    begin(2, 3);
    spray_set_flags(&spray, DROP_SPRAYING | 0x6);
    CHECK_INT(spray.drops[1].flags, DROP_SPRAYING | 0x6);
    spray_step(&spray, NULL, NULL);
    CHECK_INT(spray.drops[1].flags, 0x6);
    spray_set_move(&spray, NULL);
    spray_step(&spray, NULL, NULL);
    CHECK_INT(moves, 2);
}

TEST(only_shown_drops_draw)
{
    begin(4, 3);
    spray.drops[0].mode = DROP_WAIT;
    spray.drops[1].mode = DROP_SHOWN;
    spray.drops[3].mode = DROP_FLYING_HIDDEN;
    spray_draw(&spray);
    CHECK_INT(shown, 2);
    frame_step = 1;
    spray_draw(&spray);
    CHECK_INT(shown, 2);
}

TEST(a_drop_falls_and_slows)
{
    struct spray_drop drop = {{0}};

    drop.speed.x = 2.0F;
    drop.speed.y = 1.0F;
    spray_fall(&drop, -0.5F, 0.5F);
    CHECK_FLOAT(drop.speed.x, 1.0F);
    CHECK_FLOAT(drop.speed.y, 0.25F);
    CHECK_FLOAT(drop.pos.x, 1.0F);
    CHECK_FLOAT(drop.pos.y, 0.25F);
}

/* a splash flies while the Chao splashes, from its place and its way */
TEST(a_splash_flies_only_while_sprayed)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    NJS_VECTOR speed = {0.0F, 2.0F, 0.0F};
    Bool flew = FALSE;
    int i, j;

    spray_init_splash(&spray);
    for (i = 0; i < 200; i++) {
        spray_step(&spray, &pos, &speed);
        for (j = 0; j < 3; j++) {
            CHECK_INT(spray.drops[j].mode, DROP_WAIT);
            CHECK(spray.drops[j].timer <= 8);
        }
    }
    for (i = 0; i < 300; i++) {
        spray_set_flags(&spray, DROP_SPRAYING);
        spray_step(&spray, &pos, &speed);
        for (j = 0; j < 3; j++) {
            if (spray.drops[j].mode == DROP_FLYING &&
                spray.drops[j].timer == 1) {
                flew = TRUE;
                /* within ten degrees about x and z's axes */
                CHECK_NEAR(spray.drops[j].speed.y, 1.86F, 0.05F);
                CHECK(fabsf(spray.drops[j].speed.z) < 0.36F);
                CHECK_NEAR(spray.drops[j].pos.y, 21.86F, 0.05F);
            }
        }
    }
    CHECK(flew);
    for (i = 0; i < 20; i++) {
        spray_step(&spray, NULL, NULL);
    }
    for (j = 0; j < 3; j++) {
        CHECK_INT(spray.drops[j].mode, DROP_WAIT);
    }
}
