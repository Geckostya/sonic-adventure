/* modules/stg05/erupt.c: the mound's puffs, its glow and burst, the lava it
 * throws, the blast and the burning rocks */
#include "check.h"

#include <ninja.h>
/* the library's own draw through the hardware */
#define njSimpleDrawModel simple_model
#define njSimpleDrawObject simple_object
static void simple_model(NJS_MODEL *model);
static void simple_object(NJS_OBJECT *object);

#include "stg05/erupt.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define MOUND MOTION(TASK)
#define IT_SHAPE(i) (&children[0].shapes[i])
/* what the mound makes comes after it */
#define THROWN CHILD(1)
#define THROWN_TASK (&children[1].task)
#define ROCK ((struct erupt_rock_motion *)THROWN_TASK->motion)

static NJS_MATRIX stack[16];
static struct task_work hero, camera;
static NJS_MODEL rock_models[2], burning;
static struct particle puff;
static struct particle_pool pool;
static struct particle_anim anim;
static Bool leaves, editing, seen, no_particles, has_texture;
static int puffs, flames, looks, rumbles, blasts, flows, smokes, smokes_killed;
static int orphaned, models, objects, simples, materials;
static struct dust_params last_puffs[3], last_flame;
static Float view_radius, ground, colors[2][3];
static NJS_MODEL *mound_models[10];
static NJS_POINT3 drawn_at, drawn_side;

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

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    CHECK_PTR(ang, NULL);
    *pos = hero.pos;
    return TRUE;
}

void player_look_at_point(Uint8 player, NJS_POINT3 *pos, Uint32 steps)
{
    CHECK_INT(player, 0);
    CHECK_PTR(pos, &IT->pos);
    CHECK_INT((int)steps, 240);
    looks++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 129);
    CHECK_INT(id + priority + volume, 0);
    rumbles++;
    return 0;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, SE_ROCK_BLAST);
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 96);
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(y, 200.0F);
    CHECK_FLOAT(z, 300.0F);
    blasts++;
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, 126);
    CHECK_INT(id, (int)(size_t)IT);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 64);
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(y, 200.0F);
    CHECK_FLOAT(z, 300.0F);
    CHECK_INT(updates, 10);
    flows++;
    return 0;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK(step == erupt_blob_step);
    CHECK(flags & TASK_MOTION);
    if (task != NULL) {
        task->parent = parent;
    }
    return task;
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        struct task *child = &children[i].task;

        if (child->parent == task && child->step != task_destroy) {
            child->step(child);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    orphaned++;
}

void dust_create_glow(struct dust_params *params)
{
    CHECK_PTR(params, &erupt_puff_params);
    CHECK_FLOAT(params->scale, 1.0F);
    last_puffs[puffs++ % 3] = *params;
}

void flame_create_from(struct dust_params *params)
{
    last_flame = *params;
    flames++;
}

struct particle *particle_alloc(struct particle_pool *from,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    CHECK_PTR(from, &pool);
    CHECK(step == erupt_smoke_step);
    smokes++;
    return no_particles ? NULL : &puff;
}

void particle_kill(struct particle *particle)
{
    CHECK_PTR(particle, &puff);
    smokes_killed++;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    CHECK(slope != NULL);
    CHECK_FLOAT(x, THROWN->pos.x);
    CHECK_FLOAT(y, THROWN->pos.y + 10.0F);
    CHECK_FLOAT(z, THROWN->pos.z);
    return ground;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    view_radius = radius;
    return seen;
}

Bool texture_set_stage(void)
{
    return has_texture;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    Float *color = colors[materials++ % 2];

    CHECK_FLOAT(alpha, 1.0F);
    color[0] = red;
    color[1] = green;
    color[2] = blue;
}

static void drawn(void)
{
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
}

void draw_model(NJS_MODEL *model)
{
    mound_models[models++ % 10] = model;
    drawn();
}

static void simple_model(NJS_MODEL *model)
{
    CHECK_PTR(model, &burning);
    simples++;
    drawn();
}

static void simple_object(NJS_OBJECT *object)
{
    CHECK_PTR(object, &erupt_blob_object);
    objects++;
    drawn();
}

/* a mound at 100, 200, 300, not yet stepped, with player 0 and the camera
 * off along x */
