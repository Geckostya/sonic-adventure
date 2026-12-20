/* tasks and the heap their records come from, src/system/task.c. the
 * heap's blocks, first fit, and the merge of a freed block with its free
 * neighbours; the task pool, its levels' order, a task's records, its
 * children and its destruction, a step that destroys its own task among
 * them. the host's present_run and present_draw call the step and the draw
 * as the Dreamcast's do with no split frame */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "fakes/xmtrx.h"

#include "system/task.c"

/* ---- the game around the tasks ---- */

static int forgotten;
void present_run(struct task *task, void (*step)(struct task *task))
{
    step(task);
}
void present_draw(struct task *task, void (*draw)(struct task *task))
{
    if (draw != NULL) {
        draw(task);
    }
}
void present_forget(struct task *task)
{
    (void)task;
    forgotten++;
}

static int collisions_freed;
static int events_freed;
void collision_free(struct task_work *work)
{
    collisions_freed++;
    work->collision = NULL;
}
void event_free(struct task_work *work)
{
    events_freed++;
    work->event = NULL;
}

/* a log of the steps, draws and destructors that run, as letters: each
 * task's vars.b[0] names it */
static char log_text[256];
static int log_length;
static void note(char kind, struct task *task)
{
    log_text[log_length++] = kind;
    log_text[log_length++] = task->work ? task->work->vars.b[0] : '?';
    log_text[log_length] = 0;
}
static void step_note(struct task *task)
{
    note('s', task);
}
static void draw_note(struct task *task)
{
    note('d', task);
}
static void destructor_note(struct task *task)
{
    /* the destructor runs while the records remain */
    CHECK(task->work != NULL);
    note('x', task);
}
static void step_suicide(struct task *task)
{
    note('s', task);
    task_destroy(task);
}
static void (*seen_root_step)(struct task *task);
static void step_watch_root(struct task *task)
{
    seen_root_step = task_get_current_root_step();
    note('s', task);
}

static NJS_MATRIX matrices[8];

static void boot(void)
{
    heap_init();
    task_init();
    njInitMatrix(matrices, 8, 0);
}

static struct task *named(int level, char name, void (*step)(struct task *))
{
    struct task *task = task_create(TASK_WORK, level, step);

    CHECK(task != NULL);
    task->work->vars.b[0] = name;
    return task;
}

static int free_total(void)
{
    int total = -1;

    heap_stats(&total, NULL);
    return total;
}

static int free_largest(void)
{
    int largest = -1;

    heap_stats(NULL, &largest);
    return largest;
}

/* a block's header: 16 bytes on the console, where a pointer is 4, and 32
 * on a 64-bit host */
#define HEADER ((int)sizeof(struct heap_block))

/* the bytes the heap gives a request of size, its header among them */
static int block_bytes(int size)
{
    return (size + (int)sizeof(struct heap_block) + 15) & ~15;
}

/* ---- the heap ---- */

TEST(an_uninitialized_heap_allocates_nothing)
{
    CHECK_PTR(heap_alloc(16), NULL);
    CHECK_PTR(heap_calloc(1, 16), NULL);
    CHECK_INT(free_total(), 0);
    CHECK_INT(free_largest(), 0);
}

TEST(init_makes_one_free_block_of_0xff)
{
    int i;

    heap_init();
    CHECK_INT(free_total(), HEAP_SIZE);
    CHECK_INT(free_largest(), HEAP_SIZE);
    for (i = sizeof(struct heap_block); i < HEAP_SIZE; i += 4093) {
        CHECK_INT(heap_arena[i], 0xff);
    }
    CHECK_INT(dat_8c7a7de4, 0);
}

TEST(stats_takes_null_for_either_answer)
{
    heap_init();
    heap_stats(NULL, NULL);
    CHECK_INT(free_total(), HEAP_SIZE);
}

TEST(alloc_of_zero_is_null)
{
    heap_init();
    CHECK_PTR(heap_alloc(0), NULL);
    CHECK_INT(free_total(), HEAP_SIZE);
}

TEST(alloc_rounds_to_16_past_the_header)
{
    static const int sizes[] = {1, 15, 16, 17, 31, 32, 33, 100};
    int i;
    int before;
    Uint8 *memory;

    heap_init();
    for (i = 0; i < 8; i++) {
        before = free_total();
        memory = heap_alloc(sizes[i]);
        CHECK(memory != NULL);
        CHECK_INT((memory - heap_arena) % 16, 0);
        CHECK_INT(before - free_total(), block_bytes(sizes[i]));
    }
    /* on the console, 1 and 16 bytes take 32, and 17 take 48 */
    CHECK_INT(block_bytes(1), HEADER + 16);
    CHECK_INT(block_bytes(16), HEADER + 16);
    CHECK_INT(block_bytes(17), HEADER + 32);
}

