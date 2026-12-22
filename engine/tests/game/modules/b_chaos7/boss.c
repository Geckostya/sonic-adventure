/* modules/b_chaos7/boss.c: Perfect Chaos's modes, each run alone, his start
 * and his step */
#include "check.h"

#include "b_chaos7/boss.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

/* the disc's nodes the modes turn, hide and fade */
NJS_OBJECT dat_0c9e49d0, dat_0c9e3d2c, dat_0c9e2d88, dat_0c9e243c;
NJS_OBJECT dat_0c9c9778, dat_0c9c9a18, dat_0c9c9088, dat_0c9c9328;
NJS_OBJECT dat_0c9d32c8, dat_0c9d1004, dat_0c9ce914, dat_0c9cae64;
NJS_OBJECT dat_0c9c9cec, dat_0c9cd2d0, dat_0c9cd970;

static NJS_TEXNAME surface[16];
NJS_TEXLIST chaos7_texlist = {surface, 16};
NJS_TEXNAME water_textures[WATER_ROWS * WATER_FRAMES];

static NJS_OBJECT parts[BODY_NODES];
static NJS_POINT3 breaths[16], knocked;
static int breath_count, steps_run, welds, near_sounds, figures_drawn;
static Float form_drawn;

void chaos7_breath_create(NJS_MATRIX *mouth, NJS_POINT3 *target)
{
    CHECK_PTR(mouth, &chaos7_beam_matrices[breath_count]);
    breaths[breath_count++] = *target;
}

void chaos7_fade_start(int from, int to, int gray, int steps, int delay)
{
    say("white %d %d %d %d %d;", from, to, gray, steps, delay);
}

void player_knock_back(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    knocked.x = x;
    knocked.y = y;
    knocked.z = z;
    threw = TRUE;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    (void)id;
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    if (se == SE_NEAR) {
        CHECK_INT(updates, 10);
        near_sounds++;
    } else {
        CHECK_INT(se, SE_RUN);
        CHECK_INT(updates, 2);
        whirls++;
    }
    return 0;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)id;
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 320);
    say("held %x;", se);
    return 0;
}

void sound_stop(int se)
{
    say("stop %x;", se);
}

void vibration_start_fading(int pad, int power, int freq, int length)
{
    say("shake %d %d %d %d;", pad, power, freq, length);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, &boss);
    return task_create(flags, 1, step);
}

struct task *chaos_fade_alpha(struct task *parent, NJS_OBJECT **objects,
                              Float from, Float to, int steps)
{
    CHECK_PTR(parent, &boss);
    CHECK_PTR(objects, fading_nodes);
    say("alpha %g %g %d;", from, to, steps);
    return NULL;
}

Float chaos_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float dx = from->x - to->x;
    Float dz = from->z - to->z;

    return njSqrt((dx * dx) + (dz * dz));
}

int chaos_list_nodes(NJS_OBJECT *object, NJS_OBJECT **list)
{
    int i;

    CHECK_PTR(object, &chaos7_body_object);
    for (i = 0; i < BODY_NODES; i++) {
        list[i] = &parts[i];
    }
    list[i] = NULL;
    return i;
}

struct motion *motion_create(struct task_work *work, int size)
{
    CHECK_PTR(work, &boss_body);
    CHECK_INT(size, sizeof(struct chaos));
    return no_memory ? NULL : &chaos.motion;
}

void motion_step(struct task_work *work, struct motion *motion)
{
    CHECK_PTR(work, &boss_body);
    CHECK_PTR(motion, &chaos.motion);
    steps_run++;
}

void motion_weld(struct task_work *work, struct motion *motion)
{
    CHECK_PTR(work, &boss_body);
    CHECK_PTR(motion, &chaos.motion);
    welds++;
}

/* node i of the pose lies i along x */
Bool pose_get_matrix(Uint32 node, NJS_MATRIX *matrix)
{
    CHECK(node < BODY_NODES);
    njUnitMatrix(matrix);
    njTranslate(matrix, (Float)node, 0.0F, 0.0F);
    return TRUE;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, chaos.motion.state == MOTION_BLENDING
                          ? chaos.motion.blend
                          : chaos7_actions[chaos.motion.current].action);
    CHECK_FLOAT(frame, chaos.motion.frame);
    figures_drawn++;
}

