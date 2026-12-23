/* modules/b_chaos6/bomb.c: a bomb from its drop to its spray, struck and
 * thrown, and the frost, ice, sparks and ring that go with it */
#include "check.h"

#include <ninja.h>

#include "b_chaos6/bomb.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define DECK 752.0F
#define RECORD(i) ((struct bomb *)children[i].task.extra)

static struct task_work camera_body;
struct task_work *camera_work = &camera_body;

static NJS_MATRIX stack[16];
static struct task_work hero, body;
static struct task_motion hero_motion;
static struct player record;
static struct chaos_form form;
static NJS_MOTION walk, open, spray, close, tumble;
static Bool paused, pulled;
static Uint32 carried_flags;
static int modes, frozen, blasts, puffs, sparks, destroyed, carries, kinds,
    glows, frosts, flags_set, shadows;
static int sounds[5];
static Float alpha, floor_y;
static NJS_POINT3 blast_at, spark_at, glow_at, action_at, action_x, frost_at,
    frost_x;
static NJS_VECTOR puff_speed, thrown;
static NJS_ACTION *action_drawn;

Bool chaos6_bombs_paused(void)
{
    return paused;
}

Bool chaos6_inhale_pull(struct task_work *work)
{
    CHECK(work != NULL);
    return pulled;
}

void chaos6_set_mode(int mode)
{
    CHECK_INT(mode, BOSS_FROZEN);
    modes++;
}

void chaos6_snow_create_from(struct dust_params *params)
{
    CHECK_FLOAT(params->scale, 1.5F);
    puff_speed = params->speed;
    puffs++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 0.35F);
    blast_at = *pos;
    blasts++;
}

void lightning_create(NJS_POINT3 *pos, Float size)
{
    CHECK_FLOAT(size, 0.7F);
    spark_at = *pos;
    sparks++;
}

Bool carry_set_kind(struct task_work *work, struct task_motion *motion,
                    enum carry_kind kind)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_PTR(motion, &children[0].motion);
    CHECK_INT(kind, CARRY_KIND_SMALL);
    kinds++;
    return TRUE;
}

void carry_step_small(struct task *task)
{
    task->work->flags = (Uint16)carried_flags;
    carries++;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    CHECK_FLOAT(y, 742.0F);
    CHECK(x == x && z == z);
    slope->x = 0x4000;
    return floor_y;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    CHECK_INT(mode, PLAYER_MODE_FREEZE);
    frozen++;
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    thrown.x = x;
    thrown.y = y;
    thrown.z = z;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 6);
    CHECK_INT(freq, 30);
    CHECK_INT(time, 0);
}

/* sounds[0] counts blows, and the others the four from SE_BOMB_SPRAY */
int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority, 0);
    if (se == 25) {
        CHECK_INT(volume, 0);
        sounds[0]++;
    } else {
        CHECK_INT(se, 400);
        CHECK_INT(volume, 127);
        sounds[4]++;
    }
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    (void)id;
    CHECK(se == 397 || se == 398);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK(x == x && y == y && z == z);
    CHECK_INT(updates, se == 397 ? 6 : 10);
    sounds[se - 396]++;
    return 0;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 1, step);

    if (task != NULL) {
        task->parent = parent;
    }
    return task;
}

void task_step_children(struct task *task)
{
    CHECK(task != NULL);
}

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_FLOAT(scale, 0.7F);
    shadows++;
    return 0.0F;
}

void njFogDisable(void)
{
}

void njFogEnable(void)
{
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(r, a);
    CHECK_FLOAT(g, a);
    CHECK_FLOAT(b, a);
    alpha = a;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_FLOAT(frame, RECORD(0)->frame);
    action_drawn = action;
    action_at = placed(0.0F, 0.0F, 0.0F);
    action_x = placed(1.0F, 0.0F, 0.0F);
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_INT((int)n, 0);
    CHECK((attr & NJD_SPRITE_ALPHA) != 0);
    if (sprite == &bomb_glow) {
        CHECK_INT(bomb_glow_frame.texid, 15);
        CHECK_FLOAT(alpha, 0.15F);
        glow_at = placed(0.0F, 0.0F, 0.0F);
        glows++;
    } else {
        CHECK_PTR(sprite, &frost_sprite);
        frost_at = placed(0.0F, 0.0F, 0.0F);
        frost_x = placed(0.0F, 0.0F, 1.0F);
        frosts++;
    }
}

