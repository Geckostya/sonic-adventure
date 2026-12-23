/* Knuckles's hands, heat, punches, glide and climb, his digs and what they
 * find, his shapes and his throws. a part of knuckles.c's tests */

/* ---- the calls that leave his file -----------------------------------------
 */

static int pulses_in, pulses_out, trails_cleared, fountains, dusts, swings;
static int rings_strewn, boxes, box_kind, animals, vibrations, down_checks;
static NJS_POINT3 found_at;
static NJS_VECTOR dust_speeds[2];
static Uint32 floors_found; /* a bit for each of the zones tested */

void knuckles_pulse_in(void)
{
    pulses_in++;
}

void knuckles_pulse_out(void)
{
    pulses_out++;
}

void knuckles_trail_clear(void)
{
    trails_cleared++;
}

void knuckles_make_fountain(NJS_POINT3 *pos)
{
    fountains++;
    found_at = *pos;
}

void ring_scatter(Float x, Float y, Float z, int count)
{
    rings_strewn += count;
    found_at.x = x;
    found_at.y = y;
    found_at.z = z;
}

void item_box_air_create(NJS_POINT3 *pos, enum item_kind kind)
{
    boxes++;
    box_kind = kind;
    found_at = *pos;
}

void animal_create_rare(Float x, Float y, Float z)
{
    animals++;
    found_at.x = x;
    found_at.y = y;
    found_at.z = z;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    found_at = *pos;
    dust_speeds[dusts & 1] = *speed;
    dusts++;
}

void knuckles_draw_swing(NJS_POINT3 *pos, struct angles *ang, Float frame)
{
    CHECK_PTR(pos, &shapes[0].center);
    CHECK_PTR(ang, &work.ang);
    CHECK(frame >= 20.0F && frame < 30.0F);
    swings++;
}

void vibration_start(int pad, int power, int freq, int time)
{
    (void)pad;
    vibrations += power == 3 && freq == 15 && time == 0;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)id;
    heard = (heard * 43U) + (Uint32)((se * 7) + priority + volume);
    return 0;
}

Bool polygon_find_model_heights(struct height_query *query, NJS_OBJECT *object)
{
    (void)object;
    CHECK_FLOAT(query->pos.x, work.pos.x);
    CHECK_FLOAT(query->pos.y, work.pos.y);
    CHECK_FLOAT(query->pos.z, work.pos.z);
    return (floors_found >> down_checks++) & 1;
}

static void check_spot(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 2e-3F);
    CHECK_NEAR(point->y, y, 2e-3F);
    CHECK_NEAR(point->z, z, 2e-3F);
}

/* he stands at 10, 20, 30 on nothing, his middle 5 above, facing along x */
static struct player *place_him(int action, Float frame)
{
    struct player *record;

    reset();
    heard = 0;
    planes = 0;
    world_count = 0;
    record = start(0, CHARACTER_KNUCKLES);
    made = 0;
    pulses_in = pulses_out = trails_cleared = fountains = dusts = swings = 0;
    rings_strewn = boxes = animals = vibrations = down_checks = 0;
    box_kind = -1;
    floors_found = 0;
    record->anim.action = (Uint16)action;
    record->anim.frame = frame;
    memset(&motion.speed, 0, sizeof motion.speed);
    memset(&work.ang, 0, sizeof work.ang);
    work.flags = 0;
    work.pos = place(10.0F, 20.0F, 30.0F);
    shapes[0].center = place(10.0F, 25.0F, 30.0F);
    return record;
}

/* ---- his hands -------------------------------------------------------------
 */

static void check_hands(Uint32 upgrades, NJS_MODEL *cuff0, NJS_MODEL *hand0,
                        NJS_MODEL *fingers0, NJS_MODEL *thumb0,
                        NJS_MODEL *cuff1, NJS_MODEL *hand1, NJS_MODEL *fingers1,
                        NJS_MODEL *thumb1, const Uint16 *vertices)
{
    struct player *record = place_him(ACTION_STAND, 0.0F);

    record->upgrades = (Uint16)upgrades;
    knuckles_set_hands(&work, &motion, record);
    CHECK_PTR(knuckles_cuff_plus_z[0].model, cuff0);
    CHECK_PTR(knuckles_hand_plus_z[0].model, hand0);
    CHECK_PTR(knuckles_fingers_plus_z[0].model, fingers0);
    CHECK_PTR(knuckles_thumb_plus_z[0].model, thumb0);
    CHECK_PTR(knuckles_cuff_minus_z[0].model, cuff1);
    CHECK_PTR(knuckles_hand_minus_z[0].model, hand1);
    CHECK_PTR(knuckles_fingers_minus_z[0].model, fingers1);
    CHECK_PTR(knuckles_thumb_minus_z[0].model, thumb1);
    CHECK_PTR(knuckles_b_cuff_plus_z[0].model, cuff0);
    CHECK_PTR(knuckles_b_hand_plus_z[0].model, hand0);
    CHECK_PTR(knuckles_b_fingers_plus_z[0].model, fingers0);
    CHECK_PTR(knuckles_b_thumb_plus_z[0].model, thumb0);
    CHECK_PTR(knuckles_b_cuff_minus_z[0].model, cuff1);
    CHECK_PTR(knuckles_b_hand_minus_z[0].model, hand1);
    CHECK_PTR(knuckles_b_fingers_minus_z[0].model, fingers1);
    CHECK_PTR(knuckles_b_thumb_minus_z[0].model, thumb1);
    CHECK_PTR(knuckles_welds[10].indices, vertices);
    CHECK_PTR(knuckles_welds[11].indices, vertices);
    CHECK_PTR(knuckles_welds[22].indices, vertices);
    CHECK_PTR(knuckles_welds[23].indices, vertices);
}

TEST(his_hands_follow_his_upgrades)
{
    int i;

    /* twice, so that each row follows another */
    for (i = 0; i < 2; i++) {
        check_hands(0, knuckles_cuff_plus_z_model, knuckles_hand_plus_z_model,
                    knuckles_fingers_plus_z_model, knuckles_thumb_plus_z_model,
                    knuckles_cuff_minus_z_model, knuckles_hand_minus_z_model,
                    knuckles_fingers_minus_z_model,
                    knuckles_thumb_minus_z_model, knuckles_finger_vertices);
        check_hands(
            PLAYER_KNUCKLES_FIGHTING_GLOVES | PLAYER_KNUCKLES_SHOVEL_CLAWS,
            knuckles_glove_cuff_plus_z_model, knuckles_glove_hand_plus_z_model,
            knuckles_glove_claw_fingers_plus_z_model,
            knuckles_glove_thumb_plus_z_model,
            knuckles_glove_cuff_minus_z_model,
            knuckles_glove_hand_minus_z_model,
            knuckles_glove_claw_fingers_minus_z_model,
            knuckles_glove_thumb_minus_z_model, knuckles_claw_vertices);
        check_hands(
            PLAYER_KNUCKLES_SHOVEL_CLAWS, knuckles_cuff_plus_z_model,
            knuckles_hand_plus_z_model, knuckles_claw_fingers_plus_z_model,
            knuckles_thumb_plus_z_model, knuckles_cuff_minus_z_model,
            knuckles_hand_minus_z_model, knuckles_claw_fingers_minus_z_model,
            knuckles_thumb_minus_z_model, knuckles_claw_vertices);
        check_hands(
            PLAYER_KNUCKLES_FIGHTING_GLOVES, knuckles_glove_cuff_plus_z_model,
            knuckles_glove_hand_plus_z_model,
            knuckles_glove_fingers_plus_z_model,
            knuckles_glove_thumb_plus_z_model,
            knuckles_glove_cuff_minus_z_model,
            knuckles_glove_hand_minus_z_model,
            knuckles_glove_fingers_minus_z_model,
            knuckles_glove_thumb_minus_z_model, knuckles_finger_vertices);
    }
}

/* ---- his heat --------------------------------------------------------------
 */

static struct player *place_heat(int mode, int charge)
{
    struct player *record = place_him(ACTION_STAND, 0.0F);

    record->upgrades = PLAYER_KNUCKLES_FIGHTING_GLOVES;
    work.mode = (Sint8)mode;
    work.flags = PLAYER_ON_LAND;
    pad_records[0].on = pad_action_buttons;
    CHARGE(record) = (Sint16)charge;
    return record;
}