void draw_shape_motion(NJS_OBJECT *object, NJS_MOTION *motion,
                       NJS_MOTION *shape, Float frame)
{
    CHECK_PTR(object, &form_object);
    CHECK_PTR(motion, &form_motion);
    CHECK_PTR(shape, &form_shape);
    form_drawn = frame;
}

#define MOTION (&chaos.motion)
#define MODES(next, last)                                                      \
    do {                                                                       \
        CHECK_INT(boss_next_mode, next);                                       \
        CHECK_INT(boss_last_mode, last);                                       \
    } while (0)

static NJS_MATRIX stack[16];

static void begin(int mode)
{
    int i;

    fight_begin();
    njInitMatrix(stack, 16, 0);
    children_begin();
    roll_all(0.0F);
    memset(parts, 0, sizeof parts);
    for (i = 0; i < BODY_NODES; i++) {
        body_nodes[i] = &parts[i];
        njUnitMatrix(&chaos7_node_matrices[i]);
        njTranslate(&chaos7_node_matrices[i], (Float)i, 0.0F, 0.0F);
    }
    boss_work = &boss_body;
    chaos_record = &chaos;
    boss_body.mode = boss_next_mode = mode;
    chaos.figures = FIGURE_BODY;
    chaos.motion.actions = chaos7_actions;
    chaos7_part_2 = 0;
    chaos7_mist_on = 1;
    chaos7_boss_heading = 0x2000;
    ray_task = NULL;
    breath_count = steps_run = welds = near_sounds = figures_drawn = 0;
    form_drawn = -1.0F;
    frame_step = 1; /* no drawing, but where a test asks */
}

static int run_until(int submode)
{
    int steps = 0;

    do {
        boss_step_mode(&boss);
        CHECK(++steps < 1000);
    } while (boss_body.submode != submode);
    return steps;
}

/* ---- his breath ---------------------------------------------------------- */

TEST(his_breath_fans_out_short_of_player_0)
{
    int i;
    Float along;

    begin(BOSS_BREATH);
    hero.pos.y = 7.0F;
    boss_step_mode(&boss);
    CHECK_LOG("sound 1ae;");
    CHECK_INT(MOTION->wanted, ACTION_BREATH);
    CHECK_INT(made, 1); /* the light, every 4 steps */
    CHECK_PTR(children[0].task.step, chaos7_breath_light_start);
    chaos.steps = 3;
    boss_step_mode(&boss);
    CHECK_INT(made, 1);
    CHECK_INT(breath_count, 0);
    MOTION->current = ACTION_BREATH_FIRE;
    boss_step_mode(&boss);
    CHECK_INT(breath_count, 7);
    CHECK_FLOAT(breaths[0].x, 100.0F);
    CHECK_FLOAT(breaths[0].y, 7.0F);
    for (i = 1; i < 7; i++) {
        along = 60.0F + (3.0F * (i - 1));
        CHECK_NEAR(breaths[i].x, along, 2.0F);
        CHECK_FLOAT(breaths[i].y, 0.0F);
        CHECK_NEAR(breaths[i].z, along * njSin((Angle)(-151 + (303 * (i - 1)))),
                   0.05F);
    }
    CHECK_INT(run_until(3), 181);
    CHECK_INT(MOTION->wanted, ACTION_BREATH_END);
    boss_step_mode(&boss);
    CHECK_INT(boss_next_mode, BOSS_BREATH);
    MOTION->current = ACTION_BREATH_END;
    boss_step_mode(&boss);
    MODES(BOSS_READY, BOSS_BREATH);
}

TEST(in_part_2_his_breath_ends_as_it_fires)
{
    begin(BOSS_BREATH);
    chaos7_part_2 = 1;
    MOTION->current = ACTION_BREATH_FIRE;
    boss_step_mode(&boss);
    CHECK_INT(breath_count, 7);
    MODES(BOSS_READY, BOSS_BREATH);
}

/* ---- his tornadoes ------------------------------------------------------- */

