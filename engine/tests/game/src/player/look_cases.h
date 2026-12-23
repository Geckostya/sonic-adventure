/* the cases of a character's look step, which turns the head and eyes ahead,
 * at the camera or where an event says. include it after player_fakes.h, set
 * a struct look_traits for the character, and run each case in a test of its
 * own */
#ifndef LOOK_CASES_H
#define LOOK_CASES_H

/* how a character's look differs from the others' */
struct look_traits {
    void (*step)(struct task *task);
    int character;
    Angle head_y; /* how far the head turns to either side */
    Angle in_y, out_y; /* how far an eye turns to the nose, and away */
    Angle max_z, min_z; /* the eyes' limits down and up */
    Bool slides; /* the eyes move over the face, and don't turn */
    Bool turns_offset; /* an event task's angles turn its offset */
};

static struct task looking;
static struct task_work looking_work, looked_at;
static struct task looked_at_task;
static struct player_look_motion look_motion;
static NJS_OBJECT look_head, look_eye0, look_eye1;
static struct task_work look_camera;

/* a player at 100, 0, 0 with its middle at 100, 10, 0, facing along x, and
 * its look, not yet stepped */
static struct player_look *look_place(const struct look_traits *traits)
{
    int i;

    reset();
    start(0, traits->character);
    work.pos.x = 100.0F;
    shapes[0].center.x = 100.0F;
    shapes[0].center.y = 10.0F;
    shapes[0].center.z = 0.0F;
    work.ang.x = work.ang.y = work.ang.z = 0;
    motion.aim.y = 0;
    memset(&looking, 0, sizeof looking);
    memset(&looking_work, 0, sizeof looking_work);
    memset(&looked_at, 0, sizeof looked_at);
    memset(&looked_at_task, 0, sizeof looked_at_task);
    memset(&look_motion, 0, sizeof look_motion);
    memset(&look_camera, 0, sizeof look_camera);
    looked_at_task.work = &looked_at;
    looking.work = &looking_work;
    looking.motion = (struct task_motion *)&look_motion;
    camera_work = &look_camera;
    for (i = 0; i < 3; i++) {
        look_head.ang[i] = 11 + i;
        look_eye0.ang[i] = 21 + i;
        look_eye1.ang[i] = 31 + i;
        look_eye0.pos[i] = 2.0F + (Float)i;
        look_eye1.pos[i] = i == 2 ? -4.0F : 2.0F + (Float)i;
    }
    look_motion.look.head = &look_head;
    look_motion.look.eye0 = &look_eye0;
    look_motion.look.eye1 = &look_eye1;
    return &look_motion.look;
}

static void look_run(const struct look_traits *traits, int count)
{
    while (count-- > 0) {
        traits->step(&looking);
    }
}

static Angle look_clamp(Angle ang, Angle low, Angle high)
{
    return ang < low ? low : ang > high ? high : ang;
}

/* the look at rest, y to a side and z down from ahead: the head turns as far
 * as it can, and the eyes the rest */
static void look_check(const struct look_traits *traits, Angle y, Angle z)
{
    struct player_look *look = &look_motion.look;
    Angle head_y = look_clamp(-y, -traits->head_y, traits->head_y);
    Angle head_z = look_clamp(z, -0x1800, 0x400);
    Angle eye0 = look_clamp(y + head_y, -traits->out_y, traits->in_y);
    Angle eye1 = look_clamp(y + head_y, -traits->in_y, traits->out_y);
    Angle eyes_z = look_clamp(z - head_z, traits->min_z, traits->max_z);

    CHECK_NEAR((Float)look->head_y, (Float)head_y, 1.0F);
    CHECK_NEAR((Float)look->head_z, (Float)head_z, 1.0F);
    CHECK_INT(look_head.ang[0], 11);
    CHECK_INT(look_head.ang[1], (Uint16)look->head_y);
    CHECK_INT(look_head.ang[2], (Uint16)look->head_z);
    CHECK_NEAR((Float)look->eye0_y, (Float)eye0, 1.0F);
    CHECK_NEAR((Float)look->eye1_y, (Float)eye1, 1.0F);
    CHECK_NEAR((Float)look->eye0_z, (Float)eyes_z, 1.0F);
    CHECK_INT(look->eye1_z, look->eye0_z);
    CHECK_INT(look_eye0.ang[1], look->eye0_y);
    CHECK_INT(look_eye0.ang[2], look->eye0_z);
    CHECK_INT(look_eye1.ang[1], look->eye1_y);
    CHECK_INT(look_eye1.ang[2], look->eye1_z);
}