TEST(his_heat_charges_as_he_holds_the_button_on_the_ground)
{
    static const int modes[3] = {KNUCKLES_STAND, KNUCKLES_WALK, KNUCKLES_STOP};
    struct player *record;
    int i;

    for (i = 0; i < 3; i++) {
        record = place_heat(modes[i], 5);
        record->speed.x = 0.5F;
        knuckles_charge_heat(&work, record);
        CHECK_INT(CHARGE(record), 6);
        CHECK_INT(heard, (SE_CHARGE * 7) + 1);
        CHECK_FLOAT(record->speed.x, 0.5F);
        CHECK_INT(work.mode, modes[i]);
    }
    /* and slows him halfway to 0.5 a step */
    record = place_heat(KNUCKLES_WALK, 0);
    record->speed.x = 2.5F;
    knuckles_charge_heat(&work, record);
    CHECK_FLOAT(record->speed.x, 1.5F);
    CHECK_INT(pulses_in, 0);
    /* full, it pulses in once */
    record = place_heat(KNUCKLES_STAND, 119);
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), 120);
    CHECK_INT(pulses_in, 1);
    CHECK_INT(heard, 31U + (SE_CHARGED * 7));
    heard = 0;
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), 120);
    CHECK_INT(pulses_in, 1);
    CHECK_INT(heard, 0);
    CHECK_INT(pulses_out, 0);
}

TEST(his_full_heat_let_go_homes_in)
{
    struct player *record = place_heat(KNUCKLES_STAND, 120);

    pad_records[0].on = 0;
    knuckles_charge_heat(&work, record);
    CHECK_INT(work.mode, KNUCKLES_HOMING);
    CHECK_INT(record->anim.action, ACTION_HOMING);
    CHECK_INT(KNUCKLES_VARS(&work)->homing_steps, 180);
    CHECK_INT(CHARGE(record), -1);
    CHECK_INT(pulses_out, 1);
    CHECK_INT(trails_cleared, 1);
    CHECK_INT(heard, 31U + (SE_HEAT * 7));
    /* short of full, it's only lost */
    record = place_heat(KNUCKLES_STAND, 119);
    pad_records[0].on = 0;
    knuckles_charge_heat(&work, record);
    CHECK_INT(work.mode, KNUCKLES_STAND);
    CHECK_INT(CHARGE(record), -1);
    CHECK_INT(pulses_out, 0);
    CHECK_INT(heard, 31U + (SE_HEAT * 7));
    /* as it is off the ground, in other modes and, unheard, as he digs */
    record = place_heat(KNUCKLES_STAND, 10);
    work.flags = 0;
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), -1);
    record = place_heat(KNUCKLES_JUMP, 10);
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), -1);
    record = place_heat(KNUCKLES_DIG_DOWN, 10);
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), -1);
    CHECK_INT(heard, 1);
}

TEST(some_things_leave_his_heat_alone)
{
    struct player *record = place_heat(KNUCKLES_PUNCH, 10);

    knuckles_charge_heat(&work, NULL);
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), 10);
    record = place_heat(KNUCKLES_HOMING, 10);
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), 10);
    record = place_heat(KNUCKLES_STAND, -1);
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), -1);
    CHECK_INT(heard, 0);
    record = place_heat(KNUCKLES_STAND, 10);
    record->upgrades = 0;
    knuckles_charge_heat(&work, record);
    CHECK_INT(CHARGE(record), -1);
    CHECK_INT(heard, 0);
}

/* ---- his punches -----------------------------------------------------------
 */

TEST(a_press_chains_his_punches)
{
    struct player *record = place_him(ACTION_PUNCH_1, 19.5F);

    knuckles_actions[ACTION_PUNCH_1].next = 0;
    CHARGE(record) = 9;
    knuckles_punch_next(&work, &motion, record);
    CHECK_INT(knuckles_actions[ACTION_PUNCH_1].next, 0);
    CHECK_INT(CHARGE(record), 9);
    pad_records[0].press = pad_action_buttons;
    knuckles_punch_next(&work, &motion, record);
    CHECK_INT(knuckles_actions[ACTION_PUNCH_1].next, ACTION_PUNCH_2);
    CHECK_INT(CHARGE(record), 0);
    CHECK_INT(record->anim.action, ACTION_PUNCH_1);
    pad_records[0].press = 0;
    record->anim.frame = 20.0F;
    knuckles_punch_next(&work, &motion, record);
    CHECK_INT(record->anim.action, ACTION_PUNCH_2);
    CHECK_FLOAT(record->anim.frame, 0.0F);
    /* unmarked, a press then starts it */
    knuckles_actions[ACTION_PUNCH_2].next = 0;
    record->anim.frame = 25.0F;
    CHARGE(record) = 9;
    knuckles_punch_next(&work, &motion, record);
    CHECK_INT(record->anim.action, ACTION_PUNCH_2);
    pad_records[0].press = pad_action_buttons;
    knuckles_punch_next(&work, &motion, record);
    CHECK_INT(record->anim.action, ACTION_PUNCH_3);
    CHECK_INT(CHARGE(record), 0);
    record->anim.frame = 25.0F;
    knuckles_punch_next(&work, &motion, record);
    CHECK_INT(record->anim.action, ACTION_PUNCH_3);
}

/* a punch's row as the frames show it: the weld point it strikes from, the
 * frames it strikes on, its flash's frames and its wave's */
struct shown_punch {
    int point;
    Float hit_start, hit_end, flash_start, flash_end, wave, wave_y;
};

static const struct shown_punch shown_punches[10] = {
    {0, 2.0F, 20.0F, -1.0F, -1.0F, 8.0F, 0.0F},
    {1, 2.0F, 18.0F, -1.0F, -1.0F, 8.0F, 0.0F},
    {0, 2.0F, 49.0F, 18.0F, 22.0F, -1.0F, 0.0F},
    {1, 16.0F, 28.0F, 20.0F, 24.0F, -1.0F, 0.0F},
    {1, 16.0F, 38.0F, 17.0F, 23.0F, -1.0F, 0.0F},
    {0, 2.0F, 16.0F, -1.0F, -1.0F, 8.0F, 2.0F},
    {1, 2.0F, 16.0F, -1.0F, -1.0F, 4.0F, 2.0F},
    {0, 2.0F, 24.0F, 10.0F, 18.0F, -1.0F, 0.0F},
    {3, 8.0F, 20.0F, 10.0F, 16.0F, -1.0F, 0.0F},
    {1, 4.0F, 18.0F, 8.0F, 14.0F, -1.0F, 0.0F}};

/* he faces the way his model does, along -x */
static struct player *place_punch(int row, Float frame)
{
    struct player *record = place_him(ACTION_PUNCH_1 + row, frame);
    int i;

    work.ang.y = 0x8000;
    work.flags = PLAYER_GUARD;
    for (i = 0; i < 6; i++) {
        (&record->weld_point0)[i] = place((Float)i, 2.0F, 3.0F);
    }
    shapes[0].levels = SHAPE_ATTACK | SHAPE_GUARD;
    shapes[1].flags = 0;
    return record;
}