TEST(three_tornadoes_leave_him_and_the_middle_one_goes_straight)
{
    begin(BOSS_TORNADOES);
    boss_body.pos.z = 9.0F;
    boss_body.ang.y = 0x1234;
    MOTION->current = ACTION_TORNADOES;
    MOTION->frame = 31.0F;
    boss_step_mode(&boss);
    CHECK_INT(chaos7_mist_on, 0);
    CHECK_INT(boss_body.submode, 1);
    MOTION->frame = 31.5F;
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    CHECK_INT(made, 1);
    MOTION->frame = 56.0F;
    boss_step_mode(&boss);
    CHECK_INT(made, 2);
    MOTION->frame = 81.0F;
    boss_step_mode(&boss);
    CHECK_INT(made, 3);
    CHECK_INT(boss_next_mode, BOSS_TORNADOES);
    CHECK_PTR(children[2].task.step, chaos7_tornado_start);
    CHECK_FLOAT(CHILD(2)->pos.z, 9.0F);
    CHECK_INT(CHILD(2)->ang.y, 0x1234);
    CHECK_INT(CHILD(0)->mode, TORNADO_SWAYS);
    CHECK_INT(CHILD(1)->mode, 0);
    CHECK_INT(CHILD(2)->mode, TORNADO_SWAYS);
    MOTION->frame = 81.5F;
    boss_step_mode(&boss);
    CHECK_INT(made, 3);
    MODES(BOSS_READY, BOSS_TORNADOES);
    CHECK_INT(chaos7_mist_on, 1);
}

TEST(tornadoes_without_a_task_are_counted_all_the_same)
{
    begin(BOSS_TORNADOES);
    no_tasks = TRUE;
    boss_body.submode = 2;
    MOTION->frame = 60.0F;
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    CHECK_INT(VARS(&boss_body)->attack.tornadoes, 2);
}

/* ---- his ray ------------------------------------------------------------- */

static void ray_begin(void)
{
    begin(BOSS_RAY);
    hero.pos.x = 0.0F;
    hero.pos.z = 100.0F;
    MOTION->current = ACTION_RAY;
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    CHECK_INT(boss_body.submode, 2);
    CHECK_INT(boss_body.ang.y, 36); /* 18 a step toward player 0 */
    MOTION->frame = 12.0F;
    boss_step_mode(&boss);
    CHECK_LOG("sound 1ae;");
    CHECK_PTR(children[0].task.step, chaos7_ray_flash_start);
    boss_step_mode(&boss);
    CHECK_INT(made, 1);
    MOTION->frame = 28.0F;
    boss_step_mode(&boss);
    CHECK_PTR(children[1].task.step, chaos7_ray_ripple_start);
    CHECK_INT(CHILD(1)->vars.b[4], 3);
    MOTION->frame = 35.9F;
    boss_step_mode(&boss);
    CHECK_INT(made, 2);
}

TEST(his_ray_grows_to_the_sea_and_bursts)
{
    int i;

    ray_begin();
    MOTION->frame = 36.0F;
    boss_step_mode(&boss);
    CHECK_LOG("sound 1b7;");
    CHECK_PTR(children[2].task.step, chaos7_ray_start);
    CHILD(2)->collision = &children[2].collision;
    CHILD(2)->pos.y = 140.0F; /* 40 over the floor, straight down: 42 */
    boss_step_mode(&boss);
    CHECK_FLOAT(RAY_VARS(CHILD(2))->length, 15.0F);
    for (i = 0; i < 4; i++) {
        boss_step_mode(&boss);
    }
    CHECK_NEAR(RAY_VARS(CHILD(2))->length, 42.0F, 1e-3F);
    CHECK(!threw);
    children[2].collision.flags = COLLISION_HIT;
    boss_step_mode(&boss);
    CHECK(threw);
    children[2].collision.flags = 0;
    MOTION->frame = 86.0F;
    boss_step_mode(&boss);
    CHECK_INT(CHILD(2)->mode, RAY_BURSTING);
    i = boss_body.ang.y;
    CHECK_INT(killed, 0);
    boss_step_mode(&boss);
    CHECK_INT(killed, 1);
    CHECK(boss_body.ang.y != i);
    CHECK_INT(boss_body.ang.y, 0x2000); /* back to where he faces */
    MODES(BOSS_READY, BOSS_RAY);
    CHECK_INT(chaos7_mist_on, 1);
}

