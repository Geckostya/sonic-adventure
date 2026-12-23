/* modules/stg01/fish.c: the fish of Big's stages: their kinds, sizes and
 * weights, the chase, the bite, the fight and the way home, and the
 * generators that keep them */
#include "check.h"

#include "stg01/fish.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#define GENERATOR (&children[0].task)
#define HOME CHILD(0)
#define FISH (&children[1].task)
#define BODY CHILD(1)
#define VARS FISH_VARS(BODY)
#define MOTION FISH_MOTION(FISH)
#define EXTRA ((struct fish_extra *)children[0].record.room)

static NJS_MATRIX stack[16];
static struct task lure;
static struct task_work lure_body;
static struct task_motion lure_motion;
static struct player big;
static struct task_motion big_motion;
static NJS_MOTION swim_motion = {.nbFrame = 4};
static Uint16 stage;
static int lures_found, ahead_calls, wanders, swims, turns, sweeps, draws;
static Bool claims, watches, bites, idle, blocked, in_view, lifts;
static Float reel_out;
static NJS_POINT3 hook, drawn_at;
static NJS_ACTION *drawn[4];
static NJS_TEXLIST *texture;
static NJS_VECTOR swept;

Uint16 stage_get_stage_act(void)
{
    return stage;
}

int fishing_count_lures(void)
{
    return lures_found;
}

Bool fish_claim_lure(struct task *task)
{
    CHECK_PTR(task, FISH);
    return claims;
}

Bool fish_watch_lure(struct task *task)
{
    CHECK_PTR(task, FISH);
    return watches;
}

Bool fish_try_bite(struct task *task)
{
    CHECK_PTR(task, FISH);
    return bites;
}

Bool fish_keep_ahead_of_player(struct task *task, NJS_POINT3 *point)
{
    CHECK_PTR(task, FISH);
    CHECK_PTR(point, &BODY->pos);
    ahead_calls++;
    return TRUE;
}

void fish_wander(struct task *task)
{
    CHECK_PTR(task, FISH);
    wanders++;
}

void fish_swim(struct task *task)
{
    CHECK_PTR(task, FISH);
    swims++;
}

void fish_turn_to_lure(struct task *task)
{
    CHECK_PTR(task, FISH);
    turns++;
}

Bool big_not_fishing(struct task *task)
{
    CHECK_PTR(task, FISH);
    return idle;
}

Float fishing_get_distance(void)
{
    return reel_out;
}

Float fishing_get_water(void)
{
    return 33.0F;
}

void fishing_hook_point(NJS_POINT3 *pos)
{
    *pos = hook;
}

void fishing_start_fight(void)
{
    say("fight;");
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    say("shake %d %d %d;", power, freq, time);
}

Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    CHECK_FLOAT(pos->x, BODY->pos.x);
    CHECK_FLOAT(pos->z, BODY->pos.z);
    CHECK_PTR(ang, NULL);
    CHECK_FLOAT(radius, 5.5F);
    swept = *speed;
    sweeps++;
    if (lifts) {
        speed->y = 1.0F;
    }
    return blocked;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, BODY->pos.x);
    CHECK_FLOAT(y, BODY->pos.y);
    CHECK_FLOAT(z, BODY->pos.z);
    CHECK_FLOAT(radius, 5.0F);
    return in_view;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texture = list;
    return 0;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK_FLOAT(frame, VARS->frame);
    CHECK(draws < 4);
    drawn[draws++] = action;
    njCalcPoint(NULL, &origin, &drawn_at);
}

/* ---- the setting ------------------------------------------------------------
 */

static void begin_world(void)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&lure_body, 0, sizeof lure_body);
    memset(&lure_motion, 0, sizeof lure_motion);
    memset(&big, 0, sizeof big);
    memset(fish_model_offsets, 0, sizeof fish_model_offsets);
    lure.work = &lure_body;
    lure.motion = &lure_motion;
    big_motion.record = &big;
    player_motion[0] = &big_motion;
    for (i = 0; i < FISH_KINDS; i++) {
        fish_swim_actions[i]->motion = &swim_motion;
        fish_bite_actions[i]->motion = &swim_motion;
        fish_hooked_actions[i]->motion = &swim_motion;
        fish_held_small[i].x = 1.0F + (Float)i;
        fish_held_medium[i].y = 2.0F + (Float)i;
        fish_held_large[i].z = 3.0F + (Float)i;
    }
    big_lure = big_catch = NULL;
    stage = STAGE_ACT(STAGE_BEACH, 2);
    lures_found = 0;
    fishing_flags = 0;
    fishing_fish_count = 0;
    fishing_record_weight = 0;
    fishing_fight_steps = 0;
    ahead_calls = wanders = swims = turns = sweeps = draws = 0;
    claims = watches = bites = idle = blocked = lifts = FALSE;
    in_view = TRUE;
    reel_out = 0.0F;
    memset(&hook, 0, sizeof hook);
    hook.x = 7.0F;
    hook.y = 8.0F;
    hook.z = 9.0F;
    hero.pos.x = 0.0F;
}

/* a generator with its fish, kind 1, just made */
static void begin(void)
{
    begin_world();
    task_create(TASK_WORK, 1, fish_generator_step);
    HOME->pos.x = 10.0F;
    HOME->pos.y = -5.0F;
    HOME->pos.z = 20.0F;
    HOME->ang.y = 0x1000;
    HOME->scl.x = 1.0F;
    GENERATOR->step(GENERATOR);
    CHECK_INT(HOME->mode, GENERATOR_WAIT);
    roll_all(0.3F);
    GENERATOR->step(GENERATOR);
    CHECK_PTR(GENERATOR_VARS(HOME)->fish, FISH);
    roll_all(0.5F);
    FISH->step(FISH);
}