__attribute__((unused)) static void
look_keeps_the_models_angles(const struct look_traits *traits)
{
    struct player_look *look = look_place(traits);
    int i;

    look_run(traits, 1);
    CHECK_INT(looking_work.mode, LOOK_AHEAD);
    CHECK_INT(look_head.ang[1], 12); /* nothing moves yet */
    CHECK_INT(look->head_max_y, traits->head_y);
    CHECK_INT(look->head_min_y, -traits->head_y);
    CHECK_INT(look->head_max_z, 0x400);
    CHECK_INT(look->head_min_z, -0x1800);
    CHECK_INT(look->eye0_max_z, traits->max_z);
    CHECK_INT(look->eye0_min_z, traits->min_z);
    for (i = 0; i < 3; i++) {
        look_head.ang[i] = look_eye0.ang[i] = look_eye1.ang[i] = 999;
        look_eye0.pos[i] = look_eye1.pos[i] = 999.0F;
    }
    looking.destructor(&looking);
    for (i = 0; i < 3; i++) {
        CHECK_INT(look_head.ang[i], 11 + i);
        CHECK_INT(look_eye0.ang[i], traits->slides ? 999 : 21 + i);
        CHECK_INT(look_eye1.ang[i], traits->slides ? 999 : 31 + i);
        CHECK_FLOAT(look_eye0.pos[i],
                    traits->slides ? 2.0F + (Float)i : 999.0F);
        CHECK_FLOAT(look_eye1.pos[i], !traits->slides ? 999.0F
                                      : i == 2        ? -4.0F
                                                      : 2.0F + (Float)i);
    }
}

__attribute__((unused)) static void
look_turns_no_further_than_its_limits(const struct look_traits *traits)
{
    static const Angle ways[][2] = {
        {0, 0},           {0x1000, 0},  {-0x1000, 0}, {0x1a00, 0},
        {-0x1a00, 0},     {0x2300, 0},  {-0x2300, 0}, {0x4000, 0},
        {-0x4000, 0},     {0, 0x300},   {0, 0x500},   {0, 0x3000},
        {0, -0x1000},     {0, -0x1c00}, {0, -0x3000}, {0x1234, 0x234},
        {-0x2345, -0x789}};
    int i;

    for (i = 0; i < 17; i++) {
        look_place(traits);
        event.look = EVENT_LOOK_ANGLES;
        event.look_ang.y = ways[i][0];
        event.look_ang.z = ways[i][1];
        look_run(traits, 20);
        CHECK_INT(looking_work.mode, LOOK_EVENT);
        look_check(traits, ways[i][0], ways[i][1]);
    }
}

__attribute__((unused)) static void
look_eases_the_head_then_the_eyes(const struct look_traits *traits)
{
    struct player_look *look = look_place(traits);

    look_run(traits, 1);
    event.look = EVENT_LOOK_ANGLES;
    event.look_ang.y = -0x1800;
    event.look_ang.z = -0x1800;
    look_run(traits, 1);
    CHECK_INT(look->head_y, 0x1000);
    CHECK_INT(look->head_z, -0x1000);
    CHECK_INT(look->eyes_aim_y, -0x800);
    CHECK_INT(look->eyes_aim_z, -0x800);
    CHECK_INT(look->eye0_y, -0x800); /* the eyes lead */
    CHECK_INT(look->eye1_y, -traits->in_y);
    CHECK_INT(look->eye0_z, -0x800);
    look_run(traits, 1);
    CHECK_INT(look->head_y, 0x1800);
    CHECK_INT(look->eye0_y, 0);
    CHECK_INT(look->eye0_z, 0);
}

/* the ways from the player's middle, and the angles to them */
static const struct {
    NJS_POINT3 off;
    Angle y, z;
} look_ways[] = {
    {{10.0F, 0.0F, 0.0F}, 0, 0},
    {{10.0F, 0.0F, 10.0F}, 0x2000, 0},
    {{10.0F, 0.0F, -10.0F}, -0x2000, 0},
    {{0.0F, 0.0F, 10.0F}, 0x4000, 0},
    {{10.0F, 10.0F, 0.0F}, 0, -0x2000},
    {{10.0F, -10.0F, 0.0F}, 0, 0x2000},
    {{0.0F, 5.0F, -5.0F}, -0x4000, -0x2000},
};
#define LOOK_WAYS 7