TEST(allocs_follow_each_other_in_memory)
{
    Uint8 *one;
    Uint8 *two;

    heap_init();
    one = heap_alloc(20);
    two = heap_alloc(20);
    CHECK_PTR(one, heap_arena + sizeof(struct heap_block));
    CHECK_PTR(two, one + block_bytes(20));
}

TEST(alloc_of_the_whole_heap_fits_exactly_once)
{
    Uint8 *memory;

    heap_init();
    memory = heap_alloc(HEAP_SIZE - sizeof(struct heap_block));
    CHECK(memory != NULL);
    CHECK_INT(free_total(), 0);
    CHECK_PTR(heap_alloc(1), NULL);
    heap_free(memory);
    CHECK_INT(free_total(), HEAP_SIZE);
    CHECK(heap_alloc(1) != NULL);
}

TEST(alloc_past_the_heap_is_null_and_takes_nothing)
{
    heap_init();
    CHECK_PTR(heap_alloc(HEAP_SIZE), NULL);
    CHECK_PTR(heap_alloc(HEAP_SIZE - sizeof(struct heap_block) + 1), NULL);
    CHECK_INT(free_total(), HEAP_SIZE);
}

TEST(alloc_leaves_the_bytes_as_they_were)
{
    Uint8 *memory;

    heap_init();
    memory = heap_alloc(8);
    CHECK_INT(memory[0], 0xff);
    CHECK_INT(memory[7], 0xff);
    memset(memory, 0x11, 8);
    heap_free(memory);
    memory = heap_alloc(8);
    CHECK_INT(memory[0], 0x11);
}

TEST(calloc_clears_whole_words)
{
    int *memory;
    int i;

    heap_init();
    memory = heap_calloc(3, 3);
    /* each record rounds to a word: 3 words cleared */
    for (i = 0; i < 3; i++) {
        CHECK_INT(memory[i], 0);
    }
    /* the block's rounding past them stays 0xff */
    CHECK_INT(((Uint8 *)memory)[12], 0xff);
}

TEST(calloc_of_nothing_is_null)
{
    heap_init();
    CHECK_PTR(heap_calloc(0, 4), NULL);
    CHECK_PTR(heap_calloc(4, 0), NULL);
}

TEST(free_of_null_does_nothing)
{
    heap_init();
    heap_free(NULL);
    CHECK_INT(free_total(), HEAP_SIZE);
}

TEST(a_freed_hole_is_found_first)
{
    Uint8 *a, *b, *c, *d;

    heap_init();
    a = heap_alloc(64);
    b = heap_alloc(64);
    c = heap_alloc(64);
    (void)a;
    (void)c;
    heap_free(b);
    /* first fit: a block that fits the hole takes it */
    d = heap_alloc(64);
    CHECK_PTR(d, b);
}

TEST(a_smaller_alloc_splits_the_hole)
{
    Uint8 *a, *b, *c, *d, *e;

    heap_init();
    /* a hole of exactly three blocks of 16: the third takes the rest of it
     * whole */
    a = heap_alloc(3 * block_bytes(16) - HEADER);
    b = heap_alloc(16);
    (void)b;
    heap_free(a);
    d = heap_alloc(16);
    CHECK_PTR(d, a);
    e = heap_alloc(16);
    CHECK_PTR(e, a + block_bytes(16));
    c = heap_alloc(16);
    CHECK_PTR(c, a + 2 * block_bytes(16));
}

TEST(free_merges_with_a_free_block_before)
{
    Uint8 *a, *b, *c;

    heap_init();
    a = heap_alloc(64);
    b = heap_alloc(64);
    c = heap_alloc(64);
    (void)c;
    heap_free(a);
    heap_free(b);
    /* one hole of both blocks: an alloc of both fits it */
    CHECK_PTR(heap_alloc(2 * block_bytes(64) - HEADER), a);
}

TEST(free_merges_with_a_free_block_after)
{
    Uint8 *a, *b, *c;

    heap_init();
    a = heap_alloc(64);
    b = heap_alloc(64);
    c = heap_alloc(64);
    (void)c;
    heap_free(b);
    heap_free(a);
    CHECK_PTR(heap_alloc(2 * block_bytes(64) - HEADER), a);
}