static void begin_world(void)
{
    int i;

    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&record, 0, sizeof record);
    memset(&body, 0, sizeof body);
    memset(&camera_body, 0, sizeof camera_body);
    walk.nbFrame = 11;
    open.nbFrame = 21;
    spray.nbFrame = 31;
    close.nbFrame = 11;
    tumble.nbFrame = 5;
    bomb_walk_action.motion = &walk;
    bomb_open_action.motion = &open;
    bomb_spray_action.motion = &spray;
    bomb_close_action.motion = &close;
    bomb_tumble_action.motion = &tumble;
    hero.pos.x = 1000.0F;
    hero.pos.y = DECK;
    hero_motion.record = &record;
    player_work[0] = &hero;
    player_motion[0] = &hero_motion;
    memset(&form, 0, sizeof form);
    chaos_params = &form;
    body.mode = BOSS_CHASE;
    body.pos.x = -5000.0F;
    boss_work = &body;
    memset(&boss_points[0], 0, sizeof boss_points[0]);
    boss_points[0].pos.x = -5000.0F;
    boss_points[0].pos.y = 800.0F;
    paused = pulled = FALSE;
    chaos6_landed = FALSE;
    chaos6_bomb_count = 0;
    edit_mode = 0;
    carried_flags = 0;
    floor_y = 750.0F;
    modes = frozen = blasts = puffs = sparks = destroyed = carries = kinds =
        glows = frosts = flags_set = shadows = 0;
    for (i = 0; i < 5; i++) {
        sounds[i] = 0;
    }
}

/* a bomb Eggman drops at (200, y, 0) has taken its first step */
static void begin(Float y)
{
    begin_world();
    task_create(TASK_WORK | TASK_MOTION, 1, chaos6_bomb_step);
    CHILD(0)->pos.x = 200.0F;
    CHILD(0)->pos.y = y;
    BOMB_VARS(CHILD(0))->slot[0] = -1;
    STEP_CHILD(0);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- the drop and the walk ---------------------------------------------- */

TEST(it_hops_and_drops_to_the_deck)
{
    int count = 0;

    begin(774.0F);
    CHECK_INT(chaos6_bomb_count, 1);
    CHECK_INT(children[0].collision.kind, COLLISION_ENEMY);
    CHECK((children[0].shapes[0].flags & SHAPE_OFF) != 0);
    CHECK((children[0].shapes[1].flags & SHAPE_OFF) != 0);
    CHECK((children[0].shapes[2].flags & SHAPE_OFF) == 0);
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 777.0F);
    step(1);
    CHECK_NEAR(CHILD(0)->pos.y, 779.8F, 1e-3F);
    while (CHILD(0)->mode == BOMB_DROP) {
        step(1);
        CHECK(++count < 100);
    }
    CHECK_FLOAT(CHILD(0)->pos.y, DECK);
    CHECK_FLOAT(children[0].motion.speed.y, 0.0F);
    CHECK_INT(CHILD(0)->mode, BOMB_AIM);
    CHECK_NEAR((Float)count, 34.7F, 1.0F);
    CHECK_INT(registered, count + 1);
    CHECK_INT(shadows, count + 2);
}

/* on the deck at (200, 0), about to aim */
static void begin_on_deck(void)
{
    begin(DECK);
    children[0].motion.speed.y = 0.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_AIM);
}