TEST(each_punch_strikes_flashes_and_waves_on_its_frames)
{
    int row, half;

    for (row = 0; row < 10; row++) {
        const struct shown_punch *shown = &shown_punches[row];
        Float x = 10.0F + (Float)shown->point;
        Float y = row == 4 ? 29.5F : 27.0F;

        for (half = 0; half < 104; half++) {
            Float frame = (Float)half * 0.5F;
            struct player *record = place_punch(row, frame);
            Bool hits = frame >= shown->hit_start && frame <= shown->hit_end;
            Bool waves = shown->wave >= 0.0F && frame >= shown->wave &&
                         frame < shown->wave + 1.0F;
            Bool flashes = shown->flash_start >= 0.0F &&
                           frame >= shown->flash_start &&
                           frame <= shown->flash_end;

            knuckles_punch(&work, &motion, record);
            CHECK_INT(shapes[0].levels & (SHAPE_ATTACK | SHAPE_GUARD),
                      hits ? GUARD(3) : 0);
            CHECK_INT(shapes[1].flags & SHAPE_OFF, hits ? 0 : SHAPE_OFF);
            CHECK_INT(work.flags & PLAYER_GUARD, hits ? PLAYER_GUARD : 0);
            if (hits) {
                check_spot(&shapes[1].center, x, y, 33.0F);
            }
            CHECK_INT(made, waves + flashes);
            if (waves) {
                CHECK(made_steps[0] == knuckles_punch_wave_step);
                CHECK_INT(made_flags[0], TASK_WORK);
                CHECK_INT(made_levels[0], 6);
                check_spot(&made_works[0].pos, x, y, 33.0F);
                check_spot((NJS_POINT3 *)&made_works[0].scl,
                           shown->wave_y != 0.0F ? 0.0F : -2.0F, shown->wave_y,
                           0.0F);
            }
            if (flashes) {
                CHECK(made_steps[0] == knuckles_fist_flash_step);
                CHECK_INT(made_flags[0], TASK_WORK);
                CHECK_INT(made_levels[0], 6);
                check_spot(&made_works[0].pos, x, y, 33.0F);
                CHECK_FLOAT(made_works[0].scl.x, 1.0F);
            }
            if (frame >= shown->hit_start && frame < shown->hit_start + 1.0F) {
                CHECK_INT(heard, row < 2    ? SE_PUNCH * 7
                                 : row == 2 ? (SE_PUNCH_LAST_VOICE * 7 * 31) +
                                                  (SE_PUNCH_LAST * 7)
                                            : 0);
                CHECK_INT(vibrations, row < 2 ? 1 : 0);
            } else {
                CHECK_INT(heard, 0);
            }
        }
    }
}

TEST(his_third_punch_drives_him_on)
{
    static const Float frames[] = {14.5F, 15.0F, 17.5F, 19.5F,
                                   20.0F, 29.5F, 30.0F, 40.0F};
    static const Float speeds[] = {8.0F, 0.0F, 2.0F, 3.6F,
                                   4.0F, 4.0F, 2.0F, 2.0F};
    int i;

    for (i = 0; i < 8; i++) {
        struct player *record = place_punch(2, frames[i]);
        Bool swinging = i == 4 || i == 5;

        record->speed.x = 8.0F;
        motion.speed.x = 5.0F;
        motion.speed.y = 1.0F;
        motion.speed.z = -10.0F;
        knuckles_punch(&work, &motion, record);
        CHECK_NEAR(record->speed.x, speeds[i], 1e-5F);
        CHECK_INT(dusts, swinging ? 2 : 0);
        CHECK_INT(swings, swinging);
        CHECK_INT(vibrations, swinging);
        if (swinging) {
            check_spot(&found_at, 10.0F, 22.0F, 30.0F);
            check_spot((NJS_POINT3 *)&dust_speeds[0], -1.0F, 0.0F, 2.0F);
            check_spot((NJS_POINT3 *)&dust_speeds[1], 0.0F, 0.0F, 0.0F);
        }
    }
}

/* ---- his glide and his climb -----------------------------------------------
 */

/* the way he faces after a glide at ang off a wall that faces along -x */
static int bounced(Angle ang)
{
    struct player *record = place_him(ACTION_GLIDE, 0.0F);
    NJS_VECTOR normal;
    int i;

    for (i = 0; i < PLAYER_HISTORY_STEPS; i++) {
        player_history_pos[i][0] = place(8.0F, 20.0F, 31.0F);
    }
    normal.x = -1.0F;
    normal.y = normal.z = 0.0F;
    work.ang.y = ang;
    LEAN(record) = 7;
    knuckles_glide_bounce(&work, &motion, record, &normal);
    CHECK_INT(motion.aim.y, work.ang.y);
    CHECK_INT(LEAN(record), 0);
    check_spot(&work.pos, 10.0F + 2.0F - 1.0F, 20.0F, 30.0F - 1.0F);
    return work.ang.y & 0xffff;
}

TEST(his_glide_turns_back_off_a_wall_or_along_it)
{
    CHECK_INT(bounced(0), 0x8000);
    CHECK_INT(bounced(0x1000), 0x7000);
    CHECK_INT(bounced(-0x1000), 0x9000);
    CHECK_INT(bounced(0x2000), 0x6000);
    CHECK_INT(bounced(0x2001), 0x4000);
    CHECK_INT(bounced(0x3000), 0x4000);
    CHECK_INT(bounced(-0x3000), 0xc000);
}

/* what he glides into, with a plane facing him n, its front at level */
static enum glide_hit glide_into(Float nx, Float ny, Float level, Sint32 flags)
{
    struct player *record = place_him(ACTION_GLIDE, 0.0F);

    record->consts.height = 8.0F;
    work.mode = KNUCKLES_GLIDE;
    add_plane(nx, ny, 0.0F, level, flags);
    return knuckles_glide_collide(&work, &motion, record);
}

TEST(his_glide_tells_what_it_runs_into)
{
    /* he reaches 4 ahead of his middle, and 4 round there */
    CHECK_INT(glide_into(-1.0F, 0.0F, -18.1F, 0), GLIDE_CLEAR);
    CHECK_INT(glide_into(-1.0F, 0.0F, -17.9F, WORLD_NO_CLIMB), GLIDE_BOUNCE);
    CHECK_INT(work.ang.y & 0xffff, 0x8000);
    CHECK_INT(glide_into(-1.0F, 0.0F, -17.9F, WORLD_LIQUID), GLIDE_WATER);
    CHECK_INT(work.ang.y, 0);
    /* a floor turns him, and a ceiling pushes him down */
    CHECK_INT(glide_into(0.0F, 1.0F, 21.1F, 0), GLIDE_BOUNCE);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK(work.pos.x != 10.0F);
    CHECK_INT(glide_into(0.0F, -1.0F, -28.0F, 0), GLIDE_BOUNCE);
    check_spot(&work.pos, 10.0F + 4.0F, 20.0F - 1.0F, 30.0F);
    CHECK_INT(work.ang.y, 0);
}

TEST(a_push_leaves_him_gliding)
{
    static const int kinds[4] = {COLLISION_PLAYER, COLLISION_ATTACK,
                                 COLLISION_ITEM, COLLISION_ENEMY};
    struct player *record;
    int i;

    for (i = 0; i < 5; i++) {
        record = place_him(ACTION_GLIDE, 0.0F);
        record->consts.height = 8.0F;
        work.mode = KNUCKLES_GLIDE;
        work.flags = PLAYER_GUARD | PLAYER_ATTACKING;
        collision.flags = COLLISION_PUSHED;
        if (i < 4) {
            collision.kind = (Sint8)kinds[i];
            CHECK_INT(knuckles_glide_collide(&work, &motion, record),
                      GLIDE_CLEAR);
            CHECK_INT(work.mode, KNUCKLES_GLIDE);
        } else {
            collision.kind = 99;
            CHECK_INT(knuckles_glide_collide(&work, &motion, record),
                      GLIDE_BOUNCE);
            CHECK_INT(work.mode, KNUCKLES_FALL);
            CHECK_INT(record->anim.action, ACTION_FALL);
            CHECK_INT(work.flags & (PLAYER_GUARD | PLAYER_ATTACKING), 0);
        }
    }
}

/* whether a plane facing n from his middle, far from it, is near him */
static Bool near_wall(Float nx, Float ny, Float nz, Float far)
{
    struct player *record = place_him(ACTION_CLING, 0.0F);

    record->consts.height = 5.0F;
    motion.speed.x = motion.speed.y = motion.speed.z = 50.0F;
    add_plane(nx, ny, nz, (nx * 10.0F) + (ny * 25.0F) + (nz * 30.0F) - far, 0);
    return knuckles_wall_near(&work, &motion, record);
}

