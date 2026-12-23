/* modules/adv00/kart_pass.c: who may have the pass, how it is carried and
 * dropped, and the two ways it opens */
#include "check.h"

#include "adv00/kart_pass.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static struct placement spot;
static struct task_work hero;
static Bool leaves, editing;
static int act, character, held_kind, kinds_set, carried, holds, dropped;
static int trees, kept, sparkles, messages, tunes;
static char *const *last_message;
static Float alpha, drawn_alpha;
static NJS_POINT3 drawn_at, drawn_up, drawn_ahead, sparkle_at;
static NJS_VECTOR sparkle_speed;

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, TASK);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, TASK);
    dropped++;
}

void placement_hold(struct task *task)
{
    CHECK_PTR(task, TASK);
    task->placement->flags |= PLACEMENT_HELD;
    holds++;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(0x1a00 | act);
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

int player_get_held_kind(Uint8 player)
{
    CHECK_INT(player, 0);
    return held_kind;
}

void player_set_held_kind(Uint8 player, Sint8 kind)
{
    CHECK_INT(player, 0);
    held_kind = kind;
    kinds_set++;
}

Bool event_flag_check(int flag)
{
    return event_flags[flag];
}

void event_flag_set(int flag)
{
    event_flags[flag] = 1;
}

Bool carry_set_kind(struct task_work *work, struct task_motion *motion,
                    enum carry_kind kind)
{
    CHECK_PTR(work, IT);
    CHECK_PTR(motion, TASK->motion);
    CHECK_INT(kind, CARRY_KIND_SMALL);
    work->flags = 0;
    return TRUE;
}

void carry_step_small(struct task *task)
{
    CHECK_PTR(task, TASK);
    carried++;
}

void message_show_timed(char **text)
{
    last_message = text;
    messages++;
}

void stream_request_interlude(int music)
{
    CHECK_INT(music, MUSIC_ITEM1);
    tunes++;
}

void sparkle_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale, Angle spin)
{
    CHECK_FLOAT(scale, 0.3F);
    CHECK_INT(spin, 0x38e);
    sparkle_at = *pos;
    sparkle_speed = *speed;
    sparkles++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_attr_save(void)
{
    CHECK_INT(kept, 0);
    kept++;
}

void draw_attr_restore(void)
{
    CHECK_INT(kept, 1);
    CHECK_FLOAT(alpha, 0.0F);
    kept--;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT((int)and_attr, 0);
    CHECK_INT((int)or_attr, (int)NJD_FLAG_USE_ALPHA);
}

void draw_set_material(Float a, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red + green + blue, 0.0F);
    alpha = a;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &kart_pass_object);
    CHECK_INT(kept, 1);
    drawn_alpha = alpha;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_up = placed(0.0F, 1.0F, 0.0F);
    drawn_ahead = placed(0.0F, 0.0F, 1.0F);
    trees++;
}

/* the flags a character has of its own */
static const struct {
    int who, passport, circuit, elevator;
} carriers[3] = {{CHARACTER_TAILS, FLAG_TAILS_SS_CART_PASSPORT,
                  FLAG_TAILS_SS_ENTRANCE_CIRCUIT, FLAG_TAILS_SS_TPARK_ELEVATOR},
                 {CHARACTER_KNUCKLES, FLAG_KNUCKLES_SS_CART_PASSPORT,
                  FLAG_KNUCKLES_SS_ENTRANCE_CIRCUIT,
                  FLAG_KNUCKLES_SS_TPARK_ELEVATOR},
                 {CHARACTER_E102, FLAG_E102_SS_CART_PASSPORT,
                  FLAG_E102_SS_ENTRANCE_CIRCUIT, FLAG_E102_SS_TPARK_ELEVATOR}};