TEST(free_merges_both_sides_into_one_block)
{
    Uint8 *a, *b, *c, *d;
    int total;

    heap_init();
    a = heap_alloc(64);
    b = heap_alloc(64);
    c = heap_alloc(64);
    d = heap_alloc(64);
    (void)d;
    heap_free(a);
    heap_free(c);
    total = free_total();
    heap_free(b);
    CHECK_INT(free_total(), total + block_bytes(64));
    CHECK_PTR(heap_alloc(3 * block_bytes(64) - HEADER), a);
}

TEST(free_of_the_last_block_merges_into_the_rest)
{
    Uint8 *a, *b;

    heap_init();
    a = heap_alloc(64);
    b = heap_alloc(64);
    heap_free(b);
    heap_free(a);
    CHECK_INT(free_total(), HEAP_SIZE);
    CHECK_INT(free_largest(), HEAP_SIZE);
}

TEST(largest_names_the_biggest_hole)
{
    Uint8 *blocks[6];
    int i;

    heap_init();
    for (i = 0; i < 6; i++) {
        blocks[i] = heap_alloc(i == 3 ? 1000 : 32);
    }
    /* the rest of the heap is still the largest */
    heap_free(blocks[3]);
    CHECK_INT(free_largest(), HEAP_SIZE - 5 * block_bytes(32) -
                                  block_bytes(1000));
    /* fill the rest, and the hole is */
    CHECK(heap_alloc(free_largest() - HEADER) != NULL);
    CHECK_INT(free_largest(), block_bytes(1000));
    CHECK_INT(free_total(), block_bytes(1000));
}

TEST(a_random_run_keeps_blocks_apart_and_every_byte_counted)
{
    /* a property, over a fixed random run of allocs and frees: no two live
     * blocks overlap, each lies in the heap, and the free bytes and the
     * live blocks' bytes add up to the heap. a split can leave 16 bytes,
     * room for the console's header but not a 64-bit host's, so the sizes
     * keep every block a multiple of 32 bytes */
    enum { SLOTS = 64 };
    Uint8 *live[SLOTS] = {0};
    int sizes[SLOTS] = {0};
    unsigned seed = 12345;
    int round, i, j, used;

    heap_init();
    for (round = 0; round < 4000; round++) {
        seed = seed * 1103515245 + 12345;
        i = (seed >> 16) % SLOTS;
        if (live[i] != NULL) {
            memset(live[i], 0xee, sizes[i]);
            heap_free(live[i]);
            live[i] = NULL;
        } else {
            sizes[i] = 32 * (1 + (int)((seed >> 4) % 90));
            live[i] = heap_alloc(sizes[i]);
            if (live[i] != NULL) {
                CHECK(live[i] > heap_arena);
                CHECK(live[i] + sizes[i] <= heap_arena + HEAP_SIZE);
                memset(live[i], i, sizes[i]);
            }
        }
        if (round % 97 == 0) {
            used = 0;
            for (j = 0; j < SLOTS; j++) {
                if (live[j] != NULL) {
                    int k;

                    used += block_bytes(sizes[j]);
                    for (k = 0; k < sizes[j]; k += 499) {
                        CHECK_INT(live[j][k], j);
                    }
                }
            }
            CHECK_INT(used + free_total(), HEAP_SIZE);
        }
    }
    for (i = 0; i < SLOTS; i++) {
        heap_free(live[i]);
    }
    CHECK_INT(free_total(), HEAP_SIZE);
    CHECK_INT(free_largest(), HEAP_SIZE);
}

TEST(init_again_forgets_every_block)
{
    heap_init();
    heap_alloc(1000);
    heap_alloc(1000);
    heap_init();
    CHECK_INT(free_total(), HEAP_SIZE);
}

/* ---- the task pool ---- */

TEST(without_a_heap_no_task_is_made)
{
    task_init();
    CHECK_PTR(task_alloc(0, step_note), NULL);
    CHECK_PTR(task_create(0, 0, step_note), NULL);
}

TEST(init_takes_the_pool_from_the_heap)
{
    heap_init();
    task_init();
    CHECK_INT(HEAP_SIZE - free_total(),
              block_bytes(TASK_COUNT * sizeof(struct task)));
}

TEST(the_pool_holds_4096_tasks)
{
    int i;

    boot();
    for (i = 0; i < TASK_COUNT; i++) {
        CHECK(task_alloc(TASK_UNLINKED, NULL) != NULL);
    }
    CHECK_PTR(task_alloc(TASK_UNLINKED, NULL), NULL);
    CHECK_PTR(task_create(0, 0, NULL), NULL);
}