TEST(a_wall_is_near_within_his_height_of_nine_points)
{
    CHECK_INT(near_wall(1.0F, 0.0F, 0.0F, 8.9F), TRUE);
    CHECK_INT(near_wall(1.0F, 0.0F, 0.0F, 9.1F), FALSE);
    CHECK_INT(near_wall(-1.0F, 0.0F, 0.0F, 8.9F), TRUE);
    CHECK_INT(near_wall(-1.0F, 0.0F, 0.0F, 9.1F), FALSE);
    CHECK_INT(near_wall(0.0F, 0.0F, 1.0F, 8.9F), TRUE);
    CHECK_INT(near_wall(0.0F, 0.0F, 1.0F, 9.1F), FALSE);
    CHECK_INT(near_wall(0.0F, 0.0F, -1.0F, 8.9F), TRUE);
    CHECK_INT(near_wall(0.0F, 0.0F, -1.0F, 9.1F), FALSE);
    CHECK_INT(near_wall(0.0F, 1.0F, 0.0F, 4.9F), TRUE);
    CHECK_INT(near_wall(0.0F, 1.0F, 0.0F, 5.1F), FALSE);
    place_him(ACTION_CLING, 0.0F)->consts.height = 5.0F;
    CHECK_INT(knuckles_wall_near(&work, &motion, motion.record), FALSE);
}

static int climbs(int action, Uint32 flags, Float x, Float z)
{
    struct player *record = place_him(action, 0.0F);

    work.flags = flags;
    record->speed.x = x;
    record->speed.z = z;
    record->action_speed = 9.0F;
    knuckles_set_climb_action(&work, record);
    return record->anim.action;
}

TEST(his_climb_shows_the_way_he_moves)
{
    CHECK_INT(climbs(ACTION_GRAB_WALL, PLAYER_ON_LAND, 1.0F, 0.0F),
              ACTION_GRAB_WALL);
    CHECK_INT(climbs(ACTION_CLIMB_OUT, PLAYER_ON_LAND, 1.0F, 0.0F),
              ACTION_CLIMB_OUT);
    CHECK_INT(climbs(ACTION_STAND, 0, 1.0F, 0.0F), ACTION_CLING);
    CHECK_INT(climbs(ACTION_STAND, PLAYER_ON_LAND, 0.0F, 0.0F), ACTION_CLING);
    CHECK_INT(climbs(ACTION_STAND, PLAYER_ON_LAND, -1.0F, 0.5F), ACTION_CLIMB);
    CHECK_FLOAT(motion.record->action_speed, 9.0F);
    CHECK_INT(climbs(ACTION_STAND, PLAYER_ON_LAND, 0.5F, 1.5F),
              ACTION_CLIMB_PLUS_Z);
    CHECK_FLOAT(motion.record->action_speed, 1.5F);
    CHECK_INT(climbs(ACTION_STAND, PLAYER_ON_LAND, 1.0F, -1.0F),
              ACTION_CLIMB_MINUS_Z);
    CHECK_FLOAT(motion.record->action_speed, 1.0F);
}

/* ---- his shapes ------------------------------------------------------------
 */

static void check_levels(int mode, Uint32 flags, Uint32 effects, Uint32 levels)
{
    struct player *record = place_him(ACTION_STAND, 0.0F);
    int i;

    work.mode = (Sint8)mode;
    work.flags = flags;
    record->effects = (Uint16)effects;
    shapes[0].levels = SHAPE_ATTACK | SHAPE_GUARD;
    for (i = 0; i < 4; i++) {
        shapes[i].flags = 0;
    }
    knuckles_set_shapes(&work, record);
    CHECK_INT(shapes[0].levels, levels);
    CHECK_INT(shapes[0].flags & SHAPE_OFF, 0);
    for (i = 1; i < 4; i++) {
        CHECK_INT(shapes[i].flags & SHAPE_OFF, SHAPE_OFF);
    }
}

