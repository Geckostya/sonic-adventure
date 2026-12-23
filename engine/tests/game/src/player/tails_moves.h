/* Tails's tails as they wave, spin and strike, the chain of his blows, his
 * shapes, and the look of his flying head. a part of tails.c's tests */

#define PI_F 3.14159265F

/* ---- the wave --------------------------------------------------------------
 */

/* where the wave takes x, y: the phase splits 8 units of the tail in two,
 * each half curled along a sine, its points standing off across the curl,
 * and the whole 1.15 as long. the second half of the phase flips it */
static void check_bent(NJS_POINT3 from, NJS_POINT3 to, Float rate, int phase)
{
    Float flip = phase < 0x8000 ? 1.0F : -1.0F;
    Float place = (Float)(phase & 0x7fff) * 8.0F / 32768.0F;
    Float rest = 8.0F - place;
    Float first = place * ((rate * PI_F / 2.0F) + 1.0F - rate);
    Float second = rest * ((rate * PI_F / 2.0F) + 1.0F - rate);
    Float x = from.x;
    Float y = from.y;
    Float turn;

    if (from.x >= 0.0F && from.x < first) {
        turn = from.x / first * PI_F;
        x = (0.5F * place * (1.0F - cosf(turn))) - (flip * from.y * cosf(turn));
        y = (from.y * sinf(turn)) + (flip * place * rate * sinf(turn) * 0.5F);
    } else if (from.x >= first) {
        turn = (from.x - first) / second * PI_F;
        x = place + (0.5F * rest * (1.0F - cosf(turn))) +
            (flip * from.y * cosf(turn));
        y = (from.y * sinf(turn)) - (flip * rest * rate * sinf(turn) * 0.5F);
    }
    CHECK_NEAR(to.x, x * 1.15F, 6e-3F);
    CHECK_NEAR(to.y, y, 6e-3F);
    CHECK_FLOAT(to.z, from.z);
}

static const NJS_POINT3 tail_points[] = {
    {-1.0F, 0.5F, 0.25F}, {0.0F, 0.5F, 1.0F},  {0.7F, -0.4F, 2.0F},
    {2.0F, 0.0F, 3.0F},   {3.1F, 1.0F, -1.0F}, {5.0F, -1.0F, 0.0F},
    {7.5F, 0.3F, 0.5F},   {8.0F, 0.0F, 0.0F}};

#define TAIL_POINTS ((int)(sizeof tail_points / sizeof tail_points[0]))

TEST(a_wave_curls_a_tail_two_ways_about_its_phase)
{
    static const int phases[] = {0,      0x100,  0x2000, 0x4000, 0x6700,
                                 0x8000, 0x9000, 0xc000, 0xff00};
    static const Float rates[] = {0.0F, 0.4F, 1.0F};
    NJS_POINT3 from[TAIL_POINTS], to[TAIL_POINTS + 1];
    int p, r, i;

    memcpy(from, tail_points, sizeof from);
    for (p = 0; p < (int)(sizeof phases / sizeof phases[0]); p++) {
        for (r = 0; r < 3; r++) {
            to[TAIL_POINTS].x = 77.0F;
            tails_bend_points(rates[r], from, to, phases[p], TAIL_POINTS);
            for (i = 0; i < TAIL_POINTS; i++) {
                check_bent(from[i], to[i], rates[r], phases[p]);
            }
            CHECK_FLOAT(to[TAIL_POINTS].x, 77.0F);
        }
    }
}