TEST(it_walks_a_little_left_of_the_player)
{
    static const struct {
        Float luck, degrees, speed;
        int steps;
    } cases[] = {{0.0F, -20.0F, 0.8F, 60}, {0.5F, -15.0F, 1.04F, 120}};
    int i;

    for (i = 0; i < 2; i++) {
        Angle ang = (Angle)(cases[i].degrees * 182.0444F);

        begin_on_deck();
        roll_all(cases[i].luck);
        step(1);
        CHECK_INT(CHILD(0)->mode, BOMB_WALK);
        CHECK_AT(CHILD(0)->pos, 200.0F + (cases[i].speed * njCos(ang)), DECK,
                 cases[i].speed * njSin(ang));
        CHECK_INT(BOMB_VARS(CHILD(0))->steps, cases[i].steps - 1);
        hero.pos.x = -1000.0F; /* it keeps on until it aims again */
        step(cases[i].steps - 2);
        CHECK_INT(CHILD(0)->mode, BOMB_WALK);
        step(1);
        CHECK_INT(CHILD(0)->mode, BOMB_AIM);
        CHECK_NEAR(CHILD(0)->pos.x,
                   200.0F +
                       (cases[i].speed * (Float)cases[i].steps * njCos(ang)),
                   0.1F);
        step(1);
        CHECK(children[0].motion.speed.x < 0.0F);
    }
}

TEST(a_busy_boss_sends_it_away)
{
    begin_on_deck();
    paused = TRUE;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_WAIT);
    paused = FALSE;
    step(180);
    CHECK_INT(CHILD(0)->mode, BOMB_WAIT);
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_LEAVE);
    step(1);
    CHECK_NEAR(CHILD(0)->pos.y, 752.8F, 1e-3F);
    step(613);
    CHECK_INT(killed, 0);
    step(2);
    CHECK_INT(killed, 1);
}

TEST(a_held_bomb_drops_once_he_fights)
{
    begin(800.0F);
    CHILD(0)->mode = BOMB_HOLD;
    paused = TRUE;
    step(5);
    CHECK_FLOAT(CHILD(0)->pos.y, 800.0F);
    paused = FALSE;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_DROP);
}

TEST(it_ends_with_the_editor_or_far_below)
{
    begin(800.0F);
    edit_mode = 1;
    step(1);
    CHECK_INT(killed, 1);
    CHECK_FLOAT(CHILD(0)->pos.y, 800.0F);
    begin(800.0F);
    CHILD(0)->mode = BOMB_STILL;
    CHILD(0)->pos.y = 600.1F;
    step(1);
    CHECK_INT(killed, 0);
    CHILD(0)->pos.y = 600.0F;
    step(1);
    CHECK_INT(killed, 1);
}

TEST(it_is_a_target_for_empty_hands)
{
    begin(800.0F);
    step(1);
    CHECK((children[0].collision.flags & COLLISION_TARGET) != 0);
    hero.flags = PLAYER_HOLDING;
    step(1);
    CHECK((children[0].collision.flags & COLLISION_TARGET) == 0);
}

TEST(its_count_and_slot_empty_with_it)
{
    begin(800.0F);
    chaos6_bomb_count = 2;
    bomb_ring_slots[3] = &children[0].task;
    children[0].task.destructor(&children[0].task);
    CHECK_PTR(bomb_ring_slots[3], &children[0].task);
    CHECK_INT(chaos6_bomb_count, 1);
    BOMB_VARS(CHILD(0))->slot[0] = 3;
    children[0].task.destructor(&children[0].task);
    CHECK_PTR(bomb_ring_slots[3], NULL);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(chaos6_bomb_count, 0);
}

TEST(it_draws_a_glow_toward_the_camera)
{
    begin(800.0F);
    CHILD(0)->ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_PTR(action_drawn, &bomb_walk_action);
    CHECK_AT(action_at, 200.0F, 803.75F, 0.0F);
    CHECK_AT(action_x, 200.0F, 803.75F, -1.5F);
    CHECK_AT(glow_at, 200.0F, 803.75F, 5.0F);
    camera_body.ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_AT(glow_at, 205.0F, 803.75F, 0.0F);
}

/* ---- the spray ---------------------------------------------------------- */