TEST(his_shapes_go_with_what_he_does)
{
    struct player *record;

    check_levels(KNUCKLES_STAND, 0, 0, 0);
    check_levels(KNUCKLES_STAND, 0, PLAYER_INVINCIBLE, ATTACK(3) | GUARD(3));
    check_levels(KNUCKLES_STAND, PLAYER_BALL, 0, ATTACK(1) | GUARD(1));
    check_levels(KNUCKLES_HOMING, 0, 0, ATTACK(3) | GUARD(3));
    check_levels(KNUCKLES_MODULE_POSE, 0, 0, GUARD(1));
    /* a punch's row leaves them */
    record = place_him(ACTION_PUNCH_ROWS_LAST, 0.0F);
    shapes[1].flags = 0;
    knuckles_set_shapes(&work, record);
    CHECK_INT(shapes[1].flags & SHAPE_OFF, 0);
    /* and gliding, they reach ahead and behind */
    record = place_him(ACTION_GLIDE, 0.0F);
    work.ang.y = 0x2000;
    record->effects = PLAYER_INVINCIBLE;
    knuckles_set_shapes(&work, record);
    CHECK_INT(shapes[0].levels & (SHAPE_ATTACK | SHAPE_GUARD), GUARD(3));
    CHECK_INT(shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(shapes[2].flags & SHAPE_OFF, 0);
    CHECK_INT(shapes[3].flags & SHAPE_OFF, 0);
    check_spot(&shapes[2].center, 10.0F + 1.41421F, 25.0F, 30.0F + 1.41421F);
    check_spot(&shapes[3].center, 10.0F - 3.35876F, 24.25F, 30.0F - 3.35876F);
}

/* ---- his digs --------------------------------------------------------------
 */

/* he tries to dig on floors 0 and 1 below him, or none for flags -1 */
static struct player *place_dig(Sint32 flags0, Sint32 flags1)
{
    struct player *record = place_him(ACTION_STAND, 0.0F);

    record->upgrades = PLAYER_KNUCKLES_SHOVEL_CLAWS;
    record->consts.height = 8.0F;
    record->speed.x = record->speed.y = record->speed.z = 1.0F;
    work.flags = PLAYER_ON_LAND;
    work.mode = KNUCKLES_STAND;
    pad_records[0].on = pad_action_buttons;
    pad_records[0].press = pad_jump_buttons;
    KNUCKLES_VARS(&work)->depth = 5.0F;
    KNUCKLES_VARS(&work)->steps = 6;
    if (flags0 != -1) {
        add_plane(0.0F, 1.0F, 0.0F, 19.0F, flags0);
    }
    if (flags1 != -1) {
        add_plane(0.0F, 1.0F, 0.0F, 17.0F, flags1);
    }
    return record;
}

static void check_digs(struct player *record, Bool digs)
{
    CHECK_INT(knuckles_try_dig(&work, &motion, record), TRUE);
    CHECK_INT(work.mode, digs ? KNUCKLES_DIG_DOWN : KNUCKLES_DIG_FAIL);
    CHECK_INT(record->anim.action, digs ? ACTION_DIG_START : ACTION_DIG_FAIL);
    if (digs) {
        CHECK_INT(heard, SE_DIG_START * 7);
        CHECK_FLOAT(record->speed.x, 0.0F);
        CHECK_FLOAT(record->speed.y, 0.0F);
        CHECK_FLOAT(record->speed.z, 0.0F);
        CHECK_FLOAT(KNUCKLES_VARS(&work)->depth, 0.0F);
        CHECK_INT(KNUCKLES_VARS(&work)->steps, 0);
    } else {
        CHECK_FLOAT(record->speed.x, 1.0F);
#ifdef SA_US
        CHECK_INT(heard, SE_DIG_FAIL * 7);
#endif
    }
}

TEST(he_digs_where_the_nearest_ground_lets_him)
{
    static struct collision_work under;
    static struct collision_shape under_shape;
    struct player *record;

    check_digs(place_dig(WORLD_DIGGABLE, -1), TRUE);
    check_digs(place_dig(0, -1), FALSE);
    check_digs(place_dig(WORLD_DIGGABLE | WORLD_MOVES, -1), FALSE);
    check_digs(place_dig(-1, -1), FALSE);
    check_digs(place_dig(WORLD_DIGGABLE, 0), TRUE);
    check_digs(place_dig(0, WORLD_DIGGABLE), FALSE);
    /* on a task he needs one that he can dig */
    record = place_dig(WORLD_DIGGABLE, -1);
    work.flags = PLAYER_ON_TASK;
    under.shapes = &under_shape;
    collision.hit = &under;
    under_shape.flags = 0;
    CHECK_INT(knuckles_try_dig(&work, &motion, record), FALSE);
    under_shape.flags = SHAPE_DIGGABLE;
    check_digs(record, TRUE);
    /* without the claws, the hold, the press or the ground he doesn't try */
    record = place_dig(WORLD_DIGGABLE, -1);
    record->upgrades = PLAYER_KNUCKLES_FIGHTING_GLOVES;
    CHECK_INT(knuckles_try_dig(&work, &motion, record), FALSE);
    record = place_dig(WORLD_DIGGABLE, -1);
    pad_records[0].on = 0;
    CHECK_INT(knuckles_try_dig(&work, &motion, record), FALSE);
    record = place_dig(WORLD_DIGGABLE, -1);
    pad_records[0].press = 0;
    CHECK_INT(knuckles_try_dig(&work, &motion, record), FALSE);
    record = place_dig(WORLD_DIGGABLE, -1);
    work.flags = 0;
    CHECK_INT(knuckles_try_dig(&work, &motion, record), FALSE);
    CHECK_INT(work.mode, KNUCKLES_STAND);
    CHECK_INT(heard, 0);
}

/* the next rand gives value, by the inverse of what it multiplies by */
static void draw_next(int value)
{
    drawn = (((Uint32)value << 16) - 12345U) * 4005161829U;
    CHECK_INT(rand(), value);
    drawn = (((Uint32)value << 16) - 12345U) * 4005161829U;
}

/* a dig whose chance is fraction, with the chances anywhere. the sound that
 * waits is returned */
static int dig_finds(Float fraction, int stage)
{
    struct player *record = place_him(ACTION_DIG, 0.0F);

    stage_act = STAGE_ACT(stage, 1);
    knuckles_dig_forced = FALSE;
    memcpy(knuckles_dig_chances, knuckles_dig_chances_anywhere,
           sizeof knuckles_dig_chances);
    draw_next((int)(fraction * 32768.0F));
    knuckles_dig_find(&work, &motion, record);
    CHECK_INT(made, 1);
    CHECK(made_steps[0] == knuckles_sound_step);
    CHECK_INT(made_flags[0], TASK_WORK);
    CHECK_INT(made_levels[0], 6);
    CHECK_INT(TASK_TIMER(&made_works[0]), 60);
    CHECK_INT(heard, 0);
    return made_works[0].ang.x;
}

TEST(a_digs_finds_go_by_their_chances)
{
    CHECK_INT(dig_finds(0.0F, STAGE_WINDY), SE_DUG_ITEM);
    CHECK_INT(animals, 1);
    check_spot(&found_at, 10.0F, 20.0F, 30.0F);
    CHECK_INT(dig_finds(0.019F, STAGE_WINDY), SE_DUG_ITEM);
    CHECK_INT(animals, 1);
    CHECK_INT(dig_finds(0.021F, STAGE_WINDY), SE_DUG_ITEM);
    CHECK_INT(boxes, 1);
    CHECK_INT(animals, 0);
    check_spot(&found_at, 10.0F, 20.0F, 30.0F);
    CHECK_INT(dig_finds(0.069F, STAGE_WINDY), SE_DUG_ITEM);
    CHECK_INT(boxes, 1);
    CHECK_INT(dig_finds(0.071F, STAGE_WINDY), SE_DUG_ITEM);
    CHECK_INT(fountains, 1);
    check_spot(&found_at, 10.0F, 20.0F, 30.0F);
    CHECK_INT(dig_finds(0.099F, STAGE_WINDY), SE_DUG_ITEM);
    CHECK_INT(fountains, 1);
    CHECK_INT(dig_finds(0.101F, STAGE_WINDY), SE_DUG_RINGS);
    CHECK_INT(rings_strewn, 10);
    check_spot(&found_at, 10.0F, 12.0F, 30.0F);
    CHECK_INT(dig_finds(0.179F, STAGE_WINDY), SE_DUG_RINGS);
    CHECK_INT(rings_strewn, 10);
    CHECK_INT(dig_finds(0.181F, STAGE_WINDY), SE_DUG_RINGS);
    CHECK_INT(rings_strewn, 5);
    check_spot(&found_at, 10.0F, 12.0F, 30.0F);
    CHECK_INT(dig_finds(0.299F, STAGE_WINDY), SE_DUG_RINGS);
    CHECK_INT(rings_strewn, 5);
    CHECK_INT(dig_finds(0.301F, STAGE_WINDY), SE_DUG_RINGS);
    CHECK_INT(rings_strewn, 1);
    check_spot(&found_at, 10.0F, 12.0F, 30.0F);
    CHECK_INT(dig_finds(0.499F, STAGE_WINDY), SE_DUG_RINGS);
    CHECK_INT(rings_strewn, 1);
    CHECK_INT(dig_finds(0.501F, STAGE_WINDY), SE_DUG_NOTHING);
    CHECK_INT(dig_finds(0.99F, STAGE_WINDY), SE_DUG_NOTHING);
    CHECK_INT(rings_strewn + boxes + animals + fountains, 0);
}

TEST(rare_animals_hide_in_five_stages)
{
    static const int stages[5] = {STAGE_WINDY, STAGE_MOUNTAIN, STAGE_RUIN,
                                  STAGE_ICECAP, STAGE_FINAL};
    int stage, i;

    for (stage = 1; stage <= STAGE_FINAL + 1; stage++) {
        Bool lives = FALSE;

        for (i = 0; i < 5; i++) {
            lives |= stages[i] == stage;
        }
        CHECK_INT(dig_finds(0.01F, stage),
                  lives ? SE_DUG_ITEM : SE_DUG_NOTHING);
        CHECK_INT(animals, lives);
    }
}

TEST(a_dug_box_holds_one_of_six_items)
{
    static const enum item_kind kinds[6] = {
        ITEM_SPEED_UP, ITEM_INVINCIBLE, ITEM_BARRIER,
        ITEM_1UP,      ITEM_EXPLOSION,  ITEM_MAGNETIC_BARRIER};
    int i, second;

    for (i = 0; i < 500; i++) {
        struct player *record = place_him(ACTION_DIG, 0.0F);

        /* only a box is to be found */
        memset(knuckles_dig_chances, 0, sizeof knuckles_dig_chances);
        knuckles_dig_chances[DIG_ITEM_BOX] = 1.0F;
        draw_next(1 + (i * 65));
        rand();
        second = rand();
        draw_next(1 + (i * 65));
        knuckles_dig_find(&work, &motion, record);
        CHECK_INT(boxes, 1);
        CHECK_INT(box_kind, kinds[(int)((double)second * 5.94 / 32768.0)]);
    }
}

TEST(a_forced_dig_only_sounds)
{
    struct player *record = place_him(ACTION_DIG, 0.0F);

    knuckles_force_dig(KNUCKLES_DIG_SOUND_NOTHING);
    knuckles_dig_find(&work, &motion, record);
    CHECK_INT(heard, SE_DUG_NOTHING * 7);
    heard = 0;
    knuckles_force_dig(KNUCKLES_DIG_SOUND_ITEM);
    knuckles_dig_find(&work, &motion, record);
    CHECK_INT(heard, SE_DUG_ITEM * 7);
    heard = 0;
    knuckles_force_dig(99);
    knuckles_dig_find(&work, &motion, record);
    CHECK_INT(heard, 0);
    CHECK_INT(made, 0);
    CHECK_INT(rings_strewn + boxes + animals + fountains, 0);
}

TEST(a_finds_sound_waits_sixty_steps)
{
    static struct task sounder;
    static struct task_work sounder_work;

    heard = 0;
    killed = NULL;
    sounder.work = &sounder_work;
    TASK_TIMER(&sounder_work) = 2;
    sounder_work.ang.x = SE_DUG_ITEM;
    knuckles_sound_step(&sounder);
    CHECK_INT(heard, 0);
    CHECK_PTR(killed, NULL);
    knuckles_sound_step(&sounder);
    CHECK_INT(heard, SE_DUG_ITEM * 7);
    CHECK_PTR(killed, &sounder);
}

/* the chances at x, z, scale of the row given, where he last dug out at
 * 1000, 20, 1000 */
static void check_chances(Float x, Float z, const Float *row, Float scale)
{
    int i;

    place_him(ACTION_DIG, 0.0F);
    work.pos.x = x;
    work.pos.z = z;
    knuckles_dig_last_pos = place(1050.0F, 20.0F, 1050.0F);
    for (i = 0; i < DIG_FINDS; i++) {
        knuckles_dig_chances[i] = 9.0F;
    }
    knuckles_set_dig_chances(&work);
    for (i = 0; i < DIG_FINDS; i++) {
        CHECK_NEAR(knuckles_dig_chances[i], row[i] * scale, 1e-6F);
    }
}

TEST(a_digs_chances_go_by_where_he_is)
{
    static const Float anywhere[DIG_FINDS] = {0.0F,  0.2F,  0.12F, 0.08F,
                                              0.03F, 0.05F, 0.02F};
    static const Float near[DIG_FINDS] = {0.0F, 0.7F};
    static const Float on[DIG_FINDS] = {0.0F, 0.15F, 0.04F, 0.01F,
                                        0.0F, 0.0F,  0.3F};

    check_chances(250.0F, 250.0F, anywhere, 1.0F);
    check_chances(300.0F, 320.5F, anywhere, 1.0F);
    check_chances(300.0F, 319.5F, near, 1.0F);
    check_chances(280.5F, 300.0F, near, 1.0F);
    check_chances(300.0F, 304.5F, near, 1.0F);
    check_chances(300.0F, 303.5F, on, 1.0F);
    check_chances(296.5F, 300.0F, on, 1.0F);
    check_chances(300.0F, 304.0F, near, 1.0F);
    check_chances(300.0F, 320.0F, anywhere, 1.0F);
    /* where he dug last, less, for 15 around */
    check_chances(1050.0F, 1050.0F, anywhere, 0.0F);
    check_chances(1057.5F, 1050.0F, anywhere, 0.0F);
    check_chances(1060.0F, 1050.0F, anywhere, 0.25F);
    check_chances(1050.0F, 1064.0F, anywhere, 0.75F);
    check_chances(1050.0F, 1065.5F, anywhere, 1.0F);
}

TEST(he_is_outside_the_zones_with_none_above_or_below)
{
    static NJS_OBJECT zone_object;
    static struct death_zone zones[4];
    static struct death_zone *acts[2];

    place_him(ACTION_DIG, 0.0F);
    hunter = CHARACTER_KNUCKLES;
    stage_act = STAGE_ACT(STAGE_MOUNTAIN, 1);
    death_zones[STAGE_MOUNTAIN] = NULL;
    CHECK_INT(knuckles_outside_zones(&work), FALSE);
    death_zones[STAGE_MOUNTAIN] = acts;
    CHECK_INT(knuckles_outside_zones(&work), FALSE);
    acts[1] = zones;
    CHECK_INT(knuckles_outside_zones(&work), FALSE);
    zones[0].object = zones[1].object = zones[2].object = &zone_object;
    zones[0].characters = zones[2].characters = 1 << CHARACTER_KNUCKLES;
    zones[1].characters = ~(1U << CHARACTER_KNUCKLES);
    CHECK_INT(knuckles_outside_zones(&work), TRUE);
    CHECK_INT(down_checks, 2);
    down_checks = 0;
    floors_found = 2;
    CHECK_INT(knuckles_outside_zones(&work), FALSE);
    down_checks = 0;
    floors_found = 1;
    CHECK_INT(knuckles_outside_zones(&work), FALSE);
    CHECK_INT(down_checks, 1);
}

/* ---- his stand and his walk ------------------------------------------------
 */

static int stood(int action, int degrees, int idle, Uint32 flags)
{
    struct player *record = place_him(action, 0.0F);
    Float tip = (Float)degrees * 3.14159265F / 180.0F;

    work.ang.y = 0x1000;
    world_gravity.x = world_gravity.z = 0.0F;
    world_gravity.y = -1.0F;
    record->ground_normal.x = -sinf(tip);
    record->ground_normal.y = cosf(tip);
    record->ground_normal.z = 0.0F;
    record->ground_flags = flags;
    record->idle_steps = (Uint16)idle;
    knuckles_set_stand_action(&work, &motion, record);
    return record->anim.action;
}

TEST(he_stands_by_the_slope_and_fidgets_in_time)
{
    static const int kept[] = {ACTION_LAND,       ACTION_STAND_LANDED,
                               ACTION_STAND_ONCE, ACTION_FIDGET_START,
                               ACTION_FIDGET,     ACTION_FIDGET_END};
    int i;

    CHECK_INT(stood(ACTION_WALK, 0, 5, 0), ACTION_STAND);
    CHECK_INT(motion.record->idle_steps, 6);
    for (i = 0; i < 6; i++) {
        CHECK_INT(stood(kept[i], 0, 5, 0), kept[i]);
    }
    CHECK_INT(stood(ACTION_UNCURL, 0, 5, 0), ACTION_UNCURL);
    CHECK_INT(motion.record->idle_steps, 5);
    CHECK_INT(stood(ACTION_STAND, 0, FIDGET_STEPS, 0), ACTION_STAND);
    CHECK_INT(stood(ACTION_STAND, 0, FIDGET_STEPS + 1, 0), ACTION_FIDGET_START);
    CHECK_INT(motion.record->idle_steps, 1);
    CHECK_INT(stood(ACTION_WALK, 24, 5, 0), ACTION_STAND);
    CHECK_INT(stood(ACTION_WALK, 26, 5, 0), ACTION_STAND_UPHILL);
    CHECK_INT(stood(ACTION_WALK, 44, 5, 0), ACTION_STAND_UPHILL);
    CHECK_INT(stood(ACTION_WALK, -44, 5, 0), ACTION_STAND_DOWNHILL);
    CHECK_INT(stood(ACTION_WALK, 46, 5, 0), ACTION_WALK);
    CHECK_INT(stood(ACTION_WALK, 30, 5, WORLD_NO_SLOPE), ACTION_WALK);
}

static int walks(int action, Uint32 flags, Float speed, Float slip)
{
    struct player *record = place_him(action, 0.0F);

    work.flags = flags;
    record->speed.x = speed;
    motion.slip = slip;
    record->consts.trot_speed = 1.0F;
    record->consts.running_speed = 2.0F;
    record->consts.sprint_speed = 3.0F;
    record->consts.full_speed = 4.0F;
    record->action_speed = 9.0F;
    knuckles_set_walk_action(&work, &motion, record);
    return record->anim.action;
}

TEST(his_walk_shows_his_speed)
{
    CHECK_INT(walks(ACTION_STAND, 0, 1.0F, 0.0F), ACTION_WALK);
    CHECK_INT(walks(ACTION_STAND, 0, 1.1F, 0.0F), ACTION_TROT);
    CHECK_INT(walks(ACTION_STAND, 0, 2.0F, 0.0F), ACTION_TROT);
    CHECK_INT(walks(ACTION_STAND, 0, 2.1F, 0.0F), ACTION_RUN);
    CHECK_INT(walks(ACTION_STAND, 0, 3.0F, 0.0F), ACTION_RUN);
    CHECK_INT(walks(ACTION_STAND, 0, 3.1F, 0.0F), ACTION_SPRINT);
    CHECK_INT(walks(ACTION_STAND, 0, 4.0F, 0.0F), ACTION_SPRINT);
    CHECK_INT(walks(ACTION_STAND, 0, 1.75F, 0.5F), ACTION_FULL_SPEED);
    CHECK_FLOAT(motion.record->action_speed, 11.75F);
    CHECK_INT(walks(ACTION_STAND, PLAYER_HOLDING, 2.0F, 0.0F),
              ACTION_HOLD_WALK);
    CHECK_INT(walks(ACTION_STAND, PLAYER_HOLDING, 2.1F, 0.0F), ACTION_HOLD_RUN);
    CHECK_INT(walks(ACTION_UNCURL, 0, 1.0F, 0.0F), ACTION_UNCURL);
    CHECK_INT(walks(ACTION_TURN, 0, 1.0F, 0.0F), ACTION_TURN);
    CHECK_INT(walks(ACTION_HOLD_TURN, 0, 1.0F, 0.0F), ACTION_HOLD_TURN);
    CHECK_FLOAT(motion.record->action_speed, 9.0F);
}

/* ---- his homing, his glide's start and his grab of a wall ------------------
 */

static int trails, bursts;

void knuckles_trail_draw(struct task_work *drawn_work)
{
    CHECK_PTR(drawn_work, &work);
    trails++;
}

void knuckles_make_burst(NJS_POINT3 *pos, int unused)
{
    CHECK_PTR(pos, &work.pos);
    CHECK_INT(unused, 0);
    bursts++;
}

static struct task_work goals[2];
static struct collision_work goal_collisions[2];
static struct collision_shape goal_shapes[2];

/* two targets, both along z from him: 0 by its shape's own place, 1 by its
 * place and its shape's */
static void place_goals(Float far0, Float far1)
{
    int i;

    place_him(ACTION_HOMING, 0.0F);
    trails = bursts = 0;
    memset(goals, 0, sizeof goals);
    memset(goal_shapes, 0, sizeof goal_shapes);
    for (i = 0; i < 2; i++) {
        goals[i].collision = &goal_collisions[i];
        goal_collisions[i].shapes = &goal_shapes[i];
        near_tasks[i].work = &goals[i];
    }
    near_tasks[2].work = NULL;
    near_tasks[0].distance = far0;
    near_tasks[1].distance = far1;
    goal_shapes[0].flags = SHAPE_IN_WORLD;
    goal_shapes[0].center = place(10.0F, 20.0F, 90.0F);
    goals[0].pos = place(500.0F, 0.0F, 0.0F);
    goal_shapes[1].center = place(-10.0F, 0.0F, 0.0F);
    goals[1].pos = place(20.0F, 0.0F, -40.0F);
}

TEST(he_homes_in_on_the_nearest_target)
{
    place_goals(3600.0F, 4900.0F);
    CHECK_PTR(knuckles_home(&work), &goals[0]);
    CHECK_INT(work.ang.y, 0x1000);
    CHECK_INT(trails, 1);
    CHECK_INT(bursts, 0);
    place_goals(3600.0F, 3500.0F);
    CHECK_PTR(knuckles_home(&work), &goals[1]);
    CHECK_INT(work.ang.y, 0xf000);
    /* near it, he bursts; and past 400 there's none */
    place_goals(225.0F, 3500.0F);
    CHECK_PTR(knuckles_home(&work), &goals[0]);
    CHECK_INT(bursts, 1);
    place_goals(226.0F, 3500.0F);
    knuckles_home(&work);
    CHECK_INT(bursts, 0);
    place_goals(160000.0F, 160000.0F);
    CHECK_PTR(knuckles_home(&work), NULL);
    CHECK_INT(work.ang.y, 0);
    CHECK_INT(trails, 0);
    CHECK_INT(bursts, 0);
    /* of two as near, the first */
    place_goals(3600.0F, 3600.0F);
    CHECK_PTR(knuckles_home(&work), &goals[0]);
    place_goals(160000.0F, 159999.0F);
    CHECK_PTR(knuckles_home(&work), &goals[1]);
}

TEST(his_grab_of_a_wall_puts_him_on_it)
{
    struct player *record = place_him(ACTION_GLIDE, 0.0F);

    record->contact->hit.ang_x = 0x123;
    record->contact->hit.ang_z = 0x456;
    record->contact->hit.point = place(1.0F, 2.0F, 3.0F);
    record->speed.x = record->speed.y = record->speed.z = 4.0F;
    work.flags = PLAYER_GUARD;
    knuckles_start_climb(&work, &motion, record);
    CHECK_INT(work.flags & (PLAYER_GUARD | PLAYER_ON_LAND), PLAYER_ON_LAND);
    CHECK_INT(work.mode, KNUCKLES_CLIMB);
    CHECK_INT(record->anim.action, ACTION_GRAB_WALL);
    CHECK_INT(work.ang.x, 0x123);
    CHECK_INT(work.ang.z, 0x456);
    check_spot(&work.pos, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(record->speed.x, 0.0F);
    CHECK_FLOAT(record->speed.y, 4.0F);
    CHECK_FLOAT(record->speed.z, 0.0F);
}

TEST(his_glide_starts_no_slower_than_he_runs)
{
    struct player *record = place_him(ACTION_FALL, 0.0F);

    record->consts.running_speed = 2.0F;
    record->speed.x = 1.0F;
    record->speed.y = 3.0F;
    LEAN(record) = 5;
    knuckles_glide_start(&work, &motion, record);
    CHECK_FLOAT(record->speed.x, 2.0F);
    CHECK_FLOAT(record->speed.y, 0.0F);
    CHECK_INT(LEAN(record), 0);
    CHECK_INT(heard, SE_GLIDE_START * 7);
    record->speed.x = 3.0F;
    knuckles_glide_start(&work, &motion, record);
    CHECK_FLOAT(record->speed.x, 3.0F);
}

/* ---- his hunt's picks, and the radar's lines -------------------------------
 */

/* most picks in an act: the last place of each group ever picked, or -1 */
static void picks_reach(int act, Bool claws, int first, int buried, int second,
                        int third)
{
    int last[4] = {-1, -1, -1, -1};
    int i, j;

    hunt();
    stage_act = act;
    story_flags[FLAG_KNUCKLES_SHOVEL_CLAWS] = claws;
    for (i = 0; i < 1000; i++) {
        CHECK(knuckles_pick_pieces());
        for (j = 0; j < 3; j++) {
            int group = (knuckles_pieces[j].id >> 4) - 1;
            int place = knuckles_pieces[j].id & 15;

            CHECK(group >= 0 && group < 4);
            if (place > last[group]) {
                last[group] = place;
            }
        }
    }
    CHECK_INT(last[0], first);
    CHECK_INT(last[1], buried);
    CHECK_INT(last[2], second);
    CHECK_INT(last[3], third);
}

TEST(each_act_has_places_of_its_own_to_pick)
{
    picks_reach(STAGE_ACT(STAGE_MOUNTAIN, 2), TRUE, 5, 5, 5, 2);
    picks_reach(STAGE_ACT(STAGE_HIGHWAY, 2), TRUE, 5, -1, 11, 2);
    picks_reach(STAGE_ACT(STAGE_CASINO, 0), TRUE, 5, -1, 4, 2);
    picks_reach(STAGE_ACT(STAGE_SKY_DECK, 2), TRUE, 2, 3, 7, 5);
    picks_reach(STAGE_ACT(STAGE_RUIN, 1), TRUE, 5, 5, 5, 2);
    picks_reach(STAGE_ACT(STAGE_RUIN, 1), FALSE, 5, -1, 5, 2);
}

TEST(ids_past_the_hunts_are_no_pieces)
{
    static const int ids[2] = {PIECE_ID_FIRST - 1, PIECE_ID_LAST + 1};
    NJS_POINT3 at = place(1.0F, 2.0F, 3.0F);
    int i;

    for (i = 0; i < 2; i++) {
        hunt();
        knuckles_pieces[0].id = ids[i];
        CHECK(!knuckles_find_piece(ids[i], &at));
        CHECK(!knuckles_mark_piece(ids[i], &at));
        CHECK(!knuckles_take_piece(ids[i], &at));
    }
    for (i = 0; i < 2; i++) {
        int id = i ? PIECE_ID_LAST : PIECE_ID_FIRST;

        hunt();
        heard = 0;
        knuckles_pieces[0].id = id;
        CHECK(knuckles_find_piece(id, &at));
        CHECK(knuckles_mark_piece(id, &at));
        CHECK(knuckles_take_piece(id, &at));
        CHECK_INT(heard, SE_PIECE * 7);
    }
}

static int printed, printed_words, lines_drawn;
static Int printed_at[16];
static Uint32 printed_values[16];

void njPrintC(Int loc, const char *s)
{
    static const char *const words[4] = {"id", "bo", "ps", "cp"};

    CHECK_INT(loc, NJM_LOCATION(2 + (3 * (printed_words & 3)), 18));
    CHECK_STR(s, words[printed_words & 3]);
    printed_words++;
}

void njPrintH(Int loc, Uint32 val, Int digit)
{
    CHECK_INT(digit, (printed & 3) == 0 ? 2 : 1);
    printed_at[printed & 15] = loc;
    printed_values[printed++ & 15] = val;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &knuckles_piece_lines[2]);
    CHECK_INT(n, 1);
    CHECK_INT(attr, 0);
    lines_drawn++;
}

TEST(the_debug_view_lists_the_pieces)
{
    static const int columns[4] = {2, 6, 9, 12};
    NJS_POINT3 at = place(1.0F, 2.0F, 30.0F);
    int i, j;

    radar_begin();
    work.pos = place(4.0F, 5.0F, 6.0F);
    printed = printed_words = lines_drawn = 0;
    knuckles_radar_step(&radar);
    CHECK_INT(printed, 0);
    CHECK_INT(printed_words, 0);
    debug_hidden = 0;
    CHECK(knuckles_find_piece(knuckles_pieces[2].id, &at));
    CHECK(knuckles_mark_piece(knuckles_pieces[2].id, &at));
    knuckles_pieces[0].found = TRUE;
    knuckles_pieces[0].taken = TRUE;
    knuckles_radar_step(&radar);
    CHECK_INT(printed_words, 4);
    CHECK_INT(printed, 12);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            CHECK_INT(printed_at[(i * 4) + j],
                      NJM_LOCATION(columns[j], 20 + i));
        }
        CHECK_INT(printed_values[i * 4], knuckles_pieces[i].id);
        CHECK_INT(printed_values[(i * 4) + 1], i == 0);
        CHECK_INT(printed_values[(i * 4) + 2], i != 1);
        CHECK_INT(printed_values[(i * 4) + 3], i == 2);
    }
    CHECK_INT(lines_drawn, 1);
    check_spot(&knuckles_piece_line[0], 1.0F, 2.0F, 30.0F);
    check_spot(&knuckles_piece_line[1], 4.0F, 5.0F, 6.0F);
}