/* a pass at 100, 200, 300, not yet stepped, with no flag set */
static void place(int who)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(event_flags, 0, FLAG_COUNT);
    memset(&spot, 0, sizeof spot);
    memset(&hero, 0, sizeof hero);
    player_work[0] = &hero;
    roll_all(0.5F);
    leaves = editing = FALSE;
    act = STATION_SQUARE_STATION;
    character = who;
    held_kind = kinds_set = carried = holds = dropped = 0;
    trees = kept = sparkles = messages = tunes = 0;
    last_message = NULL;
    task_create(TASK_WORK, 2, kart_pass_init);
    TASK->motion = &children[0].motion;
    TASK->placement = &spot;
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the pass of carrier i, lying where it was placed */
static void begin(int i)
{
    place(carriers[i].who);
    event_flags[carriers[i].passport] = 1;
    run(1);
    CHECK_INT(IT->mode, PASS_PLACED);
}

static void begin_held(int i)
{
    begin(i);
    IT->flags |= CARRY_HELD;
    run(1);
    CHECK_INT(IT->mode, PASS_HELD);
    trees = carried = messages = 0;
}

static void stand(Float x, Float z)
{
    IT->pos.x = x;
    IT->pos.z = z;
}

/* how many flags are set */
static int flags_set(void)
{
    int count = 0, i;

    for (i = 0; i < FLAG_COUNT; i++) {
        count += event_flags[i] != 0;
    }
    return count;
}

/* ---- who may have it ----------------------------------------------------- */

TEST(the_pass_lies_for_three)
{
    int who, i;

    for (who = CHARACTER_SONIC; who <= CHARACTER_BIG; who++) {
        Bool may = FALSE;

        for (i = 0; i < 3; i++) {
            place(who);
            event_flags[carriers[i].passport] = 1;
            run(1);
            CHECK_INT(IT->mode,
                      who == carriers[i].who ? PASS_PLACED : PASS_HIDDEN);
            CHECK_INT(TASK->draw != NULL, who == carriers[i].who);
            may |= who == carriers[i].who;
            event_flags[carriers[i].circuit] = 1; /* it has been used */
            CHECK_INT(kart_pass_grant_and_check(), FALSE);
        }
        place(who);
        memset(event_flags, 1, FLAG_COUNT);
        for (i = 0; i < 3; i++) {
            event_flags[carriers[i].circuit] = 0;
        }
        CHECK_INT(kart_pass_grant_and_check(), may);
    }
}

TEST(three_clears_of_twinkle_park_grant_it)
{
    static const int clears[3] = {FLAG_SONIC_CLEAR_TWINKLE_PARK,
                                  FLAG_AMY_CLEAR_TWINKLE_PARK,
                                  FLAG_BIG_CLEAR_TWINKLE_PARK};
    int cleared, i;

    for (cleared = 0; cleared < 8; cleared++) {
        place(CHARACTER_TAILS);
        run(1);
        CHECK_INT(IT->mode, PASS_HIDDEN);
        for (i = 0; i < 3; i++) {
            event_flags[clears[i]] = (cleared >> i) & 1;
        }
        run(1);
        CHECK_INT(IT->mode, cleared == 7 ? PASS_PLACED : PASS_HIDDEN);
        CHECK_INT(TASK->draw != NULL, cleared == 7);
        CHECK_INT(trees + carried, 0);
        for (i = 0; i < 3; i++) {
            CHECK_INT(event_flags[carriers[i].passport], cleared == 7);
        }
    }
}

TEST(the_pass_starts_whole)
{
    begin(0);
    CHECK_FLOAT(IT->scl.x, 1.0F);
    CHECK_FLOAT(IT->scl.y, 1.0F);
    CHECK_INT(IT->flags, CARRY_WALLS);
    CHECK_INT(children[0].collision.count, 2);
    place(CHARACTER_TAILS);
    event_flags[FLAG_TAILS_SS_CART_PASSPORT] = 1;
    held_kind = HELD_KART_PASS; /* he has it already */
    run(1);
    CHECK_INT(IT->mode, PASS_ALREADY_HELD);
    run(3);
    CHECK_INT(trees + carried, 0);
    place(CHARACTER_TAILS); /* one with no passport hides even so */
    held_kind = HELD_KART_PASS;
    run(1);
    CHECK_INT(IT->mode, PASS_HIDDEN);
}

TEST(the_editor_only_draws_it)
{
    place(CHARACTER_SONIC);
    editing = TRUE;
    run(1);
    CHECK_INT(IT->mode, PASS_PLACED);
    CHECK_PTR(IT->collision, NULL);
    run(2);
    CHECK_INT(trees, 2);
    CHECK_INT(carried, 0);
    leaves = TRUE;
    run(1);
    CHECK_INT(trees, 2);
}