TEST(without_a_task_his_ray_ends)
{
    ray_begin();
    no_tasks = TRUE;
    MOTION->frame = 36.0F;
    boss_step_mode(&boss);
    CHECK_LOG("");
    CHECK_INT(killed, 0);
    MODES(BOSS_READY, BOSS_RAY);
}

TEST(the_events_ray_grows_to_a_given_length)
{
    begin(BOSS_EVENT_RAY);
    VARS(&boss_body)->attack.ray_length = 20.0F;
    boss_step_mode(&boss);
    CHECK_INT(MOTION->wanted, ACTION_EVENT_RAY);
    CHECK_INT(boss_body.submode, 1);
    MOTION->current = ACTION_EVENT_RAY;
    boss_step_mode(&boss);
    MOTION->frame = 91.0F;
    boss_step_mode(&boss);
    CHECK_INT(made, 0);
    MOTION->frame = 92.0F;
    boss_step_mode(&boss);
    CHECK_LOG(""); /* the flash makes no sound */
    MOTION->frame = 102.0F;
    boss_step_mode(&boss);
    MOTION->frame = 110.0F;
    boss_step_mode(&boss);
    CHECK_INT(made, 3);
    CHECK_LOG("sound 1b7;");
    boss_step_mode(&boss);
    CHECK_FLOAT(RAY_VARS(CHILD(2))->length, 15.0F);
    MOTION->frame = 160.0F;
    boss_step_mode(&boss);
    CHECK_FLOAT(RAY_VARS(CHILD(2))->length, 20.0F);
    CHECK_INT(CHILD(2)->mode, RAY_BURSTING);
    boss_step_mode(&boss);
    CHECK_INT(boss_next_mode, BOSS_EVENT_RAY);
    MOTION->current = ACTION_READY;
    boss_step_mode(&boss);
    MODES(BOSS_READY, BOSS_EVENT_RAY);
}

/* ---- the run up him, and what it breaks ---------------------------------- */

TEST(he_roars_once_as_he_is_run_up)
{
    begin(BOSS_RUN);
    boss_step_mode(&boss);
    CHECK_INT(MOTION->wanted, ACTION_RUN);
    CHECK_LOG("");
    CHECK_INT(whirls, 1);
    MOTION->current = ACTION_RUN;
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    CHECK_LOG("sound 1bf;");
    CHECK_INT(whirls, 3);
    CHECK_INT(boss_next_mode, BOSS_RUN);
}

TEST(hit_he_breaks_up_part_by_part)
{
    int i, hidden = 0, bursts = 0, drops = 0;

    begin(BOSS_HIT);
    parts[0].evalflags = NJD_EVAL_HIDE;
    roll_all(0.5F);
    boss_step_mode(&boss);
    CHECK_LOG("sound 1bf;sound 1c2;shake 0 7 59 6;");
    CHECK(!(parts[0].evalflags & NJD_EVAL_HIDE)); /* shown first */
    CHECK(parts[15].evalflags & NJD_EVAL_HIDE);
    CHECK(parts[17].evalflags & NJD_EVAL_HIDE);
    CHECK(!(parts[18].evalflags & NJD_EVAL_HIDE)); /* 8 steps later */
    CHECK(dat_0c9c9778.evalflags & NJD_EVAL_HIDE);
    CHECK(dat_0c9e243c.evalflags & NJD_EVAL_HIDE);
    CHECK_INT(made, 7);
    CHECK_FLOAT(CHILD(0)->pos.x, 15.0F); /* at the node */
    CHECK_INT(CHILD(0)->vars.b[4], 1);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.0F);
    CHECK_FLOAT(CHILD(1)->pos.x, 15.0F);
    /* a drop flies 2 to 4 fast. its turn about y comes before the 30 to 75
     * degrees about z, so half a turn sends it down */
    CHECK_NEAR(njScalor(&children[1].motion.speed), 3.0F, 1e-3F);
    CHECK_NEAR(children[1].motion.speed.y, -3.0F * 0.7934F, 0.01F);
    for (i = 1; i < 8; i++) {
        boss_step_mode(&boss);
        CHECK(!(parts[18].evalflags & NJD_EVAL_HIDE));
    }
    boss_step_mode(&boss);
    CHECK(parts[18].evalflags & NJD_EVAL_HIDE);
    CHECK_INT(run_until(MODE_DONE), (14 * 8) - 8);
    for (i = 0; i < BODY_NODES; i++) {
        hidden += (parts[i].evalflags & NJD_EVAL_HIDE) != 0;
    }
    CHECK_INT(hidden, 37);
    for (i = 0; i < made; i++) {
        bursts += children[i].task.step == chaos7_damage_bursts_step;
        drops += children[i].task.step == chaos7_damage_drop_start;
        if (children[i].task.step == chaos7_damage_bursts_step &&
            CHILD(i)->vars.b[4] == 8) {
            CHECK_FLOAT(CHILD(i)->vars.f[2], 300.0F);
            CHECK_FLOAT(CHILD(i)->scl.x, 2.0F);
        }
    }
    CHECK_INT(bursts, 26);
    CHECK_INT(drops, 78);
    CHECK_LOG("sound 1bd;sound 1c2;sound 1bd;sound 1c2;shake 0 7 59 6;"
              "sound 1c2;");
    MODES(BOSS_BROKEN, BOSS_HIT);
}

