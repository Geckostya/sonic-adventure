/* motion_step for a boss that plays a table of actions, as draw/motion.c
 * does but for the blend's own data, which only a console's pointers fit.
 * include it after the game's file */
#ifndef TESTS_GAME_B_CHAOS0_PLAYING_H
#define TESTS_GAME_B_CHAOS0_PLAYING_H

#include "draw/motion.h"

static NJS_ACTION blending; /* what a blending motion shows */
static int freed_motions;

struct motion *motion_create(struct task_work *work, int size)
{
    struct motion *motion = heap_calloc(1, size);

    if (motion != NULL) {
        motion->state = MOTION_START;
    }
    work->flags |= 1;
    motion_flags = 0;
    return motion;
}

/* the entry's mode, from its first frame */
static void playing_enter(struct motion *motion)
{
    struct motion_entry *entry = &motion->actions[motion->current];

    motion->state = entry->mode;
    motion->frame = entry->mode == MOTION_BACKWARD
                        ? (Float)entry->action->motion->nbFrame - 1.0F
                        : 0.0F;
}

static void playing_follow(struct motion *motion)
{
    motion->current = motion->wanted = motion->actions[motion->current].next;
    playing_enter(motion);
    motion_flags |= MOTION_ENDED;
}

void motion_step(struct task_work *work, struct motion *motion)
{
    struct motion_entry *entry = &motion->actions[motion->wanted];
    Float last;

    CHECK(work != NULL);
    if (motion->state == MOTION_FREE) {
        freed_motions++;
        return;
    }
    last = (Float)entry->action->motion->nbFrame - 1.0F;
    motion->previous = motion->current;
    if (motion->current != motion->wanted && motion->state != MOTION_BLENDING) {
        motion->state = MOTION_CHANGE;
        motion->steps = 0;
    } else {
        motion->steps++;
    }
    switch (motion->state) {
    case MOTION_START:
        motion->frame = 0.0F;
        motion->current = motion->wanted;
        motion->state = MOTION_CHANGE;
        motion->blend = &blending;
        motion_flags = 0;
        break;
    case MOTION_CHANGE:
        motion->frame = entry->blend != 1.0F ? 0.0F : 1.0F;
        motion->current = motion->wanted;
        motion->state = MOTION_BLENDING;
        /* fall through */
    case MOTION_BLENDING:
        motion->frame += entry->blend;
        if (motion->frame >= 1.0F) {
            playing_enter(motion);
        }
        break;
    case MOTION_LOOP:
        motion->frame += entry->speed;
        if (motion->frame >= last + 1.0F) {
            motion->frame -= last + 1.0F;
            motion_flags |= MOTION_ENDED;
        }
        break;
    case MOTION_ONCE:
        motion->frame += entry->speed;
        if (motion->frame >= last) {
            playing_follow(motion);
        }
        break;
    case MOTION_BACKWARD:
        motion->frame -= entry->speed;
        if (motion->frame < 0.0F) {
            playing_follow(motion);
        }
        break;
    case MOTION_HOLD:
        motion->frame += entry->speed;
        if (motion->frame >= last) {
            motion->frame = last;
            motion_flags ^= MOTION_HOLDING;
        }
        break;
    case MOTION_AT:
        motion->frame = motion->pace * (last + 1.0F);
        break;
    default:
        break;
    }
}

#endif
