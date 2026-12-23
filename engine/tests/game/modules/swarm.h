/* the fakes of the boxes of little animals that wander, Casinopolis' flies
 * and Hot Shelter's jellyfish. a test includes its game's file, and defines
 * LEAVES_BY, the squared range each box leaves by, SWARM_STEP, its first step,
 * and SWARM_ROOM, the bytes its animals take at most */
#ifndef TESTS_GAME_MODULES_SWARM_H
#define TESTS_GAME_MODULES_SWARM_H

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define BOX CHILD(0)

static NJS_MATRIX stack[16];
static struct task_work hero, camera;
static union {
    void *pointer;
    char room[SWARM_ROOM];
} animals;
static Bool leaves, editing, viewed;
static int now, allocated, freed, sprites, texts, numbers, last_number, cubes;
static Float asked_radius;
static NJS_SPRITE last_sprite;
static int last_image;
static NJS_POINT3 sprite_at, cube_at, cube_side;
static int blends[2];

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, LEAVES_BY);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

int play_time_get(void)
{
    return now;
}

void *heap_alloc(int size)
{
    CHECK(size <= (int)sizeof animals);
    memset(&animals, 0x55, sizeof animals);
    allocated = size;
    return &animals;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, &animals);
    freed++;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, BOX->pos.x);
    CHECK_FLOAT(y, BOX->pos.y);
    CHECK_FLOAT(z, BOX->pos.z);
    asked_radius = radius;
    return viewed;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red, 0.0F);
    CHECK_FLOAT(blue, 0.0F);
    CHECK_FLOAT(alpha, green == 0.0F ? 0.0F : 0.03F);
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, marker_cube_object);
    cube_at = placed(0.0F, 0.0F, 0.0F);
    cube_side = placed(1.0F, 0.0F, 0.0F);
    cubes++;
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    CHECK(s != NULL);
    texts++;
}

void njPrintD(Int loc, Int val, Int digit)
{
    (void)loc;
    CHECK_INT(digit, 4);
    last_number = val;
    numbers++;
}

void njColorBlendingMode(Int target, Int mode)
{
    blends[target == NJD_DESTINATION_COLOR] = mode;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_INT(attr, NJD_SPRITE_ANGLE | NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    last_sprite = *sp;
    last_image = n;
    sprite_at = placed(sp->p.x, sp->p.y, sp->p.z);
    sprites++;
}

/* a box of count animals, 50 to each side of 1000, 2000, 3000, after its
 * first step. player 0 stands afar, and the camera 100 off along z */
static void begin(int count)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    player_work[0] = &hero;
    camera_work = &camera;
    leaves = editing = FALSE;
    viewed = TRUE;
    frame_step = frame_redrawing = 0;
    now++;
    allocated = freed = sprites = texts = numbers = cubes = 0;
    task_create(TASK_WORK, 2, SWARM_STEP);
    BOX->pos.x = 1000.0F;
    BOX->pos.y = 2000.0F;
    BOX->pos.z = 3000.0F;
    BOX->scl.x = BOX->scl.y = BOX->scl.z = 50.0F;
    BOX->ang.z = count;
    camera.pos = BOX->pos;
    camera.pos.z += 100.0F;
    STEP_CHILD(0);
}

/* the rolls the next steps meet: a then b, c, d, e and 0.5 on */
static void luck(Float a, Float b, Float c, Float d, Float e)
{
    roll_all(0.5F);
    rolls[0] = a;
    rolls[1] = b;
    rolls[2] = c;
    rolls[3] = d;
    rolls[4] = e;
}

/* a frame: the box's count of its steps stands at timer */
static void step_at(int timer)
{
    now++;
    TASK_TIMER(BOX) = (Uint16)timer;
    STEP_CHILD(0);
}

#endif
