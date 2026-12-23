/* threads that take turns, src/system/thread.c: the root's ring, children
 * and their rings, the depth-first order of turns, creating and inserting,
 * the memory a thread takes and where its stack starts, destroying a thread
 * with its children and destructors, the running thread passing its turn
 * on as it goes, and the accessors. the switches themselves are the SH-4's
 * assembly, which the host stubs: thread_start's run and prepare, and
 * thread_destroy's resume, are counted, not run */
#include "check.h"

#include <string.h>

#include "system/thread.c"

/* ---- the heap ----------------------------------------------------------- */

#define POOL 16
static unsigned char pool[POOL][0x2000] __attribute__((aligned(64)));
static Bool pool_used[POOL];
static int heap_sizes[POOL];
static void *freed[64];
static int frees;
static Bool heap_full;

void *heap_alloc(int size)
{
    int i;

    if (heap_full) {
        return NULL;
    }
    for (i = 0; i < POOL; i++) {
        if (!pool_used[i]) {
            pool_used[i] = TRUE;
            heap_sizes[i] = size;
            return pool[i];
        }
    }
    return NULL;
}

void heap_free(void *block)
{
    int i;

    freed[frees++ & 63] = block;
    for (i = 0; i < POOL; i++) {
        if (block == pool[i]) {
            /* as the game's heap_free, the block's first words stay */
            pool_used[i] = FALSE;
        }
    }
}

static int pool_index(const void *block)
{
    return (int)(((const unsigned char *)block - pool[0]) / sizeof pool[0]);
}

/* ---- helpers ------------------------------------------------------------ */

static void entry(void *arg)
{
    (void)arg;
}

/* the order thread_next visits, from the root, until it comes back */
static int turns(struct thread **order, int max)
{
    int count = 0;

    thread_current = &thread_root;
    do {
        thread_next();
        if (count < max) {
            order[count] = thread_current;
        }
        count++;
    } while (thread_current != &thread_root && count < 100);
    return count;
}

/* the ring's links agree both ways */
static void check_ring(struct thread *first)
{
    struct thread *thread = first;
    int count = 0;

    do {
        CHECK_PTR(thread->next->prev, thread);
        CHECK_PTR(thread->prev->next, thread);
        CHECK_PTR(thread->parent, first->parent);
        thread = thread->next;
    } while (thread != first && ++count < 100);
    CHECK_PTR(thread, first);
}

/* ---- thread_init -------------------------------------------------------- */

TEST(init_makes_the_root_alone_and_running)
{
    thread_root.status = 9;
    thread_init();
    CHECK_PTR(thread_current, &thread_root);
    CHECK_PTR(thread_root.next, &thread_root);
    CHECK_PTR(thread_root.prev, &thread_root);
    CHECK_PTR(thread_root.parent, NULL);
    CHECK_PTR(thread_root.child, NULL);
    CHECK_PTR(thread_root.stack, NULL);
    CHECK_INT(thread_root.status, 0);
}

TEST(init_drops_threads_without_freeing)
{
    thread_init();
    thread_create(entry, NULL, 0);
    thread_init();
    CHECK_PTR(thread_root.next, &thread_root);
    CHECK_INT(frees, 0);
}

TEST(root_alone_turns_to_itself)
{
    struct thread *order[4];

    thread_init();
    CHECK_INT(turns(order, 4), 1);
}

/* ---- thread_create ------------------------------------------------------ */

TEST(create_takes_4096_bytes_for_0)
{
    struct thread *thread;

    thread_init();
    thread = thread_create(entry, NULL, 0);
    CHECK_PTR(thread, pool[0]);
    CHECK_INT(heap_sizes[0], THREAD_SIZE);
    thread_create(entry, NULL, 100);
    CHECK_INT(heap_sizes[1], 100);
}

TEST(create_sets_up_a_fresh_record)
{
    struct thread *thread;

    memset(pool[0], 0x5a, sizeof pool[0]);
    thread_init();
    thread = thread_create(entry, NULL, 0x800);
    CHECK_PTR(thread->parent, NULL);
    CHECK_PTR(thread->child, NULL);
    CHECK(thread->destructor == NULL);
    CHECK_INT(thread->status, 0);
    CHECK_INT(thread->unk_1c, 0);
    /* the top of its memory, in P1: on the host, the low 32 bits */
    CHECK_INT((Uint32)(size_t)thread->stack,
              ((Uint32)(size_t)thread + 0x800) | 0x80000000U);
}