TEST(his_tails_wave_at_four_paces_one_ahead)
{
    static const int paces[4] = {0x700, 0x500, 0x800, 0x600};
    NJS_POINT3 from[TAIL_POINTS], to0[TAIL_POINTS], to1[TAIL_POINTS];
    int p, i;

    reset();
    memcpy(from, tail_points, sizeof from);
    tails_tail_wave_shape[0].points = from;
    tails_tail_wave_shape[0].nbPoint = TAIL_POINTS;
    tails_tail0_wave_model[0].points = to0;
    tails_tail1_wave_model[0].points = to1;
    for (p = 0; p < 4; p++) {
        tails_wave_phase = (p << 16) + 0x3000;
        tails_wave_blend = 0.0F;
        tails_tail0_end[0].model = tails_tail1_end[0].model = NULL;
        tails_wave_tails();
        CHECK_INT(tails_wave_phase, (p << 16) + 0x3000 + paces[p]);
        CHECK_FLOAT(tails_wave_blend, 0.4F);
        for (i = 0; i < TAIL_POINTS; i++) {
            check_bent(from[i], to1[i], 0.4F, tails_wave_phase & 0xff00);
            check_bent(from[i], to0[i], 0.4F,
                       (tails_wave_phase + 0x5000) & 0xff00);
        }
        CHECK_PTR(tails_tail0_end[0].model, tails_tail0_wave_model);
        CHECK_PTR(tails_tail1_end[0].model, tails_tail1_wave_model);
    }
}

TEST(his_tails_rest_in_their_own_models)
{
    tails_tail0[0].ang[0] = tails_tail1[0].ang[0] = 0x1234;
    tails_tail0_end[0].model = tails_tail1_end[0].model = NULL;
    tails_reset_tails();
    CHECK_INT(tails_tail0[0].ang[0], 0);
    CHECK_INT(tails_tail1[0].ang[0], 0);
    CHECK_PTR(tails_tail0_end[0].model, &tails_tail0_model);
    CHECK_PTR(tails_tail1_end[0].model, &tails_tail1_model);
}

/* ---- the spin --------------------------------------------------------------
 */

static void check_spun(int from, int steps, Float flight, int ang)
{
    struct player *record;

    reset();
    record = start(0, CHARACTER_TAILS);
    frame_step_count = steps;
    record->own.tails.flight = flight;
    tails_fly_tail0->ang[0] = from;
    tails_fly_tail1->ang[0] = 0;
    tails_spin_tails(&work, record);
    CHECK_INT(tails_fly_tail0->ang[0], ang);
    CHECK_INT(tails_fly_tail1->ang[0], ang);
}

TEST(his_flying_tails_spin_by_the_step_and_his_tiredness)
{
    check_spun(0x1000, 1, 0.0F, (0x1000 + TAIL_SPIN_STEP) & 0xf800);
    check_spun(0x1000, 2, 0.0F, (0x1000 + (TAIL_SPIN_STEP * 2)) & 0xf800);
    check_spun(0x1000, 2, FLIGHT_TIRING, (0x1000 + TAIL_SPIN_STEP) & 0xf800);
    check_spun(0x1000, 1, FLIGHT_TIRING,
               (0x1000 + (TAIL_SPIN_STEP / 2)) & 0xf800);
    check_spun(0xf800, 2, FLIGHT_TIRING - 0.01F,
               (0xf800 + (TAIL_SPIN_STEP * 2)) & 0xf800);
}