static void begin_in(int mode)
{
    begin();
    BODY->mode = mode;
    MOTION->surface = 100.0F;
    MOTION->interest = 3.0F;
    fight_log[0] = 0;
}

/* with the lure out, 50 along x from the generator */
static void begin_with_lure(int mode)
{
    begin_in(mode);
    big_lure = &lure;
    lure_body.pos = HOME->pos;
    lure_body.pos.x += 50.0F;
    claims = TRUE;
}

static void step(void)
{
    draws = 0;
    FISH->step(FISH);
}

/* ---- its kind, scale, class and weight --------------------------------------
 */

TEST(a_fish_starts_where_its_generator_is)
{
    begin();
    CHECK_PTR(FISH->step, fish_step);
    CHECK_PTR(FISH->draw, fish_draw);
    CHECK_PTR(FISH->destructor, fish_destroy);
    CHECK_FLOAT(BODY->pos.x, 10.0F);
    CHECK_FLOAT(BODY->pos.y, -5.0F);
    CHECK_FLOAT(BODY->pos.z, 20.0F);
    CHECK_INT(BODY->ang.y, 0x1000);
    CHECK_INT(VARS->kind, 1);
    CHECK_PTR(EXTRA->generator, GENERATOR);
    CHECK_PTR(VARS->action, &EXTRA->action);
    CHECK_PTR(EXTRA->action.object, &fish_sb_object);
    CHECK_PTR(EXTRA->action.motion, &swim_motion);
    CHECK_INT(BODY->tick, ANIM_SWIM);
    /* halfway from 1 to 16 / 7.5 */
    CHECK_NEAR(BODY->scl.x, 1.5666667F, 1e-4F);
    CHECK_FLOAT(BODY->scl.y, 1.0F);
    CHECK_FLOAT(MOTION->weight, 1180.0F);
    CHECK_INT(BODY->mode, FISH_INIT);
    step();
    CHECK_INT(BODY->mode, FISH_WANDER);
    CHECK_INT(BODY->collision->count, 1);
    CHECK_INT(draws, 1);
}

TEST(each_stage_picks_from_its_own_list)
{
    static const struct {
        int stage, count;
        int first, last, middle;
    } cases[] = {{STAGE_BEACH, 8, 1, 6, 5},
                 {STAGE_TWINKLE, 3, 2, 12, 9},
                 {STAGE_ICECAP, 6, 2, 7, 11},
                 {STAGE_SHELTER, 6, 15, 3, 14}};
    int i;

    begin();
    for (i = 0; i < 4; i++) {
        int middle = cases[i].count == 3 ? 2 : cases[i].count / 2;

        if (cases[i].count == 6) {
            middle = 3;
        }
        stage = STAGE_ACT(cases[i].stage, 1);
        fish_choose_kind(FISH, 1);
        CHECK_INT(VARS->kind, cases[i].first);
        fish_choose_kind(FISH, middle);
        CHECK_INT(VARS->kind, cases[i].middle);
        fish_choose_kind(FISH, cases[i].count);
        CHECK_INT(VARS->kind, cases[i].last);
        /* any other number is a random entry, the last one with every
         * lure only */
        roll_all(0.999F);
        lures_found = 3;
        fish_choose_kind(FISH, cases[i].count + 1);
        CHECK(VARS->kind != cases[i].last);
        lures_found = 4;
        fish_choose_kind(FISH, 0);
        CHECK_INT(VARS->kind, cases[i].last);
        roll_all(0.0F);
        fish_choose_kind(FISH, -1);
        CHECK_INT(VARS->kind, cases[i].first);
    }
}

TEST(a_fish_with_no_kind_or_a_wrong_one_picks_its_own)
{
    static const int kinds[] = {0, -1, 16, 15, 1};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        VARS->kind = (Sint16)kinds[i];
        roll_all(0.2F); /* the beach's second of seven: 14 */
        fish_init(FISH);
        CHECK_INT(VARS->kind, i < 3 ? 14 : kinds[i]);
    }
}

TEST(its_scale_is_short_or_long_at_even_odds)
{
    begin();
    rolls[0] = 0.49F;
    rolls[1] = 0.0F;
    roll = 0;
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, 0.8F, 1e-4F);
    rolls[0] = 0.49F;
    rolls[1] = 0.5F;
    roll = 0;
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, 0.9F, 1e-4F);
    roll_all(0.0F);
    rolls[0] = 0.5F;
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, 1.0F, 1e-4F);
    /* a generator's z scale asks for a large one: from 1.6 */
    BODY->scl.z = 1.0F;
    roll_all(0.0F);
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, 1.6F, 1e-4F);
    roll_all(0.5F);
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, (1.6F + (16.0F / 7.5F)) / 2.0F, 1e-4F);
}

TEST(twinkle_park_raises_one_kinds_largest)
{
    begin();
    VARS->kind = KIND_MS;
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, 1.3F, 1e-4F);
    stage = STAGE_ACT(STAGE_TWINKLE, 0);
    roll = 0;
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, 1.5F, 1e-4F);
    VARS->kind = 9;
    roll = 0;
    fish_choose_scale(FISH);
    CHECK_NEAR(BODY->scl.x, (1.0F + (16.0F / 9.0F)) / 2.0F, 1e-4F);
}

TEST(bigs_lures_make_it_larger)
{
    static const Float gains[] = {1.0F, 1.1F, 1.05F, 1.15F, 1.2F, 1.0F};
    int i;

    begin();
    for (i = 0; i < 6; i++) {
        lures_found = i;
        roll_all(0.0F);
        rolls[0] = 0.5F;
        fish_choose_scale(FISH);
        CHECK_NEAR(BODY->scl.x, gains[i], 1e-5F);
    }
}