TEST(create_prepares_the_first_turn)
{
    thread_init();
    thread_create(entry, NULL, 0);
    CHECK_INT(stub_calls("prepare"), 1);
    CHECK_INT(stub_calls("run"), 0);
}

TEST(create_appends_to_the_roots_ring)
{
    struct thread *a;
    struct thread *b;
    struct thread *c;
    struct thread *order[8];

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    c = thread_create(entry, NULL, 0);
    CHECK_PTR(thread_root.next, a);
    CHECK_PTR(a->next, b);
    CHECK_PTR(b->next, c);
    CHECK_PTR(c->next, &thread_root);
    check_ring(&thread_root);
    CHECK_INT(turns(order, 8), 4);
    CHECK_PTR(order[0], a);
    CHECK_PTR(order[1], b);
    CHECK_PTR(order[2], c);
    CHECK_PTR(order[3], &thread_root);
}

TEST(create_without_room_is_null_and_links_nothing)
{
    thread_init();
    heap_full = TRUE;
    CHECK_PTR(thread_create(entry, NULL, 0), NULL);
    CHECK_PTR(thread_root.next, &thread_root);
    CHECK_PTR(thread_create_child(NULL, entry, NULL, 0), NULL);
    CHECK_PTR(thread_root.child, NULL);
    CHECK_INT(stub_calls("prepare"), 0);
}

/* ---- children ----------------------------------------------------------- */

TEST(first_child_makes_a_ring_of_its_own)
{
    struct thread *a;
    struct thread *child;

    thread_init();
    a = thread_create(entry, NULL, 0);
    child = thread_create_child(a, entry, NULL, 0);
    CHECK_PTR(a->child, child);
    CHECK_PTR(child->parent, a);
    CHECK_PTR(child->next, child);
    CHECK_PTR(child->prev, child);
}

TEST(more_children_go_at_the_end_of_the_ring)
{
    struct thread *a;
    struct thread *c1;
    struct thread *c2;
    struct thread *c3;

    thread_init();
    a = thread_create(entry, NULL, 0);
    c1 = thread_create_child(a, entry, NULL, 0);
    c2 = thread_create_child(a, entry, NULL, 0);
    c3 = thread_create_child(a, entry, NULL, 0);
    CHECK_PTR(a->child, c1);
    CHECK_PTR(c1->next, c2);
    CHECK_PTR(c2->next, c3);
    CHECK_PTR(c3->next, c1);
    CHECK_PTR(c2->parent, a);
    CHECK_PTR(c3->parent, a);
    check_ring(c1);
}

TEST(a_null_parent_is_the_running_thread)
{
    struct thread *a;
    struct thread *child;

    thread_init();
    a = thread_create(entry, NULL, 0);
    thread_current = a;
    child = thread_create_child(NULL, entry, NULL, 0);
    CHECK_PTR(child->parent, a);
    /* the root's children too */
    thread_current = &thread_root;
    child = thread_create_child(NULL, entry, NULL, 0);
    CHECK_PTR(thread_root.child, child);
    CHECK_PTR(child->parent, &thread_root);
}

TEST(turns_go_depth_first)
{
    /* root: a (a1, a2 (a2x)), b, and c (c1) */
    struct thread *a;
    struct thread *a1;
    struct thread *a2;
    struct thread *a2x;
    struct thread *b;
    struct thread *c;
    struct thread *c1;
    struct thread *order[16];

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    c = thread_create(entry, NULL, 0);
    a1 = thread_create_child(a, entry, NULL, 0);
    a2 = thread_create_child(a, entry, NULL, 0);
    a2x = thread_create_child(a2, entry, NULL, 0);
    c1 = thread_create_child(c, entry, NULL, 0);
    CHECK_INT(turns(order, 16), 8);
    CHECK_PTR(order[0], a);
    CHECK_PTR(order[1], a1);
    CHECK_PTR(order[2], a2);
    CHECK_PTR(order[3], a2x);
    CHECK_PTR(order[4], b);
    CHECK_PTR(order[5], c);
    CHECK_PTR(order[6], c1);
    CHECK_PTR(order[7], &thread_root);
}

TEST(roots_children_come_first)
{
    struct thread *a;
    struct thread *child;
    struct thread *order[8];

    thread_init();
    a = thread_create(entry, NULL, 0);
    child = thread_create_child(&thread_root, entry, NULL, 0);
    CHECK_INT(turns(order, 8), 3);
    CHECK_PTR(order[0], child);
    /* the ring of the root's children ends at the root's next */
    CHECK_PTR(order[1], a);
    CHECK_PTR(order[2], &thread_root);
}

