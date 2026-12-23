/* E-102's draw as it places his shapes and turns his cannon, his glow and
 * the materials that fade, his throws, his stand, his time and his sounds. a
 * part of e102.c's tests */

static NJS_OBJECT **arm_hidden, **arm_shown;

void evalflags_set_all(NJS_OBJECT **objects, Uint32 flags)
{
    CHECK_INT(flags, NJD_EVAL_HIDE);
    arm_hidden = objects;
}

void evalflags_clear_all(NJS_OBJECT **objects, Uint32 flags)
{
    CHECK_INT(flags, NJD_EVAL_HIDE);
    arm_shown = objects;
}

static struct e102 *own;
static struct task aimed_task;
static struct task_work aimed_work;

/* he stands at 100, 50, -20, his model along x, with every node of his pose
 * at his middle, 7 up */
static struct player *place_e102(void)
{
    struct player *record;

    reset();
    heard = 0;
    record = start(0, CHARACTER_E102);
    own = heap_calloc(1, sizeof *own);
    record->own.e102.record[0] = own;
    e102_current = own;
    e102_in_play = TRUE;
    e102_hovering = e102_hovered = FALSE;
    record->anim.actions = e102_actions;
    record->anim.action = ACTION_STAND;
    record->consts.center_y = 7.0F;
    work.pos.x = 100.0F;
    work.pos.y = 50.0F;
    work.pos.z = -20.0F;
    work.ang.x = work.ang.z = 0;
    work.ang.y = 0x8000;
    memset(&aimed_task, 0, sizeof aimed_task);
    memset(&aimed_work, 0, sizeof aimed_work);
    aimed_task.work = &aimed_work;
    njUnitMatrix(&cannon_matrix);
    njUnitMatrix(&booster_matrix);
    njUnitMatrix(&arm_matrix);
    njUnitMatrix(&shot_matrix);
    njUnitMatrix(&node_2_matrix);
    pose_found = TRUE;
    arm_hidden = arm_shown = NULL;
    made = 0;
    return record;
}

static void check_at(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 3e-3F);
    CHECK_NEAR(point->y, y, 3e-3F);
    CHECK_NEAR(point->z, z, 3e-3F);
}

/* what sound_play_at alone would leave in heard, from where he is */
static Uint32 heard_of(int se)
{
    Uint32 before = heard;
    Uint32 alone;

    heard = 0;
    sound_play_at(se, 0, 0, 0, work.pos.x, work.pos.y, work.pos.z);
    alone = heard;
    heard = before;
    return alone;
}

/* ---- the draw --------------------------------------------------------------
 */

TEST(his_draw_places_his_shapes_about_his_middle)
{
    place_e102();
    e102_draw(&player_task);
    check_at(&shapes[0].center, 100.0F, 57.0F, -20.0F);
    check_at(&shapes[1].center, 100.0F, 55.0F, -20.0F);
    place_e102();
    work.ang.z = 0x4000;
    e102_draw(&player_task);
    check_at(&shapes[0].center, 93.0F, 50.0F, -20.0F);
    check_at(&shapes[1].center, 93.0F, 55.0F, -20.0F);
    place_e102();
    work.ang.x = 0x4000;
    e102_draw(&player_task);
    check_at(&shapes[0].center, 100.0F, 50.0F, -13.0F);
    check_at(&shapes[1].center, 100.0F, 55.0F, -13.0F);
}

/* the fake pose puts the cannon's end 1, 3, 1 from its node */
TEST(his_draw_finds_his_muzzle_aim_and_smoke)
{
    struct player *record = place_e102();

    cannon_matrix[13] = 2.0F;
    node_2_matrix[12] = 4.0F;
    shot_matrix[14] = 6.0F;
    e102_draw(&player_task);
    check_at(&own->muzzle, 101.0F, 62.0F, -19.0F);
    check_at(&own->aim, -1.0F, 0.0F, 0.0F);
    check_at(&own->points[0], 104.0F, 57.0F, -14.0F);
    check_at(&own->points[1], 104.0F, 57.0F, -26.0F);
    check_at(&own->shot_pos, 100.0F, 57.0F, -14.0F);
    check_at(&own->shot_dir, 1.0F, 0.0F, 0.0F);
    CHECK_NEAR(record->consts.height, 17.0F, 1e-4F);
    /* he faces the other way */
    place_e102();
    work.ang.y = 0;
    node_2_matrix[12] = 4.0F;
    e102_draw(&player_task);
    check_at(&own->muzzle, 99.0F, 60.0F, -21.0F);
    check_at(&own->aim, 1.0F, 0.0F, 0.0F);
    check_at(&own->points[0], 96.0F, 57.0F, -26.0F);
    check_at(&own->shot_dir, -1.0F, 0.0F, 0.0F);
}