TEST(a_task_starts_bare)
{
    struct task *task;

    boot();
    task = task_alloc(3, step_note);
    CHECK_PTR(task->step, step_note);
    CHECK_PTR(task->draw, NULL);
    CHECK_PTR(task->destructor, NULL);
    CHECK_PTR(task->parent, NULL);
    CHECK_PTR(task->child, NULL);
    CHECK_PTR(task->work, NULL);
    CHECK_PTR(task->motion, NULL);
    CHECK_PTR(task->force, NULL);
    CHECK_PTR(task->extra, NULL);
    CHECK_PTR(task->placement, NULL);
    CHECK_PTR(task->next, NULL);
    CHECK_PTR(task->prev, NULL);
}

TEST(a_null_step_idles)
{
    struct task *task;

    boot();
    task = task_create(0, 0, NULL);
    CHECK_PTR(task->step, task_idle);
    task_idle(task);
}

TEST(create_allocates_the_records_asked_for_zeroed)
{
    struct task *task;
    int before;
    static const Uint8 zero[256];

    boot();
    before = free_total();
    task = task_create(TASK_WORK | TASK_MOTION | TASK_FORCE | TASK_EXTRA, 0,
                       step_note);
    CHECK(task->work != NULL);
    CHECK(task->motion != NULL);
    CHECK(task->force != NULL);
    CHECK(task->extra != NULL);
    CHECK_MEM(task->work, zero, sizeof(struct task_work));
    CHECK_MEM(task->motion, zero, sizeof(struct task_motion));
    CHECK_MEM(task->force, zero, TASK_FORCES * sizeof(struct task_force));
    CHECK_MEM(task->extra, zero, TASK_EXTRA_SIZE);
    CHECK_INT(before - free_total(),
              block_bytes(sizeof(struct task_work)) +
                  block_bytes(sizeof(struct task_motion)) +
                  block_bytes(TASK_FORCES * sizeof(struct task_force)) +
                  block_bytes(TASK_EXTRA_SIZE));
}

TEST(create_with_each_flag_alone)
{
    struct task *task;

    boot();
    task = task_create(TASK_MOTION, 0, NULL);
    CHECK(task->motion != NULL && !task->work && !task->force && !task->extra);
    task = task_create(TASK_FORCE, 0, NULL);
    CHECK(task->force != NULL && !task->work && !task->motion && !task->extra);
    task = task_create(TASK_EXTRA, 0, NULL);
    CHECK(task->extra != NULL && !task->work && !task->motion && !task->force);
    /* a flag past the four allocates nothing */
    task = task_create(0x10, 0, NULL);
    CHECK(!task->extra && !task->work && !task->motion && !task->force);
}

TEST(a_create_the_heap_cant_finish_returns_null_and_gives_all_back)
{
    struct task *task;
    int total;
    Uint8 *rest;

    boot();
    /* leave room for the work and the force, but not the motion */
    rest = heap_alloc(free_largest() - HEADER -
                      block_bytes(sizeof(struct task_work)) -
                      block_bytes(TASK_FORCES * sizeof(struct task_force)));
    CHECK(rest != NULL);
    total = free_total();
    task = task_create(TASK_WORK | TASK_FORCE | TASK_MOTION, 0, step_note);
    CHECK_PTR(task, NULL);
    CHECK_INT(free_total(), total);
    /* the task went back to the pool, and out of its level */
    CHECK_PTR(task_levels[0], NULL);
    task = task_create(TASK_WORK | TASK_FORCE, 0, step_note);
    CHECK(task != NULL);
}

TEST(each_record_the_heap_cant_give_fails_the_create)
{
    static const Uint16 flags[] = {TASK_WORK, TASK_FORCE, TASK_MOTION,
                                   TASK_EXTRA};
    int i;

    for (i = 0; i < 4; i++) {
        boot();
        heap_alloc(free_largest() - HEADER);
        CHECK_PTR(task_create(flags[i], 0, NULL), NULL);
        CHECK_PTR(task_levels[0], NULL);
    }
}

TEST(a_new_task_goes_to_the_head_of_its_level)
{
    struct task *a, *b, *c;

    boot();
    a = task_alloc(2, NULL);
    b = task_alloc(2, NULL);
    c = task_alloc(2, NULL);
    CHECK_PTR(task_levels[2], c);
    CHECK_PTR(c->next, b);
    CHECK_PTR(b->next, a);
    CHECK_PTR(a->next, NULL);
    CHECK_PTR(a->prev, b);
    CHECK_PTR(b->prev, c);
    CHECK_PTR(c->prev, NULL);
}