TEST(he_breaks_up_without_tasks_too)
{
    begin(BOSS_HIT);
    no_tasks = TRUE;
    run_until(MODE_DONE);
    CHECK_INT(boss_next_mode, BOSS_BROKEN);
}

TEST(broken_he_is_not_drawn_until_he_leaves_it)
{
    begin(BOSS_BROKEN);
    parts[5].evalflags = NJD_EVAL_HIDE;
    boss_step_mode(&boss);
    CHECK_INT(chaos.figures, 0);
    CHECK(parts[5].evalflags & NJD_EVAL_HIDE);
    boss_body.submode = MODE_DONE;
    boss_step_mode(&boss);
    CHECK(!(parts[5].evalflags & NJD_EVAL_HIDE));
    CHECK_INT(MOTION->wanted, ACTION_READY);
}

/* ---- form and melt ------------------------------------------------------- */

TEST(he_forms_in_4_seconds_and_fades_in_for_2)
{
    begin(BOSS_FORM);
    dat_0c9e49d0.evalflags = NJD_EVAL_HIDE;
    boss_step_mode(&boss);
    CHECK_INT(chaos.figures, FIGURE_FORM);
    CHECK(motion_flags & MOTION_HOLDING);
    CHECK_LOG("held 1c4;");
    CHECK_INT(run_until(2), 237);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK(!(motion_flags & MOTION_HOLDING));
    CHECK(!(dat_0c9e49d0.evalflags & NJD_EVAL_HIDE));
    CHECK_LOG("alpha 0 1 120;");
    CHECK_INT(run_until(MODE_DONE), 120);
    CHECK_LOG("stop 1c4;");
    MODES(BOSS_READY, BOSS_FORM);
}

TEST(he_melts_once_faded_and_ready)
{
    begin(BOSS_MELT);
    MOTION->current = ACTION_RUN;
    boss_step_mode(&boss);
    CHECK_LOG("alpha 1 0 120;");
    chaos.steps = 0;
    while (VARS(&boss_body)->timer < 200) {
        boss_step_mode(&boss);
    }
    CHECK_INT(boss_body.submode, 1); /* until his motion ends */
    begin(BOSS_MELT);
    CHECK_INT(run_until(2), 122);
    CHECK_INT(chaos.figures, FIGURE_FORM);
    CHECK_LOG("alpha 1 0 120;held 1c4;");
    CHECK_INT(run_until(MODE_DONE), 238);
    CHECK_LOG("stop 1c4;");
    CHECK_INT(chaos.figures, 0);
    MODES(BOSS_MELTED, BOSS_MELT);
}

/* ---- the reactions ------------------------------------------------------- */

static void react(int mode, int action, Float frame)
{
    begin(mode);
    boss_body.flags = REACTION_SOUNDED;
    MOTION->current = action;
    boss_step_mode(&boss);
    CHECK_INT(MOTION->wanted, action);
    MOTION->frame = frame - 0.5F;
    boss_step_mode(&boss);
    CHECK_LOG("");
    MOTION->frame = frame;
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    CHECK_LOG("sound 1be;"); /* once */
    CHECK_INT(boss_next_mode, mode);
    MOTION->current = ACTION_READY;
    boss_step_mode(&boss);
    MODES(BOSS_READY, mode);
}