/* the cannon's turn after one draw from ang, in an aim's mode, with the
 * stick at stick, or let go below 0 */
static Angle cannon_after(Angle ang, int aim_mode, int stick)
{
    place_e102();
    own->cannon_ang = ang;
    own->aim_mode = (Sint8)aim_mode;
    pad_sticks[0].stroke = stick < 0 ? 0.0F : 1.0F;
    pad_sticks[0].ang = stick < 0 ? 0x1234 : stick;
    e102_draw(&player_task);
    return own->cannon_ang;
}

TEST(his_cannon_turns_eight_degrees_a_draw)
{
    int by = NJM_DEG_ANG(8);

    CHECK_INT(by, 1456);
    CHECK_INT(cannon_after(0x2000, E102_AIM_READY, 0x1000), 0x2000 - by);
    CHECK_INT(cannon_after(-0x2000, E102_AIM_READY, 0x1000), by - 0x2000);
    CHECK_INT(cannon_after(by - 1, E102_AIM_READY, 0x1000), 0);
    CHECK_INT(cannon_after(1 - by, E102_AIM_READY, 0x1000), 0);
    CHECK_INT(cannon_after(0, E102_AIM_LOCKING, 0x7000), 0x1000 < by ? 0 : by);
    CHECK_INT(cannon_after(0, E102_AIM_LOCKING, 0x7f00), 0x100);
    CHECK_INT(cannon_after(0, E102_AIM_LOCKING, 0x8100), -0x100);
    CHECK_INT(cannon_after(0x100, E102_AIM_LOCKING, -1), 0);
}

TEST(locked_on_his_cannon_snaps_to_its_target)
{
    place_e102();
    own->aim_mode = E102_AIM_LOCKING;
    own->aim_draws = 2;
    own->target = &aimed_task;
    own->muzzle.x = 100.0F;
    own->muzzle.z = -20.0F;
    aimed_work.pos.x = 100.0F;
    aimed_work.pos.y = 60.0F;
    aimed_work.pos.z = 30.0F; /* a quarter from ahead */
    e102_draw(&player_task);
    CHECK_INT(own->cannon_ang, 0x4000);
    CHECK_INT(own->aim_draws, 1);
    /* the turned cannon's end, then the way to the target from it */
    check_at(&own->muzzle, 101.0F, 60.0F, -21.0F);
    check_at(&own->aim, -1.0F / sqrtf(2602.0F), 0.0F, 51.0F / sqrtf(2602.0F));
    /* let go, the draws still count and still aim, but the cannon turns
     * back */
    own->aim_mode = E102_AIM_READY;
    e102_draw(&player_task);
    CHECK_INT(own->cannon_ang, 0x4000 - NJM_DEG_ANG(8));
    CHECK_INT(own->aim_draws, 0);
    e102_draw(&player_task);
    CHECK_INT(own->aim_draws, 0);
}

static int glow_alpha(void)
{
    return e102_head_materials[GLOW_MATERIAL].diffuse.argb.a;
}

TEST(he_glows_by_a_sine_of_the_draws)
{
    int i;

    place_e102();
    for (i = 1; i <= 64; i++) {
        e102_draw(&player_task);
        CHECK_INT(own->glow, i * 0x400);
        CHECK_NEAR((Float)glow_alpha(),
                   fabsf(sinf((Float)i * 3.14159265F / 32.0F)) * 255.0F, 1.0F);
    }
}