TEST(a_beep_swells_its_own_sprite)
{
    radar_begin();
    sprite_at(120.0F);
    RADAR_VARS(&radar_work)->pulse[2] = 0;
    TASK_TIMER(&radar_work) = 10;
    knuckles_radar_step(&radar);
    CHECK_INT(RADAR_VARS(&radar_work)->pulse[2], 76 - 10 - 5);
    CHECK_INT(RADAR_VARS(&radar_work)->pulse[0], 0);
    knuckles_radar_step(&radar);
    CHECK_NEAR(radar_scale, 0.5F + (61.0F * 0.005F), 1e-5F);
}

TEST(a_buried_piece_is_felt_by_knuckles_alone)
{
    NJS_POINT3 at = place(5.0F, 0.0F, 0.0F);

    hunt();
    knuckles_pieces[1].id = PIECE_BURIED | 2;
    CHECK(knuckles_find_piece(PIECE_BURIED | 2, &at));
    CHECK(knuckles_buried_piece_near(&at));
    PLAYER_VARS(&work)->character = CHARACTER_SONIC;
    CHECK(!knuckles_buried_piece_near(&at));
    PLAYER_VARS(&work)->character = CHARACTER_KNUCKLES;
    knuckles_pieces_picked = FALSE;
    CHECK(!knuckles_buried_piece_near(&at));
    knuckles_pieces_picked = TRUE;
    knuckles_pieces_taken = 3;
    CHECK(!knuckles_buried_piece_near(&at));
    knuckles_pieces_taken = 2;
    CHECK(knuckles_buried_piece_near(&at));
}

