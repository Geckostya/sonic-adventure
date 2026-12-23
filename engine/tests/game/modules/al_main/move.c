/* modules/al_main/move.c: how a Chao makes for its target */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/move.c"
#undef rand

#include "pet.h"

static int turns, places, ripples, flaps;
static NJS_POINT3 ripple_at;
static NJS_OBJECT eyes[2];
static NJS_MODEL eye_models[2];
static NJS_MATERIAL eye_mats[2];
static struct alife_entry entry;

Angle alife_turn_to_target(struct task_work *work, struct alife_chao *chao)
{
    turns++;
    return 0;
}

Float alife_target_distance2(struct task_work *work, struct alife_chao *chao)
{
    Float x = chao->target.x - work->pos.x, y = chao->target.y - work->pos.y,
          z = chao->target.z - work->pos.z;

    return (x * x) + (y * y) + (z * z);
}

void alife_go_to_place(struct task_work *work, struct alife_chao *chao)
{
    places++;
}

Bool status_require_minimal(struct alife_chao *chao, int kind)
{
    CHECK_INT(kind, 2);
    minimal_asked++;
    return !untaught;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, SE_FLY);
    CHECK_INT(updates, 4);
    flaps++;
    return 0;
}

void ripple_create(NJS_POINT3 *pos, NJS_VECTOR *growth, Float size)
{
    ripple_at = *pos;
    CHECK_VEC(*growth, 0.02F, 0.0F, 0.6F, 0.0F);
    CHECK_FLOAT(size, 0.5F);
    ripples++;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return way > step ? from + step : way < -step ? from - step : to;
}

/* a grown, well Chao with a far target, making move */
static void begin(int move)
{
    int i;

    pet_begin();
    memset(&pet.speed, 0, sizeof pet.speed);
    memset(&pet.accel, 0, sizeof pet.accel);
    memset(&pet_record.skills, 0, sizeof pet_record.skills);
    memset(&pet.motion, 0, sizeof pet.motion);
    memset(&entry, 0, sizeof entry);
    pet_unit.task.extra = &entry;
    entry.task = &pet_unit.task;
    for (i = 0; i < 2; i++) {
        eyes[i].model = &eye_models[i];
        eye_models[i].mats = &eye_mats[i];
        eye_mats[i].attr_texId = 77;
    }
    pet.shape.objects[NODE_EYE_0] = &eyes[0];
    pet.shape.objects[NODE_EYE_1] = &eyes[1];
    pet_record.hp = 500;
    pet_record.life = 100;
    pet_record.growth = 0.5F;
    pet.terrain.flags = 0;
    pet.terrain.water_level = -1000.0F;
    pet.flags = 0;
    PET->flags = 0;
    PET->submode = 0;
    PET->timer = 0;
    PET->ang.y = 0;
    pet.spin = 0;
    pet.bob_phase = 0;
    pet.mode_timer = 0;
    pet.move = move;
    place(&pet.target, 1000.0F, 2.0F, 3.0F);
    turns = places = ripples = flaps = minimal_asked = 0;
    untaught = FALSE;
    DICE(0.5);
}

static void step(void)
{
    move_step(PET, &pet);
}

#define MOTION_IS(number)                                                      \
    do {                                                                       \
        CHECK_INT(pet.motion.flags & MOTION_NEW, MOTION_NEW);                  \
        CHECK_INT(pet.motion.id, number);                                      \
    } while (0)

static void walk_as(int run, double odds, int motion)
{
    pet_record.skills.run = run;
    PET->submode = 0;
    pet.motion.flags = 0;
    DICE(odds);
    step();
    MOTION_IS(motion);
    CHECK_INT(PET->submode, 1);
}