static void check_faded(int action, Float frame, int alpha)
{
    struct player *record = place_e102();

    e102_eye_plus_z_materials[FADE_MATERIAL].diffuse.argb.a = 9;
    e102_eye_minus_z_materials[FADE_MATERIAL].diffuse.argb.a = 9;
    e102_toe_plus_z_materials[FADE_MATERIAL].diffuse.argb.a = 9;
    e102_toe_minus_z_materials[FADE_MATERIAL].diffuse.argb.a = 9;
    own->glow = 0x3c00;
    record->anim.action = (Uint16)action;
    record->anim.frame = frame;
    e102_draw(&player_task);
    CHECK_INT(glow_alpha(), alpha == 9 ? 255 : alpha);
    CHECK_INT(e102_eye_plus_z_materials[FADE_MATERIAL].diffuse.argb.a, alpha);
    CHECK_INT(e102_eye_minus_z_materials[FADE_MATERIAL].diffuse.argb.a, alpha);
    CHECK_INT(e102_toe_plus_z_materials[FADE_MATERIAL].diffuse.argb.a, alpha);
    CHECK_INT(e102_toe_minus_z_materials[FADE_MATERIAL].diffuse.argb.a, alpha);
}

TEST(going_down_his_lights_fade_over_forty_frames)
{
    check_faded(ACTION_DOWN, 39.5F, 9);
    check_faded(ACTION_DOWN, 40.0F, 255);
    check_faded(ACTION_DOWN, 60.0F, 127);
    check_faded(ACTION_DOWN, 76.0F, 25);
    check_faded(ACTION_DOWN, 80.0F, 0);
    check_faded(ACTION_STAND, 60.0F, 9);
}

/* the bob's phase after a draw at the speed */
static Angle bobbed(int action, Float x, Float z)
{
    struct player *record = place_e102();

    own->bob = 0x100;
    record->anim.action = (Uint16)action;
    record->speed.x = x;
    record->speed.z = z;
    e102_draw(&player_task);
    return own->bob;
}

TEST(he_bobs_on_water_by_his_speed)
{
    CHECK_INT(bobbed(ACTION_STAND, 3.0F, 0.0F), 0);
    CHECK_INT(bobbed(ACTION_WATER_SKATE, 0.5F, 0.0F), 0x700);
    CHECK_NEAR((Float)bobbed(ACTION_WATER_SKATE, -1.0F, -0.8F), 0x700 + 1536.0F,
               1.0F);
    CHECK_INT(bobbed(ACTION_WATER_SKATE, 9.0F, 0.0F), 0x700 + 3072);
    CHECK_INT(bobbed(ACTION_HOLD_WATER_SKATE, 9.0F, 0.0F), 0x700 + 3072);
}

/* whether his own arm hides behind the shot's */
static Bool arm_away(int phase, int aim_mode)
{
    place_e102();
    own->shot_phase = (Sint8)phase;
    own->aim_mode = (Sint8)aim_mode;
    e102_draw(&player_task);
    CHECK((arm_hidden != NULL) != (arm_shown != NULL));
    CHECK(arm_hidden == NULL || arm_hidden == e102_arm_objects);
    CHECK(arm_shown == NULL || arm_shown == e102_arm_objects);
    return arm_hidden != NULL;
}

TEST(the_shots_arm_takes_his_arms_place)
{
    int i;

    for (i = E102_SHOT_START; i <= E102_SHOT_KICK + 1; i++) {
        CHECK_INT(arm_away(i, E102_AIM_INIT),
                  i >= E102_SHOT_MARK && i <= E102_SHOT_KICK);
    }
    for (i = E102_AIM_INIT; i <= E102_AIM_CANCELLED; i++) {
        CHECK_INT(arm_away(E102_SHOT_START, i),
                  i == E102_AIM_START || i == E102_AIM_LOCKING);
    }
}

TEST(he_blinks_two_steps_in_four)
{
    int i;

    for (i = 0; i < 8; i++) {
        place_e102();
        TASK_TIMER(&work) = (Uint16)i;
        e102_draw(&player_task);
        CHECK_INT(own->glow, (i & 2) ? 0 : 0x400);
    }
}

TEST(his_laser_changes_both_his_guns)
{
    static NJS_OBJECT plain_child, laser_child;
    struct player *record;

    e102_plain_gun.child = &plain_child;
    e102_laser_gun.child = &laser_child;
    place_e102();
    e102_draw(&player_task);
    CHECK_PTR(e102_gun_mount->sibling, &e102_plain_gun);
    CHECK_PTR(e102_shot_gun_mount.sibling, &e102_shot_plain_gun);
    CHECK_PTR(e102_welds[0].object_a, &plain_child);
    record = place_e102();
    record->upgrades = PLAYER_E102_LASER;
    e102_draw(&player_task);
    CHECK_PTR(e102_gun_mount->sibling, &e102_laser_gun);
    CHECK_PTR(e102_shot_gun_mount.sibling, &e102_shot_laser_gun);
    CHECK_PTR(e102_welds[0].object_a, &laser_child);
}