/* ---- what his heat shows ---------------------------------------------------
 */

static int motes, auras;
static Float mote, aura;

void knuckles_make_mote(Float charge)
{
    motes++;
    mote = charge;
}

void knuckles_draw_aura(NJS_POINT3 *pos, Float pulse)
{
    CHECK_PTR(pos, &work.collision->shapes->center);
    auras++;
    aura = pulse;
}

TEST(his_heat_shows_a_mote_every_fourth_step_then_an_aura)
{
    struct task heat = {0};
    struct task_work heat_work;
    Sint16 charge;

    place_him(ACTION_STAND, 0.0F);
    memset(&heat_work, 0, sizeof heat_work);
    heat.work = &heat_work;
    HEAT_VARS(&heat_work)->charge = &charge;
    motes = auras = 0;
    for (charge = 0; charge < KNUCKLES_CHARGED; charge++) {
        int before = motes;

        knuckles_heat_step(&heat);
        CHECK_INT(motes - before, charge != 0 && charge % 4 == 0);
        if (motes != before) {
            CHECK_NEAR(mote, (Float)charge / 120.0F, 1e-6F);
        }
    }
    CHECK_INT(auras, 0);
    motes = 0;
    heat_work.tick = 15;
    knuckles_heat_step(&heat);
    CHECK_INT(motes, 0);
    CHECK_INT(auras, 1);
    CHECK_NEAR(aura, 1.0F, 1e-4F);
    heat_work.tick = 47;
    knuckles_heat_step(&heat);
    CHECK_NEAR(aura, 0.0F, 1e-4F);
}

