/* a Chao to put through its behaviors: its work, record and collision, and
 * fakes that log its voices. include it after the behavior's source, which
 * draws its numbers from pet_rand */
#include "src/object/objects.h"

static struct unit pet_unit;
static struct alife_chao pet;
static struct chao pet_record;
static struct collision_work pet_collision;
static struct collision_shape pet_shapes[3];
static int voice, voices; /* the last voice and their count */
static int eyes_shown, mouth_shown, look_x;
static int minimal_asked;
static Bool untaught; /* its record lacks the trick */
static int releases;

#define PET (&pet_unit.body.work)

static void pet_begin(void)
{
    world_begin();
    memset(&pet_unit, 0, sizeof pet_unit);
    unit_init(&pet_unit);
    PET->collision = &pet_collision;
    pet_collision.shapes = pet_shapes;
    pet.record = &pet_record;
    pet.task = &pet_unit.task;
    pet_unit.task.motion = (struct task_motion *)&pet;
    place(&PET->pos, 1.0F, 2.0F, 3.0F);
    PET->mode = 21;
    pet.mode_timer = 5;
    voice = voices = 0;
    eyes_shown = mouth_shown = -1;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(volume, -20);
    CHECK_FLOAT(x, 1.0F);
    CHECK_FLOAT(y, 2.0F);
    CHECK_FLOAT(z, 3.0F);
    voice = se;
    voices++;
    return 0;
}

void alife_face_set_eyes(struct alife_chao *chao, int eyes, int steps)
{
    eyes_shown = eyes;
}

void alife_face_set_mouth(struct alife_chao *chao, int mouth, int steps)
{
    mouth_shown = mouth;
}

void alife_face_look(struct alife_chao *chao, Angle x, Angle z, int steps)
{
    look_x = x;
}

void lockon_release(struct task *target)
{
    CHECK_PTR(target, &pet_unit.task);
    releases++;
}

typedef void pet_behavior(struct task_work *work, struct alife_chao *chao);

/* steps of a behavior, with the timer's count as its caller keeps it */
static void pet_step(pet_behavior *behave, int steps)
{
    while (steps--) {
        behave(PET, &pet);
        PET->timer++;
    }
}