/* ---- his start -------------------------------------------------------------
 */

static void check_fades(const NJS_MATERIAL *material)
{
    CHECK_INT(material->attrflags, (~(Uint32)(NJD_SA_MASK | NJD_DA_MASK)) |
                                       NJD_SA_SRC | NJD_FLAG_USE_ALPHA);
}

static void check_opaque_fades(const NJS_MATERIAL *material)
{
    check_fades(material);
    CHECK_INT(material->diffuse.argb.a, 255);
}

TEST(his_start_lets_his_lights_fade)
{
    e102_head_materials[GLOW_MATERIAL].attrflags = 0xffffffffU;
    e102_eye_plus_z_materials[FADE_MATERIAL].attrflags = 0xffffffffU;
    e102_eye_minus_z_materials[FADE_MATERIAL].attrflags = 0xffffffffU;
    e102_toe_plus_z_materials[FADE_MATERIAL].attrflags = 0xffffffffU;
    e102_toe_minus_z_materials[FADE_MATERIAL].attrflags = 0xffffffffU;
    character_start(e102_step, CHARACTER_E102);
    check_fades(&e102_head_materials[GLOW_MATERIAL]);
    check_opaque_fades(&e102_eye_plus_z_materials[FADE_MATERIAL]);
    check_opaque_fades(&e102_eye_minus_z_materials[FADE_MATERIAL]);
    check_opaque_fades(&e102_toe_plus_z_materials[FADE_MATERIAL]);
    check_opaque_fades(&e102_toe_minus_z_materials[FADE_MATERIAL]);
    CHECK_PTR(e102_beam.p, e102_beam_points);
    CHECK_PTR(e102_beam.col, e102_beam_colors);
    CHECK_PTR(e102_beam.tex, NULL);
    CHECK_INT(e102_beam.num, 2);
}

/* ---- his throws ------------------------------------------------------------
 */

static struct task held_task;
static struct task_work held_work;
static struct task_motion held_motion;

static struct player *place_throw(int action, Float frame)
{
    struct player *record = place_e102();

    memset(&held_task, 0, sizeof held_task);
    memset(&held_work, 0, sizeof held_work);
    memset(&held_motion, 0, sizeof held_motion);
    memset(near_tasks, 0, 4 * sizeof near_tasks[0]);
    held_task.work = &held_work;
    held_task.motion = &held_motion;
    held_work.flags = CARRY_HELD | 1;
    record->held = &held_task;
    record->anim.action = (Uint16)action;
    record->anim.frame = frame;
    work.flags = PLAYER_HOLDING;
    work.ang.y = 0;
    return record;
}

static void check_thrown(const struct player *record, Float x, Float y)
{
    CHECK_PTR(record->held, NULL);
    CHECK_INT(work.flags & PLAYER_HOLDING, 0);
    CHECK_INT(held_work.flags, 1);
    check_at((NJS_POINT3 *)&held_motion.speed, x, y, 0.0F);
}

TEST(he_throws_ahead_and_a_little_up)
{
    struct player *record = place_throw(ACTION_THROW, 24.0F);

    CHECK_INT(e102_try_release(&work, &motion, record), TRUE);
    check_thrown(record, 2.0F, 0.8F);
    CHECK_INT(heard, heard_of(SE_THROW));
    record = place_throw(ACTION_AIR_THROW, 6.0F);
    e102_in_play = FALSE;
    CHECK_INT(e102_try_release(&work, &motion, record), TRUE);
    check_thrown(record, 2.0F, 0.8F);
    CHECK_INT(heard, 0);
    record = place_throw(ACTION_THROW, 23.0F);
    CHECK_INT(e102_try_release(&work, &motion, record), FALSE);
    CHECK_PTR(record->held, &held_task);
    CHECK_INT(work.flags & PLAYER_HOLDING, PLAYER_HOLDING);
    record = place_throw(ACTION_AIR_THROW, 7.0F);
    CHECK_INT(e102_try_release(&work, &motion, record), FALSE);
}