TEST(its_class_goes_by_its_length)
{
    static const struct {
        Float length;
        int size;
    } cases[] = {{6.0F, 0}, {9.99F, 0}, {10.01F, 1}, {13.99F, 1}, {14.01F, 2}};
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        BODY->scl.x = cases[i].length / 7.5F;
        CHECK_INT(fish_classify(FISH), cases[i].size);
        CHECK_FLOAT(BODY->scl.y, (Float)cases[i].size);
        CHECK_INT(fish_size_class(FISH), cases[i].size);
    }
}

TEST(its_weight_rounds_up_to_tens)
{
    begin();
    BODY->scl.x = 1.0F;
    fish_weigh(FISH);
    CHECK_FLOAT(MOTION->weight, 750.0F);
    BODY->scl.x = 751.0F / 750.0F;
    fish_weigh(FISH);
    CHECK_FLOAT(MOTION->weight, 760.0F);
}

TEST(once_a_record_is_heavy_a_heavy_fish_weighs_by_chance)
{
    begin();
    VARS->kind = 10; /* 1300 at scale 1, 2400 at 1.2 of its longest */
    BODY->scl.x = 1.85F; /* 2405 */
    fishing_record_weight = 2349;
    fish_weigh(FISH);
    CHECK_FLOAT(MOTION->weight, 2410.0F);
    fishing_record_weight = 3000;
    roll_all(0.0F);
    fish_weigh(FISH);
    CHECK_NEAR(MOTION->weight, 2400.0F, 10.0F);
    roll_all(0.5F);
    fish_weigh(FISH);
    CHECK_NEAR(MOTION->weight, 2710.0F, 10.0F);
    roll_all(0.9999F);
    fish_weigh(FISH);
    CHECK_NEAR(MOTION->weight, 3020.0F, 10.0F);
    BODY->scl.x = 1.8F; /* 2340 */
    fish_weigh(FISH);
    CHECK_FLOAT(MOTION->weight, 2340.0F);
}

TEST(each_kind_plays_its_familys_actions_on_its_own_model)
{
    int kind;

    begin();
    for (kind = 0; kind < FISH_KINDS; kind++) {
        NJS_MOTION swim, bite, hooked;

        VARS->kind = (Sint16)kind;
        fish_swim_actions[kind]->motion = &swim;
        fish_bite_actions[kind]->motion = &bite;
        fish_hooked_actions[kind]->motion = &hooked;
        fish_set_action(FISH, ANIM_SWIM);
        CHECK_PTR(VARS->action->motion, &swim);
        fish_set_action(FISH, ANIM_BITE);
        CHECK_PTR(VARS->action->motion, &bite);
        CHECK_INT(BODY->tick, ANIM_BITE);
        fish_set_action(FISH, ANIM_HOOKED);
        CHECK_PTR(VARS->action->motion, &hooked);
        CHECK_PTR(VARS->action->object, fish_objects[kind]);
        CHECK_PTR(fish_swim_actions[kind], kind < 8    ? &fish_sb_swim_action
                                           : kind < 13 ? &fish_an_swim_action
                                                       : &fish_una_swim_action);
    }
}

/* ---- when it goes
 * ------------------------------------------------------------- */

