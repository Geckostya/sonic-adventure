/* what the tests of a character's sway step share: a player whose action
 * poses a tree the test gives, the sway's task, and a point turned about a
 * pivot. include it after player_fakes.h */
#ifndef SWAY_CASES_H
#define SWAY_CASES_H

#define SWAY_POINTS 12

static struct task swaying;
static struct task_work swaying_work;
static struct player_sway sway_motion;
static NJS_POINT3 sway_from[SWAY_POINTS], sway_to[SWAY_POINTS];
static NJS_MODEL sway_model, swayed_model;
static NJS_ACTION sway_action;
static struct player *sway_owner;

/* the sway of a player whose action poses object, not yet stepped. each
 * swayed point starts at 99, 99, 99 */
static void sway_place(struct player_action *actions, NJS_OBJECT *object,
                       int character)
{
    int i;

    reset();
    sway_owner = start(0, character);
    memset(&motion.speed, 0, sizeof motion.speed);
    memset(&swaying, 0, sizeof swaying);
    memset(&swaying_work, 0, sizeof swaying_work);
    memset(&sway_motion, 0, sizeof sway_motion);
    swaying.work = &swaying_work;
    swaying.motion = (struct task_motion *)&sway_motion;
    sway_action.object = object;
    sway_owner->anim.action = 3;
    actions[3].action = &sway_action;
    sway_model.points = sway_from;
    sway_model.nbPoint = SWAY_POINTS;
    swayed_model.points = sway_to;
    swayed_model.nbPoint = SWAY_POINTS;
    for (i = 0; i < SWAY_POINTS; i++) {
        sway_from[i].x = sway_from[i].y = sway_from[i].z = 0.0F;
        sway_to[i].x = sway_to[i].y = sway_to[i].z = 99.0F;
    }
}

static void sway_point(int i, Float x, Float y, Float z)
{
    sway_from[i].x = x;
    sway_from[i].y = y;
    sway_from[i].z = z;
}

/* point i stands where a turn of ang about z through x, y takes it */
static void sway_check(int i, Float x, Float y, Angle ang)
{
    Float turn = (Float)ang * (3.14159265F / 32768.0F);
    Float dx = sway_from[i].x - x;
    Float dy = sway_from[i].y - y;

    CHECK_NEAR(sway_to[i].x, x + (dx * cosf(turn)) - (dy * sinf(turn)), 2e-3F);
    CHECK_NEAR(sway_to[i].y, y + (dx * sinf(turn)) + (dy * cosf(turn)), 2e-3F);
    CHECK_FLOAT(sway_to[i].z, sway_from[i].z);
}

static void sway_check_still(int i)
{
    CHECK_FLOAT(sway_to[i].x, 99.0F);
    CHECK_FLOAT(sway_to[i].y, 99.0F);
    CHECK_FLOAT(sway_to[i].z, 99.0F);
}

/* the bob and its turn over steps: it takes twice the player's speed, at
 * most most, loses to by decay each step, and rests below 0.2. the phase
 * goes 0x800 a step and more as it bobs, at most fastest */
static void sway_check_bob(void (*step)(struct task *task), Float speed,
                           Float most, Float decay, int fastest, int steps)
{
    Float bob = 0.0F;
    int phase = 0;
    int i;

    motion.speed.x = speed * 0.6F;
    motion.speed.y = speed * -0.8F;
    step(&swaying);
    CHECK_INT(swaying_work.mode, SWAY_SWAY);
    CHECK_FLOAT(sway_motion.bob, 0.0F);
    for (i = 0; i < steps; i++) {
        int by;

        step(&swaying);
        if (i == 0) {
            bob = speed * 2.0F > most ? most : speed * 2.0F;
            motion.speed.x = motion.speed.y = 0.0F;
        }
        bob = bob >= 0.2F ? bob * decay : 0.0F;
        CHECK_NEAR(sway_motion.bob, bob, 1e-4F);
        by = (int)(sway_motion.bob * 512.0F) + 0x800;
        phase += by > fastest ? fastest : by;
        CHECK_INT(sway_motion.bob_phase, phase);
        CHECK_NEAR((Float)swaying_work.ang.z,
                   cosf((Float)(phase & 0xffff) * (3.14159265F / 32768.0F)) *
                       bob * 819.2F,
                   3.0F);
    }
}

#endif