TEST(he_puts_down_without_a_toss)
{
    struct player *record = place_throw(ACTION_PUT_DOWN, 12.0F);

    CHECK_INT(e102_try_release(&work, &motion, record), TRUE);
    check_thrown(record, 0.0F, 0.0F);
    CHECK_INT(heard, 0);
    record = place_throw(ACTION_PUT_DOWN, 11.0F);
    CHECK_INT(e102_try_release(&work, &motion, record), FALSE);
    /* and once it's gone by itself, his hands are free */
    record = place_throw(ACTION_PUT_DOWN, 11.0F);
    record->held = NULL;
    CHECK_INT(e102_try_release(&work, &motion, record), TRUE);
    CHECK_INT(work.flags & PLAYER_HOLDING, 0);
    CHECK_INT(e102_try_release(&work, &motion, record), FALSE);
}

TEST(he_throws_at_the_nearest_of_the_tasks_near)
{
    static struct task_work goals[3];
    static struct collision_work goal_collision;
    static struct collision_shape goal_shape;
    static const Float far[3] = {50.0F, 20.0F, 30.0F};
    struct player *record;
    int air, i;

    for (air = 0; air < 2; air++) {
        record = place_throw(air ? ACTION_AIR_THROW_AT : ACTION_THROW_AT,
                             air ? 7.0F : 20.0F);
        memset(goals, 0, sizeof goals);
        goal_collision.shapes = &goal_shape;
        goal_shape.center.x = 1.0F;
        goal_shape.center.y = 2.0F;
        goal_shape.center.z = 4.0F;
        for (i = 0; i < 3; i++) {
            goals[i].collision = &goal_collision;
            goals[i].pos.y = -500.0F;
            near_tasks[i].work = &goals[i];
            near_tasks[i].distance = far[i];
        }
        /* 6, 8 across is 10; and 24 up */
        goals[1].pos.x = 105.0F;
        goals[1].pos.y = 72.0F;
        goals[1].pos.z = -16.0F;
        CHECK_INT(e102_try_release(&work, &motion, record), TRUE);
        check_thrown(record, 30.0F / 26.0F, 72.0F / 26.0F);
        CHECK_INT(heard, heard_of(SE_THROW));
    }
    /* with none near, it stays in his hands */
    record = place_throw(ACTION_THROW_AT, 20.0F);
    CHECK_INT(e102_try_release(&work, &motion, record), FALSE);
    CHECK_PTR(record->held, &held_task);
}

/* ---- his time --------------------------------------------------------------
 */

static struct player *place_time_up(int mode)
{
    struct player *record = place_e102();

    e102_time_runs = TRUE;
    e102_time_up = TRUE;
    own->steps = TIME_UP_WAIT;
    own->aim_mode = E102_AIM_READY;
    work.mode = (Sint8)mode;
    work.id = PLAYER_ID;
    return record;
}

TEST(his_time_run_out_he_goes_down)
{
    static const int modes[3] = {E102_STAND, E102_SKATE, E102_WATER_SKATE};
    static const int actions[3] = {ACTION_DOWN, ACTION_SKATE_DOWN,
                                   ACTION_WATER_DOWN};
    struct player *record;
    int i;

    for (i = 0; i < 3; i++) {
        record = place_time_up(modes[i]);
        CHECK_INT(e102_try_time_up(&work, record), TRUE);
        CHECK_INT(work.mode, E102_TIME_UP);
        CHECK_INT(record->anim.action, actions[i]);
        CHECK_INT(own->aim_mode, E102_AIM_READY);
        CHECK(heard != 0);
    }
    record = place_time_up(E102_STAND);
    own->aim_mode = E102_AIM_LOCKING;
    CHECK_INT(e102_try_time_up(&work, record), TRUE);
    CHECK_INT(own->aim_mode, E102_AIM_CANCEL);
}

