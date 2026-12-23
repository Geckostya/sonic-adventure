/* modules/stg09/cards.c: the second pinball table's cards, and the hand of
 * five they deal */
#include <stdlib.h>

static unsigned seed = 1;

static int test_rand(void)
{
    seed = (seed * 1103515245) + 12345;
    return seed >> 16 & RAND_MAX;
}

#include "check.h"

#define rand test_rand
#include "stg09/cards.c"
#undef rand

#include "src/object/objects.h"

static Uint16 stage_act = STAGE_ACT(STAGE_CASINO, 3);
static int rings_given;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void pinball_give_rings(Uint8 count)
{
    rings_given += count;
}

static int sprites, names;
static Float name_alpha;
static Float material_alpha;

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material_alpha = a;
}

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float pri, Uint32 attr)
{
    if (sprite == &card_hand_sprite) {
        names++;
        name_alpha = material_alpha;
    } else if (sprite == &card_face_sprite) {
        CHECK_INT(n, pinball_cards[sprites]);
        CHECK_FLOAT(sprite->p.y, COLUMN_BOTTOM - (sprites * COLUMN_RISE));
        sprites++;
    }
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
}

void njColorBlendingMode(Int target, Int mode)
{
}

/* the rings a hand should pay, by the rules as they are written on the
 * table: how many cards share each face */
static int worth(const Uint8 *cards)
{
    int counts[CARD_FACES] = {0};
    int fours = 0, threes = 0, pairs = 0, side_a = 0, i;

    for (i = 0; i < 5; i++) {
        counts[cards[i]]++;
        side_a += cards[i] < 5;
    }
    for (i = 0; i < CARD_FACES; i++) {
        fours += counts[i] == 4;
        threes += counts[i] == 3;
        pairs += counts[i] == 2;
        if (counts[i] == 5) {
            return 0; /* five of a kind pays nothing */
        }
    }
    if (fours) {
        return 70;
    }
    if (threes) {
        return pairs ? 50 : 30;
    }
    if (pairs) {
        return pairs * 10;
    }
    return side_a == 5 || side_a == 0 ? 100 : 0;
}

TEST(every_hand_pays_what_it_is_worth)
{
    int hand, i, left;

    for (hand = 0; hand < 100000; hand++) {
        for (i = 0, left = hand; i < 5; i++, left /= 10) {
            pinball_cards[i] = left % 10;
        }
        made = 1;
        rings_given = 0;
        world_log[0] = 0;
        card_hand_score();
        CHECK_INT(rings_given, worth(pinball_cards));
        CHECK_INT(made, rings_given ? 2 : 1);
        if (rings_given) {
            CHECK_LOG("sound %d;", SE_HAND);
        }
    }
}

/* the best hand there is, and card_deal lets it come up */
TEST(five_of_a_kind_pays_nothing)
{
    memset(pinball_cards, 3, sizeof pinball_cards);
    card_hand_score();
    CHECK_INT(rings_given, 0);
    CHECK_LOG("%s", "");
}

/* the hand's task, made for these cards */
static struct task *hand(int a, int b, int c, int d, int e)
{
    pinball_cards[0] = a;
    pinball_cards[1] = b;
    pinball_cards[2] = c;
    pinball_cards[3] = d;
    pinball_cards[4] = e;
    world_begin();
    made = 1;
    card_hand_score();
    CHECK_INT(made, 2);
    world_log[0] = 0;
    return &MADE(0)->task;
}

static void run(struct task *task, int steps)
{
    while (steps--) {
        sprites = names = 0;
        card_hand_run(task);
    }
}

TEST(its_name_shows_for_two_seconds_and_fades)
{
    struct task *task = hand(0, 0, 1, 2, 9);
    int steps, blinks = 0;

    for (steps = 1; steps < HAND_SHOWN; steps++) {
        run(task, 1);
        CHECK_INT(names, 2);
        CHECK(sprites == 0 || sprites == 5);
        blinks += sprites == 0;
        CHECK_NEAR(name_alpha,
                   steps <= 100 ? 1.0F : 1.0F - ((steps - 100) * 0.1F), 1e-5F);
    }
    CHECK_NEAR(blinks, HAND_SHOWN / 2, HAND_BLINK);
    CHECK_LOG("%s", "");
    run(task, 1);
    CHECK_INT(names, 0);
    CHECK_LOG("sound %d;kill;", SE_COUNTDOWN_OVER);
}