TEST(level_first_is_level_7)
{
    struct task *task;

    boot();
    task = task_alloc(TASK_LEVEL_FIRST, NULL);
    CHECK_PTR(task_levels[TASK_LEVELS - 1], task);
}

TEST(an_unlinked_task_is_in_no_level)
{
    int i;

    boot();
    task_alloc(TASK_UNLINKED, NULL);
    for (i = 0; i < TASK_LEVELS; i++) {
        CHECK_PTR(task_levels[i], NULL);
    }
}

TEST(step_all_runs_level_7_then_0_to_6_newest_first)
{
    boot();
    named(3, 'a', step_note);
    named(0, 'b', step_note);
    named(TASK_LEVEL_FIRST, 'c', step_note);
    named(0, 'd', step_note);
    named(6, 'e', step_note);
    task_step_all();
    CHECK_STR(log_text, "scsdsbsase");
}

TEST(step_level_runs_one_level)
{
    boot();
    named(1, 'a', step_note);
    named(2, 'b', step_note);
    task_step_level(2);
    CHECK_STR(log_text, "sb");
    task_step_level(TASK_LEVEL_FIRST);
    task_step_level(5);
    CHECK_STR(log_text, "sb");
}

TEST(the_root_step_is_known_during_the_step_alone)
{
    boot();
    named(0, 'a', step_watch_root);
    CHECK_PTR(task_get_current_root_step(), NULL);
    task_step_all();
    CHECK_PTR(seen_root_step, step_watch_root);
    CHECK_PTR(task_get_current_root_step(), NULL);
}

TEST(a_step_may_destroy_its_own_task)
{
    boot();
    named(0, 'a', step_note);
    named(0, 'b', step_suicide);
    named(0, 'c', step_note);
    task_step_all();
    CHECK_STR(log_text, "scsbsa");
    log_length = 0;
    task_step_all();
    CHECK_STR(log_text, "scsa");
}

TEST(draw_all_draws_roots_and_children_in_order)
{
    struct task *a, *b, *child, *grandchild;

    boot();
    a = named(0, 'a', step_note);
    b = named(TASK_LEVEL_FIRST, 'b', step_note);
    a->draw = draw_note;
    b->draw = draw_note;
    child = task_create_child(TASK_WORK, step_note, a);
    child->work->vars.b[0] = 'c';
    child->draw = draw_note;
    grandchild = task_create_child(TASK_WORK, step_note, child);
    grandchild->work->vars.b[0] = 'g';
    grandchild->draw = draw_note;
    task_draw_all();
    CHECK_STR(log_text, "dbdadcdg");
    /* a step runs only the roots */
    log_length = 0;
    task_step_all();
    CHECK_STR(log_text, "sbsa");
}

TEST(a_task_without_a_draw_still_draws_its_children)
{
    struct task *a, *child;

    boot();
    a = named(0, 'a', step_note);
    child = task_create_child(TASK_WORK, step_note, a);
    child->work->vars.b[0] = 'c';
    child->draw = draw_note;
    task_draw_level(0);
    CHECK_STR(log_text, "dc");
}

TEST(draw_level_takes_level_first)
{
    struct task *a;

    boot();
    a = named(TASK_LEVEL_FIRST, 'a', NULL);
    a->draw = draw_note;
    task_draw_level(TASK_LEVEL_FIRST);
    CHECK_STR(log_text, "da");
}

/* ---- destruction ---- */

TEST(destroy_runs_the_destructor_first_and_frees_everything)
{
    struct task *task;
    int before;

    boot();
    before = free_total();
    task = task_create(TASK_WORK | TASK_MOTION | TASK_FORCE | TASK_EXTRA, 0,
                       step_note);
    task->work->vars.b[0] = 't';
    task->destructor = destructor_note;
    task_destroy(task);
    CHECK_STR(log_text, "xt");
    CHECK_INT(free_total(), before);
    CHECK_PTR(task->work, NULL);
    CHECK_PTR(task->motion, NULL);
    CHECK_PTR(task->force, NULL);
    CHECK_PTR(task->extra, NULL);
    CHECK_PTR(task->step, NULL);
    CHECK_PTR(task->draw, NULL);
    CHECK_PTR(task->destructor, NULL);
    CHECK_PTR(task_levels[0], NULL);
    CHECK_INT(forgotten, 1);
}