TEST(with_no_lure_a_fish_goes_far_from_big_or_past_wandering)
{
    static const struct {
        int mode;
        Float away;
        Bool goes;
    } cases[] = {{FISH_INIT, 401.0F, FALSE},  {FISH_WANDER, 399.0F, FALSE},
                 {FISH_WANDER, 401.0F, TRUE}, {FISH_RETURN, 0.0F, TRUE},
                 {FISH_ARRIVE, 0.0F, TRUE},   {FISH_CHASE, 0.0F, TRUE},
                 {FISH_FIGHT, 0.0F, TRUE},    {FISH_LANDED, 0.0F, TRUE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_in(cases[i].mode);
        hero.pos = BODY->pos;
        hero.pos.z += cases[i].away;
        step();
        CHECK_INT(killed, cases[i].goes);
        CHECK_INT(draws, !cases[i].goes);
    }
}

TEST(with_the_lure_out_only_a_free_fish_far_from_it_goes)
{
    static const struct {
        int mode;
        Float away;
        Bool goes;
    } cases[] = {{FISH_WANDER, 399.0F, FALSE}, {FISH_WANDER, 401.0F, TRUE},
                 {FISH_RETURN, 401.0F, TRUE},  {FISH_ARRIVE, 401.0F, TRUE},
                 {FISH_CHASE, 401.0F, FALSE},  {FISH_FIGHT, 401.0F, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        begin_with_lure(cases[i].mode);
        lure_body.pos = BODY->pos;
        lure_body.pos.y += cases[i].away;
        hero.pos.x = 5000.0F; /* the lure counts, not Big */
        step();
        CHECK_INT(killed, cases[i].goes);
    }
}

TEST(another_fish_hooked_sends_the_free_ones_off)
{
    begin_with_lure(FISH_WANDER);
    fishing_flags = FISHING_HOOKED;
    big_catch = &boss;
    step();
    CHECK_INT(killed, 1);
    begin_with_lure(FISH_WANDER);
    fishing_flags = FISHING_HOOKED;
    big_catch = FISH;
    step();
    CHECK_INT(killed, 0);
    begin_with_lure(FISH_CHASE);
    fishing_flags = FISHING_HOOKED;
    big_catch = &boss;
    step();
    CHECK_INT(killed, 0);
}

/* ---- it wanders, chases and bites
 * -------------------------------------------- */

TEST(wandering_it_chases_the_lure_it_watches_and_claims)
{
    int k;

    for (k = 0; k < 4; k++) {
        begin_with_lure(FISH_WANDER);
        claims = k & 1;
        watches = k >> 1;
        step();
        CHECK_INT(BODY->mode, k == 3 ? FISH_CHASE : FISH_WANDER);
        CHECK_FLOAT(MOTION->surface, k == 3 ? 33.0F : 100.0F);
        CHECK_INT(wanders, 1);
        CHECK_INT(swims, 1);
    }
    begin_in(FISH_WANDER); /* no lure */
    claims = watches = TRUE;
    step();
    CHECK_INT(BODY->mode, FISH_WANDER);
}

TEST(chasing_it_swims_straight_at_the_lure)
{
    begin_with_lure(FISH_CHASE);
    BODY->ang.y = MOTION->aim.y = 0;
    step();
    CHECK_INT(turns, 1);
    CHECK_NEAR(swept.x, 0.4F, 1e-5F); /* it looks twice as far ahead */
    CHECK_NEAR(BODY->pos.x, 10.2F, 1e-4F);
    CHECK_FLOAT(BODY->pos.z, 20.0F);
    CHECK_INT(BODY->mode, FISH_CHASE);
    /* no higher than the water */
    MOTION->surface = -7.0F;
    step();
    CHECK_NEAR(BODY->pos.y, -7.1F, 1e-4F);
}

TEST(it_holds_still_until_it_faces_the_lure)
{
    static const struct {
        Angle heading, aim;
        Bool swims;
    } cases[] = {{0x1000, 0, TRUE},      {0x1001, 0, FALSE}, {0xf000, 0, TRUE},
                 {0xefff, 0, FALSE},     {0, 0x1000, TRUE},  {0, 0x1001, FALSE},
                 {0x8000, 0x8000, TRUE}, {0x8000, 0, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_with_lure(FISH_CHASE);
        BODY->ang.y = cases[i].heading;
        MOTION->aim.y = cases[i].aim;
        step();
        CHECK_INT(sweeps, cases[i].swims);
        CHECK_INT(BODY->mode, FISH_CHASE);
    }
}

TEST(it_lets_go_of_a_lure_lost_or_behind_a_wall)
{
    int k;

    for (k = 0; k < 2; k++) {
        begin_with_lure(FISH_CHASE);
        BODY->ang.y = MOTION->aim.y = 0;
        claims = k == 1;
        blocked = k == 1;
        big_catch = FISH;
        fishing_flags =
            FISHING_HOOKED | FISHING_LOST | FISHING_KICK | FISHING_CAMERA;
        step();
        CHECK_INT(BODY->mode, FISH_RETURN);
        CHECK_PTR(big_catch, NULL);
        CHECK_INT(fishing_flags, FISHING_CAMERA);
        CHECK_FLOAT(MOTION->interest, 2.0F);
        CHECK_FLOAT(BODY->pos.x, 10.0F);
    }
    begin_with_lure(FISH_CHASE);
    claims = FALSE;
    big_catch = &boss; /* another's */
    MOTION->interest = 1.0F;
    fishing_flags = FISHING_LOST;
    step();
    CHECK_PTR(big_catch, &boss);
    CHECK_INT(fishing_flags, FISHING_LOST);
    CHECK_FLOAT(MOTION->interest, 1.0F);
}

TEST(a_chase_after_the_catch_itself_needs_the_camera)
{
    static struct task_work catch_body;
    int k;

    /* no caller asks for it: 0 goes on, the rest end it */
    for (k = 0; k < 4; k++) {
        begin_with_lure(FISH_CHASE);
        BODY->ang.y = MOTION->aim.y = 0;
        boss.work = &catch_body;
        catch_body.pos = BODY->pos;
        catch_body.pos.x += 100.0F;
        big_catch = &boss;
        hero.pos = BODY->pos;
        hero.pos.z += k == 3 ? 49.0F : 51.0F;
        fishing_flags = k == 1 ? 0 : FISHING_CAMERA;
        if (k == 2) {
            fishing_flags |= FISHING_BOTTOM;
        }
        CHECK_INT(fish_chase(FISH, big_catch), k == 0);
    }
    CHECK_INT(fish_chase(FISH, NULL), FALSE);
}

TEST(a_bite_hooks_it_and_shakes_the_pad_by_its_class)
{
    static const char *const shakes[] = {"shake 3 10 2;", "shake 5 15 4;",
                                         "shake 7 15 6;"};
    int i;

    for (i = 0; i < 3; i++) {
        begin_with_lure(FISH_CHASE);
        BODY->scl.y = (Float)i;
        bites = TRUE;
        lure_motion.aim.y = 0x9000;
        MOTION->speed.x = 5.0F;
        step();
        CHECK_INT(BODY->mode, FISH_BITE);
        CHECK_INT(MOTION->aim.y, 0x1000);
        CHECK_INT(BODY->timer, 45);
        CHECK_INT(BODY->tick, ANIM_BITE);
        CHECK_INT(fishing_flags, FISHING_HOOKED);
        CHECK_FLOAT(MOTION->speed.x, 0.0F);
        CHECK_LOG(shakes[i]);
    }
}

TEST(biting_it_lets_go_unless_big_pulls)
{
    int steps;

    begin_with_lure(FISH_BITE);
    BODY->timer = 45;
    for (steps = 0; BODY->mode == FISH_BITE; steps++) {
        step();
        CHECK(steps < 100);
    }
    CHECK_INT(steps, 46);
    CHECK_INT(BODY->mode, FISH_RETURN);
    CHECK_LOG("");
    CHECK_FLOAT(BODY->pos.x, 7.0F); /* it stayed at the hook */
}

TEST(a_pull_starts_the_fight_far_or_close)
{
    static const struct {
        int stage;
        Float distance;
        int mode;
    } cases[] = {{STAGE_BEACH, 100.1F, FISH_FIGHT},
                 {STAGE_BEACH, 100.0F, FISH_CLOSE},
                 {STAGE_ICECAP, 50.0F, FISH_FIGHT},
                 {STAGE_TWINKLE, 50.0F, FISH_CLOSE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_with_lure(FISH_BITE);
        BODY->timer = 45;
        stage = STAGE_ACT(cases[i].stage, 0);
        reel_out = cases[i].distance;
        fishing_flags = FISHING_HOOKED | FISHING_PULL;
        fishing_fight_steps = 77;
        step();
        CHECK_INT(BODY->mode, cases[i].mode);
        CHECK_INT(fishing_fight_steps, 0);
        CHECK_LOG("sound 520;shake 5 15 4;fight;");
        CHECK_INT(BODY->tick, ANIM_HOOKED);
        CHECK_INT(fishing_flags & FISHING_KICK,
                  cases[i].mode == FISH_CLOSE ? FISHING_KICK : 0);
    }
    /* the smallest fight without a pull */
    begin_with_lure(FISH_BITE);
    BODY->timer = 45;
    BODY->scl.y = 0.0F;
    reel_out = 200.0F;
    step();
    CHECK_INT(BODY->mode, FISH_FIGHT);
    CHECK_LOG("sound 520;shake 3 10 2;fight;");
}

/* ---- the fight
 * ------------------------------------------------------------------ */

static const int fights[] = {FISH_BITE, FISH_FIGHT, FISH_FIGHT_BACK,
                             FISH_CLOSE};

TEST(on_the_hook_it_lands_or_gets_away)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin_with_lure(fights[i]);
        BODY->timer = 45;
        BODY->ang.x = 5;
        big_catch = FISH;
        fishing_flags = FISHING_HOOKED | FISHING_LANDED | FISHING_LOST;
        step(); /* landing comes first */
        CHECK_INT(BODY->mode, FISH_LANDED);
        CHECK_INT(BODY->ang.x, 0);
        CHECK_INT(BODY->ang.y, 0);
        CHECK_INT(BODY->ang.z, 0x4000);
        CHECK_INT(BODY->tick, ANIM_SWIM);
        begin_with_lure(fights[i]);
        BODY->timer = 45;
        big_catch = FISH;
        fishing_flags = FISHING_HOOKED | FISHING_LOST;
        step();
        CHECK_INT(BODY->mode, FISH_RETURN);
        CHECK_PTR(big_catch, NULL);
        begin_with_lure(fights[i]);
        BODY->timer = 45;
        fishing_flags = FISHING_HOOKED | FISHING_SNAPPED;
        step();
        CHECK_INT(BODY->mode, FISH_RETURN);
    }
}

TEST(a_pull_tires_it_twice_as_fast)
{
    int i;

    for (i = 1; i < 4; i++) {
        begin_with_lure(fights[i]);
        VARS->turn_steps = 50;
        step();
        CHECK_INT(fishing_fight_steps, 1);
        fishing_flags |= FISHING_PULL;
        step();
        CHECK_INT(fishing_fight_steps, 3);
    }
}

TEST(fighting_it_turns_to_its_aim_between_new_ones)
{
    begin_with_lure(FISH_FIGHT);
    VARS->turn_steps = 50;
    BODY->ang.y = 0x2000;
    MOTION->aim.y = 0x3000;
    step();
    CHECK_INT(BODY->ang.y, 0x2100);
    MOTION->aim.y = 0x100;
    step();
    CHECK_INT(BODY->ang.y, 0x2000);
    CHECK_INT(ahead_calls, 0);
    /* it goes the long way round */
    MOTION->aim.y = 0xffff;
    step();
    CHECK_INT(BODY->ang.y, 0x2100);
    BODY->ang.y = 0;
    MOTION->aim.y = 0;
    step();
    CHECK_INT(BODY->ang.y, 0xff00);
    fishing_flags |= FISHING_KICK;
    BODY->timer = 5;
    step();
    CHECK_INT(ahead_calls, 1);
}

static void new_aim(int mode, Float side, Float kick, Float weight, int fought)
{
    begin_with_lure(mode);
    VARS->turn_steps = 1;
    lure_motion.aim.y = 0x9000;
    MOTION->weight = weight;
    fishing_fight_steps = fought;
    rolls[0] = 0.5F;
    rolls[1] = side;
    rolls[2] = kick;
    roll = 0;
    step();
}

TEST(a_new_aim_lies_to_either_side_and_may_come_with_a_kick)
{
    new_aim(FISH_FIGHT, 0.49F, 0.21F, 600.0F, 0);
    CHECK_INT(VARS->turn_steps, 90);
    CHECK_INT(MOTION->aim.y, 0xc000);
    CHECK_INT(BODY->ang.y, 0x1000);
    CHECK_LOG("shake 1 15 5;");
    CHECK_INT(fishing_flags & FISHING_KICK, 0);
    new_aim(FISH_FIGHT, 0.5F, 0.19F, 600.0F, 0);
    CHECK_INT(MOTION->aim.y, 0x6000);
    CHECK_LOG("sound 321;shake 5 15 4;");
    CHECK_INT(fishing_flags & FISHING_KICK, FISHING_KICK);
    CHECK_INT(BODY->timer, 119);
    CHECK_INT(BODY->tick, ANIM_HOOKED);
}

TEST(a_kicks_chance_goes_by_its_weight_and_the_time_fought)
{
    static const struct {
        Float weight, kick;
        int fought;
        Bool kicks;
    } cases[] = {{1400.0F, 0.29F, 0, TRUE},   {1400.0F, 0.31F, 0, FALSE},
                 {200.0F, 0.14F, 0, TRUE},    {200.0F, 0.16F, 0, FALSE},
                 {1400.0F, 0.29F, 898, TRUE}, {1400.0F, 0.11F, 899, FALSE},
                 {1400.0F, 0.09F, 899, TRUE}, {600.0F, 0.0F, 899, FALSE}};
    static const int modes[] = {FISH_FIGHT, FISH_FIGHT_BACK};
    int i, k;

    for (k = 0; k < 2; k++) {
        for (i = 0; i < 8; i++) {
            new_aim(modes[k], 0.5F, cases[i].kick, cases[i].weight,
                    cases[i].fought);
            CHECK_INT(!!(fishing_flags & FISHING_KICK), cases[i].kicks);
            CHECK_INT(BODY->mode, FISH_FIGHT);
        }
    }
}

TEST(turned_back_it_stays_at_the_hook_then_fights_on)
{
    begin_with_lure(FISH_FIGHT_BACK);
    VARS->turn_steps = 3;
    BODY->ang.y = 0x2000;
    MOTION->aim.y = 0x4000;
    MOTION->speed.x = 5.0F;
    step();
    CHECK_INT(BODY->mode, FISH_FIGHT_BACK);
    CHECK_INT(BODY->ang.y, 0x2200);
    CHECK_FLOAT(BODY->pos.x, 7.0F);
    CHECK_FLOAT(BODY->pos.y, 8.0F);
    CHECK_FLOAT(BODY->pos.z, 9.0F);
    CHECK_FLOAT(MOTION->speed.x, 0.0F);
    CHECK_INT(sweeps, 0);
    MOTION->aim.y = 0;
    step();
    CHECK_INT(BODY->ang.y, 0x2000);
    /* its new aim is off the reverse of the lure's heading */
    new_aim(FISH_FIGHT_BACK, 0.49F, 0.9F, 600.0F, 0);
    CHECK_INT(MOTION->aim.y, 0x4000);
    CHECK_INT(BODY->ang.y, 0x1200);
    CHECK_LOG("shake 1 15 5;");
    new_aim(FISH_FIGHT_BACK, 0.5F, 0.1F, 600.0F, 0);
    CHECK_INT(MOTION->aim.y, 0xe000);
    CHECK_LOG("sound 321;shake 5 15 4;");
    CHECK_INT(BODY->timer, KICK_STEPS);
}

TEST(it_pulls_the_lure_along_its_heading)
{
    begin_with_lure(FISH_FIGHT);
    BODY->ang.y = 0x4000;
    BODY->timer = 2;
    VARS->turn_steps = 50;
    fish_pull(FISH);
    CHECK_NEAR(swept.x, 0.0F, 1e-4F);
    CHECK_NEAR(swept.y, -0.002F, 1e-6F);
    CHECK_NEAR(swept.z, 0.4F, 1e-4F);
    CHECK_NEAR(MOTION->speed.z, 0.2F, 1e-4F);
    CHECK_FLOAT(BODY->pos.x, 7.0F);
    CHECK_INT(BODY->timer, 1);
    /* a kick doubles it at even odds */
    fishing_flags = FISHING_KICK;
    roll_all(0.49F);
    fish_pull(FISH);
    CHECK_NEAR(MOTION->speed.z, 0.4F, 1e-4F);
    CHECK_INT(fishing_flags, FISHING_KICK);
    roll_all(0.5F);
    fish_pull(FISH); /* its time is up */
    CHECK_NEAR(MOTION->speed.z, 0.2F, 1e-4F);
    CHECK_INT(fishing_flags, 0);
    big_lure = NULL;
    sweeps = 0;
    fish_pull(FISH);
    CHECK_INT(sweeps, 0);
}

TEST(the_world_under_it_turns_it_back)
{
    begin_with_lure(FISH_FIGHT);
    VARS->turn_steps = 50;
    MOTION->aim.y = 0x9000;
    BODY->timer = 30;
    fishing_flags = FISHING_KICK;
    blocked = TRUE; /* a wall that doesn't lift it is no matter */
    fish_pull(FISH);
    CHECK_INT(BODY->mode, FISH_FIGHT);
    CHECK_INT(VARS->turn_steps, 50);
    lifts = TRUE;
    fish_pull(FISH);
    CHECK_INT(BODY->mode, FISH_FIGHT_BACK);
    CHECK_INT(VARS->turn_steps, 64);
    CHECK_INT(MOTION->aim.y, 0x1000);
    CHECK_INT(fishing_flags, 0);
    CHECK_FLOAT(MOTION->speed.y, 0.0F);
    BODY->mode = FISH_BITE; /* a biting one bites on */
    fish_pull(FISH);
    CHECK_INT(BODY->mode, FISH_BITE);
    blocked = FALSE;
    BODY->mode = FISH_FIGHT;
    fish_pull(FISH);
    CHECK_INT(BODY->mode, FISH_FIGHT);
}

TEST(close_to_big_it_turns_until_a_wall_or_its_line_is_out)
{
    static const struct {
        Float size, distance;
        Bool wall, leaves;
    } cases[] = {{0.0F, 130.0F, FALSE, FALSE}, {0.0F, 130.1F, FALSE, TRUE},
                 {1.0F, 160.0F, FALSE, FALSE}, {1.0F, 160.1F, FALSE, TRUE},
                 {2.0F, 190.0F, FALSE, FALSE}, {2.0F, 190.1F, FALSE, TRUE},
                 {2.0F, 50.0F, TRUE, TRUE}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_with_lure(FISH_CLOSE);
        BODY->ang.y = 0x100;
        MOTION->aim.y = 0;
        BODY->scl.y = cases[i].size;
        reel_out = cases[i].distance;
        blocked = cases[i].wall;
        step();
        CHECK_INT(BODY->mode, cases[i].leaves ? FISH_FIGHT : FISH_CLOSE);
        CHECK_INT(BODY->ang.y, 0);
        CHECK_NEAR(swept.x, -0.3F, 1e-4F);
        CHECK_FLOAT(BODY->pos.x, 7.0F);
    }
    begin_with_lure(FISH_CLOSE);
    BODY->ang.y = 0;
    MOTION->aim.y = 0x7fff; /* here it takes the short way */
    step();
    CHECK_INT(BODY->ang.y, 0x100);
    MOTION->aim.y = 0x9000;
    step();
    CHECK_INT(BODY->ang.y, 0);
}

/* ---- landed, or home
 * --------------------------------------------------------------- */

TEST(landed_it_lies_in_bigs_hand)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin_with_lure(FISH_LANDED);
        BODY->scl.y = (Float)i;
        BODY->ang.x = 77;
        BODY->ang.z = 77;
        hero.pos.x = 100.0F;
        hero.ang.y = 0x4000; /* his frame's x is the world's -z */
        big.weld_point0.x = 10.0F;
        big.weld_point0.y = 20.0F;
        big.weld_point0.z = 30.0F;
        big.consts.center_y = 5.0F;
        step();
        CHECK_NEAR(BODY->pos.x, 100.0F + 30.0F + (i == 2 ? 4.0F : 0.0F), 1e-3F);
        CHECK_NEAR(BODY->pos.y, 25.0F + (i == 1 ? 3.0F : 0.0F), 1e-3F);
        CHECK_NEAR(BODY->pos.z, -10.0F - (i == 0 ? 2.0F : 0.0F), 1e-3F);
        CHECK_INT(BODY->ang.z, i == 0 ? 0x4000 : 0);
        CHECK_INT(BODY->ang.x, 0);
        CHECK_INT(BODY->ang.y, i == 0 ? 0x1000 : 0);
        CHECK_INT(killed, 0);
        idle = TRUE;
        step();
        CHECK_INT(killed, 1);
    }
}