TEST(near_the_player_and_off_center_it_rises)
{
    static const struct {
        Float x, y, away;
        Bool rises;
    } cases[] = {{200.0F, DECK, 29.9F, TRUE},
                 {200.0F, DECK, 30.1F, FALSE},
                 {200.0F, DECK + 0.1F, 10.0F, FALSE},
                 {90.0F, DECK, 10.0F, FALSE},
                 {-90.1F, DECK, 10.0F, TRUE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(cases[i].y);
        CHILD(0)->mode = BOMB_STILL;
        CHILD(0)->pos.x = cases[i].x;
        hero.pos.x = cases[i].x;
        hero.pos.y = 5000.0F; /* his height doesn't count */
        hero.pos.z = cases[i].away;
        step(1);
        CHECK_INT(CHILD(0)->mode, cases[i].rises ? BOMB_RISE : BOMB_STILL);
        CHECK_INT(RECORD(0)->next,
                  cases[i].rises ? BOMB_OPEN_ACTION : BOMB_WALK_ACTION);
    }
}

/* it has risen by the player, who then steps away, and it sprays */
static void begin_spraying(void)
{
    int count = 0;

    begin(DECK);
    CHILD(0)->mode = BOMB_STILL;
    hero.pos.x = 200.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_RISE);
    hero.pos.x = 1000.0F;
    step(1);
    CHECK_NEAR(CHILD(0)->pos.y, DECK + 0.2F, 1e-3F);
    while (CHILD(0)->mode == BOMB_RISE) {
        step(1);
        CHECK(++count < 200);
    }
    CHECK_NEAR(CHILD(0)->pos.y, 769.0F, 0.3F);
    CHECK_INT(RECORD(0)->action, BOMB_SPRAY_ACTION);
    CHECK_INT(CHILD(0)->mode, BOMB_SPRAY);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == chaos6_ice_step);
    CHECK_FLOAT(CHILD(1)->pos.x, 200.0F);
}

TEST(it_waits_up_high_until_it_has_opened)
{
    begin(DECK);
    CHILD(0)->mode = BOMB_RISE;
    CHILD(0)->pos.y = 769.0F;
    RECORD(0)->next = BOMB_OPEN_ACTION;
    step(9 + 20);
    CHECK_INT(CHILD(0)->mode, BOMB_RISE);
    CHECK_PTR(action_drawn, &bomb_open_action);
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_RISE);
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_SPRAY);
    CHECK_FLOAT(CHILD(0)->pos.y, 769.0F);
}

/* its frosts look for the floor 10 below it */
static void level_off(void)
{
    CHILD(0)->pos.y = DECK;
}

TEST(a_spray_lasts_91_steps)
{
    begin_spraying();
    level_off();
    step(90);
    CHECK_INT(CHILD(0)->mode, BOMB_SPRAY);
    CHECK_INT(puffs, 22);
    CHECK_INT(sounds[1], 90);
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_AIM);
    CHECK_INT(puffs, 23);
    CHECK_INT(made, 2 + 23);
    CHECK_INT(RECORD(0)->next, BOMB_CLOSE_ACTION);
    CHECK_INT(frozen, 0);
    begin_spraying();
    level_off();
    BOMB_VARS(CHILD(0))->slot[0] = 2;
    step(91);
    CHECK_INT(CHILD(0)->mode, BOMB_LEAVE);
}

TEST(its_frosts_lie_ever_farther)
{
    begin_spraying();
    level_off();
    step(3); /* the 90th left and the 89th make none */
    CHECK_INT(made, 3);
    CHECK_AT(CHILD(2)->pos, 200.0F, 751.0F, 0.0F);
    rolls[3] = 0.0F;
    roll_all(0.25F);
    step(4);
    CHECK_INT(made, 4);
    CHECK_AT(CHILD(3)->pos, 200.0F, 751.0F, 16.0F / 9.0F);
    step(4);
    CHECK_AT(CHILD(4)->pos, 200.0F, 751.0F, 32.0F / 9.0F);
    CHECK_FLOAT(puff_speed.y, -0.75F);
    CHECK_NEAR(puff_speed.x, -0.075F, 1e-5F);
    no_tasks = TRUE;
    step(4);
    CHECK_INT(made, 5);
    CHECK_INT(puffs, 4);
}