TEST(his_flying_tails_stretch_as_he_dives)
{
    struct player *record;
    int i;

    reset();
    record = start(0, CHARACTER_TAILS);
    tails_fly_tail0->scl[0] = tails_fly_tail0->scl[1] = 1.0F;
    TAILS_CLIMB(&work) = -1;
    for (i = 1; i <= 20; i++) {
        Float grown = i < 16 ? (Float)i * 0.02F : 0.3F;

        tails_spin_tails(&work, record);
        CHECK_NEAR(tails_fly_tail0->scl[0], 1.0F + grown, 0.0201F);
        CHECK_NEAR(tails_fly_tail0->scl[0] + tails_fly_tail0->scl[1], 2.0F,
                   1e-5F);
        CHECK_FLOAT(tails_fly_tail0->scl[2], tails_fly_tail0->scl[0]);
        CHECK_FLOAT(tails_fly_tail1->scl[0], tails_fly_tail0->scl[0]);
        CHECK_FLOAT(tails_fly_tail1->scl[1], tails_fly_tail0->scl[1]);
        CHECK_FLOAT(tails_fly_tail1->scl[2], tails_fly_tail0->scl[0]);
    }
    CHECK_FLOAT(tails_fly_tail0->scl[0], 1.3F);
    CHECK_FLOAT(tails_fly_tail0->scl[1], 0.7F);
    TAILS_CLIMB(&work) = 0;
    tails_spin_tails(&work, record);
    CHECK_NEAR(tails_fly_tail0->scl[0], 1.28F, 1e-5F);
    CHECK_NEAR(tails_fly_tail0->scl[1], 0.72F, 1e-5F);
    for (i = 0; i < 20; i++) {
        tails_spin_tails(&work, record);
    }
    CHECK_FLOAT(tails_fly_tail0->scl[0], 1.0F);
    CHECK_FLOAT(tails_fly_tail0->scl[1], 1.0F);
}

/* ---- the chain of his blows ------------------------------------------------
 */

static NJS_MOTION blow_motion;
static NJS_ACTION blow_action;

/* what he does after action, at frame of 40, with the button held and the
 * stick at x, y, or let go at 0, 0 */
static int next_blow(int action, Float frame, int x, int y, Uint32 upgrades)
{
    struct player *record;

    reset();
    heard = 0;
    record = start(0, CHARACTER_TAILS);
    blow_motion.nbFrame = 40;
    blow_action.motion = &blow_motion;
    tails_actions[action].action = &blow_action;
    tails_actions[action].next = 99;
    record->anim.action = (Uint16)action;
    record->anim.frame = frame;
    record->upgrades = (Uint16)upgrades;
    pad_records[0].on = pad_action_buttons;
    pad_records[0].x1 = (Sint16)x;
    pad_records[0].y1 = (Sint16)y;
    pad_sticks[0].stroke = x != 0 || y != 0 ? 1.0F : 0.0F;
    tails_attack_next(&work, record);
    return tails_actions[action].next;
}

#define BROOCH PLAYER_TAILS_RHYTHM_BROOCH
#define BLOW_SOUND ((Uint32)SE_TAIL_ATTACK * 7U)

TEST(a_blow_ends_standing_until_its_last_ten_frames)
{
    CHECK_INT(next_blow(ACTION_ATTACK, 5.0F, 0, 0, BROOCH), ACTION_STAND);
    CHECK_INT(next_blow(ACTION_ATTACK, 30.0F, 0, 0, BROOCH), ACTION_STAND);
    CHECK_INT(next_blow(ACTION_ATTACK, 30.5F, 0, 0, 0), 99);
    CHECK_INT(next_blow(ACTION_ATTACK - 1, 5.0F, 0, 0, BROOCH), 99);
    CHECK_INT(next_blow(ACTION_ATTACK_UP_RIGHT + 1, 5.0F, 0, 0, BROOCH), 99);
    CHECK_INT(next_blow(ACTION_ATTACK_UP_RIGHT, 5.0F, 0, 0, BROOCH),
              ACTION_STAND);
    CHECK_INT(heard, 0);
}

TEST(with_the_stick_let_go_his_still_blows_take_turns)
{
    CHECK_INT(next_blow(ACTION_ATTACK_STILL_A, 31.0F, 0, 0, BROOCH),
              ACTION_ATTACK_STILL_B);
    CHECK_INT(heard, BLOW_SOUND);
    CHECK_INT(next_blow(ACTION_ATTACK_STILL_B, 31.0F, 0, 0, BROOCH),
              ACTION_ATTACK_STILL_A);
    CHECK_INT(heard, BLOW_SOUND);
    CHECK_INT(next_blow(ACTION_ATTACK, 31.0F, 0, 0, BROOCH),
              ACTION_ATTACK_STILL_B);
    CHECK_INT(heard, 0);
    CHECK_INT(next_blow(ACTION_ATTACK, 32.5F, 0, 0, BROOCH),
              ACTION_ATTACK_STILL_A);
}