TEST(let_go_it_swims_home_and_turns_as_its_generator_does)
{
    int steps;

    begin_with_lure(FISH_RETURN);
    BODY->pos.x += 10.0F;
    BODY->ang.y = 0x7fff; /* home is at heading 0 */
    step();
    CHECK_INT(MOTION->aim.y & 0xffff, 0);
    CHECK_INT(BODY->ang.y, 0x7f7f);
    CHECK_FLOAT(BODY->pos.x, 20.0F); /* it turns first */
    for (steps = 0; BODY->mode == FISH_RETURN; steps++) {
        step();
        CHECK(steps < 1000);
    }
    CHECK_INT(BODY->mode, FISH_ARRIVE);
    CHECK_FLOAT(BODY->pos.x, 10.0F);
    CHECK_INT(MOTION->aim.y, 0x1000);
    BODY->ang.y = 0;
    for (steps = 0; BODY->mode == FISH_ARRIVE; steps++) {
        step();
        CHECK(steps < 1000);
    }
    /* it stops the step after its turn is done */
    CHECK_INT(steps, (0x1000 / HOME_TURN) + 1);
    CHECK_INT(BODY->mode, FISH_WANDER);
    CHECK_INT(BODY->ang.y, 0x1000);
    CHECK_FLOAT(MOTION->interest, 2.0F);
    CHECK_INT(killed, 0);
}