TEST(he_reacts_with_one_sound)
{
    react(BOSS_MODE_13, ACTION_MODE_13, 40.0F);
    react(BOSS_MODE_14, ACTION_MODE_14, 16.0F);
}

TEST(standing_modes_only_pose_him)
{
    begin(BOSS_READY);
    MOTION->wanted = ACTION_RUN;
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    CHECK_INT(MOTION->wanted, ACTION_READY);
    begin(BOSS_MODE_2);
    chaos.figures = 0;
    boss_step_mode(&boss);
    boss_step_mode(&boss);
    CHECK_INT(MOTION->wanted, ACTION_MODE_2);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    begin(BOSS_MELTED);
    boss_step_mode(&boss);
    CHECK_INT(chaos.figures, 0);
    CHECK_INT(boss_next_mode, BOSS_MELTED);
}

/* ---- his step ------------------------------------------------------------ */

TEST(his_first_step_sets_him_up)
{
    begin(BOSS_SETUP);
    no_memory = TRUE;
    chaos7_boss_step(&boss);
    CHECK_INT(boss_body.mode, BOSS_SETUP); /* tries again */
    CHECK_INT(made, 0);
    no_memory = FALSE;
    dat_0c9c9778.evalflags = 0;
    chaos7_boss_step(&boss);
    CHECK_INT(boss_body.mode, BOSS_READY);
    CHECK_FLOAT(chaos.health, 6.0F);
    CHECK_FLOAT(life_gauge_health, 6.0F);
    CHECK_INT(chaos_current_form, CHAOS_7);
    CHECK_INT(made, 5);
    CHECK_PTR(children[3].task.step, chaos7_mist_start);
    CHECK_PTR(children[4].task.step, chaos7_mist_fade);
    CHECK_INT(chaos7_mist_on, 0);
    CHECK(dat_0c9c9778.evalflags & NJD_EVAL_HIDE);
    CHECK_PTR(boss.destructor, boss_destroy);
    CHECK_INT(chaos.steps, 1);
}

TEST(a_step_keeps_where_each_node_is)
{
    begin(BOSS_READY);
    chaos.texlist = &chaos7_texlist;
    boss_body.pos.y = 50.0F;
    chaos7_boss_step(&boss);
    /* his figure faces back along x */
    CHECK_NEAR(chaos7_node_matrices[21][12], -21.0F, 1e-3F);
    CHECK_NEAR(chaos7_node_matrices[21][13], 50.0F, 1e-3F);
    CHECK_NEAR(chaos7_beam_matrices[0][12], -16.0F, 1e-3F);
    CHECK_NEAR(chaos7_beam_matrices[CHAOS7_RAY_BEAM][12], -15.0F, 1e-3F);
    CHECK_INT(steps_run, 1);
    motion_flags = MOTION_HOLDING;
    chaos7_boss_step(&boss);
    CHECK_INT(steps_run, 1); /* held */
    CHECK_INT(welds, 2);
}

TEST(his_water_and_his_nodes_turn)
{
    int i;

    begin(BOSS_READY);
    chaos.texlist = &chaos7_texlist;
    for (i = 0; i < 16; i++) {
        water_textures[i].texaddr = 100 + i;
    }
    dat_0c9e49d0.ang[1] = dat_0c9e3d2c.ang[1] = dat_0c9e243c.ang[1] = 0;
    dat_0c9e49d0.evalflags = NJD_EVAL_UNIT_ANG;
    for (i = 0; i < 3; i++) {
        chaos7_boss_step(&boss);
    }
    CHECK_INT(surface[3].texaddr, 100);
    CHECK_INT(surface[2].texaddr, 104);
    chaos7_boss_step(&boss); /* the 4th moves the water on */
    CHECK_INT(surface[3].texaddr, 101);
    CHECK_INT(surface[10].texaddr, 113);
    for (i = 0; i < 12; i++) {
        chaos7_boss_step(&boss);
    }
    CHECK_INT(surface[9].texaddr, 108); /* round again */
    CHECK_INT(dat_0c9e49d0.ang[1], 16 * 0xccc);
    CHECK(!(dat_0c9e49d0.evalflags & NJD_EVAL_UNIT_ANG));
    CHECK_INT(dat_0c9e3d2c.ang[1], 0);
    CHECK_INT(dat_0c9e243c.ang[1], 16 * 0x666);
}