TEST(destroy_frees_a_works_collision_and_event)
{
    struct task *task;

    boot();
    task = task_create(TASK_WORK, 0, NULL);
    task->work->collision = (struct collision_work *)1;
    task->work->event = (struct event_work *)1;
    task_destroy(task);
    CHECK_INT(collisions_freed, 1);
    CHECK_INT(events_freed, 1);
    task = task_create(TASK_WORK, 0, NULL);
    task_destroy(task);
    CHECK_INT(collisions_freed, 1);
    CHECK_INT(events_freed, 1);
}

TEST(destroy_clears_the_placements_live_flag_alone)
{
    struct task *task;
    struct placement placement = {0};

    boot();
    placement.flags = PLACEMENT_LIVE | PLACEMENT_SAVED | 0x40;
    task = task_create(0, 0, NULL);
    task->placement = &placement;
    task_destroy(task);
    CHECK_INT(placement.flags, PLACEMENT_SAVED | 0x40);
    CHECK_PTR(task->placement, NULL);
}

TEST(a_destroyed_task_is_the_next_one_made)
{
    struct task *a, *b;

    boot();
    a = task_alloc(0, NULL);
    task_destroy(a);
    b = task_alloc(1, NULL);
    CHECK_PTR(b, a);
    CHECK_PTR(task_levels[0], NULL);
    CHECK_PTR(task_levels[1], b);
}

TEST(destroy_unlinks_the_head_middle_and_tail_of_a_level)
{
    struct task *a, *b, *c, *d;

    boot();
    a = named(4, 'a', step_note);
    b = named(4, 'b', step_note);
    c = named(4, 'c', step_note);
    d = named(4, 'd', step_note);
    /* d c b a */
    task_destroy(c);
    task_step_level(4);
    CHECK_STR(log_text, "sdsbsa");
    task_destroy(d);
    CHECK_PTR(task_levels[4], b);
    CHECK_PTR(b->prev, NULL);
    task_destroy(a);
    CHECK_PTR(b->next, NULL);
    task_destroy(b);
    CHECK_PTR(task_levels[4], NULL);
}

TEST(destroy_destroys_the_children_too)
{
    struct task *parent, *one, *two;
    int before;

    boot();
    before = free_total();
    parent = named(0, 'p', step_note);
    one = task_create_child(TASK_WORK, step_note, parent);
    one->work->vars.b[0] = '1';
    one->destructor = destructor_note;
    two = task_create_child(TASK_WORK, step_note, parent);
    two->work->vars.b[0] = '2';
    two->destructor = destructor_note;
    parent->destructor = destructor_note;
    task_destroy(parent);
    /* the parent's destructor first, then its children, first to last */
    CHECK_STR(log_text, "xpx2x1");
    CHECK_INT(free_total(), before);
}

TEST(destroy_of_a_first_child_moves_the_parent_to_the_next)
{
    struct task *parent, *one, *two;

    boot();
    parent = named(0, 'p', step_note);
    one = task_create_child(0, NULL, parent);
    two = task_create_child(0, NULL, parent);
    /* two is first */
    task_destroy(two);
    CHECK_PTR(parent->child, one);
    CHECK_PTR(one->prev, NULL);
    task_destroy(one);
    CHECK_PTR(parent->child, NULL);
}

TEST(destroy_of_a_later_child_keeps_the_first)
{
    struct task *parent, *one, *two, *three;

    boot();
    parent = named(0, 'p', step_note);
    one = task_create_child(0, NULL, parent);
    two = task_create_child(0, NULL, parent);
    three = task_create_child(0, NULL, parent);
    /* three two one */
    task_destroy(two);
    CHECK_PTR(parent->child, three);
    CHECK_PTR(three->next, one);
    CHECK_PTR(one->prev, three);
    task_destroy(one);
    CHECK_PTR(three->next, NULL);
}

TEST(kill_destroys_on_the_next_step)
{
    struct task *task;

    boot();
    task = named(0, 'a', step_note);
    task_kill(task);
    CHECK_PTR(task->step, task_destroy);
    CHECK_PTR(task_levels[0], task);
    task_step_all();
    CHECK_PTR(task_levels[0], NULL);
}

TEST(destroy_level_destroys_each_task_of_one_level)
{
    boot();
    named(2, 'a', step_note);
    named(2, 'b', step_note);
    named(3, 'c', step_note);
    task_destroy_level(2);
    CHECK_PTR(task_levels[2], NULL);
    task_step_all();
    CHECK_STR(log_text, "sc");
}