TEST(turning_home_from_the_other_side)
{
    begin_with_lure(FISH_RETURN);
    BODY->pos.x += 10.0F;
    BODY->ang.y = 0x8001;
    step();
    CHECK_INT(BODY->ang.y, 0x8081);
    begin_with_lure(FISH_ARRIVE);
    MOTION->aim.y = 0x1000;
    BODY->ang.y = 0x1000 + 80;
    step();
    CHECK_INT(BODY->mode, FISH_ARRIVE);
    begin_with_lure(FISH_ARRIVE);
    MOTION->aim.y = 0x1000;
    BODY->ang.y = 0x1000 + 79;
    step();
    CHECK_INT(BODY->mode, FISH_WANDER);
    begin_with_lure(FISH_ARRIVE);
    MOTION->aim.y = 0x1000;
    BODY->ang.y = 0x1000 - 0x80;
    step();
    CHECK_INT(BODY->mode, FISH_ARRIVE);
    CHECK_INT(BODY->ang.y, 0x1000);
}

TEST(a_fish_with_no_home_never_arrives)
{
    begin_with_lure(FISH_RETURN);
    EXTRA->generator = NULL;
    CHECK_INT(fish_return(FISH), FALSE);
    FISH->extra = NULL;
    CHECK_INT(fish_return(FISH), FALSE);
}

