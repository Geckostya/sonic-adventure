/* the fakes the tests of src/collision/collision.c share. each test
 * includes collision.c whole, then this header. the heap is the host's,
 * traced; records are built by hand on tasks of their own, at the origin
 * unturned; and the checks draw nothing, debug_hidden below 0, unless a case
 * asks */
#ifndef ENGINE_TESTS_GAME_SRC_COLLISION_COLLISION_FAKES_H
#define ENGINE_TESTS_GAME_SRC_COLLISION_COLLISION_FAKES_H

#include "check.h"

#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the trace ------------------------------------------------------------ */

static char trace[65536];

static void add(const char *format, ...)
{
    size_t used = strlen(trace);
    va_list args;

    if (used + 160 > sizeof trace) {
        return;
    }
    if (used != 0) {
        trace[used++] = ' ';
    }
    va_start(args, format);
    vsnprintf(trace + used, sizeof trace - used, format, args);
    va_end(args);
}

static Bool traced(const char *text)
{
    return strstr(trace, text) != NULL;
}

static int count_traced(const char *text)
{
    int count = 0;
    const char *at = trace;

    while ((at = strstr(at, text)) != NULL) {
        count++;
        at += strlen(text);
    }
    return count;
}

/* ---- the debug's words -------------------------------------------------- */

/* where a print leaves to, when a case sets it: the way out of a loop
 * that prints forever */
static jmp_buf *print_escape;

void njPrintC(Int loc, const char *text)
{
    add("print:%x:%s", (unsigned)loc, text);
    if (print_escape != NULL) {
        longjmp(*print_escape, 1);
    }
}

/* ---- the heap ------------------------------------------------------------- */

/* the next allocations to fail: a bit for each, from the lowest */
static unsigned calloc_fails;
static int allocated;
static void *allocations[16];

void *heap_calloc(int count, int size)
{
    void *memory = NULL;
    int which = allocated++;

    if (!(calloc_fails & (1u << which))) {
        memory = calloc(count, size);
    }
    if (which < 16) {
        allocations[which] = memory;
    }
    add("calloc:%d*%d%s", (int)count, (int)size, memory ? "" : "=null");
    return memory;
}

void heap_free(void *memory)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (allocations[i] == memory && memory != NULL) {
            add("free:%d", i);
            free(memory);
            allocations[i] = NULL;
            return;
        }
    }
    add("free:?");
}

/* ---- records -------------------------------------------------------------- */

#define RECORDS 6
#define SHAPES 4

static struct task tasks[RECORDS];
static struct task_work works[RECORDS];
static struct collision_work records[RECORDS];
static struct collision_shape shapes[RECORDS][SHAPES];

/* record i: kind, count shapes, its task at the origin unturned, every
 * shape a sphere of radius 1 at its center */
static struct collision_work *record(int i, int kind, int count)
{
    struct collision_work *collision = &records[i];

    memset(&tasks[i], 0, sizeof tasks[i]);
    memset(&works[i], 0, sizeof works[i]);
    memset(collision, 0, sizeof *collision);
    memset(shapes[i], 0, sizeof shapes[i]);
    tasks[i].work = &works[i];
    works[i].collision = collision;
    collision->kind = kind;
    collision->count = count;
    collision->shapes = shapes[i];
    collision->owner = &tasks[i];
    collision->own_shape = collision->hit_shape = -1;
    return collision;
}

static void place(int i, Float x, Float y, Float z)
{
    works[i].pos.x = x;
    works[i].pos.y = y;
    works[i].pos.z = z;
}

static struct collision_shape *shape_of(int i, int which, Uint32 flags,
                                        Float radius, Float size_y,
                                        Float size_z)
{
    struct collision_shape *shape = &shapes[i][which];

    shape->flags = flags;
    shape->radius = radius;
    shape->size_y = size_y;
    shape->size_z = size_z;
    shape->hit_shape = -1;
    return shape;
}

static void set_point(NJS_POINT3 *point, Float x, Float y, Float z)
{
    point->x = x;
    point->y = y;
    point->z = z;
}

#define CHECK_POINT(point, px, py, pz)                                         \
    do {                                                                       \
        CHECK_NEAR((point).x, (px), 0.001F);                                   \
        CHECK_NEAR((point).y, (py), 0.001F);                                   \
        CHECK_NEAR((point).z, (pz), 0.001F);                                   \
    } while (0)

static NJS_MATRIX matrix_stack[16];

static void collision_setup(void)
{
    int i;

    njInitMatrix(matrix_stack, 16, 0);
    trace[0] = '\0';
    calloc_fails = 0;
    allocated = 0;
    memset(allocations, 0, sizeof allocations);
    debug_hidden = -1;
    edit_mode = 0;
    for (i = 0; i < RECORDS; i++) {
        record(i, COLLISION_OBJECT, 1);
    }
    collision_clear_lists();
    player_work[0] = player_work[1] = NULL;
}

#endif