TEST(the_stick_picks_his_next_blow_by_eighths)
{
    static const int sticks[8][2] = {{100, 0},    {100, 100}, {0, 100},
                                     {-100, 100}, {-100, 0},  {-100, -100},
                                     {0, -100},   {100, -100}};
    int i;

    for (i = 0; i < 8; i++) {
        CHECK_INT(
            next_blow(ACTION_ATTACK, 35.0F, sticks[i][0], sticks[i][1], BROOCH),
            ACTION_ATTACK_RIGHT + i);
        CHECK_INT(heard, BLOW_SOUND);
        /* in that one already, a still one */
        CHECK_INT(next_blow(ACTION_ATTACK_RIGHT + i, 35.0F, sticks[i][0],
                            sticks[i][1], BROOCH),
                  ACTION_ATTACK_STILL_B);
        CHECK_INT(heard, 0);
    }
    /* an eighth ends 22.5 degrees to either side */
    CHECK_INT(next_blow(ACTION_ATTACK, 35.0F, 100, 41, BROOCH),
              ACTION_ATTACK_RIGHT);
    CHECK_INT(next_blow(ACTION_ATTACK, 35.0F, 100, 42, BROOCH),
              ACTION_ATTACK_RIGHT + 1);
}

/* ---- the trails of his blows -----------------------------------------------
 */

static struct player *place_blow(void)
{
    struct player *record;
    int i;

    reset();
    record = start(0, CHARACTER_TAILS);
    made = 0;
    pose_found = TRUE;
    record->anim.action = ACTION_ATTACK;
    record->anim.frame = 0.0F;
    shapes[0].center.x = 10.0F;
    shapes[0].center.y = 20.0F;
    shapes[0].center.z = 30.0F;
    motion.speed.x = 1.0F;
    motion.speed.y = 2.0F;
    motion.speed.z = 4.0F;
    for (i = 0; i < 6; i++) {
        record->own.tails.tips.coord[i] = 100.0F + (Float)i;
    }
    return record;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 2e-3F);
    CHECK_NEAR(point->y, y, 2e-3F);
    CHECK_NEAR(point->z, z, 2e-3F);
}

/* a trail from a kept end to the end the pose gives, up by lift */
static void check_trail(int i, void (*step)(struct task *task), Float x,
                        Float to_x, Float lift)
{
    struct tails_trail_work *trail = TAILS_TRAIL_WORK(&made_tasks[i]);

    CHECK(made_steps[i] == step);
    CHECK_INT(made_flags[i], TASK_WORK | TASK_EXTRA);
    CHECK_INT(made_levels[i], 6);
    check_point(&trail->from, x, x + 1.0F + lift, x + 2.0F);
    check_point(&trail->to, to_x, 3.0F + lift, 2.0F);
    check_point(&trail->center, 9.0F, 18.0F + lift, 26.0F);
    check_point(TAILS_TRAIL_CENTER(&made_tasks[i]), 10.0F, 20.0F + lift, 30.0F);
}