TEST(insert_before_takes_the_same_parent)
{
    struct thread *a;
    struct thread *b;
    struct thread *made;
    struct thread *c1;
    struct thread *c2;

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    made = thread_insert_before(b, entry, NULL, 0);
    CHECK_PTR(a->next, made);
    CHECK_PTR(made->next, b);
    CHECK_PTR(made->parent, NULL);
    c1 = thread_create_child(a, entry, NULL, 0);
    c2 = thread_insert_before(c1, entry, NULL, 0);
    /* before the first child: the ring's end, and still not first */
    CHECK_PTR(a->child, c1);
    CHECK_PTR(c2->parent, a);
    CHECK_PTR(c1->next, c2);
    CHECK_PTR(c2->next, c1);
    check_ring(&thread_root);
}

/* ---- thread_start -------------------------------------------------------- */

TEST(start_the_running_thread_or_null_runs_at_once)
{
    struct thread *a;

    thread_init();
    a = thread_create(entry, NULL, 0);
    stub_reset();
    thread_start(NULL, entry, NULL);
    CHECK_INT(stub_calls("run"), 1);
    thread_current = a;
    thread_start(a, entry, NULL);
    CHECK_INT(stub_calls("run"), 2);
    CHECK_INT(stub_calls("prepare"), 0);
}

TEST(start_another_thread_prepares_its_next_turn)
{
    struct thread *a;

    thread_init();
    a = thread_create(entry, NULL, 0);
    stub_reset();
    thread_start(a, entry, NULL);
    CHECK_INT(stub_calls("prepare"), 1);
    CHECK_INT(stub_calls("run"), 0);
}

/* ---- destroying --------------------------------------------------------- */

static struct thread *destroyed[16];
static struct thread *current_at[16];
static int destructions;

static void destructor(void)
{
    destroyed[destructions] = thread_current;
    current_at[destructions] = thread_current;
    destructions++;
}

TEST(destroy_unlinks_and_frees)
{
    struct thread *a;
    struct thread *b;
    struct thread *c;

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    c = thread_create(entry, NULL, 0);
    thread_destroy(b);
    CHECK_PTR(a->next, c);
    CHECK_PTR(c->prev, a);
    CHECK_INT(frees, 1);
    CHECK_PTR(freed[0], b);
    CHECK_INT(pool_used[pool_index(b)], FALSE);
    check_ring(&thread_root);
    CHECK_INT(stub_calls("resume"), 0);
}

TEST(destroy_frees_children_first_and_runs_destructors_once)
{
    struct thread *a;
    struct thread *a1;
    struct thread *a2;
    struct thread *a1x;

    thread_init();
    a = thread_create(entry, NULL, 0);
    a1 = thread_create_child(a, entry, NULL, 0);
    a2 = thread_create_child(a, entry, NULL, 0);
    a1x = thread_create_child(a1, entry, NULL, 0);
    thread_set_destructor(a, destructor);
    thread_set_destructor(a1, destructor);
    thread_set_destructor(a1x, destructor);
    thread_destroy(a);
    CHECK_INT(destructions, 3);
    CHECK_PTR(destroyed[0], a1x);
    CHECK_PTR(destroyed[1], a1);
    CHECK_PTR(destroyed[2], a);
    CHECK_INT(frees, 4);
    CHECK_PTR(freed[0], a1x);
    CHECK_PTR(freed[1], a1);
    CHECK_PTR(freed[2], a2);
    CHECK_PTR(freed[3], a);
    CHECK_PTR(thread_root.next, &thread_root);
    /* the running thread is back to what it was */
    CHECK_PTR(thread_current, &thread_root);
}

TEST(destroy_first_child_hands_on_the_parents_child)
{
    struct thread *a;
    struct thread *c1;
    struct thread *c2;

    thread_init();
    a = thread_create(entry, NULL, 0);
    c1 = thread_create_child(a, entry, NULL, 0);
    c2 = thread_create_child(a, entry, NULL, 0);
    thread_destroy(c1);
    CHECK_PTR(a->child, c2);
    CHECK_PTR(c2->next, c2);
    thread_destroy(c2);
    CHECK_PTR(a->child, NULL);
}

TEST(destroy_a_later_child_keeps_the_first)
{
    struct thread *a;
    struct thread *c1;
    struct thread *c2;

    thread_init();
    a = thread_create(entry, NULL, 0);
    c1 = thread_create_child(a, entry, NULL, 0);
    c2 = thread_create_child(a, entry, NULL, 0);
    thread_destroy(c2);
    CHECK_PTR(a->child, c1);
    CHECK_PTR(c1->next, c1);
    CHECK_PTR(c1->prev, c1);
}