static void place(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&puff, 0, sizeof puff);
    leaves = editing = no_particles = FALSE;
    seen = has_texture = TRUE;
    puffs = flames = looks = rumbles = blasts = flows = smokes = 0;
    smokes_killed = orphaned = models = objects = simples = materials = 0;
    ground = 0.0F;
    rubble_0_object.model = &rock_models[0];
    rubble_1_object.model = &rock_models[1];
    rubble_4_object.model = &burning;
    for (i = 0; i < 11; i++) {
        memset(&erupt_poses[i], 0, sizeof erupt_poses[i]);
        erupt_poses[i].scl.x = erupt_poses[i].scl.y = erupt_poses[i].scl.z =
            1.0F;
    }
    anim.frames = 4;
    pool.anim = &anim;
    bomb_pool.pool = &pool;
    camera_work = &camera;
    player_work[0] = &hero;
    task_create(TASK_WORK, 2, erupt_step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    hero.pos = camera.pos = IT->pos;
    hero.pos.x += 500.0F;
    camera.pos.x += 500.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void step_thrown(int count)
{
    while (count-- > 0) {
        STEP_CHILD(1);
    }
}

/* a mound in a mode, from its first step on */
static void begin(int mode)
{
    place();
    run(1);
    CHECK_INT(IT->mode, ERUPT_WAIT);
    IT->mode = (Sint8)mode;
}

/* ---- the mound ----------------------------------------------------------- */

TEST(the_mound_starts_cold)
{
    place();
    leaves = TRUE;
    run(1);
    CHECK_INT(IT->mode, ERUPT_INIT);
    CHECK_INT(models, 0);
    leaves = FALSE;
    MOUND->color.x = MOUND->color.y = MOUND->color.z = 3.0F;
    run(1);
    CHECK_INT(children[0].collision.count, 2);
    CHECK(IT_SHAPE(0)->flags & SHAPE_OFF);
    CHECK(!(IT_SHAPE(1)->flags & SHAPE_OFF));
    CHECK_FLOAT(colors[0][0] + colors[0][1] + colors[0][2], 0.0F);
    CHECK_INT(registered, 1);
    CHECK_INT(models, 10);
    TASK->draw(TASK);
    CHECK_INT(models, 20);
    TASK->destructor(TASK);
    CHECK_INT(orphaned, 1);
}

TEST(the_editor_only_draws_the_mound)
{
    place();
    editing = TRUE;
    run(2);
    CHECK_INT(IT->mode, ERUPT_INIT);
    CHECK_INT(models, 20);
    CHECK_INT(registered, 0);
}

TEST(the_mound_draws_ten_rocks)
{
    int i;

    begin(ERUPT_WAIT);
    IT->ang.y = 0x4000;
    MOUND->color.x = 0.5F;
    MOUND->color.y = 0.25F;
    MOUND->color.z = 0.125F;
    erupt_poses[9].pos.x = 10.0F;
    erupt_poses[9].scl.x = 2.0F;
    erupt_poses[9].ang.z = 0x4000;
    models = materials = 0;
    TASK->draw(TASK);
    CHECK_FLOAT(view_radius, 50.0F);
    for (i = 0; i < 10; i++) {
        CHECK_PTR(mound_models[i], &rock_models[i >= 5]);
    }
    CHECK_AT(drawn_at, 100.0F, 206.0F, 292.0F);
    CHECK_AT(drawn_side, 100.0F, 207.6F, 292.0F);
    CHECK_FLOAT(colors[0][0], 0.5F);
    CHECK_FLOAT(colors[0][1], 0.25F);
    CHECK_FLOAT(colors[0][2], 0.125F);
    CHECK_FLOAT(colors[1][0] + colors[1][1] + colors[1][2], 0.0F);
    erupt_poses[9].ang.x = erupt_poses[9].ang.y = 0x4000;
    erupt_poses[9].ang.z = 0;
    TASK->draw(TASK); /* y first, then x */
    CHECK_AT(drawn_side, 100.0F, 207.6F, 292.0F);
    seen = FALSE;
    TASK->draw(TASK);
    CHECK_INT(models, 20);
}

/* ---- its wait and its glow ----------------------------------------------- */

TEST(the_mound_puffs_as_it_waits)
{
    begin(ERUPT_WAIT);
    run(96);
    CHECK_INT(puffs, 0);
    run(1);
    CHECK_INT(puffs, 3);
    CHECK_AT(last_puffs[0].pos, 95.38F, 203.83F, 292.0F);
    CHECK_AT(last_puffs[1].pos, 98.09F, 209.24F, 303.31F);
    CHECK_AT(last_puffs[2].pos, 107.07F, 207.07F, 300.0F);
    CHECK_AT(last_puffs[2].speed, 2.652F, 2.652F, 0.0F);
    run(1);
    CHECK_INT(puffs, 3);
    run(30);
    CHECK_INT(puffs, 48);
    run(96);
    CHECK_INT(puffs, 48);
    run(1);
    CHECK_INT(puffs, 51);
}

TEST(a_puff_leaves_by_chance_and_turns_with_the_mound)
{
    begin(ERUPT_WAIT);
    IT->ang.y = 0x4000;
    IT->timer = 96;
    rolls[6] = 0.0F; /* the third puff's x, then its y and z */
    roll = 0;
    rolls[7] = 0.75F;
    run(1);
    /* along x at 3, up its vent by 45 degrees, 0.25 off in y and z */
    CHECK_AT(last_puffs[2].pos, 100.0F, 207.07F, 292.93F);
    CHECK_AT(last_puffs[2].speed, 0.25F, (3.0F + 0.25F) * 0.70711F,
             -(3.0F - 0.25F) * 0.70711F);
}

TEST(the_mound_glows_once_player_0_is_near)
{
    begin(ERUPT_WAIT);
    hero.pos.x = 200.0F;
    run(1);
    CHECK_INT(IT->mode, ERUPT_WAIT);
    CHECK_INT(IT->timer, 1);
    hero.pos.x = 199.0F;
    IT->submode = 5;
    run(1);
    CHECK_INT(IT->mode, ERUPT_GLOW);
    CHECK_INT(IT->submode, 0);
    CHECK_INT(IT->timer, 1);
    CHECK_INT(rumbles, 1);
    run(1);
    CHECK_FLOAT(MOUND->color.x, 0.0F);
    CHECK_INT(puffs, 3);
    CHECK_INT(IT->timer, 1);
    run(5);
    CHECK_NEAR(MOUND->color.x, 2.0F / 3.0F, 1e-5F);
    CHECK_NEAR(MOUND->color.y, 0.4F / 3.0F, 1e-5F);
    CHECK_FLOAT(MOUND->color.z, MOUND->color.y);
    CHECK_INT(puffs, 9);
    run(9);
    CHECK_INT(IT->mode, ERUPT_GLOW);
    CHECK_INT(blasts, 0);
    run(1);
    CHECK_INT(IT->mode, ERUPT_BURST);
    CHECK_INT(blasts, 1);
    CHECK_NEAR(MOUND->color.x, 2.0F, 1e-5F);
    CHECK_NEAR(MOUND->color.y, 0.4F, 1e-5F);
    CHECK_INT(puffs, 24);
    CHECK_INT(rumbles, 1);
}

/* ---- the burst ----------------------------------------------------------- */

TEST(the_burst_throws_eight_rocks_and_a_blast)
{
    int i;

    begin(ERUPT_BURST);
    roll_all(0.0F);
    run(1);
    CHECK_INT(IT->mode, ERUPT_FLOW);
    CHECK_INT(looks, 1);
    CHECK_INT(made, 10);
    CHECK(children[9].task.step == erupt_blast_step);
    CHECK_AT(CHILD(9)->pos, 100.0F, 200.0F, 300.0F);
    for (i = 0; i < 8; i++) { /* from an eighth of a turn one way */
        Float yaw = (45.0F - (11.25F * (Float)i)) * 3.1415927F / 180.0F;
        struct erupt_rock_motion *rock =
            (struct erupt_rock_motion *)children[1 + i].task.motion;

        CHECK(children[1 + i].task.step == erupt_rock_step);
        CHECK_AT(CHILD(1 + i)->pos, 100.0F + (5.0F * cosf(yaw)), 210.0F,
                 300.0F + (5.0F * sinf(yaw)));
        CHECK_NEAR(rock->speed.x, 1.84776F * cosf(yaw), 1e-3F);
        CHECK_NEAR(rock->speed.y, 0.76537F, 1e-3F);
        CHECK_NEAR(rock->speed.z, 1.84776F * sinf(yaw), 1e-3F);
        CHECK_FLOAT(CHILD(1 + i)->scl.x, 0.2F);
        CHECK_INT(rock->spin.x, -0x800);
        CHECK_INT(rock->spin.z, -0x800);
        CHECK_PTR(MODEL(CHILD(1 + i))->object, &rubble_4_object);
    }
}

TEST(a_thrown_rocks_make_is_by_chance)
{
    begin(ERUPT_BURST);
    rolls[0] = 0.5F; /* fly 4, yaw 5.6 degrees on, pitch 33.75 */
    rolls[1] = 0.5F;
    rolls[2] = 0.5F;
    rolls[3] = 0.5F;
    rolls[4] = 0.75F;
    rolls[5] = 0.25F;
    hero.pos = IT->pos;
    hero.pos.z += 50.0F; /* the way out is along z */
    run(1);
    CHECK_NEAR(ROCK->speed.y, 4.0F * 0.55557F, 1e-2F);
    CHECK_NEAR(ROCK->speed.x, 4.0F * 0.83147F * cosf(2.45437F), 1e-2F);
    CHECK_NEAR(ROCK->speed.z, 4.0F * 0.83147F * sinf(2.45437F), 1e-2F);
    CHECK_NEAR(THROWN->scl.x, 0.45F, 1e-4F);
    CHECK_INT(ROCK->spin.x, 0x400);
    CHECK_INT(ROCK->spin.z, -0x400);
}

TEST(with_no_tasks_the_burst_still_goes_on)
{
    begin(ERUPT_BURST);
    no_tasks = TRUE;
    run(20);
    CHECK_INT(IT->mode, ERUPT_FLOW);
    CHECK_INT(made, 1);
}

/* ---- the lava ------------------------------------------------------------ */

TEST(the_lava_rises_to_100)
{
    begin(ERUPT_FLOW);
    no_tasks = TRUE;
    run(1);
    CHECK_INT(IT->submode, 1);
    CHECK(!(IT_SHAPE(0)->flags & SHAPE_OFF));
    CHECK_FLOAT(IT_SHAPE(0)->size_y, 0.0F);
    CHECK_INT(flows, 1);
    run(1);
    CHECK_NEAR(MOUND->height, 2.94F, 1e-4F);
    CHECK_FLOAT(IT_SHAPE(0)->size_y, MOUND->height);
    run(55);
    CHECK_INT(IT->submode, 1);
    CHECK_NEAR(MOUND->height, 147.0F * (1.0F - powf(0.98F, 56.0F)), 1e-2F);
    run(1);
    CHECK_INT(IT->submode, 2);
    CHECK_FLOAT(MOUND->height, 100.0F);
    CHECK_FLOAT(IT_SHAPE(0)->size_y, 100.0F);
    run(10);
    CHECK_FLOAT(MOUND->height, 100.0F);
}

/* the tasks of the mound with a step so far */
static int count_made(void (*step)(struct task *task))
{
    int count = 0, i;

    for (i = 1; i < made; i++) {
        count += children[i].task.step == step;
    }
    return count;
}

TEST(the_lava_throws_blobs_and_rocks)
{
    begin(ERUPT_FLOW);
    run(1); /* only a rock on its first step */
    CHECK_INT(made, 2);
    CHECK(THROWN_TASK->step == erupt_rock_step);
    CHECK_AT(THROWN->pos, 105.0F, 210.0F, 300.0F);
    CHECK_NEAR(ROCK->speed.x, 4.5F * 0.38268F, 1e-3F);
    CHECK_NEAR(ROCK->speed.y, 4.5F * 0.92388F, 1e-3F);
    CHECK_NEAR(ROCK->speed.z, 0.0F, 1e-3F);
    CHECK_NEAR(THROWN->scl.x, 0.45F, 1e-4F);
    run(7);
    CHECK_INT(made, 2);
    run(1);
    CHECK_INT(made, 3);
    CHECK(children[2].task.parent == TASK);
    run(8);
    CHECK_INT(made, 5);
    CHECK_INT(count_made(erupt_rock_step), 2);
    IT->submode = 2;
    IT->timer = 8;
    run(1);
    CHECK_INT(made, 6);
    run(1);
    CHECK_INT(made, 6);
}

TEST(the_lava_smokes_every_3_steps_on_the_cameras_side)
{
    static const Float turns[4] = {0.0F, 45.0F, -45.0F, 0.0F};
    int i;

    begin(ERUPT_FLOW);
    no_tasks = TRUE;
    for (i = 0; i < 4; i++) {
        Float turn = turns[i] * 3.1415927F / 180.0F;

        run(2);
        CHECK_INT(smokes, i);
        run(1);
        CHECK_INT(smokes, i + 1);
        CHECK_AT(puff.pos, 100.0F + (10.0F * cosf(turn)), 200.0F,
                 300.0F - (10.0F * sinf(turn)));
        CHECK_NEAR(puff.speed.x, 0.8F * cosf(turn), 1e-3F);
        CHECK_NEAR(puff.speed.y, 6.5F, 1e-3F);
        CHECK_NEAR(puff.speed.z, -0.8F * sinf(turn), 1e-3F);
    }
    CHECK_FLOAT(puff.scale, 0.4F);
    CHECK_NEAR(puff.time, 1.0F, 1e-3F);
    CHECK_INT(puff.ang, 0);
    CHECK_FLOAT(puff.color.a, 1.0F);
    CHECK_FLOAT(puff.color.r, 1.0F);
    CHECK_FLOAT(puff.color.g, 0.8F);
    CHECK_FLOAT(puff.color.b, 0.8F);
    no_particles = TRUE; /* the turn goes on without one */
    run(3);
    CHECK_INT(VARS(IT)->smoke_turn, -0x2000);
}

TEST(smoke_slows_grows_and_ends_with_its_frames)
{
    place();
    puff.time = 1.9F;
    puff.scale = 0.4F;
    puff.speed.x = 1.0F;
    puff.speed.y = 2.0F;
    puff.speed.z = -1.0F;
    erupt_smoke_step(&puff, &pool);
    CHECK_INT(puff.frame, 1);
    CHECK_NEAR(puff.time, 2.3F, 1e-5F);
    CHECK_NEAR(puff.speed.x, 0.95F, 1e-5F);
    CHECK_NEAR(puff.speed.y, 1.92F, 1e-5F);
    CHECK_NEAR(puff.speed.z, -0.95F, 1e-5F);
    CHECK_NEAR(puff.pos.x, 0.95F, 1e-5F);
    CHECK_NEAR(puff.pos.y, 1.92F, 1e-5F);
    CHECK_NEAR(puff.pos.z, -0.95F, 1e-5F);
    CHECK_NEAR(puff.scale, 0.405F, 1e-5F);
    puff.time = 3.9F;
    erupt_smoke_step(&puff, &pool);
    CHECK_INT(puff.frame, 3);
    CHECK_INT(smokes_killed, 0);
    erupt_smoke_step(&puff, &pool);
    CHECK_INT(puff.frame, 3);
    CHECK_INT(smokes_killed, 1);
}

/* ---- the blobs ----------------------------------------------------------- */

#define BLOB MOTION(THROWN_TASK)

static void begin_blob(void)
{
    begin(ERUPT_FLOW);
    MOUND->height = 1000.0F;
    erupt_blob_create(TASK, IT);
    CHECK_INT(made, 2);
}

TEST(a_blob_starts_by_chance)
{
    place();
    rolls[0] = 0.0F;
    rolls[1] = 0.5F;
    rolls[2] = 0.25F;
    rolls[3] = 0.5F;
    rolls[4] = 0.75F;
    rolls[5] = 0.25F;
    rolls[6] = 0.5F;
    erupt_blob_create(TASK, IT);
    CHECK_INT(BLOB->spin.x, -1024);
    CHECK_INT(BLOB->spin.y, -768);
    CHECK_NEAR(BLOB->speed.x, 0.0F, 1e-4F);
    CHECK_NEAR(BLOB->speed.y, 3.45F, 1e-4F);
    CHECK_NEAR(BLOB->speed.z, 0.05F, 1e-4F);
    CHECK_AT(THROWN->pos, 100.0F, 200.0F, 302.0F);
    CHECK_NEAR(BLOB->scale, 2.55F, 1e-4F);
    CHECK_FLOAT(BLOB->color.x, 1.0F);
    CHECK_NEAR(BLOB->color.y, -0.25F, 1e-4F);
    CHECK_FLOAT(BLOB->color.z, BLOB->color.y);
}

TEST(a_blob_flies_until_it_tops_the_lava)
{
    begin_blob();
    BLOB->speed.x = 1.0F;
    BLOB->speed.y = 2.0F;
    BLOB->speed.z = -1.0F;
    BLOB->spin.z = 5;
    MOUND->height = 3.9F;
    step_thrown(1);
    CHECK_AT(THROWN->pos, 98.98F, 201.96F, 299.02F);
    CHECK_INT(THROWN->ang.x, -768);
    CHECK_INT(THROWN->ang.y, -768);
    CHECK_INT(THROWN->ang.z, 5);
    CHECK_NEAR(BLOB->height, 1.96F, 1e-4F);
    CHECK_INT(killed, 0);
    step_thrown(1); /* 3.8808 */
    CHECK_INT(killed, 0);
    CHECK_INT(objects, 2);
    step_thrown(1);
    CHECK_INT(killed, 1);
    CHECK_INT(objects, 2);
}

TEST(a_blob_lasts_101_steps)
{
    begin_blob();
    step_thrown(101);
    CHECK_INT(killed, 0);
    step_thrown(1);
    CHECK_INT(killed, 1);
    CHECK_INT(objects, 101);
}

TEST(a_blob_draws_scaled_and_turned)
{
    begin_blob();
    THROWN->ang.y = 0x4000;
    materials = 0;
    THROWN_TASK->draw(THROWN_TASK);
    CHECK_FLOAT(view_radius, 8.0F);
    CHECK_AT(drawn_at, 98.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 98.0F, 200.0F, 297.3F);
    CHECK_FLOAT(colors[0][0], 1.0F);
    CHECK_NEAR(colors[0][1], -0.25F, 1e-4F);
    CHECK_FLOAT(colors[1][0], 0.0F);
    THROWN->ang.x = 0x4000; /* y first, then x, then z */
    THROWN_TASK->draw(THROWN_TASK);
    CHECK_AT(drawn_side, 98.0F, 202.7F, 300.0F);
    THROWN->ang.z = 0x4000;
    THROWN_TASK->draw(THROWN_TASK);
    CHECK_AT(drawn_side, 95.3F, 200.0F, 300.0F);
    seen = FALSE;
    THROWN_TASK->draw(THROWN_TASK);
    CHECK_INT(objects, 3);
}

/* ---- the blast ----------------------------------------------------------- */

TEST(the_blast_grows_for_31_steps)
{
    place();
    task_create(TASK_WORK, 3, erupt_blast_step);
    step_thrown(1);
    CHECK_FLOAT(children[1].shapes[0].radius, 15.0F);
    CHECK_INT(registered, 1);
    step_thrown(1);
    CHECK_NEAR(children[1].shapes[0].radius, 12.88F, 1e-4F);
    step_thrown(1);
    CHECK_NEAR(children[1].shapes[0].radius, 15.472F, 1e-4F);
    step_thrown(28);
    CHECK_INT(killed, 0);
    CHECK_INT(registered, 31);
    CHECK_NEAR(children[1].shapes[0].radius,
               10.0F + (28.8F * (1.0F - powf(0.9F, 30.0F))), 1e-3F);
    step_thrown(1);
    CHECK_INT(killed, 1);
    CHECK_INT(registered, 31);
}

/* ---- the rocks ----------------------------------------------------------- */

/* a rock at 10, 20, 30 at a speed */
static void begin_rock(Float vx, Float vy, Float vz)
{
    static NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    NJS_VECTOR speed;

    speed.x = vx;
    speed.y = vy;
    speed.z = vz;
    place();
    erupt_rock_create(&pos, &speed, 2.0F);
    ROCK->spin.x = 100;
    ROCK->spin.z = -50;
}

TEST(a_rock_heads_the_way_it_flies)
{
    begin_rock(1.0F, 5.0F, 0.0F);
    CHECK_INT((Uint16)THROWN->ang.y, 0x8000);
    begin_rock(0.0F, 5.0F, 1.0F);
    CHECK_INT((Uint16)THROWN->ang.y, 0x4000);
}

TEST(a_rock_flies_burning)
{
    begin_rock(1.0F, 2.0F, -1.0F);
    step_thrown(1);
    CHECK_AT(THROWN->pos, 10.97F, 21.84F, 29.03F);
    CHECK_INT(THROWN->ang.x, 100);
    CHECK_INT(THROWN->ang.z, -50);
    CHECK_FLOAT(last_flame.pos.x, 10.0F);
    CHECK_FLOAT(last_flame.pos.y, 20.0F);
    CHECK_FLOAT(last_flame.pos.z, 30.0F);
    CHECK_NEAR(last_flame.speed.x, 0.7F, 1e-5F);
    CHECK_NEAR(last_flame.speed.y, 1.4F, 1e-5F);
    CHECK_NEAR(last_flame.speed.z, -0.7F, 1e-5F);
    CHECK_INT(simples, 1);
    step_thrown(2);
    CHECK_INT(flames, 3);
    step_thrown(1);
    CHECK_INT(flames, 3);
    step_thrown(1);
    CHECK_INT(flames, 4);
}

TEST(a_rock_ends_on_its_241st_step)
{
    begin_rock(0.0F, 100.0F, 0.0F);
    ground = -100000.0F;
    step_thrown(240);
    CHECK_INT(killed, 0);
    CHECK_INT(simples, 240);
    step_thrown(1);
    CHECK_INT(killed, 1);
    CHECK_INT(simples, 240);
}

TEST(a_rock_bounces_off_the_ground)
{
    begin_rock(1.0F, 0.0F, 0.0F);
    ground = 5.0F;
    step_thrown(1);
    CHECK_INT(THROWN->mode, 1);
    CHECK_FLOAT(ROCK->ground, 20.0F);
    step_thrown(1); /* down past its start, it finds the ground */
    CHECK_INT(THROWN->mode, 2);
    CHECK_FLOAT(ROCK->ground, 5.0F);
    THROWN->pos.y = 5.0F;
    ROCK->speed.x = 1.0F;
    ROCK->speed.y = -2.0F;
    ROCK->speed.z = 0.0F;
    ROCK->spin.x = 100;
    ROCK->spin.z = -50;
    THROWN->ang.y = 0x8000; /* its way is along x */
    step_thrown(1);
    CHECK_INT(THROWN->mode, 1);
    CHECK_INT(THROWN->tick, 1);
    CHECK_NEAR(ROCK->speed.x, 1.8F * 0.97F, 1e-4F);
    CHECK_NEAR(ROCK->speed.y, (1.2F * 0.97F) - 0.1F, 1e-4F);
    CHECK_NEAR(ROCK->speed.z, 0.0F, 1e-3F);
    CHECK_NEAR(THROWN->pos.y, 5.1F + 1.064F, 1e-3F);
    CHECK_INT(ROCK->spin.x, 60);
    CHECK_INT(ROCK->spin.z, -30);
    /* along z, it gains by its speed after the bounce */
    THROWN->mode = 2;
    THROWN->pos.y = 5.0F;
    ROCK->speed.x = 0.0F;
    ROCK->speed.y = -2.0F;
    ROCK->speed.z = 1.0F;
    THROWN->ang.y = 0x4000;
    step_thrown(1);
    CHECK_NEAR(ROCK->speed.x, 0.0F, 1e-3F);
    CHECK_NEAR(ROCK->speed.z, 1.48F * 0.97F, 1e-4F);
}

TEST(a_rock_sinks_at_its_third_landing)
{
    begin_rock(0.0F, 0.0F, 0.0F);
    ground = 5.0F;
    step_thrown(2);
    THROWN->tick = 2;
    THROWN->pos.y = 5.1F;
    ROCK->speed.y = 0.0F;
    step_thrown(1);
    CHECK_INT(THROWN->mode, 2); /* not down yet */
    THROWN->pos.y = 5.0F;
    ROCK->speed.y = -1.0F;
    step_thrown(1);
    CHECK_INT(THROWN->mode, 3);
    CHECK_NEAR(ROCK->speed.y, -1.07F, 1e-4F);
    THROWN->pos.y = -14.9F;
    step_thrown(1);
    CHECK_INT(killed, 0);
    THROWN->pos.y = -15.0F;
    step_thrown(1);
    CHECK_INT(killed, 1);
}

TEST(a_rock_draws_scaled_and_turned)
{
    begin_rock(0.0F, 0.0F, 0.0F);
    step_thrown(1);
    THROWN->pos.x = 10.0F;
    THROWN->pos.y = 20.0F;
    THROWN->ang.x = 0;
    THROWN->ang.z = 0x4000;
    THROWN_TASK->draw(THROWN_TASK);
    CHECK_FLOAT(view_radius, 40.0F);
    CHECK_AT(drawn_at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(drawn_side, 10.0F, 22.0F, 30.0F);
    has_texture = FALSE;
    THROWN_TASK->draw(THROWN_TASK);
    has_texture = TRUE;
    seen = FALSE;
    THROWN_TASK->draw(THROWN_TASK);
    CHECK_INT(simples, 2);
}