/* ---- picked up and dropped ----------------------------------------------- */

TEST(a_lying_pass_spins_until_it_is_taken)
{
    begin(0);
    run(3);
    CHECK_INT(IT->ang.y, 0xc00);
    CHECK_INT(carried, 3);
    CHECK_INT(IT->timer, 0);
    CHECK_INT(messages, 0);
    IT->flags |= CARRY_HELD;
    run(1);
    CHECK_INT(IT->mode, PASS_HELD);
    CHECK_INT(held_kind, HELD_KART_PASS);
    CHECK_INT(messages, 1);
    CHECK_PTR(last_message, kart_pass_found);
}

TEST(a_held_pass_faces_as_player_0_does)
{
    begin_held(0);
    hero.ang.y = 0x1234;
    run(1);
    CHECK_INT(IT->ang.y, -0x1234);
    CHECK_INT(carried, 1);
    CHECK_INT(holds, 1);
    CHECK(spot.flags & PLACEMENT_HELD);
    IT->flags &= ~CARRY_HELD;
    run(1);
    CHECK_INT(IT->mode, PASS_DROPPED);
    CHECK_INT(held_kind, 0);
    CHECK(!(spot.flags & PLACEMENT_HELD));
    CHECK_INT(holds, 1);
}

TEST(a_dropped_pass_goes_after_1801_steps)
{
    begin_held(0);
    IT->flags &= ~CARRY_HELD;
    run(1801);
    CHECK_INT(killed, 0);
    run(1);
    CHECK_INT(killed, 1);
    begin_held(0);
    IT->flags &= ~CARRY_HELD;
    run(1000);
    IT->flags |= CARRY_HELD; /* unless it's taken again */
    run(2000);
    CHECK_INT(killed, 0);
    CHECK_INT(IT->mode, PASS_HELD);
    CHECK_INT(messages, 1);
    IT->flags &= ~CARRY_HELD;
    run(803); /* its wait goes on from where it was */
    CHECK_INT(killed, 1);
}

TEST(its_end_lets_its_placement_go)
{
    begin(0);
    spot.flags = PLACEMENT_HELD | 1;
    TASK->destructor(TASK);
    CHECK_INT(spot.flags, 1);
}

/* ---- the ways it opens --------------------------------------------------- */

TEST(the_pass_opens_the_elevator_in_the_station)
{
    int i, before;

    for (i = 0; i < 3; i++) {
        begin_held(i);
        before = flags_set();
        stand(356.0F + 12.0F, 1607.0F - 16.0F); /* 20 away */
        run(1);
        CHECK_INT(tunes, 0);
        stand(356.0F + 12.0F, 1607.0F - 15.9F);
        act = STATION_SQUARE_TWINKLE;
        run(1);
        CHECK_INT(tunes, 0);
        act = STATION_SQUARE_STATION;
        run(1);
        CHECK_INT(tunes, 1);
        CHECK_INT(event_flags[carriers[i].elevator], TRUE);
        CHECK_INT(flags_set(), before + 1);
        CHECK_INT(messages, 0);
        CHECK_INT(IT->mode, PASS_HELD);
        run(2); /* once */
        CHECK_INT(tunes, 1);
    }
}

TEST(the_pass_opens_the_circuit_in_twinkle_park)
{
    int i, before;

    for (i = 0; i < 3; i++) {
        begin_held(i);
        before = flags_set();
        act = STATION_SQUARE_TWINKLE;
        stand(757.0F - 9.0F, 1740.0F + 12.0F); /* 15 away */
        run(1);
        CHECK_INT(tunes, 0);
        stand(757.0F - 9.0F, 1740.0F + 11.9F);
        act = STATION_SQUARE_STATION;
        run(1);
        CHECK_INT(tunes, 0);
        act = STATION_SQUARE_TWINKLE;
        run(1);
        CHECK_INT(tunes, 1);
        CHECK_INT(messages, 1);
        CHECK_PTR(last_message, kart_pass_welcome);
        CHECK_INT(event_flags[carriers[i].circuit], TRUE);
        CHECK_INT(flags_set(), before + 1);
        run(2);
        CHECK_INT(tunes, 1);
    }
}