TEST(a_walk_goes_by_growth_and_run)
{
    begin(MOVE_WALK);
    pet_record.growth = 0.29F;
    walk_as(299, 0.0, 46);
    walk_as(300, 0.0, 158);
    pet_record.growth = 0.3F;
    walk_as(0, 0.0, 158);
    walk_as(3499, 0.9, 158);
    walk_as(3500, 0.5, 50);
    walk_as(3500, 0.51, 49);
    pet_record.hp = 199;
    walk_as(3500, 0.51, 51);
    pet_record.hp = 200;
    pet_record.life = 20;
    walk_as(0, 0.0, 158);
    pet_record.life = 19;
    walk_as(0, 0.0, 51);
}

TEST(a_walk_speeds_up_along_its_facing)
{
    begin(MOVE_WALK);
    pet.speed.x = pet.speed.z = 0.01F;
    step();
    CHECK_NEAR(pet.accel.x, 0.23F / 3.0F, 1e-6F);
    CHECK_NEAR(pet.accel.z, -0.0003F, 1e-7F);
    CHECK_INT(pet.flags & 0x80, 0x80);
    CHECK_FLOAT(pet.terrain.query_height, 4.5F);
    CHECK_INT(turns, 1);
    CHECK_INT(pet.turn_speed, 0x200);
    PET->ang.y = 0x4000; /* toward -z */
    pet_record.skills.power = 5000;
    pet_record.skills.run = 15000;
    step();
    CHECK_NEAR(pet.accel.z, -0.23F, 1e-6F);
    CHECK_NEAR(pet.accel.x, -0.0003F, 1e-7F);
}

TEST(a_walk_has_a_top_speed_across)
{
    begin(MOVE_WALK);
    pet.speed.x = 0.6F;
    pet.speed.y = -5.0F;
    pet.speed.z = -0.8F;
    step();
    CHECK_VEC(pet.speed, 0.6F * 0.024F, -5.0F, -0.8F * 0.024F, 1e-7F);
    pet.speed.x = 0.023F;
    pet.speed.z = 0.0F;
    step();
    CHECK_FLOAT(pet.speed.x, 0.023F);
}

TEST(a_poor_runner_tires)
{
    begin(MOVE_WALK);
    PET->submode = 1;
    DICE(0.0);
    PET->timer = 300;
    step();
    CHECK_INT(pet.move, MOVE_WALK);
    PET->timer = 301;
    DICE(33.0 / 32768.0); /* 1 in 1000 */
    step();
    CHECK_INT(pet.move, MOVE_WALK);
    DICE(32.0 / 32768.0);
    pet.motion.current = 46;
    step();
    pet.motion.current = 47;
    step();
    CHECK_INT(pet.move, MOVE_WALK);
    pet.motion.current = 158;
    pet.mode_timer = 9;
    step();
    CHECK_INT(pet.move, MOVE_STOP);
    CHECK_INT(PET->timer, 0);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(pet.mode_timer, 0);
    begin(MOVE_WALK);
    pet_record.skills.run = 1000;
    PET->timer = 30000;
    DICE(0.0);
    step();
    CHECK_INT(pet.move, MOVE_WALK);
}

/* the timer is kept by the caller */
static void stop_for(int steps)
{
    while (steps--) {
        step();
        PET->timer++;
    }
}