TEST(a_small_hand_opens_the_door_once)
{
    casino_flags = 0;
    run(hand(0, 0, 1, 1, 9), HAND_SHOWN);
    CHECK_INT(casino_flags, CASINO_BANJU_DOOR_OPEN);
    CHECK_LOG("sound %d;kill;", SE_COUNTDOWN_OVER);
    run(hand(0, 0, 1, 2, 9), HAND_SHOWN);
    CHECK_LOG("kill;");
}

TEST(a_big_hand_starts_its_countdown_and_shuts_the_door)
{
    casino_flags = CASINO_BANJU_DOOR_OPEN;
    run(hand(0, 0, 0, 1, 9), HAND_SHOWN);
    CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT3_0);
    CHECK_PTR(MADE(1)->task.step, pinball_act3_countdown0_step);
    CHECK_INT(MADE(1)->body.work.timer, 1800);
    CHECK_INT(pinball_right_lane_touches, 1);

    casino_flags = CASINO_BANJU_DOOR_OPEN;
    pinball_ride_touches = 5;
    run(hand(0, 0, 0, 1, 1), HAND_SHOWN);
    CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT3_1);
    CHECK_PTR(MADE(1)->task.step, pinball_act3_countdown1_step);
    CHECK_INT(MADE(1)->body.work.timer, 1800);
    CHECK_INT(pinball_ride_touches, 0);

    casino_flags = CASINO_BANJU_DOOR_OPEN;
    pinball_target_bonuses = 5;
    run(hand(0, 0, 0, 1, 0), HAND_SHOWN);
    CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT3_2);
    CHECK_PTR(MADE(1)->task.step, pinball_act3_countdown2_step);
    CHECK_INT(MADE(1)->body.work.timer, 2700);
    CHECK_INT(pinball_target_bonuses, 0);

    casino_flags = CASINO_BANJU_DOOR_OPEN;
    run(hand(4, 1, 0, 2, 3), HAND_SHOWN);
    CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT3_3);
    CHECK_PTR(MADE(1)->task.step, pinball_act3_countdown3_step);
    CHECK_INT(MADE(1)->body.work.timer, 3600);
}

TEST(a_running_countdown_keeps_a_hand_from_its_effect)
{
    int i;

    for (i = 0; i < 4; i++) {
        casino_flags = CASINO_COUNTDOWN_ACT3_0 << i;
        run(hand(0, 0, 0, 1, 9), HAND_SHOWN);
        CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT3_0 << i);
        CHECK_INT(made, 2);
        CHECK_LOG("kill;");
    }
}

TEST(a_hand_ends_as_the_table_is_left)
{
    struct task *task = hand(0, 0, 0, 1, 9);

    casino_flags = 0;
    stage_act = STAGE_ACT(STAGE_CASINO, 0);
    run(task, 1);
    CHECK_LOG("kill;");
    CHECK_INT(casino_flags, 0);
}

/* the copies of a face on the table and in the hand never pass five, and
 * the tenth never comes */
TEST(the_deal_keeps_to_five_of_each)
{
    int counts[CARD_FACES];
    int seen = 0, times, i;

    world_begin();
    memset(pinball_cards, 0, sizeof pinball_cards);
    for (times = 0; times < 20000; times++) {
        WORK->submode = times % CARD_TABLE;
        card_deal(WORK);
        CHECK_INT(card_table_faces[WORK->submode], WORK->tick);
        CHECK(WORK->tick < 9);
        seen |= 1 << WORK->tick;
        pinball_cards[times % 5] = test_rand() % 3 ? WORK->tick : 9;
        memset(counts, 0, sizeof counts);
        for (i = 0; i < CARD_TABLE; i++) {
            if (card_table_faces[i] != CARD_NONE) {
                counts[card_table_faces[i]]++;
            }
        }
        CHECK(counts[WORK->tick] <= CARD_COPIES);
    }
    CHECK_INT(seen, 0x1ff);
}

static void card_begin(void)
{
    world_begin();
    WORK->scl.x = 7.0F;
    WORK->ang.y = 0x1234;
    card_step(SELF);
}

static void step(int steps)
{
    while (steps--) {
        SELF->step(SELF);
    }
}

TEST(a_card_rises_to_its_place_and_waits)
{
    card_begin();
    CHECK_INT(WORK->submode, 7);
    CHECK_FLOAT(WORK->pos.y, 20.0F - CARD_DROP);
    step(100);
    CHECK_INT(WORK->mode, CARD_RISING);
    CHECK_FLOAT(WORK->pos.y, 20.0F);
    step(1);
    CHECK_INT(WORK->mode, CARD_WAITING);
    CHECK_FLOAT(WORK->pos.y, 20.0F);
    step(100);
    CHECK_INT(WORK->mode, CARD_WAITING);
    CHECK_INT(WORK->ang.y, 0x1234);
    CHECK_INT(registers, 201);
}