/* the camera, a point and a task's place are looked at alike */
__attribute__((unused)) static void
look_finds_what_it_looks_at(const struct look_traits *traits)
{
    int kind, i;

    for (kind = 0; kind < 3; kind++) {
        for (i = 0; i < LOOK_WAYS; i++) {
            NJS_POINT3 at = look_ways[i].off;

            look_place(traits);
            at.x += 100.0F;
            at.y += 10.0F;
            if (kind == 0) {
                pad_records[0].on = PDD_DGT_TZ;
                look_camera.pos = at;
            } else if (kind == 1) {
                event.look = EVENT_LOOK_POINT;
                event.look_pos = at;
                pad_records[0].on = PDD_DGT_TZ; /* the event goes first */
            } else {
                event.look = EVENT_LOOK_TASK;
                event.look_task = &looked_at_task;
                event.look_pos.x = 1.0F;
                event.look_pos.y = 2.0F;
                event.look_pos.z = 3.0F;
                looked_at.pos.x = at.x - 1.0F;
                looked_at.pos.y = at.y - 2.0F;
                looked_at.pos.z = at.z - 3.0F;
            }
            look_run(traits, 20);
            CHECK_INT(looking_work.mode, kind == 0 ? LOOK_CAMERA : LOOK_EVENT);
            look_check(traits, look_ways[i].y, look_ways[i].z);
        }
    }
}

/* the player's own turn comes off the angles */
__attribute__((unused)) static void
look_goes_by_the_way_the_player_faces(const struct look_traits *traits)
{
    int kind;

    for (kind = 0; kind < 3; kind++) {
        NJS_POINT3 at = {100.0F, 10.0F, 10.0F};

        look_place(traits);
        work.ang.y = 0x2000; /* it faces between x and z */
        look_camera.pos = event.look_pos = at;
        event.look_task = &looked_at_task;
        event.look = kind == 0   ? EVENT_LOOK_NONE
                     : kind == 1 ? EVENT_LOOK_POINT
                                 : EVENT_LOOK_TASK;
        pad_records[0].on = PDD_DGT_TZ;
        look_run(traits, 20);
        look_check(traits, 0x2000, 0);
    }
}

__attribute__((unused)) static void
look_turns_a_tasks_offset(const struct look_traits *traits)
{
    look_place(traits);
    event.look = EVENT_LOOK_TASK;
    event.look_task = &looked_at_task;
    looked_at.pos.x = 110.0F;
    looked_at.pos.y = 10.0F;
    looked_at.ang.y = 0x4000;
    event.look_pos.x = 10.0F;
    look_run(traits, 20);
    look_check(traits, traits->turns_offset ? -0x2000 : 0, 0);
}

__attribute__((unused)) static void
look_goes_ahead_without_the_tasks_work(const struct look_traits *traits)
{
    int i;

    for (i = 0; i < (traits->turns_offset ? 2 : 1); i++) {
        look_place(traits);
        look_run(traits, 1);
        event.look = EVENT_LOOK_TASK;
        event.look_task = i ? NULL : &looked_at_task;
        looked_at_task.work = NULL;
        look_motion.look.head_y = 0x2000;
        look_run(traits, 1);
        CHECK_INT(event.look,
                  traits->turns_offset ? EVENT_LOOK_NONE : EVENT_LOOK_TASK);
        look_run(traits, 19);
        look_check(traits, 0, 0);
    }
}

/* an event of a kind unknown looks ahead */
__attribute__((unused)) static void
look_ahead_leads_the_players_turn(const struct look_traits *traits)
{
    static const Angle turns[] = {0, 0x1000, -0x1000, 0x7000, -0x7000};
    int i;

    for (i = 0; i < 5; i++) {
        look_place(traits);
        work.ang.y = 0xf800;
        motion.aim.y = (Uint16)(0xf800 + turns[i]);
        look_motion.look.eye0_y = 0x600;
        look_motion.look.eye0_z = 0x600;
        look_run(traits, 20);
        CHECK_INT(looking_work.mode, LOOK_AHEAD);
        CHECK_INT(look_motion.look.head_y,
                  look_clamp(-turns[i], -traits->head_y, traits->head_y));
        CHECK_INT(look_motion.look.head_z, 0);
        CHECK_INT(look_motion.look.eye0_y, 0);
        CHECK_INT(look_motion.look.eye1_y, 0);
        CHECK_INT(look_motion.look.eye0_z, 0);
        event.look = 9;
        look_run(traits, 20);
        look_check(traits, 0, 0);
    }
}

__attribute__((unused)) static void
look_ends_with_its_player(const struct look_traits *traits)
{
    look_place(traits);
    look_run(traits, 1);
    player_work[0] = NULL;
    look_run(traits, 1);
    CHECK_INT(looking_work.mode, LOOK_END);
    CHECK_INT(look_head.ang[1], 12);
    look_place(traits);
    looking_work.mode = LOOK_INIT;
    player_work[0] = NULL;
    look_run(traits, 1);
    CHECK_INT(looking_work.mode, LOOK_END);
}