TEST(home_above_the_water_it_goes)
{
    begin_in(FISH_ARRIVE);
    big_catch = FISH;
    fishing_flags = FISHING_HOOKED | FISHING_LOST | FISHING_PULL;
    MOTION->surface = -5.0F;
    MOTION->interest = 0.5F;
    fish_rest(FISH);
    CHECK_INT(killed, 0);
    CHECK_PTR(big_catch, NULL);
    CHECK_INT(fishing_flags, FISHING_PULL);
    CHECK_FLOAT(MOTION->interest, 0.5F);
    MOTION->surface = -5.1F;
    fish_rest(FISH);
    CHECK_INT(killed, 1);
}

/* ---- its picture
 * ---------------------------------------------------------------------- */

TEST(its_motion_loops_by_half_frames)
{
    int i;

    begin_in(FISH_WANDER);
    fish_set_action(FISH, ANIM_BITE);
    for (i = 1; i < 8; i++) {
        fish_animate(FISH);
        CHECK_FLOAT(VARS->frame, 0.5F * (Float)i);
    }
    fish_animate(FISH);
    CHECK_FLOAT(VARS->frame, 0.0F);
    /* a defect of the game's: the loop was to start the swim again */
    CHECK_INT(BODY->tick, ANIM_BITE);
}