/* ---- his walk's stops, and the end of his climb ----------------------------
 */

static NJS_VECTOR walked_normal; /* of what pushes him back */

/* the mode he walks into: at speed, pushed back from the side by a firm
 * shape or not */
static int walked(Float speed, Sint32 flags, Sint32 hit_flags, Uint32 push)
{
    struct player *record = place_him(ACTION_WALK, 0.0F);

    work.mode = KNUCKLES_WALK;
    work.flags = flags | PLAYER_ON_LAND;
    work.timer = KNUCKLES_TIMER_HELD;
    hit_normal = walked_normal;
    record->speed.x = speed;
    record->consts.trot_speed = 1.0F;
    prop_setup(record);
    record->held = NULL;
    work.collision->flags = (Uint16)hit_flags;
    work.collision->hit = &prop_collision;
    work.collision->hit_shape = 0;
    prop_shapes[0].push = (Uint8)push;
    knuckles_choose_mode(&work, &motion, record);
    return work.mode;
}

TEST(he_pushes_only_what_pushes_back_from_the_side)
{
    int all = COLLISION_PUSHED | COLLISION_HIT_SIDE;

    CHECK_INT(walked(0.5F, 0, 0, PUSH_ALL), KNUCKLES_WALK);
    CHECK_INT(walked(0.5F, 0, COLLISION_PUSHED, PUSH_ALL), KNUCKLES_WALK);
    CHECK_INT(walked(0.5F, 0, COLLISION_HIT_SIDE, PUSH_ALL), KNUCKLES_WALK);
    CHECK_INT(walked(0.5F, 0, all, 0), KNUCKLES_WALK);
    /* head on, he pushes, unless he's hurt */
    walked_normal = place(-1.0F, 0.0F, 0.0F);
    CHECK_INT(walked(0.5F, 0, all, PUSH_ALL), KNUCKLES_PUSH);
    CHECK_INT(motion.record->anim.action, ACTION_PUSH_START);
    CHECK_INT(walked(0.5F, PLAYER_HURT, all, PUSH_ALL), KNUCKLES_WALK);
    walked_normal = place(0.0F, 0.0F, 1.0F);
    CHECK_INT(walked(0.5F, 0, all, PUSH_ALL), KNUCKLES_WALK);
}

/* the mode he walks into at speed with the stick held back */
static int skids(Float speed)
{
    struct player *record;

    walked(speed, 0, 0, 0);
    record = motion.record;
    heard = 0;
    work.mode = KNUCKLES_WALK;
    record->speed.x = speed;
    record->launch_steps = 0;
    pad_sticks[0].stroke = 1.0F;
    pad_sticks[0].ang = 0x8000;
    knuckles_choose_mode(&work, &motion, record);
    return work.mode;
}

TEST(he_skids_from_a_trot_as_the_stick_turns_back)
{
    CHECK_INT(skids(1.0F), KNUCKLES_STOP);
    CHECK_INT(motion.record->anim.action, ACTION_SKID);
    CHECK_INT(heard, SE_SKID * 7);
    CHECK_INT(skids(0.99F), KNUCKLES_WALK);
    CHECK_INT(heard, 0);
}

TEST(climbing_down_to_the_ground_he_stands_off_the_wall)
{
    struct player *record = place_him(ACTION_CLIMB, 0.0F);

    work.mode = KNUCKLES_CLIMB;
    work.flags = PLAYER_ON_LAND;
    work.timer = 5;
    record->consts.height = 10.0F;
    record->speed.y = motion.speed.y = -1.0F;
    record->contact->hit.normal = place(0.3F, 0.87F, -0.2F);
    knuckles_choose_mode(&work, &motion, record);
    CHECK_INT(work.mode, KNUCKLES_STAND);
    CHECK_NEAR(work.pos.x, 10.0F + 0.9F, 1e-4F);
    CHECK_NEAR(work.pos.z, 30.0F - 0.6F, 1e-4F);
    CHECK_FLOAT(record->speed.y, 0.0F);
}