TEST(a_touch_spins_it_away_and_deals_it)
{
    int face, i;

    card_begin();
    step(101);
    face = WORK->tick = CARD_FACE_IDEA;
    pinball_cards_dealt = 2;
    WORK->collision->flags |= COLLISION_HIT;
    step(1);
    CHECK_INT(WORK->mode, CARD_SPINNING);
    CHECK_INT(abs(CARD_VARS(WORK)->spin), CARD_SPIN);
    made = 1;
    for (i = 0; i < CARD_SPIN_STEPS; i++) {
        made = 1;
        step(1);
        CHECK_INT(made, 2); /* a sparkle each step */
        CHECK_FLOAT(MADE(0)->body.work.pos.y, 20.0F + SPARKLE_RISE);
    }
    CHECK_INT(WORK->mode, CARD_SLOWING);
    for (i = 0; WORK->mode == CARD_SLOWING; i++) {
        CHECK(i < 100);
        CHECK_INT(pinball_cards_dealt, 2);
        step(1);
    }
    CHECK_NEAR(i, 51, 1);
    CHECK_INT(pinball_cards_dealt, 3);
    CHECK_INT(pinball_cards[2], face);
    CHECK_INT(pinball_idea_draws, 1);
    CHECK_FLOAT(WORK->scl.z, 1.0F);
    CHECK_INT(WORK->ang.y, 0x1234);
    CHECK_FLOAT(WORK->pos.y, 20.0F - CARD_DROP);
    CHECK_INT(WORK->timer, 0);
}

TEST(the_fifth_card_scores_the_hand)
{
    card_begin();
    memset(pinball_cards, 1, 4);
    pinball_cards_dealt = 4;
    WORK->mode = CARD_SLOWING;
    WORK->scl.z = -0.01F;
    WORK->tick = 2;
    step(1);
    CHECK_INT(pinball_cards_dealt, 0);
    CHECK_INT(rings_given, 70);
    CHECK_INT(pinball_idea_draws, 0);
}

/* it turns away from the side he hits it on. seen from above, with the card
 * facing +z (ang 0) */
static int spin_from(Float x, Float z)
{
    WORK->mode = CARD_WAITING;
    WORK->ang.y = 0;
    WORK->collision->flags |= COLLISION_HIT;
    place(&PLAYER(0)->pos, 10.0F + x, 0.0F, 30.0F + z);
    step(1);
    return CARD_VARS(WORK)->spin;
}

TEST(the_side_he_comes_from_sets_the_way_it_turns)
{
    int front_right, front_left;

    card_begin();
    front_right = spin_from(3.0F, 10.0F);
    front_left = spin_from(-3.0F, 10.0F);
    CHECK_INT(front_left, -front_right);
    /* from behind, his right is its left */
    CHECK_INT(spin_from(3.0F, -10.0F), front_left);
    CHECK_INT(spin_from(-3.0F, -10.0F), front_right);
}

TEST(a_sparkle_drifts_out_and_ends)
{
    static struct task_work camera;
    struct task *sparkle;
    int i;

    world_begin();
    camera_work = &camera;
    sparkle = task_create_child(TASK_WORK, card_sparkle_run, SELF);
    SPARKLE_VARS(sparkle->work)->radius = SPARKLE_RADIUS;
    WORK->flags = CARD_HELD;
    card_sparkle_run(sparkle);
    CHECK_INT(SPARKLE_VARS(sparkle->work)->frame, 0);
    WORK->flags = 0;
    for (i = 0; i < SPARKLE_FRAMES; i++) {
        CHECK_LOG("%s", "");
        card_sparkle_run(sparkle);
    }
    CHECK_LOG("kill;");
    CHECK_FLOAT(SPARKLE_VARS(sparkle->work)->radius, 16.0F);
    CHECK_FLOAT(sparkle->work->pos.y, 20.0F - 12.0F);
    CHECK_POPPED();
}

TEST(the_column_shows_the_cards_dealt)
{
    int dealt;

    world_begin();
    for (dealt = 0; dealt < 5; dealt++) {
        pinball_cards_dealt = dealt;
        pinball_cards[dealt] = dealt + 2;
        sprites = 0;
        card_display_draw(SELF);
        CHECK_INT(sprites, dealt);
    }
    frame_step = 1;
    sprites = 0;
    card_display_draw(SELF);
    CHECK_INT(sprites, 0);
}