TEST(late_in_the_spray_it_freezes_the_player)
{
    static const struct {
        Float x, y;
        Bool freezes;
    } cases[] = {{3.4F, 7.4F, TRUE}, {3.5F, 0.0F, FALSE}, {0.0F, 7.5F, FALSE}};
    int i;

    for (i = 0; i < 3; i++) {
        begin_spraying();
        level_off();
        hero.pos.x = 200.0F + cases[i].x;
        hero.pos.y = DECK + cases[i].y;
        step(41);
        CHECK_INT(frozen, 0);
        CHECK_INT(RECORD(0)->spray, 49);
        step(1);
        CHECK_INT(frozen, cases[i].freezes);
        CHECK_INT(CHILD(0)->mode, cases[i].freezes ? BOMB_WAIT : BOMB_SPRAY);
    }
}

/* ---- struck ------------------------------------------------------------- */

static void begin_struck(void)
{
    begin(800.0F);
    CHILD(0)->mode = BOMB_WALK;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    hero_motion.speed.x = 10.0F;
    hero_motion.speed.y = -5.0F;
    hero_motion.speed.z = 2.0F;
    children[0].motion.accel.x = 9.0F;
    step(1);
}

TEST(a_blow_sends_it_flying)
{
    begin_struck();
    CHECK_INT(CHILD(0)->mode, BOMB_STRUCK);
    CHECK_AT(children[0].motion.speed, 3.0F, 0.0F, 0.6F);
    CHECK_FLOAT(children[0].motion.accel.x, 0.0F);
    CHECK_INT(kinds, 1);
    CHECK_INT(children[0].collision.kind, COLLISION_OBJECT_MUTUAL);
    CHECK((children[0].collision.flags & COLLISION_TARGET) == 0);
    CHECK((children[0].shapes[0].flags & SHAPE_OFF) == 0);
    CHECK((children[0].shapes[1].flags & SHAPE_OFF) == 0);
    CHECK((children[0].shapes[2].flags & SHAPE_OFF) != 0);
    CHECK_AT(thrown, 0.0F, 2.0F, 0.0F);
    CHECK_INT(sounds[0], 1);
    CHECK_INT(made, 2);
    CHECK_PTR(children[1].task.parent, &children[0].task);
    glows = 0;
    step(10);
    CHECK_INT(glows, 0);
    CHECK_INT(carries, 10);
    CHECK_PTR(action_drawn, &bomb_tumble_action);
}

TEST(a_held_or_still_bomb_takes_no_blow)
{
    begin(800.0F);
    CHILD(0)->mode = BOMB_HOLD;
    paused = TRUE;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_HOLD);
    CHILD(0)->mode = BOMB_LEAVE;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_STRUCK);
}

TEST(it_stops_tumbling_as_it_lands)
{
    Float frame;

    begin_struck();
    step(2);
    CHECK_INT(RECORD(0)->age, 2);
    carried_flags = CARRY_GROUND;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_STRUCK);
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_LANDED);
    CHECK_INT(RECORD(0)->age, 0);
    frame = RECORD(0)->frame;
    step(3);
    CHECK_FLOAT(RECORD(0)->frame, frame);
}

static void begin_landed(void)
{
    begin_struck();
    carried_flags = CARRY_GROUND;
    step(2);
    CHECK_INT(CHILD(0)->mode, BOMB_LANDED);
}

static void check_blast(Float x)
{
    CHECK_INT(CHILD(0)->mode, BOMB_BLAST);
    CHECK_INT(blasts, 0);
    step(1);
    CHECK_INT(blasts, 1);
    CHECK_INT(sounds[4], 1);
    CHECK_INT(killed, 1);
    CHECK_FLOAT(blast_at.x, x);
}

TEST(his_breath_draws_it_in_and_freezes_him)
{
    begin_landed();
    pulled = TRUE;
    step(1);
    CHECK_INT(modes, 1);
    check_blast(-5000.0F);
}

TEST(on_the_deck_his_landing_blows_it_up)
{
    begin_landed();
    chaos6_landed = TRUE;
    carried_flags = 0;
    CHILD(0)->flags = 0; /* in flight it doesn't */
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_LANDED);
    CHILD(0)->flags = CARRY_GROUND;
    step(1);
    check_blast(200.0F);
    CHECK_INT(modes, 0);
}

