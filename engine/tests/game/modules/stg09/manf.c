/* modules/stg09/manf.c: a hinged flap that opens while its switch is on */
#include "check.h"

#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>

#include "collision/collision.h"
#include "collision/world.h"
#include "debug/editor.h"
#include "draw/draw.h"
#include "draw/pose.h"
#include "draw/tree.h"
#include "object/placement.h"
#include "object/switch.h"
#include "player/player.h"
#include "sound/sound.h"
#include "stg09/casino.h"
#include "stg09/helpers.h"
#include "stg09/manf.h"
#include "system/task.h"
#include "system/util.h"

/* the game rounds an address down as a Uint32, which holds one in the port */
#define Uint32 size_t
#include "stg09/manf.c"
#undef Uint32

#include "src/object/objects.h"

static Bool on;
static NJS_OBJECT flap;
static Angle pitch;
static Float posed, shown;
static Bool poses = TRUE;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 360010.0F);
    return leaves;
}

Bool switch_is_on(Uint32 id)
{
    CHECK_INT(id, 6);
    return on;
}

void casino_world_add(struct task *task, NJS_OBJECT *object, Float radius,
                      Sint32 flags)
{
    CHECK_PTR(object->child, NULL);
    CHECK_FLOAT(radius, 23.0F);
    CHECK_INT(flags, WORLD_MOVES);
    say("add;");
}

void casino_world_remove(struct task *task)
{
    say("remove;");
}

/* the flap turned about x by pitch, at 0, 1, 2 */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, NULL);
    CHECK_PTR(action, &manf_action);
    CHECK_INT(node, 1);
    CHECK_INT((int)((size_t)out & 7), 0);
    posed = frame;
    if (poses) {
        njUnitMatrix(out);
        njTranslate(out, 0.0F, 1.0F, 2.0F);
        njRotateX(out, pitch);
    }
    return poses;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_PTR(motion, &manf_motion);
    shown = frame;
    note_draw(object);
}

static void begin(void)
{
    world_begin();
    memset(&flap, 0, sizeof flap);
    manf_object.child = &flap;
    manf_motion.nbFrame = 10;
    on = FALSE;
    WORK->scl.z = 6.7F;
    WORK->ang.x = WORK->ang.z = 5;
    WORK->ang.y = 0x4000;
    WORK->mode = 9;
    manf_step(SELF);
    CHECK_LOG("add;");
    CHECK_INT(WORK->ang.x | WORK->ang.z, 0);
    CHECK_INT(WORK->mode, FLAP_SHUT);
}

static void steps(int count)
{
    while (count--) {
        SELF->step(SELF);
    }
}

TEST(it_opens_and_shuts_with_its_switch)
{
    begin();
    steps(5);
    CHECK_INT(WORK->mode, FLAP_SHUT);
    CHECK_INT(TASK_TIMER(WORK), 5);
    on = TRUE;
    steps(1);
    CHECK_INT(WORK->mode, FLAP_OPENING);
    CHECK_INT(TASK_TIMER(WORK), 1);
    on = FALSE; /* it opens all the way first */
    steps(29);
    CHECK_INT(WORK->mode, FLAP_OPENING);
    CHECK_NEAR(posed, 8.7F, 1e-4F);
    CHECK_LOG("%s", "");
    steps(1);
    CHECK_INT(WORK->mode, FLAP_OPEN);
    CHECK_LOG("sound 265;");
    steps(1);
    CHECK_INT(WORK->mode, FLAP_CLOSING);
    steps(1);
    CHECK_NEAR(posed, 8.7F, 1e-4F);
    steps(28);
    CHECK_NEAR(posed, 0.3F, 1e-4F);
    steps(1);
    CHECK_INT(WORK->mode, FLAP_SHUT);
    CHECK_LOG("sound 265;");
    CHECK_INT(registers, 38 + 29);
}

TEST(a_flap_without_a_switch_stays_as_it_is)
{
    begin();
    WORK->scl.z = 0.9F;
    on = TRUE;
    steps(3);
    CHECK_INT(WORK->mode, FLAP_SHUT);
    WORK->mode = FLAP_OPEN;
    on = FALSE;
    steps(3);
    CHECK_INT(WORK->mode, FLAP_OPEN);
}

TEST(its_shape_moves_with_the_flap)
{
    struct collision_shape *shape;
    static const int modes[2] = {FLAP_OPENING, FLAP_CLOSING};
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        shape = WORK->collision->shapes;
        flap.pos[0] = 3.0F;
        flap.pos[1] = 4.0F;
        pitch = -0x2000; /* z turns up */
        poses = TRUE;
        WORK->mode = modes[i];
        steps(1);
        /* 0, -.25, 7.93 turned 45 degrees, from 0, 1, 2 */
        CHECK_VEC(shape->center, 0.0F, 6.4305F, 7.7841F, 1e-3F);
        CHECK_NEAR(shape->ang.z, -(0x2000 - 329), 2.0F);
        poses = FALSE;
        pitch = 0;
        steps(1);
        CHECK_NEAR(shape->center.y, 6.4305F, 1e-3F);
        CHECK_POPPED();
    }
}

TEST(it_draws_as_its_mode_says)
{
    begin();
    SELF->draw(SELF);
    CHECK_PTR(drawn[0].what, &manf_object);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    WORK->mode = FLAP_OPEN;
    SELF->draw(SELF);
    CHECK_FLOAT(shown, 9.0F);
    WORK->mode = FLAP_OPENING;
    WORK->timer = 10;
    SELF->draw(SELF);
    CHECK_NEAR(shown, 3.0F, 1e-5F);
    WORK->timer = 40;
    SELF->draw(SELF);
    CHECK_FLOAT(shown, 9.0F);
    WORK->mode = FLAP_CLOSING;
    SELF->draw(SELF);
    CHECK_FLOAT(shown, 0.0F);
    WORK->timer = 10;
    SELF->draw(SELF);
    CHECK_NEAR(shown, 6.0F, 1e-5F);
    CHECK_INT(draws, 6);
    WORK->mode = 7;
    SELF->draw(SELF);
    leaves = TRUE;
    SELF->draw(SELF);
    SELF->step(SELF);
    CHECK_INT(draws, 6);
    CHECK_INT(registers, 0);
    CHECK_POPPED();
    SELF->destructor(SELF);
    CHECK_LOG("remove;");
}

TEST(its_timer_stops_at_its_top)
{
    begin();
    TASK_TIMER(WORK) = 65534;
    steps(3);
    CHECK_INT(TASK_TIMER(WORK), 65535);
}

TEST(the_editor_shows_its_switch)
{
    world_begin();
    editing = TRUE;
    WORK->collision = NULL;
    manf_step(SELF);
    CHECK_LOG("%s", "");
    CHECK_PTR(WORK->collision, NULL);
    steps(1);
    CHECK(strstr(world_log, "-> ID ") != NULL);
    CHECK_INT(registers, 0);
    leaves = TRUE;
    SELF->step = NULL;
    manf_step(SELF);
    CHECK_PTR(SELF->step, NULL);
}