TEST(destroy_levels_0_to_6_keeps_level_7)
{
    int i;

    boot();
    for (i = 0; i < TASK_LEVELS - 1; i++) {
        named(i, 'a' + i, step_note);
    }
    named(TASK_LEVEL_FIRST, 'z', step_note);
    task_destroy_levels_0_to_6();
    task_step_all();
    CHECK_STR(log_text, "sz");
    task_destroy_all();
    CHECK_PTR(task_levels[TASK_LEVELS - 1], NULL);
}

TEST(destroy_all_gives_back_every_record)
{
    int before;
    int i;

    boot();
    before = free_total();
    for (i = 0; i < 100; i++) {
        /* levels 0 to 6 and the first: task_create's 7 links no task */
        struct task *task = task_create(TASK_WORK | TASK_MOTION,
                                        i % 8 == 7 ? TASK_LEVEL_FIRST : i % 8,
                                        NULL);

        task_create_child(TASK_WORK | TASK_EXTRA, NULL, task);
    }
    task_destroy_all();
    CHECK_INT(free_total(), before);
}

/* ---- children ---- */

TEST(a_child_starts_at_its_parents_place_and_angles)
{
    struct task *parent, *child;

    boot();
    parent = task_create(TASK_WORK, 0, NULL);
    parent->work->pos.x = 1;
    parent->work->pos.y = 2;
    parent->work->pos.z = 3;
    parent->work->ang.x = 0x100;
    parent->work->ang.y = 0x200;
    parent->work->ang.z = 0x300;
    parent->work->scl.x = 9;
    child = task_create_child(TASK_WORK, NULL, parent);
    CHECK_PTR(child->parent, parent);
    CHECK_PTR(parent->child, child);
    CHECK_FLOAT(child->work->pos.x, 1);
    CHECK_FLOAT(child->work->pos.z, 3);
    CHECK_INT(child->work->ang.y, 0x200);
    CHECK_INT(child->work->ang.z, 0x300);
    /* nothing else of the work */
    CHECK_FLOAT(child->work->scl.x, 0);
    /* a child is in no level */
    CHECK_PTR(task_levels[0], parent);
    CHECK_PTR(parent->next, NULL);
}

TEST(a_child_without_a_work_or_a_parent_without_one_copies_nothing)
{
    struct task *parent, *child;

    boot();
    parent = task_create(0, 0, NULL);
    child = task_create_child(TASK_WORK, NULL, parent);
    CHECK_FLOAT(child->work->pos.x, 0);
    parent = task_create(TASK_WORK, 0, NULL);
    child = task_create_child(0, NULL, parent);
    CHECK_PTR(child->work, NULL);
}

TEST(create_child_fails_when_the_pool_runs_out)
{
    struct task *parent;

    boot();
    parent = task_create(0, 0, NULL);
    while (task_alloc(TASK_UNLINKED, NULL) != NULL) {
    }
    CHECK_PTR(task_create_child(0, NULL, parent), NULL);
    CHECK_PTR(parent->child, NULL);
}

static void step_children_note(struct task *task)
{
    note('s', task);
    task_step_children(task);
}

TEST(step_children_runs_each_child_first_to_last)
{
    struct task *parent, *child;

    boot();
    parent = named(0, 'p', step_children_note);
    child = task_create_child(TASK_WORK, step_note, parent);
    child->work->vars.b[0] = '1';
    child = task_create_child(TASK_WORK, step_children_note, parent);
    child->work->vars.b[0] = '2';
    child = task_create_child(TASK_WORK, step_note, child);
    child->work->vars.b[0] = '3';
    task_step_all();
    CHECK_STR(log_text, "sps2s3s1");
}

TEST(destroy_children_called_directly_destroys_them_now)
{
    struct task *parent;

    boot();
    parent = named(0, 'p', step_note);
    task_create_child(0, NULL, parent);
    task_create_child(0, NULL, parent);
    task_destroy_children(parent);
    CHECK_PTR(parent->child, NULL);
    CHECK_PTR(parent->step, step_note);
}

static void step_child_dies(struct task *task)
{
    note('s', task);
    task_destroy(task);
}

TEST(destroy_children_as_a_step_waits_for_them_then_ends_its_task)
{
    struct task *parent, *child;

    boot();
    parent = named(0, 'p', task_destroy_children);
    child = task_create_child(TASK_WORK, step_child_dies, parent);
    child->work->vars.b[0] = 'c';
    task_step_all();
    /* the child ran and died: the parent will end on its next step */
    CHECK_STR(log_text, "sc");
    CHECK_PTR(parent->child, NULL);
    CHECK_PTR(parent->step, task_destroy);
    task_step_all();
    CHECK_PTR(task_levels[0], NULL);
}