TEST(some_things_keep_him_up_past_his_time)
{
    struct player *record = place_time_up(E102_STAND);

    e102_time_runs = FALSE;
    CHECK_INT(e102_try_time_up(&work, record), FALSE);
    record = place_time_up(E102_STAND);
    e102_time_up = FALSE;
    CHECK_INT(e102_try_time_up(&work, record), FALSE);
    record = place_time_up(E102_STAND);
    own->shot_count = 1;
    CHECK_INT(e102_try_time_up(&work, record), FALSE);
    record = place_time_up(E102_STAND);
    own->steps = TIME_UP_WAIT - 1;
    CHECK_INT(e102_try_time_up(&work, record), FALSE);
    record = place_time_up(E102_STAND);
    work.id = RIVAL_ID;
    CHECK_INT(e102_try_time_up(&work, record), FALSE);
    record = place_time_up(E102_TIME_UP);
    CHECK_INT(e102_try_time_up(&work, record), FALSE);
    record = place_time_up(E102_DOWN);
    CHECK_INT(e102_try_time_up(&work, record), FALSE);
    CHECK_INT(record->anim.action, ACTION_STAND);
    CHECK_INT(heard, 0);
}

/* ---- his sounds, his hurt and his stand ------------------------------------
 */

TEST(a_footstep_sounds_each_fifty_he_walks)
{
    struct player *record = place_e102();

    record->speed.x = -30.0F;
    e102_step_sound(&work, record, own);
    CHECK_FLOAT(own->walked, 30.0F);
    CHECK_INT(heard, 0);
    record->speed.x = 20.0F;
    e102_step_sound(&work, record, own);
    CHECK_FLOAT(own->walked, 50.0F);
    CHECK_INT(heard, 0);
    record->speed.x = 1.0F;
    e102_step_sound(&work, record, own);
    CHECK_FLOAT(own->walked, 1.0F);
    CHECK_INT(heard, heard_of(SE_STEP));
    e102_in_play = FALSE;
    heard = 0;
    own->walked = 60.0F;
    e102_step_sound(&work, record, own);
    CHECK_FLOAT(own->walked, 11.0F);
    CHECK_INT(heard, 0);
}

TEST(the_skates_sound_starts_and_brakes_once)
{
    place_e102();
    own->flags = 0x40;
    e102_skate_sound_off(&work, own);
    CHECK_INT(heard, 0);
    e102_skate_sound_on(&work, own);
    CHECK_INT(heard, heard_of(SE_SKATE));
    CHECK_INT(own->flags, 0x40 | E102_SKATE_SOUND);
    heard = 0;
    e102_skate_sound_on(&work, own);
    CHECK_INT(heard, 0);
    e102_skate_sound_off(&work, own);
    CHECK_INT(own->flags, 0x40);
    {
        Uint32 got = heard;

        heard = 0;
        sound_stop(SE_SKATE);
        sound_play_at(SE_BRAKE, 0, 0, 0, work.pos.x, work.pos.y, work.pos.z);
        CHECK_INT(got, heard);
    }
}

TEST(a_hit_throws_him_back)
{
    struct player *record = place_e102();

    CHECK_INT(e102_try_hurt(&work, &motion, NULL), FALSE);
    CHECK_INT(e102_try_hurt(&work, &motion, record), FALSE);
    work.flags = PLAYER_HURT;
    work.mode = E102_MODULE_POSE;
    CHECK_INT(e102_try_hurt(&work, &motion, record), FALSE);
    work.mode = E102_WALK;
    own->lockon_number = 5;
    own->unk_0c = 6;
    record->consts.jump_speed = 1.5F;
    record->consts.running_speed = 2.5F;
    CHECK_INT(e102_try_hurt(&work, &motion, record), TRUE);
    CHECK_INT(work.mode, E102_HURT);
    CHECK_INT(work.flags & PLAYER_HURT, 0);
    CHECK_INT(record->anim.action, ACTION_HURT);
    CHECK_FLOAT(record->speed.x, -2.5F);
    CHECK_FLOAT(record->speed.y, 1.5F);
    CHECK_INT(work.timer, PLAYER_HURT_STEPS);
    CHECK_INT(own->lockon_number, 0);
    CHECK_INT(own->unk_0c, 0);
    CHECK_INT(heard, SE_HURT * 7);
    record = place_e102();
    work.mode = E102_WALK;
    record->ground_flags = WORLD_HURTS;
    CHECK_INT(e102_try_hurt(&work, &motion, record), TRUE);
}

/* his action after a step standing on ground tipped by degrees, its uphill
 * ahead of him or, below 0, behind him, and a little aside: straight
 * against the slope, rounding can put the cosine past -1, whose arc has no
 * angle */