TEST(the_pass_opens_nothing_for_the_rest)
{
    static const int others[3] = {CHARACTER_SONIC, CHARACTER_AMY,
                                  CHARACTER_BIG};
    int i, before;

    for (i = 0; i < 3; i++) {
        begin_held(0);
        character = others[i];
        before = flags_set();
        stand(356.0F, 1607.0F);
        run(2);
        act = STATION_SQUARE_TWINKLE;
        stand(757.0F, 1740.0F);
        run(2);
        CHECK_INT(flags_set(), before);
        CHECK_INT(tunes, 4); /* though the tune plays each step */
    }
}

/* ---- the modes nothing sets ---------------------------------------------- */

TEST(a_swelling_pass_stretches_and_is_held)
{
    int count = 0;

    begin(0);
    IT->mode = PASS_SWELLING;
    VARS(IT)->swell_speed = 0.25F;
    run(4);
    CHECK_FLOAT(IT->scl.y, 2.0F);
    CHECK_INT(IT->tick, 0);
    run(1);
    CHECK_FLOAT(IT->scl.y, 2.25F);
    CHECK_FLOAT(VARS(IT)->swell_speed, -0.25F);
    CHECK_INT(IT->tick, 1);
    run(5);
    CHECK_FLOAT(IT->scl.y, 1.0F);
    CHECK_FLOAT(VARS(IT)->swell_speed, 0.25F);
    CHECK_INT(IT->tick, 2);
    while (IT->mode == PASS_SWELLING) {
        CHECK(count++ < 100);
        run(1);
    }
    CHECK_INT(count, 45); /* 11 turns in all */
    CHECK_INT(IT->mode, PASS_HELD);
    CHECK_FLOAT(IT->scl.y, 1.0F);
    CHECK_INT(IT->tick, 0);
}

TEST(a_fading_pass_rises_with_sparkles)
{
    int count = 0;

    begin(0);
    IT->mode = PASS_FADING;
    IT->scl.x = 0.5F;
    rolls[0] = 0.0F;
    rolls[1] = 0.75F;
    run(6);
    CHECK_INT(sparkles, 0);
    CHECK_INT(IT->ang.y, 6 * 0x800);
    CHECK_NEAR(IT->scl.y, 1.12F, 1e-5F);
    CHECK_FLOAT(IT->scl.x, 0.5F); /* it goes to 1.5 and back */
    CHECK_NEAR(drawn_alpha, -0.03F, 1e-6F);
    run(1);
    CHECK_INT(sparkles, 1);
    CHECK_FLOAT(IT->scl.x, 1.5F);
    CHECK_NEAR(IT->pos.y, 201.05F, 1e-3F);
    CHECK_NEAR(sparkle_at.y, 209.05F, 1e-3F);
    CHECK_FLOAT(sparkle_speed.x, -1.0F);
    CHECK_FLOAT(sparkle_speed.y, 0.5F);
    CHECK_FLOAT(sparkle_speed.z, 0.0F);
    while (IT->mode == PASS_FADING) {
        CHECK(count++ < 300);
        run(1);
    }
    CHECK(count == 193 || count == 194);
    CHECK_FLOAT(VARS(IT)->fade, -1.0F);
    CHECK_INT(sparkles, 28);
    CHECK_INT(dropped, 0);
    run(1);
    CHECK_INT(dropped, 1);
}

/* ---- its draw ------------------------------------------------------------ */

TEST(the_pass_draws_stretched)
{
    begin(0);
    IT->ang.y = 0x4000;
    IT->scl.x = 5.0F; /* unread */
    IT->scl.y = 1.5F;
    VARS(IT)->fade = -0.25F;
    TASK->draw(TASK);
    CHECK_INT(trees, 1);
    CHECK_FLOAT(drawn_alpha, -0.25F);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_up, 100.0F, 201.5F, 300.0F);
    CHECK_AT(drawn_ahead, 101.0F, 200.0F, 300.0F);
}