TEST(destroy_children_as_a_step_keeps_waiting_while_a_child_lives)
{
    struct task *parent, *child;

    boot();
    parent = named(0, 'p', task_destroy_children);
    child = task_create_child(TASK_WORK, step_note, parent);
    child->work->vars.b[0] = 'c';
    task_step_all();
    task_step_all();
    CHECK_STR(log_text, "scsc");
    CHECK_PTR(parent->step, task_destroy_children);
}

/* ---- children from specs ---- */

static struct task_spec specs[4];

TEST(create_children_makes_one_per_spec_in_order_ahead_of_the_rest)
{
    struct task *parent, *old, *first;

    boot();
    parent = task_create(TASK_WORK, 0, NULL);
    old = task_create_child(0, NULL, parent);
    specs[0].step = step_note;
    specs[0].create = 0;
    specs[1].step = draw_note;
    specs[1].create = 0;
    first = task_create_children(specs, parent);
    CHECK_PTR(parent->child, first);
    CHECK_PTR(first->step, step_note);
    CHECK_PTR(first->next->step, draw_note);
    CHECK_PTR(first->next->next, old);
    CHECK_PTR(old->prev, first->next);
    CHECK_PTR(first->prev, NULL);
    CHECK_PTR(first->parent, parent);
    CHECK_PTR(first->next->parent, parent);
    /* the matrix stack is as it was */
    CHECK_INT(_stack_size_, 1);
}

TEST(create_children_of_no_spec_makes_nothing)
{
    struct task *parent;

    boot();
    parent = task_create(TASK_WORK, 0, NULL);
    CHECK_PTR(task_create_children(specs, parent), NULL);
    CHECK_PTR(parent->child, NULL);
    CHECK_INT(_stack_size_, 1);
}

TEST(create_children_places_each_by_the_parents_turn)
{
    struct task *parent, *child;

    boot();
    parent = task_create(TASK_WORK, 0, NULL);
    parent->work->pos.x = 100;
    parent->work->pos.y = 50;
    parent->work->ang.y = 0x4000;
    parent->work->ang.x = 0x10;
    specs[0].step = step_note;
    specs[0].create = TASK_WORK;
    specs[0].flags = 0x1234;
    specs[0].pos.z = 10;
    specs[0].ang.y = 0x100;
    specs[0].ang.z = -5;
    specs[0].var = -77;
    parent->work->ang.x = 0;
    child = task_create_children(specs, parent);
    /* a quarter turn about y takes z to x */
    CHECK_NEAR(child->work->pos.x, 110, 1e-4);
    CHECK_NEAR(child->work->pos.y, 50, 1e-4);
    CHECK_NEAR(child->work->pos.z, 0, 1e-4);
    CHECK_INT(child->work->ang.y, 0x4100);
    CHECK_INT(child->work->ang.z, -5);
    CHECK_INT(child->work->flags, 0x1234);
    CHECK_INT(child->work->vars.l[0], -77);
}

TEST(create_children_skips_a_spec_the_heap_cant_make)
{
    struct task *parent, *first;

    boot();
    parent = task_create(TASK_WORK, 0, NULL);
    specs[0].step = step_note;
    specs[0].create = 0;
    specs[1].step = draw_note;
    specs[1].create = TASK_EXTRA;
    specs[2].step = step_watch_root;
    specs[2].create = 0;
    heap_alloc(free_largest() - HEADER);
    first = task_create_children(specs, parent);
    CHECK_PTR(first->step, step_note);
    CHECK_PTR(first->next->step, step_watch_root);
    CHECK_PTR(first->next->next, NULL);
}

TEST(create_children_with_no_room_for_any_makes_none)
{
    struct task *parent;

    boot();
    parent = task_create(TASK_WORK, 0, NULL);
    specs[0].step = step_note;
    specs[0].create = TASK_WORK;
    heap_alloc(free_largest() - HEADER);
    CHECK_PTR(task_create_children(specs, parent), NULL);
    CHECK_PTR(parent->child, NULL);
    CHECK_INT(_stack_size_, 1);
}

TEST(an_unlinked_task_outlives_destroy_all)
{
    struct task *task;

    boot();
    task = task_create(TASK_WORK, TASK_UNLINKED, step_note);
    task_destroy_all();
    CHECK_PTR(task->step, step_note);
    CHECK(task->work != NULL);
}