TEST(chasing_near_the_player_he_blows_it_up)
{
    begin_landed();
    hero.pos.x = -5000.0F + 30.1F;
    hero.pos.y = 0.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_LANDED);
    hero.pos.x -= 1.0F;
    body.mode = BOSS_STRIKE;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_LANDED);
    body.mode = BOSS_CHASE;
    step(1);
    check_blast(200.0F);
}

TEST(near_him_it_blows_up_unless_he_is_frozen)
{
    begin_struck();
    body.pos = CHILD(0)->pos;
    body.pos.x += 29.9F;
    body.mode = BOSS_FROZEN;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_STRUCK);
    body.mode = BOSS_LEAP;
    body.pos.x += 0.2F;
    step(1);
    CHECK_INT(CHILD(0)->mode, BOMB_STRUCK);
    body.pos.x -= 0.2F;
    step(1);
    check_blast(200.0F);
}

TEST(thrown_in_his_mouth_it_freezes_him)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin_struck();
        boss_points[0].pos = CHILD(0)->pos;
        boss_points[0].pos.x += i == 3 ? 25.1F : 24.9F;
        carried_flags = i == 1 ? CARRY_HELD : i == 2 ? CARRY_GROUND : 0;
        CHILD(0)->flags = (Uint16)carried_flags;
        step(1);
        CHECK_INT(modes, i == 0);
    }
    begin_struck();
    boss_points[0].pos = CHILD(0)->pos;
    boss_points[0].pos.x += 24.9F;
    body.mode = BOSS_STRIKE; /* only as he chases */
    step(1);
    CHECK_INT(modes, 0);
    body.mode = BOSS_CHASE;
    step(1);
    CHECK_INT(modes, 1);
    check_blast(224.9F);
}

TEST(held_it_turns_with_the_player)
{
    begin_struck();
    CHILD(0)->flags = CARRY_HELD;
    hero.ang.y = 0x1000;
    step(1);
    CHECK_INT((Uint16)CHILD(0)->ang.y, 0x3000);
    CHILD(0)->pos.y = 600.0F;
    step(1);
    CHECK_INT(killed, 1);
}

TEST(on_the_deck_it_keeps_in_the_arena)
{
    begin_landed();
    form.center.x = 50.0F;
    form.center.z = 10.0F;
    CHILD(0)->pos.x = 50.0F + 300.0F;
    CHILD(0)->pos.z = 10.0F + 400.0F;
    step(1);
    CHECK_NEAR(CHILD(0)->pos.x, 50.0F + 135.0F, 0.05F);
    CHECK_NEAR(CHILD(0)->pos.z, 10.0F + 180.0F, 0.05F);
    CHILD(0)->pos.x = 50.0F - 224.0F;
    CHILD(0)->pos.z = 10.0F;
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.x, -174.0F);
}

/* ---- sparks, frosts and ice --------------------------------------------- */

TEST(sparks_play_about_it_for_60_steps)
{
    int i;

    begin_struck();
    STEP_CHILD(1);
    CHECK_AT(spark_at, 204.0F, 804.0F, 4.0F);
    roll = 0;
    rolls[0] = 0.5F;
    rolls[1] = 0.75F;
    STEP_CHILD(1);
    CHECK_AT(spark_at, 200.0F, 802.0F - 4.0F, 4.0F);
    children[0].task.work = NULL;
    STEP_CHILD(1);
    children[1].task.parent = NULL;
    STEP_CHILD(1);
    CHECK_INT(sparks, 2);
    for (i = 4; i < 60; i++) {
        STEP_CHILD(1);
    }
    CHECK_INT(destroyed, 0);
    STEP_CHILD(1);
    CHECK_INT(destroyed, 1);
}