TEST(destroy_the_running_thread_passes_the_turn_and_resumes)
{
    struct thread *a;
    struct thread *b;

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    thread_current = a;
    thread_set_destructor(a, destructor);
    thread_destroy(a);
    /* the destructor ran as a, before a passed its turn to b */
    CHECK_PTR(current_at[0], a);
    CHECK_PTR(thread_current, b);
    CHECK_INT(stub_calls("resume"), 1);
}

TEST(destroy_a_running_childs_parent)
{
    struct thread *a;
    struct thread *child;
    struct thread *b;

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    child = thread_create_child(a, entry, NULL, 0);
    thread_current = child;
    thread_destroy(a);
    /* the child, running, passed the turn on past its ring to b */
    CHECK_PTR(thread_current, b);
    CHECK_INT(stub_calls("resume"), 1);
}

TEST(destructor_sees_the_thread_as_running_and_is_cleared)
{
    struct thread *a;
    struct thread *b;

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    thread_current = b;
    thread_set_destructor(a, destructor);
    thread_destroy(a);
    CHECK_PTR(current_at[0], a);
    CHECK_PTR(thread_current, b);
    CHECK(a->destructor == NULL);
    CHECK_INT(stub_calls("resume"), 0);
}

TEST(exit_destroys_the_running_thread)
{
    struct thread *a;

    thread_init();
    a = thread_create(entry, NULL, 0);
    thread_current = a;
    thread_exit();
    CHECK_PTR(freed[0], a);
    CHECK_PTR(thread_current, &thread_root);
}

TEST(destroy_all_but_the_root)
{
    struct thread *a;
    struct thread *b;
    int i;

    thread_init();
    a = thread_create(entry, NULL, 0);
    b = thread_create(entry, NULL, 0);
    thread_create(entry, NULL, 0);
    thread_create_child(a, entry, NULL, 0);
    thread_create_child(b, entry, NULL, 0);
    thread_destroy_all();
    CHECK_INT(frees, 5);
    CHECK_PTR(thread_root.next, &thread_root);
    CHECK_PTR(thread_root.prev, &thread_root);
    CHECK_PTR(thread_current, &thread_root);
    for (i = 0; i < POOL; i++) {
        CHECK_INT(pool_used[i], FALSE);
    }
}

TEST(destroy_all_leaves_the_roots_children)
{
    /* the root's children ring isn't the root's ring: they stay */
    struct thread *child;

    thread_init();
    thread_create(entry, NULL, 0);
    child = thread_create_child(&thread_root, entry, NULL, 0);
    thread_destroy_all();
    CHECK_INT(frees, 1);
    CHECK_PTR(thread_root.child, child);
}

TEST(destroy_all_with_none)
{
    thread_init();
    thread_destroy_all();
    CHECK_INT(frees, 0);
}

/* ---- accessors ---------------------------------------------------------- */

TEST(data_follows_the_record)
{
    struct thread *a;

    thread_init();
    a = thread_create(entry, NULL, 0);
    CHECK_PTR(thread_get_data(a), (char *)a + sizeof(struct thread));
    thread_current = a;
    CHECK_PTR(thread_get_data(NULL), (char *)a + sizeof(struct thread));
}

TEST(status_and_unk_1c_by_thread_or_running)
{
    struct thread *a;

    thread_init();
    a = thread_create(entry, NULL, 0);
    thread_set_status(a, 7);
    thread_set_unk_1c(a, -3);
    CHECK_INT(thread_get_status(a), 7);
    CHECK_INT(thread_get_unk_1c(a), -3);
    CHECK_INT(thread_get_status(NULL), 0);
    thread_current = a;
    CHECK_INT(thread_get_status(NULL), 7);
    CHECK_INT(thread_get_unk_1c(NULL), -3);
    thread_set_status(NULL, 9);
    thread_set_unk_1c(NULL, 11);
    CHECK_INT(a->status, 9);
    CHECK_INT(a->unk_1c, 11);
    /* the root's own */
    thread_current = &thread_root;
    thread_set_status(NULL, 5);
    CHECK_INT(thread_root.status, 5);
}

TEST(destructor_by_thread_or_running)
{
    struct thread *a;

    thread_init();
    a = thread_create(entry, NULL, 0);
    thread_current = a;
    thread_set_destructor(NULL, destructor);
    CHECK(a->destructor == destructor);
}