TEST(a_stop_makes_a_face_and_ends_idle)
{
    static const int moods[][2] = {{51, 3},  {50, 2},  {1, 2},  {0, 5},
                                   {-49, 5}, {-50, 6}, {-90, 6}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(MOVE_STOP);
        pet_record.agres = moods[i][0];
        pet.speed.x = 1.0F;
        pet.speed.z = -2.0F;
        stop_for(25);
        MOTION_IS(1);
        CHECK_VEC(pet.accel, -0.2F, 0.0F, 0.4F, 1e-6F);
        CHECK_INT(mouth_shown, -1);
        CHECK_LOG("%s", "");
        stop_for(1);
        CHECK_INT(mouth_shown, moods[i][1]);
        CHECK_INT(eyes_shown, 1);
        CHECK_FLOAT(pet.scale_speed, 0.16F);
        CHECK_LOG("sound %d;", SE_HATCH);
    }
    stop_for(215);
    CHECK_INT(PET->submode, 1);
    stop_for(1);
    MOTION_IS(2);
    CHECK_INT(eyes_shown, 0);
    CHECK_INT(eye_mats[0].attr_texId, 2);
    CHECK_INT(eye_mats[1].attr_texId, 2);
    stop_for(100);
    CHECK_INT(PET->mode, 21);
    pet.motion.flags = MOTION_ENDED;
    stop_for(1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(PET->submode, 0);
}

TEST(a_flight_lasts_by_its_skill)
{
    int i;

    begin(MOVE_FLY);
    pet_record.skills.fly = 7;
    for (i = 0; i < 13; i++) {
        step();
        CHECK_INT(pet.move, MOVE_FLY);
    }
    MOTION_IS(14);
    pet.mode_timer = 9;
    step();
    CHECK_INT(pet.move, MOVE_DESCEND);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(pet.mode_timer, 0);
    CHECK_INT(flaps, 14);
    CHECK_INT(pet.bob_phase, 14 * 0x300);
}

static Float rise(Float x, Float y, int waited)
{
    begin(MOVE_FLY);
    pet_record.skills.fly = 5000;
    place(&pet.target, 1.0F + x, 2.0F + y, 3.0F);
    pet.mode_timer = waited;
    step();
    return PET->pos.y - 2.0F;
}

TEST(a_flier_makes_for_over_its_target_and_then_for_it)
{
    CHECK_NEAR(rise(5.1F, -14.9F, 599), 1.0F * 0.15F, 1e-4F);
    CHECK_NEAR(rise(5.1F, -15.0F, 599), -0.15F, 1e-4F);
    CHECK_NEAR(rise(5.1F, -14.9F, 600), -0.05F, 1e-4F);
    CHECK_NEAR(rise(5.0F, 0.6F, 0), 0.05F, 1e-4F);
    CHECK_NEAR(rise(5.0F, 0.5F, 0), -0.05F, 1e-4F);
}

TEST(a_flight_s_push_and_top_speed)
{
    begin(MOVE_FLY);
    pet.speed.z = 0.1F;
    pet.bob_phase = 0x4000;
    step();
    CHECK_VEC(pet.accel, 0.023F, 0.06F, -0.003F, 1e-6F);
    CHECK_FLOAT(pet.speed.z, 0.1F);
    pet.speed.x = 0.0F;
    pet.speed.y = 3.0F;
    pet.speed.z = -4.0F;
    step();
    CHECK_VEC(pet.speed, 0.0F, 0.24F, -0.32F, 1e-6F);
}

static void swim_as(int swim, double odds, int motion, int asked)
{
    pet_record.skills.swim = swim;
    PET->submode = 0;
    pet.motion.flags = 0;
    minimal_asked = 0;
    eyes_shown = -1;
    DICE(odds);
    step();
    MOTION_IS(motion);
    CHECK_INT(minimal_asked, asked);
    CHECK_INT(eyes_shown, swim < 200 ? 1 : -1);
}

TEST(a_stroke_goes_by_its_skill)
{
    begin(MOVE_SWIM);
    swim_as(199, 0.0, 36, 0);
    swim_as(200, 0.0, 16, 0);
    swim_as(499, 0.0, 16, 0);
    swim_as(500, 0.09, 99, 1);
    swim_as(500, 0.11, 15, 0);
    swim_as(2499, 0.11, 15, 0);
    swim_as(2500, 0.29, 99, 1);
    swim_as(4999, 0.31, 15, 0);
    swim_as(5000, 0.69, 99, 1);
    swim_as(5000, 0.71, 15, 0);
    untaught = TRUE;
    swim_as(500, 0.0, 15, 1);
    swim_as(2500, 0.0, 15, 1);
    swim_as(5000, 0.0, 15, 1);
}

static Float buoyancy(Float depth)
{
    begin(MOVE_SWIM);
    pet.terrain.water_level = PET->pos.y + depth;
    step();
    return pet.accel.y;
}

TEST(the_water_holds_it_just_under)
{
    CHECK_NEAR(buoyancy(1.6F), 0.05F, 1e-6F);
    CHECK_NEAR(buoyancy(11.6F), 0.06F, 1e-6F);
    CHECK_NEAR(buoyancy(0.7F), 0.0491F, 1e-6F);
    CHECK_NEAR(buoyancy(0.5F), 0.046F, 1e-6F);
}

TEST(a_swim_s_speed_paces_its_stroke)
{
    begin(MOVE_SWIM);
    pet.speed.x = 3.0F;
    pet.speed.y = -9.0F; /* held to 1 first */
    pet.speed.z = 0.0F;
    pet_record.skills.swim = 2000;
    step();
    CHECK_VEC(pet.speed, 0.1F * 0.9486833F, -0.1F * 0.3162278F, 0.0F, 1e-6F);
    CHECK_NEAR(pet.motion.rate, 0.4F, 1e-6F);
    pet.speed.x = 0.0F;
    pet.speed.y = 9.0F;
    pet.speed.z = 3.0F;
    step();
    CHECK_VEC(pet.speed, 0.0F, 0.1F * 0.3162278F, 0.1F * 0.9486833F, 1e-6F);
    CHECK_INT(pet.turn_speed, 0x100);
}

TEST(a_swimmer_ripples_near_the_surface)
{
    begin(MOVE_SWIM);
    pet.terrain.water_level = 4.0F;
    PET->timer = 31;
    DICE(0.94, 0.0, 0.5);
    step();
    CHECK_INT(ripples, 1);
    CHECK_VEC(ripple_at, 1.1F, 4.0F, 3.0F, 1e-6F);
    DICE(0.93);
    step();
    DICE(0.99);
    PET->timer = 30;
    step();
    PET->timer = 31;
    pet.terrain.water_level = 5.0F;
    step();
    pet.terrain.water_level = 2.0F;
    step();
    CHECK_INT(ripples, 1);
}

TEST(a_swimmer_at_its_target_goes_on)
{
    begin(MOVE_SWIM);
    pet.target.x = 14.0F;
    step();
    CHECK_INT(places, 0);
    pet.target.x = 13.9F;
    step();
    CHECK_INT(places, 1);
}

TEST(a_descent_lands_and_walks)
{
    begin(MOVE_DESCEND);
    step();
    step();
    MOTION_IS(37);
    CHECK_NEAR(pet.accel.y, 0.08F, 1e-6F);
    pet.motion.flags = MOTION_DONE;
    step();
    pet.motion.flags = 0;
    step();
    CHECK_INT(PET->submode, 2);
    CHECK_NEAR(pet.accel.y, 0.12F, 1e-6F);
    PET->flags = CHAO_ON_GROUND;
    step();
    MOTION_IS(40);
    step();
    CHECK_INT(pet.move, MOVE_DESCEND);
    pet.motion.flags |= MOTION_DONE;
    step();
    CHECK_INT(pet.move, MOVE_WALK);
    CHECK_INT(PET->submode, 0);
    PET->submode = 4;
    pet.move = MOVE_DESCEND;
    step();
    CHECK_INT(PET->submode, 4);
}

TEST(a_climb_goes_up_and_over)
{
    begin(MOVE_CLIMB);
    pet.flags = 0x80;
    place(&pet.speed, 3.0F, 5.0F, 4.0F);
    step();
    MOTION_IS(55);
    CHECK_VEC(PET->pos, 1.3F, 2.0F, 3.0F, 1e-6F);
    CHECK_VEC(pet.speed, 0.0F, 0.1F, 0.0F, 1e-6F);
    pet.flags = 0; /* a floor */
    step();
    MOTION_IS(56);
    CHECK_NEAR(pet.speed.y, 1.1F, 1e-6F);
    CHECK_FLOAT(pet.terrain.query_height, 3.0F);
    pet.flags = 0x80;
    PET->timer = 7;
    step();
    CHECK_INT(PET->submode, 2);
    CHECK_INT(PET->timer, 0);
    CHECK_NEAR(pet.accel.x, 0.002F, 1e-7F);
    CHECK_NEAR(pet.accel.y, 0.055F, 1e-6F);
    CHECK_NEAR(pet.speed.y, 0.1F, 1e-6F);
    pet.flags = 0;
    step();
    CHECK_INT(PET->submode, 3);
    CHECK_NEAR(pet.speed.y, 0.1F, 1e-6F);
    PET->timer = 30;
    step();
    CHECK_NEAR(pet.accel.x, 0.006F, 1e-6F);
    CHECK_INT(pet.move, MOVE_CLIMB);
    PET->timer = 31;
    step();
    CHECK_INT(pet.move, MOVE_WALK);
    pet.move = MOVE_CLIMB;
    PET->submode = 3;
    PET->timer = 0;
    PET->flags = CHAO_ON_GROUND;
    step();
    CHECK_INT(pet.move, MOVE_WALK);
}

/* what the terrain makes of a move */
static int choose(int move, int flags, Float depth)
{
    begin(move);
    PET->submode = 3;
    pet.mode_timer = 9;
    pet.terrain.flags = flags;
    pet.terrain.water_level = PET->pos.y + depth;
    move_choose(PET, &pet);
    if (pet.move != move) {
        CHECK_INT(PET->submode, 0);
        CHECK_INT(pet.mode_timer, 0);
    } else {
        CHECK_INT(PET->submode, 3);
        CHECK_INT(pet.mode_timer, 9);
    }
    CHECK_INT(voices, pet.move == MOVE_SWIM && move != MOVE_SWIM);
    return pet.move;
}

TEST(water_makes_a_swimmer)
{
    CHECK_INT(choose(MOVE_WALK, 0, 1.5F), MOVE_WALK);
    CHECK_INT(choose(MOVE_WALK, 0, 1.6F), MOVE_SWIM);
    CHECK_INT(voice, SE_SPLASH);
    CHECK_INT(choose(MOVE_STOP, 0, 50.0F), MOVE_STOP);
    CHECK_INT(choose(MOVE_STOP, TERRAIN_DEEP, 0.0F), MOVE_SWIM);
    CHECK_INT(choose(MOVE_FLY, 0, 50.0F), MOVE_FLY);
    CHECK_INT(choose(MOVE_FLY, TERRAIN_DEEP | TERRAIN_FLOOR, 0.0F), MOVE_SWIM);
    CHECK_INT(choose(MOVE_DESCEND, TERRAIN_FLOOR, 50.0F), MOVE_DESCEND);
    CHECK_INT(choose(MOVE_DESCEND, TERRAIN_DEEP, 0.0F), MOVE_SWIM);
    CHECK_INT(choose(MOVE_3, TERRAIN_DEEP, 50.0F), MOVE_3);
}

TEST(a_floor_makes_a_walker)
{
    CHECK_INT(choose(MOVE_FLY, TERRAIN_FLOOR, 0.0F), MOVE_WALK);
    CHECK_INT(choose(MOVE_SWIM, TERRAIN_FLOOR, 0.6F), MOVE_WALK);
    CHECK_INT(choose(MOVE_SWIM, TERRAIN_FLOOR, 0.8F), MOVE_SWIM);
    CHECK_INT(choose(MOVE_SWIM, 0, 0.0F), MOVE_SWIM);
}

TEST(a_swimmer_at_a_wall_goes_elsewhere)
{
    choose(MOVE_SWIM, TERRAIN_FACING_WALL, 0.9F);
    CHECK_INT(places, 1);
    choose(MOVE_SWIM, TERRAIN_FACING_WALL, 1.1F);
    CHECK_INT(places, 0);
    choose(MOVE_SWIM, 0, 0.9F);
    CHECK_INT(places, 0);
}

TEST(a_high_target_is_flown_to)
{
    begin(MOVE_WALK);
    pet_record.skills.fly = 401;
    pet.target.y = 12.0F;
    move_choose(PET, &pet);
    CHECK_INT(pet.move, MOVE_WALK);
    pet.target.y = 12.1F;
    pet_record.skills.fly = 400;
    move_choose(PET, &pet);
    CHECK_INT(pet.move, MOVE_WALK);
    pet_record.skills.fly = 401;
    move_choose(PET, &pet);
    CHECK_INT(pet.move, MOVE_FLY);
}

TEST(a_climber_with_its_target_behind_flies)
{
    begin(MOVE_CLIMB);
    move_choose(PET, &pet);
    CHECK_INT(pet.move, MOVE_CLIMB);
    place(&pet.target, 1.0F, 900.0F, 3.0F); /* straight over it */
    move_choose(PET, &pet);
    CHECK_INT(pet.move, MOVE_CLIMB);
    place(&pet.target, 1.0F - 7.9F, 2.0F, 3.0F + 6.1F);
    move_choose(PET, &pet);
    CHECK_INT(pet.move, MOVE_CLIMB);
    place(&pet.target, 1.0F - 8.1F, 900.0F, 3.0F - 6.0F);
    move_choose(PET, &pet);
    CHECK_INT(pet.move, MOVE_FLY);
}

TEST(a_step_eases_its_spin)
{
    begin(MOVE_3);
    pet.spin = 0x1000;
    pet.terrain.query_height = 9.0F;
    step();
    CHECK_INT(pet.spin, 0x800);
    CHECK_FLOAT(pet.terrain.query_height, 4.5F);
    step();
    step();
    CHECK_INT(pet.spin, 0);
}

/* a behavior that ends within reach, or once it has waited */
static void check_ends(pet_behavior *behave, Float reach, int wait)
{
    begin(MOVE_3);
    pet.target.x = 1.0F + reach;
    behave(PET, &pet);
    CHECK_INT(PET->mode, 21);
    pet.target.x = 1.0F + reach - 0.1F;
    PET->submode = PET->timer = 5;
    behave(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(PET->timer, 0);
    begin(MOVE_3);
    pet.mode_timer = wait;
    behave(PET, &pet);
    CHECK_INT(PET->mode, 21);
    behave(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
}

TEST(it_goes_until_there_or_tired)
{
    check_ends(alife_go, 10.0F, 2000);
    check_ends(fun_0c9170c0, 10.0F, 2000);
    check_ends(alife_join_court, 10.0F, 2000);
}

TEST(it_goes_to_the_player)
{
    begin(MOVE_3);
    place(&player_work[0]->pos, 14.0F, 2.0F, 3.0F);
    alife_go_to_player(PET, &pet);
    CHECK_VEC(pet.target, 14.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(eyes_shown, 2);
    CHECK_INT(PET->mode, 21);
    player_work[0]->pos.x = 13.9F;
    alife_go_to_player(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
    begin(MOVE_3);
    player_work[0]->pos.x = 500.0F;
    pet.mode_timer = 1200;
    alife_go_to_player(PET, &pet);
    CHECK_INT(PET->mode, 21);
    alife_go_to_player(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
}

/* it means to flee, but its target is the player's place less twice its own */
TEST(a_scared_chao_calls_and_runs_the_wrong_way)
{
    begin(MOVE_WALK);
    place(&player_work[0]->pos, 100.0F, 0.0F, 0.0F);
    fun_0c917140(PET, &pet);
    CHECK_INT(voice, SE_CALL);
    CHECK_VEC(pet.target, 98.0F, -4.0F, -6.0F, 0.0F);
    CHECK_INT(pet.motion.flags, 0); /* the walk's start is skipped */
    fun_0c917140(PET, &pet);
    CHECK_INT(voices, 1);
    pet.mode_timer = 1201;
    fun_0c917140(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
    begin(MOVE_3);
    place(&player_work[0]->pos, 3.0F + 14.9F, 6.0F, 9.0F);
    fun_0c917140(PET, &pet);
    CHECK_INT(PET->mode, MODE_IDLE);
    begin(MOVE_WALK);
    place(&player_work[0]->pos, 20.0F, 6.0F, 9.0F);
    pet.mode_timer = 30000;
    fun_0c917240(PET, &pet);
    CHECK_VEC(pet.target, 18.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(PET->mode, 21);
    MOTION_IS(158);
}

TEST(it_pairs_with_one_that_waits)
{
    static struct unit others[3];
    static struct alife_entry theirs[3];
    int i;

    begin(MOVE_3);
    for (i = 0; i < 3; i++) {
        unit_init(&others[i]);
        theirs[i].kind = ALIFE_HATCHED;
        theirs[i].task = &others[i].task;
        theirs[i].held = NULL;
        others[i].body.work.mode = MODE_COURT;
        entry.hits[i] = &theirs[i];
    }
    entry.hit_count = 1;
    alife_join_court(PET, &pet);
    CHECK_PTR(entry.held, NULL);
    entry.flags = ENTRY_TOUCHING;
    theirs[0].kind = ALIFE_HATCHED + 1;
    alife_join_court(PET, &pet);
    theirs[0].kind = ALIFE_HATCHED;
    others[0].body.work.mode = MODE_IDLE;
    alife_join_court(PET, &pet);
    others[0].body.work.mode = MODE_COURT;
    theirs[0].held = &theirs[1];
    alife_join_court(PET, &pet);
    CHECK_PTR(entry.held, NULL);
    CHECK_INT(PET->mode, 21);
    /* of two free ones, both take it and it keeps the last */
    entry.hit_count = 3;
    alife_join_court(PET, &pet);
    CHECK_PTR(entry.held, &theirs[2]);
    CHECK_PTR(theirs[1].held, &entry);
    CHECK_PTR(theirs[2].held, &entry);
    CHECK_PTR(theirs[0].held, &theirs[1]);
    CHECK_INT(PET->mode, MODE_PARTNER);
    CHECK_LOG("sound %d;sound %d;", SE_PAIR, SE_PAIR);
}

TEST(one_in_water_drops_what_it_does)
{
    static const int goers[] = {MODE_GO, MODE_GO_TO_PLAYER, MODE_GO_2, 10, 31};
    struct alife_entry held = {0};
    int i;

    begin(MOVE_WALK);
    pet.terrain.water_level = 3.0F;
    CHECK_INT(fun_0c915b00(PET, &pet), FALSE);
    pet.terrain.water_level = 3.1F;
    for (i = 0; i < 5; i++) {
        PET->mode = goers[i];
        CHECK_INT(fun_0c915b00(PET, &pet), FALSE);
    }
    PET->mode = 21;
    PET->ang.y = 0x4000;
    PET->submode = PET->timer = pet.mode_timer = 5;
    pet.unk_112 = 0;
    entry.held = &held;
    held.held = &entry;
    CHECK_INT(fun_0c915b00(PET, &pet), TRUE);
    CHECK_VEC(pet.target, 1.0F, 2.0F, -37.0F, 1e-4F);
    CHECK_INT(PET->mode, MODE_GO);
    CHECK_INT(pet.last_mode, 21);
    CHECK_INT(PET->submode | PET->timer | pet.mode_timer, 0);
    CHECK_INT(pet.unk_112 & 1, 1);
    CHECK_PTR(entry.held, NULL);
    CHECK_PTR(held.held, NULL);
    /* what holds another is let be */
    PET->mode = 21;
    entry.held = &held;
    held.held = &held;
    CHECK_INT(fun_0c915b00(PET, &pet), TRUE);
    CHECK_PTR(entry.held, NULL);
    CHECK_PTR(held.held, &held);
    CHECK_INT(fun_0c915be0(), 1);
}