TEST(it_draws_with_its_own_texture_and_offset)
{
    begin_in(FISH_WANDER);
    BODY->scl.x = 2.0F;
    BODY->ang.y = 0x8000;
    fish_model_offsets[1].x = 3.0F;
    fish_draw(FISH);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0], VARS->action);
    CHECK_PTR(texture, &fish_sb_texlist);
    CHECK_NEAR(drawn_at.x, 16.0F, 1e-3F);
    CHECK_NEAR(drawn_at.y, -5.0F, 1e-3F);
    CHECK_NEAR(drawn_at.z, 20.0F, 1e-3F);
    in_view = FALSE;
    draws = 0;
    fish_draw(FISH);
    CHECK_INT(draws, 0);
}

TEST(one_kind_has_a_second_model)
{
    NJS_ACTION *const second[] = {&fish_an_ke_swim_action,
                                  &fish_an_ke_bite_action,
                                  &fish_an_ke_hooked_action};
    int i;

    begin_in(FISH_WANDER);
    VARS->kind = KIND_AN;
    for (i = 0; i < 3; i++) {
        fish_set_action(FISH, (Uint8)i);
        draws = 0;
        fish_draw(FISH);
        CHECK_INT(draws, 2);
        CHECK_PTR(drawn[1], second[i]);
        CHECK_PTR(texture, &fish_an_ke_texlist);
    }
}

/* ---- the generators
 * ------------------------------------------------------------------ */

static void begin_generator(void)
{
    begin_world();
    task_create(TASK_WORK, 1, fish_bass_step);
    HOME->mode = GENERATOR_WAIT;
    hero.pos = HOME->pos;
    roll_all(0.0F);
}

TEST(a_generator_makes_a_fish_only_as_it_may)
{
    int k;

    /* k: 0 makes one, then one thing amiss at a time */
    for (k = 0; k < 10; k++) {
        begin_generator();
        fishing_fish_count = k == 1 ? 5 : 4;
        hero.pos.x += k == 2 ? 401.0F : 399.0F;
        fishing_flags = k == 3 ? FISHING_HOOKED : FISHING_CAMERA;
        rolls[0] = k == 4 ? 0.31F : 0.29F;
        no_tasks = k == 5;
        no_memory = k == 6;
        if (k >= 7) { /* Hot Shelter holds some till it is ready */
            stage = STAGE_ACT(STAGE_SHELTER, 0);
        }
        HOME->scl.y = k == 7 || k == 8 ? 1.0F : 0.0F;
        fishing_shelter_ready = k == 8;
        GENERATOR->step(GENERATOR);
        CHECK_INT(HOME->mode,
                  k == 0 || k >= 8 ? GENERATOR_SWIMMING : GENERATOR_WAIT);
        CHECK_INT(fishing_fish_count, k == 0 || k >= 8 ? 5 : k == 1 ? 5 : 4);
        CHECK_INT(killed, k == 6); /* with no record, no fish */
    }
}

TEST(its_fish_gone_it_waits_again)
{
    begin();
    CHECK_INT(fishing_fish_count, 1);
    GENERATOR->step(GENERATOR);
    CHECK_INT(HOME->mode, GENERATOR_SWIMMING);
    FISH->destructor(FISH);
    CHECK_INT(fishing_fish_count, 0);
    CHECK_PTR(GENERATOR_VARS(HOME)->fish, NULL);
    GENERATOR->step(GENERATOR);
    CHECK_INT(HOME->mode, GENERATOR_WAIT);
    FISH->extra = NULL; /* one never given to a generator */
    FISH->destructor(FISH);
    CHECK_INT(fishing_fish_count, 0);
    GENERATOR->destructor(GENERATOR);
}

TEST(its_fish_landed_it_rests_five_minutes)
{
    int i;

    begin();
    big_catch = FISH;
    fishing_flags = FISHING_LANDED;
    GENERATOR->step(GENERATOR);
    CHECK_INT(HOME->mode, GENERATOR_SWIMMING);
    fishing_flags = FISHING_HOOKED | FISHING_LANDED;
    big_catch = &boss;
    GENERATOR->step(GENERATOR);
    CHECK_INT(HOME->mode, GENERATOR_SWIMMING);
    big_catch = FISH;
    GENERATOR->step(GENERATOR);
    CHECK_INT(HOME->mode, GENERATOR_REST);
    for (i = 1; i < 18000; i++) {
        GENERATOR->step(GENERATOR);
    }
    CHECK_INT(HOME->mode, GENERATOR_REST);
    GENERATOR->step(GENERATOR);
    CHECK_INT(HOME->mode, GENERATOR_WAIT);
}

TEST(its_scales_pass_on_the_kind_and_the_size)
{
    begin_generator();
    HOME->scl.x = 3.0F;
    HOME->scl.z = 1.0F;
    GENERATOR->step(GENERATOR);
    CHECK_INT(VARS->kind, 4);
    CHECK_FLOAT(BODY->scl.z, 1.0F);
    CHECK_INT(HOME->mode, GENERATOR_SWIMMING);
}