TEST(a_mode_cut_short_ends_before_the_next)
{
    begin(BOSS_TORNADOES);
    chaos.texlist = &chaos7_texlist;
    chaos7_boss_step(&boss);
    CHECK_INT(chaos7_mist_on, 0);
    chaos7_set_mode(BOSS_RUN);
    MODES(BOSS_RUN, BOSS_TORNADOES);
    chaos7_boss_step(&boss);
    /* the tornadoes' own end asks for BOSS_READY over the mode set */
    CHECK_INT(boss_body.mode, BOSS_READY);
    CHECK_INT(boss_body.submode, 0);
    CHECK_INT(chaos7_mist_on, 1);
    chaos7_boss_step(&boss);
    chaos7_set_mode(BOSS_RUN); /* the ready mode's asks nothing */
    chaos7_boss_step(&boss);
    CHECK_INT(boss_body.mode, BOSS_RUN);
}

TEST(his_end_frees_his_motion)
{
    begin(BOSS_RAY);
    ray_task = &children[0].task;
    boss_destroy(&boss);
    CHECK_INT(killed, 1); /* the ray too */
    CHECK_INT(MOTION->state, MOTION_FREE);
    CHECK_INT(MOTION->weld_mode, PLAYER_WELD_FREE);
    CHECK_INT(steps_run, 1);
    CHECK_INT(welds, 1);
}

/* ---- drawing, and the rest ----------------------------------------------- */

TEST(his_body_or_his_forming_water_is_drawn)
{
    begin(BOSS_READY);
    boss_draw(&boss);
    CHECK_INT(figures_drawn, 0); /* on a step drawn over */
    frame_step = 0;
    hero.pos.x = 399.0F;
    boss_draw(&boss);
    CHECK_INT(figures_drawn, 1);
    CHECK_FLOAT(form_drawn, -1.0F);
    CHECK_INT(near_sounds, 1);
    hero.pos.x = 400.0F;
    chaos.figures = FIGURE_FORM;
    form_frame = 12.0F;
    boss_draw(&boss);
    CHECK_INT(figures_drawn, 1);
    CHECK_FLOAT(form_drawn, 12.0F);
    CHECK_INT(near_sounds, 1);
    chaos.figures = FIGURE_BODY;
    MOTION->state = MOTION_BLENDING;
    boss_draw(&boss); /* the blend, not the action */
    CHECK_INT(figures_drawn, 2);
}

TEST(player_0_is_knocked_the_way_his_figure_faces)
{
    begin(BOSS_RAY);
    boss_body.ang.y = 0x4000;
    chaos.attack_timer = 5;
    chaos7_knock_player_back();
    CHECK_NEAR(knocked.x, 0.0F, 1e-3F);
    CHECK_FLOAT(knocked.y, 1.0F);
    CHECK_NEAR(knocked.z, 2.5F, 1e-3F);
    CHECK_LOG("white 180 0 255 60 90;");
    CHECK_INT(chaos.attack_timer, 5);
    chaos7_part_2 = 1; /* there he lets player 0 up */
    chaos7_knock_player_back();
    CHECK_INT(chaos.attack_timer, 60);
    chaos.attack_timer = 30;
    chaos7_knock_player_back();
    CHECK_INT(chaos.attack_timer, 30);
}

TEST(another_can_set_or_hit_him)
{
    begin(BOSS_READY);
    chaos7_set_mode(BOSS_READY);
    CHECK_INT(boss_last_mode, 0);
    chaos7_set_mode(BOSS_MELT);
    MODES(BOSS_MELT, BOSS_READY);
    boss_body.mode = BOSS_TORNADOES;
    boss_body.submode = 1;
    fun_0c916df8(&boss);
    CHECK_INT(boss_body.mode, BOSS_HIT);
    CHECK_INT(boss_body.submode, 0);
}