static int stood(int action, int degrees, int idle, Uint32 flags)
{
    struct player *record = place_e102();
    Float tip = (Float)degrees * 3.14159265F / 180.0F;

    work.ang.y = 0x1000;
    world_gravity.x = world_gravity.z = 0.0F;
    world_gravity.y = -1.0F;
    record->ground_normal.x = -sinf(tip);
    record->ground_normal.y = cosf(tip);
    record->ground_normal.z = 0.0F;
    record->ground_flags = flags;
    record->anim.action = (Uint16)action;
    record->idle_steps = (Uint16)idle;
    e102_set_stand_action(&work, &motion, record);
    CHECK_INT(record->idle_steps, record->anim.action == ACTION_FIDGET_START &&
                                          action != ACTION_FIDGET_START
                                      ? 1
                                      : idle + 1);
    return record->anim.action;
}

TEST(he_stands_by_the_slope_and_fidgets_in_time)
{
    CHECK_INT(stood(ACTION_WALK, 0, 5, 0), ACTION_STAND);
    CHECK_INT(stood(ACTION_WALK, 0, 9000, 0), ACTION_STAND);
    CHECK_INT(stood(ACTION_SLIDE_STOP, 0, 5, 0), ACTION_SLIDE_STOP);
    CHECK_INT(stood(ACTION_SLIDE_STAND, 0, 5, 0), ACTION_SLIDE_STAND);
    CHECK_INT(stood(ACTION_FIDGET, 0, 5, 0), ACTION_FIDGET);
    CHECK_INT(stood(ACTION_FIDGET_END, 0, 5, 0), ACTION_FIDGET_END);
    CHECK_INT(stood(ACTION_FIDGET_START, 0, 5, 0), ACTION_FIDGET_START);
    CHECK_INT(stood(ACTION_STAND, 0, 1800, 0), ACTION_STAND);
    CHECK_INT(stood(ACTION_STAND, 0, 1801, 0), ACTION_FIDGET_START);
    CHECK_INT(stood(ACTION_WALK, 24, 5, 0), ACTION_STAND);
    CHECK_INT(stood(ACTION_WALK, 26, 5, 0), ACTION_STAND_UPHILL);
    CHECK_INT(stood(ACTION_WALK, 44, 5, 0), ACTION_STAND_UPHILL);
    CHECK_INT(stood(ACTION_WALK, -44, 5, 0), ACTION_STAND_DOWNHILL);
    CHECK_INT(stood(ACTION_WALK, 46, 5, 0), ACTION_WALK);
    CHECK_INT(stood(ACTION_WALK, 30, 5, WORLD_NO_SLOPE), ACTION_WALK);
}

/* ---- his landings and skates ---------------------------------------
 */

/* he lands from a throw in the air, falling at fall and moving at speed.
 * the action he takes, with the sound checked */
static int thrown_and_landed(Float fall, Float speed, Bool holds, int se)
{
    struct player *record = place_e102();

    prop_setup(record);
    prop_work.id = CARRY_KIND_SMALL;
    if (!holds) {
        record->held = NULL;
    }
    record->launch_steps = 0;
    work.mode = E102_AIR_THROW;
    work.flags = PLAYER_ON_LAND | (holds ? PLAYER_HOLDING : 0);
    work.timer = 5;
    world_gravity.x = world_gravity.z = 0.0F;
    world_gravity.y = -1.0F;
    record->ground_normal.x = record->ground_normal.z = 0.0F;
    record->ground_normal.y = 1.0F;
    motion.aim.x = 0x111;
    motion.aim.z = 0x222;
    motion.speed.y = fall;
    record->speed.x = speed;
    record->anim.action = ACTION_AIR_THROW;
    pad_sticks[0].stroke = 0.0F;
    heard = 0;
    e102_choose_mode(&player_task, &motion, record);
    CHECK_INT(heard, se ? heard_of(se) : 0);
    CHECK_INT(work.ang.x, 0x111);
    CHECK_INT(work.ang.z, 0x222);
    return record->anim.action;
}