TEST(each_tails_end_leaves_two_trails)
{
    struct player *record = place_blow();
    int i;

    tails_attack_trails(&work, &motion, record);
    CHECK_INT(made, 4);
    check_trail(0, tails_trail_step, 100.0F, 40.0F, 0.0F);
    check_trail(1, tails_trail_inner_step, 100.0F, 40.0F, 0.5F);
    check_trail(2, tails_trail_step, 103.0F, 38.0F, 0.0F);
    check_trail(3, tails_trail_inner_step, 103.0F, 38.0F, 0.5F);
    check_point(&record->own.tails.tips.point[0], 40.0F, 3.0F, 2.0F);
    check_point(&record->own.tails.tips.point[1], 38.0F, 3.0F, 2.0F);
    /* an end not kept yet leaves none, but both are kept */
    for (i = 0; i < 6; i++) {
        record = place_blow();
        record->own.tails.tips.coord[i] = 0.0F;
        tails_attack_trails(&work, &motion, record);
        CHECK_INT(made, 0);
        check_point(&record->own.tails.tips.point[0], 40.0F, 3.0F, 2.0F);
        check_point(&record->own.tails.tips.point[1], 38.0F, 3.0F, 2.0F);
    }
    /* nor do they with no task to be had */
    record = place_blow();
    tasks_refused = TRUE;
    tails_attack_trails(&work, &motion, record);
    check_point(&record->own.tails.tips.point[0], 40.0F, 3.0F, 2.0F);
    /* and with no pose nothing is kept */
    record = place_blow();
    pose_found = FALSE;
    tails_attack_trails(&work, &motion, record);
    CHECK_INT(made, 0);
    CHECK_FLOAT(record->own.tails.tips.coord[0], 100.0F);
    pose_found = TRUE;
}

/* the pose stands on his middle, turned as he is */
TEST(his_blows_are_posed_where_he_stands_and_faces)
{
    static const NJS_POINT3 ahead = {1.0F, 0.0F, 0.0F};
    static const NJS_POINT3 aside = {0.0F, 0.0F, 1.0F};
    struct player *record = place_blow();
    NJS_POINT3 from, to;

    tails_attack_trails(&work, &motion, record);
    from = ahead;
    njCalcPoint(&tails_matrix0, &from, &to);
    check_point(&to, 9.0F, 20.0F, 30.0F);
    record = place_blow();
    work.ang.y = 0x4000;
    tails_attack_trails(&work, &motion, record);
    njCalcPoint(&tails_matrix0, &from, &to);
    check_point(&to, 10.0F, 20.0F, 29.0F);
    record = place_blow();
    work.ang.y = 0x8000;
    work.ang.z = 0x4000;
    tails_attack_trails(&work, &motion, record);
    njCalcPoint(&tails_matrix0, &from, &to);
    check_point(&to, 10.0F, 21.0F, 30.0F);
    record = place_blow();
    work.ang.y = 0x8000;
    work.ang.x = 0x4000;
    tails_attack_trails(&work, &motion, record);
    from = aside;
    njCalcPoint(&tails_matrix0, &from, &to);
    check_point(&to, 10.0F, 19.0F, 30.0F);
}

/* ---- his shapes ------------------------------------------------------------
 */

static struct player *place_shapes(int mode)
{
    struct player *record;
    int i;

    reset();
    record = start(0, CHARACTER_TAILS);
    work.mode = (Sint8)mode;
    work.flags = 0;
    shapes[0].levels = SHAPE_ATTACK | SHAPE_GUARD;
    for (i = 0; i < 4; i++) {
        shapes[i].flags = 0;
        record->own.tails.tips.coord[i] = (Float)(i + 1);
    }
    record->own.tails.tips.coord[4] = 5.0F;
    record->own.tails.tips.coord[5] = 6.0F;
    return record;
}