TEST(a_frost_fades_in_lies_and_fades_out)
{
    NJS_POINT3 center = {10.0F, DECK, 30.0F};
    int count;

    begin_world();
    chaos6_frost_create(&center, 0);
    STEP_CHILD(0);
    CHECK_NEAR(alpha, 0.0125F, 1e-6F);
    CHECK_AT(frost_at, 10.0F, 751.0F, 30.0F);
    /* a quarter turn, then the floor's own */
    CHECK_AT(frost_x, 10.0F, 751.0F, 29.0F);
    for (count = 1; CHILD(0)->mode == FROST_IN; count++) {
        STEP_CHILD(0);
    }
    CHECK_NEAR((Float)count, 60.0F, 2.0F);
    CHECK_INT(sounds[2], count);
    for (count = 0; CHILD(0)->mode == FROST_HOLD; count++) {
        STEP_CHILD(0);
    }
    CHECK_INT(count, 600);
    CHECK_NEAR(alpha, 0.75F, 0.0126F);
    frosts = 0;
    for (count = 0; destroyed == 0; count++) {
        STEP_CHILD(0);
    }
    CHECK_NEAR((Float)count, 60.0F, 2.0F);
    CHECK_INT(frosts, count - 1);
}

TEST(the_ice_takes_his_grip_for_600_steps)
{
    int i;

    begin_world();
    task_create(TASK_WORK, 0, chaos6_ice_step);
    hero.pos.x = 4.0F;
    hero.pos.z = 2.0F;
    STEP_CHILD(0);
    CHECK_INT((int)record.ground_flags, 0);
    hero.flags = PLAYER_ON_LAND;
    STEP_CHILD(0);
    CHECK_INT((int)record.ground_flags, (int)WORLD_GRIP_LEAST);
    record.ground_flags = 0;
    hero.pos.z = 2.1F;
    STEP_CHILD(0);
    CHECK_INT((int)record.ground_flags, 0);
    for (i = 3; i < 600; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(destroyed, 0);
    hero.pos.z = 0.0F;
    STEP_CHILD(0);
    CHECK_INT(destroyed, 1);
    CHECK_INT((int)record.ground_flags, 0);
}

/* ---- the ring ----------------------------------------------------------- */

static void begin_ring(void)
{
    begin_world();
    body.pos.x = 100.0F;
    body.pos.z = 300.0F;
    bomb_ring_slots[0] = &children[9].task; /* the last fight's */
    task_create(TASK_WORK, 1, chaos6_bomb_ring_step);
}

TEST(six_bombs_circle_him)
{
    int i;

    begin_ring();
    paused = TRUE;
    STEP_CHILD(0);
    CHECK_INT(made, 1);
    paused = FALSE;
    STEP_CHILD(0);
    CHECK_INT(made, 7);
    for (i = 0; i < 6; i++) {
        Angle ang = 48 + (i * 10922);

        CHECK_INT(BOMB_VARS(CHILD(1 + i))->slot[0], i);
        CHECK_AT(CHILD(1 + i)->pos, 100.0F + (125.0F * njCos(ang)), 1244.0F,
                 300.0F + (125.0F * njSin(ang)));
    }
    STEP_CHILD(0);
    CHECK_INT(made, 7);
}

TEST(an_empty_slot_fills_again)
{
    begin_ring();
    STEP_CHILD(0);
    CHECK_INT(made, 7);
    bomb_ring_slots[4] = NULL;
    no_tasks = TRUE;
    STEP_CHILD(0);
    CHECK_PTR(bomb_ring_slots[4], NULL);
    no_tasks = FALSE;
    paused = TRUE;
    STEP_CHILD(0);
    CHECK_INT(made, 7);
    paused = FALSE;
    STEP_CHILD(0);
    CHECK_INT(made, 8);
    CHECK_INT(BOMB_VARS(CHILD(7))->slot[0], 4);
    CHECK_PTR(bomb_ring_slots[4], &children[7].task);
}

TEST(a_rings_bomb_keeps_to_its_slot)
{
    begin(DECK);
    CHILD(0)->mode = BOMB_WALK;
    BOMB_VARS(CHILD(0))->slot[0] = 2;
    BOMB_VARS(CHILD(0))->steps = 1;
    bomb_ring_points[2].x = 7.0F;
    bomb_ring_points[2].y = 8.0F;
    bomb_ring_points[2].z = 9.0F;
    step(3);
    CHECK_AT(CHILD(0)->pos, 7.0F, DECK, 9.0F);
    CHECK_INT(CHILD(0)->mode, BOMB_WALK);
}