TEST(he_lands_from_a_throw_softly_or_hard)
{
    CHECK_INT(thrown_and_landed(-4.9F, 0.0F, FALSE, SE_STEP), ACTION_STAND);
    CHECK_INT(work.mode, E102_STAND);
    CHECK_INT(thrown_and_landed(-5.0F, 0.0F, FALSE, SE_THUD),
              ACTION_HARD_LANDING);
    CHECK_INT(thrown_and_landed(-4.9F, 0.0F, TRUE, SE_STEP), ACTION_HOLD_STAND);
    CHECK_INT(work.mode, E102_HOLD_STAND);
    CHECK_INT(thrown_and_landed(-5.0F, 0.0F, TRUE, SE_THUD),
              ACTION_HOLD_HARD_LANDING);
    thrown_and_landed(-5.0F, 0.5F, FALSE, 0);
    CHECK_INT(work.mode, E102_WALK);
    thrown_and_landed(-5.0F, 0.5F, TRUE, 0);
    CHECK_INT(work.mode, E102_HOLD_WALK);
}

TEST(the_end_of_a_throw_in_the_air_is_a_fall)
{
    static const int actions[3] = {ACTION_AIR_THROW, ACTION_AIR_THROW_AT,
                                   ACTION_JUMP};
    int i;

    for (i = 0; i < 3; i++) {
        struct player *record = place_e102();

        work.mode = E102_AIR_THROW;
        work.flags = 0;
        work.timer = 5;
        record->anim.action = (Uint16)actions[i];
        e102_choose_mode(&player_task, &motion, record);
        CHECK_INT(work.mode, i == 2 ? E102_FALL : E102_AIR_THROW);
        CHECK_INT(record->anim.action, i == 2 ? ACTION_FALL : actions[i]);
    }
}

/* a step of his walk at speed, steps into his running, on ground */
static struct player *walked(Float over, int steps, Uint32 ground)
{
    struct player *record = place_e102();

    work.mode = E102_WALK;
    work.flags = PLAYER_ON_LAND;
    work.timer = 5;
    record->launch_steps = 0;
    record->consts.running_speed = 3.0F;
    record->speed.x = 3.0F + over;
    record->ground_flags = ground;
    record->anim.action = ACTION_WALK;
    record->own.e102.skate_steps = steps;
    pad_sticks[0].stroke = 1.0F;
    pad_sticks[0].ang = work.ang.y;
    heard = 0;
    e102_choose_mode(&player_task, &motion, record);
    return record;
}

TEST(a_long_run_becomes_a_skate)
{
    struct player *record = walked(0.5F, 131, 0);

    CHECK_INT(work.mode, E102_WALK);
    CHECK_INT(record->own.e102.skate_steps, 132);
    CHECK_FLOAT(record->speed.x, 3.0F);
    record = walked(0.0F, 132, 0);
    CHECK_INT(work.mode, E102_SKATE);
    CHECK_INT(record->own.e102.skate_steps, 0);
    CHECK_INT(record->anim.action, ACTION_SKATE_START);
    CHECK_INT(heard, heard_of(SE_SKATE_START));
    record = walked(-0.1F, 132, 0);
    CHECK_INT(work.mode, E102_WALK);
    CHECK_INT(record->own.e102.skate_steps, 0);
    CHECK_FLOAT(record->speed.x, 3.0F - 0.1F);
}

TEST(water_under_his_walk_makes_it_a_skate)
{
    struct player *record = walked(-0.1F, 0, WORLD_WATER);

    CHECK_INT(work.mode, E102_WATER_SKATE);
    CHECK_INT(record->anim.action, ACTION_WATER_START);
    record = walked(-0.1F, 0, WORLD_SOLID);
    CHECK_INT(work.mode, E102_WALK);
}

TEST(riding_off_his_pose_he_springs)
{
    int i;

    for (i = 0; i < 4; i++) {
        struct player *record = place_e102();
        Bool off = i == 3;

        work.mode = E102_MODULE_POSE;
        work.timer = 5;
        work.flags = PLAYER_ON_PATH | PLAYER_BALL | PLAYER_GUARD |
                     ((i & 1) ? PLAYER_REQUEST : 0);
        work.submode = (i & 2) ? PLAYER_MODE_RIDE_OFF : 0;
        record->anim.action = 98;
        e102_choose_mode(&player_task, &motion, record);
        CHECK_INT(work.mode, off ? E102_SPRING : E102_MODULE_POSE);
        CHECK_INT(record->anim.action, off ? ACTION_JUMP : 98);
        CHECK_INT(work.flags & (PLAYER_ON_PATH | PLAYER_ATTACKING),
                  off ? 0 : PLAYER_ON_PATH | PLAYER_ATTACKING);
    }
}