TEST(his_shapes_go_with_what_he_does)
{
    struct player *record = place_shapes(TAILS_STAND);
    int i;

    tails_set_shapes(&work, record);
    CHECK_FLOAT(shapes[0].radius, 4.0F);
    CHECK_INT(shapes[0].levels & (SHAPE_ATTACK | SHAPE_GUARD), 0);
    CHECK_INT(shapes[0].flags & SHAPE_OFF, 0);
    for (i = 1; i < 4; i++) {
        CHECK_INT(shapes[i].flags & SHAPE_OFF, SHAPE_OFF);
    }
    record = place_shapes(TAILS_STAND);
    work.flags = PLAYER_BALL;
    tails_set_shapes(&work, record);
    CHECK_INT(shapes[0].levels & (SHAPE_ATTACK | SHAPE_GUARD),
              ATTACK(1) | GUARD(1));
    record = place_shapes(TAILS_TAIL_ATTACK);
    tails_set_shapes(&work, record);
    CHECK_INT(shapes[1].flags & SHAPE_OFF, 0);
    CHECK_INT(shapes[2].flags & SHAPE_OFF, 0);
    CHECK_INT(shapes[3].flags & SHAPE_OFF, SHAPE_OFF);
    check_point(&shapes[1].center, 1.0F, 2.0F, 3.0F);
    check_point(&shapes[2].center, 4.0F, 5.0F, 6.0F);
    record = place_shapes(TAILS_FLY);
    work.pos.x = 10.0F;
    work.pos.y = 20.0F;
    work.pos.z = 30.0F;
    work.ang.y = 0x2000;
    tails_set_shapes(&work, record);
    CHECK_FLOAT(shapes[0].radius, 2.25F);
    CHECK_INT(shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(shapes[2].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(shapes[3].flags & SHAPE_OFF, 0);
    check_point(&shapes[3].center, 10.0F - 1.41421F, 28.25F, 30.0F - 1.41421F);
}

/* ---- the look of his flying head -------------------------------------------
 */

static struct task fly_look;
static struct task_work fly_look_work;
static struct player_look_motion fly_look_motion;
static NJS_OBJECT fly_head, fly_eye0, fly_eye1;

/* past its first step, he at the origin facing along x */
static struct player_look *place_fly_look(void)
{
    struct player_look *look = &fly_look_motion.look;

    reset();
    start(0, CHARACTER_TAILS)->consts.eye_height = 0.0F;
    memset(&work.pos, 0, sizeof work.pos);
    memset(&work.ang, 0, sizeof work.ang);
    memset(&motion.speed, 0, sizeof motion.speed);
    memset(&fly_look, 0, sizeof fly_look);
    memset(&fly_look_work, 0, sizeof fly_look_work);
    memset(&fly_look_motion, 0, sizeof fly_look_motion);
    memset(&fly_head, 0, sizeof fly_head);
    memset(&fly_eye0, 0, sizeof fly_eye0);
    memset(&fly_eye1, 0, sizeof fly_eye1);
    fly_look.work = &fly_look_work;
    fly_look.motion = (struct task_motion *)&fly_look_motion;
    look->head = &fly_head;
    look->eye0 = &fly_eye0;
    look->eye1 = &fly_eye1;
    fly_head.ang[0] = 11;
    fly_head.ang[1] = 12;
    fly_head.ang[2] = 13;
    fly_eye0.pos[0] = fly_eye1.pos[0] = 2.0F;
    fly_eye0.pos[1] = 1.0F;
    fly_eye1.pos[2] = 3.0F;
    tails_fly_look_step(&fly_look);
    return look;
}

TEST(his_flying_look_keeps_the_models_places_first)
{
    place_fly_look();
    CHECK_INT(fly_look_work.mode, LOOK_AHEAD);
    CHECK(fly_look.destructor == tails_look_destroy);
    CHECK_INT(fly_look_motion.head_ang[0], 11);
    CHECK_INT(fly_look_motion.head_ang[1], 12);
    CHECK_INT(fly_look_motion.head_ang[2], 13);
    CHECK_FLOAT(fly_look_motion.eye0.pos[0], 2.0F);
    CHECK_FLOAT(fly_look_motion.eye0.pos[1], 1.0F);
    CHECK_FLOAT(fly_look_motion.eye0.pos[2], 0.0F);
    CHECK_FLOAT(fly_look_motion.eye1.pos[0], 2.0F);
    CHECK_FLOAT(fly_look_motion.eye1.pos[1], 0.0F);
    CHECK_FLOAT(fly_look_motion.eye1.pos[2], 3.0F);
}

/* the head's turn after steps in mode at the speed up */
static int tipped(int mode, Float up, int steps)
{
    place_fly_look();
    fly_look_work.mode = (Sint8)mode;
    motion.speed.y = up;
    while (steps-- > 0) {
        if (mode == LOOK_CAMERA) {
            pad_records[0].on = PDD_DGT_TZ;
        }
        tails_fly_look_step(&fly_look);
    }
    CHECK_INT(fly_head.ang[2], fly_look_work.ang.z);
    return (Sint16)fly_look_work.ang.z;
}

TEST(his_flying_head_tips_against_his_climb_and_fall)
{
    static struct task_work camera;

    camera_work = &camera;
    CHECK_INT(tipped(LOOK_AHEAD, 0.5F, 1), -0x400);
    CHECK_INT(tipped(LOOK_AHEAD, 0.5F, 9), -0x1000);
    CHECK_INT(tipped(LOOK_AHEAD, -0.5F, 9), 0x400);
    CHECK_INT(tipped(LOOK_AHEAD, 0.0F, 9), 0);
    CHECK_INT(tipped(LOOK_CAMERA, 1.5F, 9), -0x1000);
    CHECK_INT(tipped(LOOK_CAMERA, 1.0F, 9), 0);
    CHECK_INT(tipped(LOOK_CAMERA, -1.0F, 9), 0);
    CHECK_INT(tipped(LOOK_CAMERA, -1.5F, 2), 0x800);
    CHECK_INT(tipped(LOOK_CAMERA, -1.5F, 9), 0x1000);
}

TEST(a_trigger_turns_his_flying_eyes_to_the_camera)
{
    static struct task_work camera;
    struct player_look *look = place_fly_look();
    int i;

    camera_work = &camera;
    pad_records[0].on = PDD_DGT_TZ;
    tails_fly_look_step(&fly_look);
    CHECK_INT(fly_look_work.mode, LOOK_CAMERA);
    /* aside and above, both eyes go as far as they can */
    camera.pos.x = 10.0F;
    camera.pos.y = 10.0F;
    camera.pos.z = 30.0F;
    for (i = 0; i < 12; i++) {
        tails_fly_look_step(&fly_look);
    }
    CHECK_INT(look->eyes_aim_y,
              (int)(atan2f(10.0F, -30.0F) * ANGLE_PER_RADIAN) -
                  (int)(atan2f(1.0F, 0.0F) * ANGLE_PER_RADIAN));
    CHECK_NEAR((Float)look->eyes_aim_z,
               atan2f(-10.0F, sqrtf(1000.0F)) * ANGLE_PER_RADIAN, 1.0F);
    CHECK_INT(look->eye0_y, 0x200);
    CHECK_INT(look->eye1_y, 0x1000);
    CHECK_INT(look->eye0_z, look->eye1_z);
    CHECK_INT(look->eye0_z, look->eyes_aim_z >> 1);
    camera.pos.y = -30.0F;
    camera.pos.z = -30.0F;
    for (i = 0; i < 12; i++) {
        tails_fly_look_step(&fly_look);
    }
    CHECK_INT(look->eye0_y, -0x1000);
    CHECK_INT(look->eye1_y, -0x200);
    CHECK_INT(look->eye0_z, 0x400);
    CHECK_INT(look->eye1_z, 0x400);
    pad_records[0].on = 0;
    tails_fly_look_step(&fly_look);
    CHECK_INT(fly_look_work.mode, LOOK_AHEAD);
    for (i = 0; i < 12; i++) {
        tails_fly_look_step(&fly_look);
    }
    CHECK_INT(look->eyes_aim_y, 0);
    CHECK_INT(look->eyes_aim_z, 0);
    CHECK_INT(look->eye0_y, 0);
    CHECK_INT(look->eye1_y, 0);
    CHECK_INT(look->eye0_z, 0);
    CHECK_INT(look->eye1_z, 0);
}