/* a look is the second player's when its task says so */
__attribute__((unused)) static void
look_is_its_own_players(const struct look_traits *traits)
{
    look_place(traits);
    PLAYER_VARS(&looking_work)->player = 1;
    player_work[1] = &work;
    player_motion[1] = &motion;
    player_work[0] = NULL;
    pad_records[1].on = PDD_DGT_TZ;
    look_camera.pos.x = 100.0F;
    look_camera.pos.y = 10.0F;
    look_camera.pos.z = 10.0F;
    look_run(traits, 20);
    CHECK_INT(looking_work.mode, LOOK_CAMERA);
    look_check(traits, 0x4000, 0);
    pad_records[1].on = 0;
    look_run(traits, 1);
    CHECK_INT(looking_work.mode, LOOK_AHEAD);
}

/* an eye that slides stays in the plane its place and normal give, where the
 * line from the head's middle through its place, turned, meets it */
static void look_check_slide(const NJS_OBJECT *eye, const Float place[3],
                             const NJS_VECTOR *normal, Angle y, Angle z)
{
    NJS_VECTOR from, along;
    Float out;

    from.x = place[0];
    from.y = place[1];
    from.z = place[2];
    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    njRotateZ(NULL, z);
    njRotateY(NULL, y);
    njCalcVector(NULL, &from, &along);
    njPopMatrix(1);
    out = njInnerProduct((NJS_VECTOR *)&from, (NJS_VECTOR *)normal) /
          njInnerProduct(&along, (NJS_VECTOR *)normal);
    CHECK_NEAR(eye->pos[0], along.x * out, 2e-3F);
    CHECK_NEAR(eye->pos[1], along.y * out, 2e-3F);
    CHECK_NEAR(eye->pos[2], along.z * out, 2e-3F);
}

__attribute__((unused)) static void
look_slides_the_eyes(const struct look_traits *traits,
                     const NJS_VECTOR *normal0, const NJS_VECTOR *normal1)
{
    static const Float place0[3] = {2.0F, 3.0F, 4.0F};
    static const Float place1[3] = {2.0F, 3.0F, -4.0F};
    static const Angle ways[][2] = {{0, 0},       {0x1c00, 0},
                                    {-0x1c00, 0}, {0, 0x700},
                                    {0, -0x1e00}, {0x4000, -0x4000}};
    struct player_look *look;
    int i;

    for (i = 0; i < 6; i++) {
        look = look_place(traits);
        event.look = EVENT_LOOK_ANGLES;
        event.look_ang.y = ways[i][0];
        event.look_ang.z = ways[i][1];
        look_run(traits, 20);
        look_check_slide(&look_eye0, place0, normal0, look->eye0_y,
                         look->eye0_z);
        look_check_slide(&look_eye1, place1, normal1, look->eye1_y,
                         look->eye1_z);
    }
}

/* a character's TEST of each case but the slides */
#define LOOK_TESTS(traits)                                                     \
    TEST(a_look_keeps_the_models_angles)                                       \
    {                                                                          \
        look_keeps_the_models_angles(&(traits));                               \
    }                                                                          \
    TEST(a_look_turns_no_further_than_its_limits)                              \
    {                                                                          \
        look_turns_no_further_than_its_limits(&(traits));                      \
    }                                                                          \
    TEST(a_look_eases_the_head_then_the_eyes)                                  \
    {                                                                          \
        look_eases_the_head_then_the_eyes(&(traits));                          \
    }                                                                          \
    TEST(a_look_finds_what_it_looks_at)                                        \
    {                                                                          \
        look_finds_what_it_looks_at(&(traits));                                \
    }                                                                          \
    TEST(a_look_goes_by_the_way_the_player_faces)                              \
    {                                                                          \
        look_goes_by_the_way_the_player_faces(&(traits));                      \
    }                                                                          \
    TEST(a_look_at_a_task_minds_its_offset)                                    \
    {                                                                          \
        look_turns_a_tasks_offset(&(traits));                                  \
    }                                                                          \
    TEST(a_look_ahead_leads_the_players_turn)                                  \
    {                                                                          \
        look_ahead_leads_the_players_turn(&(traits));                          \
    }                                                                          \
    TEST(a_look_ends_with_its_player)                                          \
    {                                                                          \
        look_ends_with_its_player(&(traits));                                  \
    }                                                                          \
    TEST(a_look_is_its_own_players)                                            \
    {                                                                          \
        look_is_its_own_players(&(traits));                                    \
    }

#endif
