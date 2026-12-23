/* src/draw/motion.c: a model playing a table of actions. motion_blend_free
 * steps over a node's data four or seven words at a time, as the console's
 * 32-bit pointers lay it out, so on this host only a model of one node can
 * play through motion_step; the blend of more is made alone. a 32-bit build
 * plays three */
#include "check.h"

#include <stdlib.h>

#include "draw/motion.c"

#include "fakes/xmtrx.h"

#define ENTRIES 6

static NJS_OBJECT nodes[3];
static NJS_MATRIX stack[16];
static NJS_MDATA2 data[ENTRIES][2];
static NJS_MDATA3 scaled[ENTRIES][2];
static NJS_MOTION motions[ENTRIES];
static NJS_ACTION actions[ENTRIES];
static struct motion_entry entries[ENTRIES];
static struct task_work work;
static struct motion *motion;
static int blocks;
static int last_size;
static Bool heap_full;

void *heap_alloc(int size)
{
    void *block = malloc((size_t)size);

    last_size = size;
    memset(block, 0x5a, (size_t)size);
    blocks++;
    return block;
}

void *heap_calloc(int count, int size)
{
    if (heap_full) {
        return NULL;
    }
    blocks++;
    return calloc((size_t)count, (size_t)size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

/* util.c's */
#undef angle_difference
Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

Angle angle_unwrap(Angle from, Angle to)
{
    return from + (Sint16)(to - from);
}

int tree_list_nodes(NJS_OBJECT *root, NJS_OBJECT **list)
{
    int count = 0;

    for (; root != NULL; root = root->child) {
        list[count++] = root;
    }
    return count;
}

int tree_node_index(NJS_OBJECT *root, NJS_OBJECT *object)
{
    return (int)(object - root);
}

/* pose.c's: each node's matrix, as a test sets it */
static NJS_MATRIX posed[3];
static NJS_ACTION *posed_action;
static Float posed_frame;
static Uint32 posed_node;

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, &_unit_matrix_);
    posed_action = action;
    posed_frame = frame;
    posed_node = node;
    return TRUE;
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    CHECK(node < 3);
    njSetMatrix(out, &posed[node]);
    return TRUE;
}

/* the tests' matrices only move */
Bool njInvertMatrix(NJS_MATRIX *matrix)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    njCalcPoint(matrix, &zero, &zero);
    njUnitMatrix(matrix);
    njTranslate(matrix, -zero.x, -zero.y, -zero.z);
    return TRUE;
}

static void setup(void)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    memset(data, 0, sizeof data);
    memset(scaled, 0, sizeof scaled);
    memset(&work, 0, sizeof work);
    memset(entries, 0, sizeof entries);
    for (i = 0; i < ENTRIES; i++) {
        motions[i].mdata = data[i];
        motions[i].nbFrame = 10;
        motions[i].type = NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1;
        motions[i].inp_fn = 2;
        actions[i].object = &nodes[0];
        actions[i].motion = &motions[i];
        entries[i].action = &actions[i];
        entries[i].nodes = 1;
        entries[i].mode = MOTION_LOOP;
        entries[i].blend = 1.0F;
        entries[i].speed = 1.0F;
    }
    njInitMatrix(stack, 16, 0);
    blocks = 0;
    motion_flags = 0x55;
    motion = motion_create(&work, sizeof *motion);
    CHECK_INT(motion_flags, 0);
    motion->actions = entries;
}

static void steps(int count)
{
    while (count-- > 0) {
        motion_step(&work, motion);
    }
}

/* a motion playing entry 0 from frame 0 */
static void setup_playing(int mode)
{
    setup();
    entries[0].mode = (Sint8)mode;
    steps(2);
    CHECK_INT(motion->state, mode);
}

TEST(create_starts_a_motion)
{
    setup();
    CHECK_INT(motion->state, MOTION_START);
    CHECK_INT(motion->weld_mode, PLAYER_WELD_MAKE);
    CHECK_INT(work.flags & 1, 1);
    heap_full = TRUE;
    CHECK_PTR(motion_create(&work, sizeof *motion), NULL);
}

TEST(the_first_step_allocates_and_the_second_cuts)
{
    setup();
    /* one that starts on an entry past 0 must be on it already: wanted
     * alone reads as a change, which skips MOTION_START and its blend */
    motion->wanted = motion->current = 2;
    entries[2].mode = MOTION_STILL;
    steps(1);
    CHECK_INT(motion->state, MOTION_CHANGE);
    CHECK_INT(motion->current, 2);
    CHECK_PTR(motion->blend->object, &nodes[0]);
    CHECK_INT(motion->blend->motion->nbFrame, 2);
    CHECK_INT(motion->blend->motion->inp_fn, 2);
    CHECK_INT(motion->steps, 1);
    steps(1);
    CHECK_INT(motion->state, MOTION_STILL);
    CHECK_FLOAT(motion->frame, 0.0F);
    steps(3);
    CHECK_FLOAT(motion->frame, 0.0F);
    CHECK_INT(motion->steps, 5);
}

TEST(a_loop_wraps_and_says_so)
{
    setup_playing(MOTION_LOOP);
    entries[0].speed = 4.0F;
    steps(2);
    CHECK_FLOAT(motion->frame, 8.0F);
    CHECK_INT(motion_flags, 0);
    steps(1);
    CHECK_FLOAT(motion->frame, 2.0F);
    CHECK_INT(motion_flags, MOTION_ENDED);
    motion->frame = 6.0F; /* exactly the end wraps too */
    steps(1);
    CHECK_FLOAT(motion->frame, 0.0F);
}

TEST(a_paced_motion_wraps_at_both_ends)
{
    setup_playing(MOTION_PACED);
    entries[0].speed = 2.0F;
    motion->speed = -1.5F;
    steps(1);
    CHECK_FLOAT(motion->frame, 7.0F);
    motion->speed = 1.5F;
    steps(1);
    CHECK_FLOAT(motion->frame, 0.0F);
    motion->speed = 0.0F;
    steps(1);
    CHECK_FLOAT(motion->frame, 0.0F);
    CHECK_INT(motion_flags, 0);
}

TEST(a_motion_at_a_share)
{
    setup_playing(MOTION_AT);
    motion->pace = 0.25F;
    steps(2);
    CHECK_FLOAT(motion->frame, 2.5F);
}

TEST(a_stepped_motion_goes_on_to_the_next)
{
    setup_playing(MOTION_STEP);
    entries[0].next = 3;
    entries[3].mode = MOTION_BACKWARD;
    entries[3].next = 1;
    entries[1].mode = MOTION_STILL;
    motion->pace = 8.5F;
    steps(1);
    CHECK_FLOAT(motion->frame, 8.5F);
    motion->pace = 0.5F;
    steps(1); /* 9 is the last frame */
    CHECK_INT(motion->current, 3);
    CHECK_INT(motion->wanted, 3);
    CHECK_INT(motion->previous, 0);
    CHECK_INT(motion->state, MOTION_BACKWARD);
    CHECK_FLOAT(motion->frame, 9.0F); /* where a backward one starts */
    CHECK_INT(motion_flags, 0);
    entries[3].speed = 4.5F;
    steps(2);
    CHECK_FLOAT(motion->frame, 0.0F); /* which is still in it */
    CHECK_INT(motion->current, 3);
    steps(1);
    CHECK_INT(motion->current, 1);
    CHECK_INT(motion->state, MOTION_STILL);
    CHECK_INT(motion_flags, MOTION_ENDED);
}

TEST(a_motion_played_once)
{
    setup_playing(MOTION_ONCE);
    entries[0].next = 1;
    steps(8);
    CHECK_INT(motion->current, 0);
    CHECK_INT(motion_flags, 0);
    steps(1);
    CHECK_INT(motion->current, 1);
    CHECK_INT(motion->state, MOTION_LOOP);
    CHECK_FLOAT(motion->frame, 0.0F);
    CHECK_INT(motion_flags, MOTION_ENDED);
}

TEST(a_held_motion_flickers_its_flag)
{
    setup_playing(MOTION_HOLD);
    motion_flags = MOTION_ENDED;
    steps(8);
    CHECK_INT(motion_flags, MOTION_ENDED);
    steps(1);
    CHECK_FLOAT(motion->frame, 9.0F);
    CHECK_INT(motion_flags, MOTION_ENDED | MOTION_HOLDING);
    steps(1);
    CHECK_FLOAT(motion->frame, 9.0F);
    CHECK_INT(motion_flags, MOTION_ENDED);
}

TEST(a_posed_motion_is_left_alone)
{
    setup_playing(MOTION_POSED);
    motion->frame = 3.0F;
    steps(4);
    CHECK_FLOAT(motion->frame, 3.0F);
}

static NJS_MKEY_F *blend_keys(int factor)
{
    return (NJS_MKEY_F *)((NJS_MDATA2 *)motion->blend->motion->mdata)
        ->p[factor];
}

TEST(a_change_blends_then_plays)
{
    static NJS_MKEY_F from[2] = {{0, {0.0F, 0.0F, 0.0F}},
                                 {8, {8.0F, 16.0F, -8.0F}}};
    static NJS_MKEY_F to[2] = {{0, {5.0F, 6.0F, 7.0F}},
                               {9, {99.0F, 99.0F, 99.0F}}};
    int before;

    setup_playing(MOTION_LOOP);
    data[0][0].p[0] = from;
    data[0][0].nb[0] = 2;
    data[1][0].p[0] = to;
    data[1][0].nb[0] = 2;
    entries[1].blend = 0.25F;
    steps(2);
    before = blocks;
    motion->wanted = 1;
    steps(1);
    CHECK_INT(motion->state, MOTION_BLENDING);
    CHECK_INT(motion->previous, 0);
    CHECK_INT(motion->current, 1);
    CHECK_INT(motion->steps, 0);
    CHECK_FLOAT(motion->frame, 0.25F);
    CHECK_INT(blend_keys(0)[0].keyframe, 0);
    CHECK_INT(blend_keys(0)[1].keyframe, 1);
    CHECK_FLOAT(blend_keys(0)[0].key[0], 2.0F);
    CHECK_FLOAT(blend_keys(0)[0].key[1], 4.0F);
    CHECK_FLOAT(blend_keys(0)[0].key[2], -2.0F);
    CHECK_FLOAT(blend_keys(0)[1].key[0], 5.0F);
    CHECK_FLOAT(blend_keys(0)[1].key[1], 6.0F);
    CHECK_FLOAT(blend_keys(0)[1].key[2], 7.0F);
    CHECK_PTR(blend_keys(1), NULL);
    CHECK_INT(blocks, before + 1);
    motion->wanted = 2; /* waits for the blend to end */
    entries[2].blend = 0.25F;
    steps(1);
    CHECK_INT(motion->current, 1);
    CHECK_INT(motion->steps, 1);
    motion->wanted = 1;
    steps(2);
    CHECK_INT(motion->state, MOTION_LOOP);
    CHECK_FLOAT(motion->frame, 0.0F);
    CHECK_PTR(blend_keys(0), NULL);
    CHECK_INT(blocks, before);
}

TEST(another_model_is_cut_to)
{
    setup_playing(MOTION_LOOP);
    entries[1].blend = 0.25F;
    actions[1].object = &nodes[1];
    motion->wanted = 1;
    steps(1);
    CHECK_INT(motion->state, MOTION_LOOP);
    CHECK_INT(motion->current, 1);
}

TEST(free_gives_every_block_back)
{
    static NJS_MKEY_A turns[1] = {{0, {1, 2, 3}}};
    static NJS_MKEY_F grow[1] = {{0, {1.0F, 1.0F, 1.0F}}};

    setup_playing(MOTION_LOOP);
    motions[1].type |= NJD_MTYPE_SCL_2;
    motions[1].mdata = scaled[1];
    scaled[1][0].p[0] = scaled[1][0].p[2] = grow;
    scaled[1][0].p[1] = turns;
    entries[1].blend = 0.25F;
    motion->wanted = 1;
    steps(1);
    CHECK_INT(blocks, 1 + 3 + 3);
    motion->state = MOTION_FREE;
    motion->steps = 7;
    steps(1);
    CHECK_INT(motion->steps, 7);
    CHECK_PTR(motion->blend, NULL);
    CHECK_INT(blocks, 1); /* the record */
}

/* the blend's data from entry 0 at frame into entry 1, for two nodes */
static void make_blend(Float frame)
{
    nodes[0].child = &nodes[1];
    entries[1].nodes = 2;
    motion->frame = frame;
    motion->current = 0;
    motion->wanted = 1;
    memset(motion->blend->motion->mdata, 0xff, 3 * sizeof(NJS_MDATA3));
    motion_blend_start(&work, motion);
}

/* each factor of a node, keyed or not on each side of the blend, with the
 * node's own values where a side has no keys */
TEST(a_blend_of_every_mix_of_keys)
{
    /* the first key alone counts: the second lies past the one it has */
    static NJS_MKEY_F from[2] = {{0, {1.0F, 2.0F, 3.0F}},
                                 {4, {90.0F, 91.0F, 92.0F}}};
    static NJS_MKEY_F to[1] = {{0, {4.0F, 5.0F, 6.0F}}};
    static NJS_MKEY_A turn_from[2] = {{0, {0x18000 + 1, 0x19000, 0x1a000}},
                                      {4, {0, 0, 0}}};
    static NJS_MKEY_A turn_to[1] = {{0, {0x1000, 0x2000, 0x3000}}};
    int mix, i, factor, node;

    for (mix = 0; mix < 256; mix++) {
        Bool prev_scaled = mix & 1, next_scaled = (mix >> 1) & 1;
        int factors = prev_scaled || next_scaled ? 3 : 2;

        setup_playing(MOTION_LOOP);
        for (node = 0; node < 2; node++) {
            for (i = 0; i < 3; i++) {
                nodes[node].pos[i] = (Float)(10 + i + (node * 100));
                nodes[node].scl[i] = (Float)(20 + i + (node * 100));
                nodes[node].ang[i] = 0x18100 + (i * 0x1000) + node;
            }
        }
        for (node = 0; node < 2; node++) {
            for (factor = 0; factor < 3; factor++) {
                Bool in_prev = (mix >> (2 + factor)) & 1;
                Bool in_next = (mix >> (5 + factor)) & 1;
                void *prev_keys = factor == 1 ? (void *)turn_from : from;
                void *next_keys = factor == 1 ? (void *)turn_to : to;

                if (prev_scaled) {
                    scaled[0][node].p[factor] = in_prev ? prev_keys : NULL;
                    scaled[0][node].nb[factor] = 1;
                } else if (factor < 2) {
                    data[0][node].p[factor] = in_prev ? prev_keys : NULL;
                    data[0][node].nb[factor] = 1;
                }
                if (next_scaled) {
                    scaled[1][node].p[factor] = in_next ? next_keys : NULL;
                    scaled[1][node].nb[factor] = 1;
                } else if (factor < 2) {
                    data[1][node].p[factor] = in_next ? next_keys : NULL;
                    data[1][node].nb[factor] = 1;
                }
            }
        }
        if (prev_scaled) {
            motions[0].type |= NJD_MTYPE_SCL_2;
            motions[0].mdata = scaled[0];
        }
        if (next_scaled) {
            motions[1].type |= NJD_MTYPE_SCL_2;
            motions[1].mdata = scaled[1];
        }
        /* at 0 where the count of keys can't be read, see below */
        make_blend(prev_scaled ? 0.0F : 2.0F);
        CHECK_INT(motion->blend->motion->inp_fn, factors);
        for (node = 0; node < 2; node++) {
            for (factor = 0; factor < factors; factor++) {
                NJS_MDATA2 *made2 = motion->blend->motion->mdata;
                NJS_MDATA3 *made3 = motion->blend->motion->mdata;
                Bool scl = factor == 2;
                Bool in_prev =
                    ((mix >> (2 + factor)) & 1) && (!scl || prev_scaled);
                Bool in_next =
                    ((mix >> (5 + factor)) & 1) && (!scl || next_scaled);
                void *keys = factors == 3 ? made3[node].p[factor]
                                          : made2[node].p[factor];
                Uint32 count = factors == 3 ? made3[node].nb[factor]
                                            : made2[node].nb[factor];
                const NJS_MKEY_F *key = keys;
                const NJS_MKEY_A *turn = keys;

                if (!in_prev && !in_next) {
                    CHECK_PTR(keys, NULL);
                    CHECK_INT(count, 0);
                    continue;
                }
                CHECK_INT(count, 2);
                CHECK_INT(key[0].keyframe, 0);
                CHECK_INT(key[1].keyframe, 1);
                for (i = 0; i < 3; i++) {
                    if (factor == 1) {
                        /* without new angles the node's take the old key's
                         * place, the game's bug */
                        Angle first = in_prev && in_next ? turn_from[0].key[i]
                                                         : nodes[node].ang[i];

                        CHECK_INT(turn[0].key[i], (Sint16)first);
                        if (in_next) {
                            CHECK_INT(turn[1].key[i] & 0xffff,
                                      turn_to[0].key[i]);
                            CHECK(abs(turn[1].key[i] - turn[0].key[i]) <=
                                  0x8000);
                        }
                    } else {
                        Float own =
                            scl ? nodes[node].scl[i] : nodes[node].pos[i];

                        CHECK_FLOAT(key[0].key[i],
                                    in_prev ? from[0].key[i] : own);
                        CHECK_FLOAT(key[1].key[i],
                                    in_next ? to[0].key[i] : own);
                    }
                }
            }
        }
    }
}

/* the scales' own count is read where it lies, so theirs run back to the
 * first key past the last, and a single key stands alone */
TEST(a_blend_of_scales_past_the_last_key)
{
    static NJS_MKEY_F from[3] = {{0, {0.0F, 2.0F, 6.0F}},
                                 {8, {4.0F, 10.0F, 80.0F}},
                                 {9, {500.0F, 500.0F, 500.0F}}};
    NJS_MKEY_F *keys;
    int count;

    for (count = 2; count >= 1; count--) {
        setup_playing(MOTION_LOOP);
        motions[0].type |= NJD_MTYPE_SCL_2;
        motions[0].mdata = scaled[0];
        scaled[0][1].p[2] = from;
        scaled[0][1].nb[2] = count;
        make_blend(count == 2 ? 9.0F : 5.0F);
        keys = ((NJS_MDATA3 *)motion->blend->motion->mdata)[1].p[2];
        CHECK_FLOAT(keys[0].key[0], count == 2 ? 2.0F : 0.0F);
        CHECK_FLOAT(keys[0].key[1], count == 2 ? 6.0F : 2.0F);
        CHECK_FLOAT(keys[0].key[2], count == 2 ? 43.0F : 6.0F);
    }
}

/* the walk that frees a blend, over words laid out as the console's */
TEST(a_free_walks_the_consoles_words)
{
    void *words[14];
    int factors, i;

    for (factors = 2; factors <= 3; factors++) {
        int entry = factors * 2;

        setup_playing(MOTION_LOOP);
        for (i = 0; i < 14; i++) {
            words[i] = (void *)(size_t)(i + 1);
        }
        blocks = 0;
        for (i = 0; i < entry * 2; i++) {
            if (i % entry < factors) {
                words[i] = i == 1 ? NULL : heap_alloc(4);
            }
        }
        entries[0].nodes = 2;
        motion->blend->motion->mdata = words;
        motion->blend->motion->inp_fn = (Uint16)factors;
        motion_blend_free(&work, motion);
        CHECK_INT(blocks, 0);
        for (i = 0; i < entry * 2; i++) {
            /* an unkeyed factor's count is left as it was */
            if (i == 1 + factors) {
                CHECK_PTR(words[i], (void *)(size_t)(i + 1));
            } else {
                CHECK_PTR(words[i], NULL);
            }
        }
        for (; i < 14; i++) {
            CHECK_PTR(words[i], (void *)(size_t)(i + 1));
        }
    }
}

/* past the old action's last key, the blend starts between it and the
 * first */
TEST(a_blend_past_the_last_key_runs_to_the_first)
{
    static NJS_MKEY_F from[2] = {{0, {0.0F, 0.0F, 6.0F}},
                                 {8, {0.0F, 10.0F, 80.0F}}};
    NJS_MKEY_F *keys;

    setup_playing(MOTION_LOOP);
    data[0][1].p[0] = from;
    data[0][1].nb[0] = 2;
    make_blend(9.0F);
    keys = ((NJS_MDATA2 *)motion->blend->motion->mdata)[1].p[0];
    CHECK_FLOAT(keys[0].key[0], 0.0F);
    CHECK_FLOAT(keys[0].key[1], 5.0F);
    CHECK_FLOAT(keys[0].key[2], 43.0F);
}

/* an action with scales stops at its last key here. past it the game reads
 * the key count through the layout of two factors, which holds the scales'
 * pointer there, so the search runs on past the keys */
TEST(a_blend_starts_between_the_old_keys)
{
    static NJS_MKEY_F from[3] = {{0, {0.0F, 0.0F, 0.0F}},
                                 {4, {8.0F, 4.0F, 0.0F}},
                                 {8, {0.0F, 0.0F, 80.0F}}};
    static const Float at[][4] = {{0.0F, 0.0F, 0.0F, 0.0F},
                                  {1.0F, 2.0F, 1.0F, 0.0F},
                                  {4.0F, 8.0F, 4.0F, 0.0F},
                                  {6.0F, 4.0F, 2.0F, 40.0F},
                                  {8.0F, 0.0F, 0.0F, 80.0F}};
    int i, factor;

    for (i = 0; i < 5; i++) {
        setup_playing(MOTION_LOOP);
        nodes[1].pos[0] = 3.0F;
        nodes[1].scl[1] = 4.0F;
        motions[0].type |= NJD_MTYPE_SCL_2;
        motions[0].mdata = scaled[0];
        scaled[0][1].p[0] = scaled[0][1].p[2] = from;
        scaled[0][1].nb[0] = scaled[0][1].nb[2] = 3;
        make_blend(at[i][0]);
        for (factor = 0; factor <= 2; factor += 2) {
            NJS_MDATA3 *made = motion->blend->motion->mdata;
            NJS_MKEY_F *keys = made[1].p[factor];

            CHECK_PTR(made[0].p[factor], NULL);
            CHECK_INT(made[0].nb[factor], 0);
            CHECK_INT(made[1].nb[factor], 2);
            CHECK_FLOAT(keys[0].key[0], at[i][1]);
            CHECK_FLOAT(keys[0].key[1], at[i][2]);
            CHECK_FLOAT(keys[0].key[2], at[i][3]);
            /* the new action has no keys, so the node's own */
            CHECK_FLOAT(keys[1].key[0], factor == 0 ? 3.0F : 0.0F);
            CHECK_FLOAT(keys[1].key[1], factor == 0 ? 0.0F : 4.0F);
        }
        CHECK_INT(motion->blend->motion->inp_fn, 3);
        CHECK_INT(motion->blend->motion->type,
                  NJD_MTYPE_POS_0 | NJD_MTYPE_ANG_1 | NJD_MTYPE_SCL_2);
    }
}

TEST(a_blend_into_an_action_with_scales)
{
    static NJS_MKEY_F to[1] = {{0, {2.0F, 3.0F, 4.0F}}};
    NJS_MDATA3 *made;
    NJS_MKEY_F *keys;

    setup_playing(MOTION_LOOP);
    nodes[1].scl[0] = 9.0F;
    nodes[1].pos[2] = 8.0F;
    motions[1].type |= NJD_MTYPE_SCL_2;
    motions[1].mdata = scaled[1];
    scaled[1][1].p[0] = scaled[1][1].p[2] = to;
    make_blend(3.0F);
    made = motion->blend->motion->mdata;
    CHECK_PTR(made[0].p[2], NULL);
    keys = made[1].p[2];
    CHECK_FLOAT(keys[0].key[0], 9.0F);
    CHECK_FLOAT(keys[1].key[0], 2.0F);
    CHECK_FLOAT(keys[1].key[1], 3.0F);
    CHECK_FLOAT(keys[1].key[2], 4.0F);
    CHECK_INT(keys[0].keyframe, 0);
    CHECK_INT(keys[1].keyframe, 1);
    keys = made[1].p[0];
    CHECK_FLOAT(keys[0].key[2], 8.0F);
    CHECK_FLOAT(keys[1].key[2], 4.0F);
}

TEST(a_blend_turns_the_short_way)
{
    static NJS_MKEY_A from[2] = {{0, {0xf000, 0, 0x100}},
                                 {8, {0x1000, 0x80, 0x500}}};
    static NJS_MKEY_A to[1] = {{0, {0xe000, 0x9000, 0x7000}}};
    NJS_MDATA2 *made;
    NJS_MKEY_A *keys;

    setup_playing(MOTION_LOOP);
    data[0][1].p[1] = from;
    data[0][1].nb[1] = 2;
    data[1][1].p[1] = to;
    make_blend(2.0F);
    made = motion->blend->motion->mdata;
    CHECK_PTR(made[0].p[1], NULL);
    CHECK_INT(made[1].nb[1], 2);
    keys = made[1].p[1];
    CHECK_INT(keys[0].key[0], -0x800); /* a quarter of the way over 0 */
    CHECK_INT(keys[0].key[1], 0x20);
    CHECK_INT(keys[0].key[2], 0x200);
    CHECK_INT(keys[1].key[0], -0x2000);
    CHECK_INT(keys[1].key[1], -0x7000);
    CHECK_INT(keys[1].key[2], 0x7000);
    CHECK_INT(motion->blend->motion->inp_fn, 2);
    /* past the last key, the angles run back to the first */
    setup_playing(MOTION_LOOP);
    data[0][1].p[1] = from;
    data[0][1].nb[1] = 2;
    data[1][1].p[1] = to;
    make_blend(9.0F);
    keys = ((NJS_MDATA2 *)motion->blend->motion->mdata)[1].p[1];
    CHECK_INT(keys[0].key[0], 0);
    CHECK_INT(keys[0].key[1], 0x40);
    CHECK_INT(keys[0].key[2], 0x300);
}

TEST(a_new_action_without_angles_loses_the_old_ones)
{
    static NJS_MKEY_A from[1] = {{0, {0x100, 0x200, 0x300}}};
    NJS_MKEY_A *keys;

    /* the game's bug: the node's angles land in the first key, and the
     * second keeps what the heap held. the repair gives the second the
     * node's angles too */
    setup_playing(MOTION_LOOP);
    nodes[0].ang[0] = 0x10;
    nodes[0].ang[1] = 0x20;
    nodes[0].ang[2] = 0x30;
    data[0][0].p[1] = from;
    data[0][0].nb[1] = 1;
    make_blend(0.0F);
    keys = ((NJS_MDATA2 *)motion->blend->motion->mdata)[0].p[1];
    CHECK_INT(keys[0].key[0], 0x10);
    CHECK_INT(keys[0].key[1], 0x20);
    CHECK_INT(keys[0].key[2], 0x30);
    CHECK_INT(keys[1].key[0], 0x10);
    CHECK_INT(keys[1].key[1], 0x20);
    CHECK_INT(keys[1].key[2], 0x30);
}

TEST(a_new_angle_starts_from_the_nodes_own)
{
    static NJS_MKEY_A to[1] = {{0, {0x100, 0x200, 0x300}}};
    NJS_MKEY_A *keys;

    setup_playing(MOTION_LOOP);
    nodes[0].ang[0] = 0x10;
    nodes[0].ang[1] = 0x20;
    nodes[0].ang[2] = 0x1fff0;
    data[1][0].p[1] = to;
    make_blend(0.0F);
    keys = ((NJS_MDATA2 *)motion->blend->motion->mdata)[0].p[1];
    CHECK_INT(keys[0].key[0], 0x10);
    CHECK_INT(keys[0].key[1], 0x20);
    CHECK_INT(keys[0].key[2], -0x10);
    CHECK_INT(keys[1].key[0], 0x100);
    CHECK_INT(keys[1].key[2], 0x300);
}

static NJS_MODEL models[2];
static NJS_POINT3 points[2][3];
static NJS_VECTOR normals[2][3];
static Uint16 indices[4] = {0, 1, 2, 0}; /* a's 0 to b's 1, a's 2 to b's 0 */
static struct weld welds[2];

static void setup_welds(int kind)
{
    int i, j;

    setup_playing(MOTION_LOOP);
    memset(welds, 0, sizeof welds);
    for (i = 0; i < 2; i++) {
        models[i].points = points[i];
        models[i].normals = normals[i];
        nodes[i + 1].model = &models[i];
        for (j = 0; j < 3; j++) {
            points[i][j].x = (Float)((i * 10) + j);
            points[i][j].y = points[i][j].z = 0.0F;
            normals[i][j].x = normals[i][j].z = 0.0F;
            normals[i][j].y = (Float)((i * 10) + j);
        }
        njUnitMatrix(&posed[i + 1]);
    }
    njTranslate(&posed[1], 100.0F, 0.0F, 0.0F);
    njTranslate(&posed[2], 300.0F, 0.0F, 0.0F);
    welds[0].base = &nodes[0];
    welds[0].object_a = &nodes[1];
    welds[0].object_b = &nodes[2];
    welds[0].count = 2;
    welds[0].kind = (Sint8)kind;
    welds[0].indices = indices;
    motion->welds = welds;
    memset(&motion_weld_inverse_a, 0xff, sizeof(NJS_MATRIX));
    memset(&motion_weld_inverse_b, 0xff, sizeof(NJS_MATRIX));
}

TEST(a_weld_keeps_its_vertices)
{
    setup_welds(WELD_TO_A);
    motion_weld(&work, motion);
    CHECK_INT(motion->weld_mode, PLAYER_WELDING);
    CHECK_INT(last_size, 2 * 4 * sizeof(NJS_POINT3));
    CHECK_INT(welds[0].node_a, 1);
    CHECK_INT(welds[0].node_b, 2);
    CHECK_FLOAT(welds[0].vertices[2].x, 11.0F);
    CHECK_FLOAT(welds[0].vertices[4].x, 2.0F);
    CHECK_FLOAT(welds[0].vertices[5].y, 2.0F);
    CHECK_FLOAT(welds[0].vertices[7].y, 10.0F);
}

TEST(a_weld_carries_one_side_onto_the_other)
{
    static const int kinds[2] = {WELD_BOTH, WELD_TO_A};
    int i;

    for (i = 0; i < 2; i++) {
        setup_welds(kinds[i]);
        motion_weld(&work, motion);
        points[0][0].x = 55.0F; /* put back from the copy */
        motion->frame = 3.0F;
        motion_weld(&work, motion);
        CHECK_PTR(posed_action, &actions[0]);
        CHECK_FLOAT(posed_frame, 3.0F);
        CHECK_INT(posed_node, 1);
        CHECK_FLOAT(points[0][0].x, 0.0F);
        CHECK_NEAR(points[1][1].x, -200.0F, 0.01F);
        CHECK_NEAR(points[1][0].x, -198.0F, 0.01F);
        CHECK_FLOAT(points[1][2].x, 12.0F); /* in no pair */
        CHECK_FLOAT(normals[1][1].y, 0.0F);
        CHECK_FLOAT(normals[1][0].y, 2.0F);
        CHECK_INT(_stack_size_, 1);
    }
    setup_welds(WELD_TO_B);
    motion_weld(&work, motion);
    points[1][1].x = 55.0F;
    motion_weld(&work, motion);
    CHECK_FLOAT(points[1][1].x, 11.0F);
    CHECK_NEAR(points[0][0].x, 211.0F, 0.01F);
    CHECK_NEAR(points[0][2].x, 210.0F, 0.01F);
    CHECK_FLOAT(points[0][1].x, 1.0F);
    CHECK_FLOAT(normals[0][0].y, 11.0F);
    CHECK_FLOAT(normals[0][2].y, 10.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_weld_off_or_of_another_model_moves_nothing)
{
    setup_welds(WELD_OFF);
    motion_weld(&work, motion);
    motion_weld(&work, motion);
    CHECK_FLOAT(points[1][1].x, 11.0F);
    setup_welds(WELD_TO_A);
    motion_weld(&work, motion);
    actions[0].object = &nodes[1];
    motion_weld(&work, motion);
    CHECK_FLOAT(points[1][1].x, 11.0F);
}

TEST(a_weld_poses_the_blend_while_blending)
{
    setup_welds(WELD_OFF);
    motion_weld(&work, motion);
    motion->state = MOTION_BLENDING;
    motion_weld(&work, motion);
    CHECK_PTR(posed_action, motion->blend);
}

TEST(a_freed_weld_puts_every_vertex_back)
{
    int before;

    setup_welds(WELD_TO_A);
    before = blocks;
    motion_weld(&work, motion);
    CHECK_INT(blocks, before + 1);
    motion_weld(&work, motion);
    points[0][2].x = normals[0][2].y = normals[1][0].y = 77.0F;
    motion->weld_mode = PLAYER_WELD_FREE;
    motion_weld(&work, motion);
    CHECK_INT(blocks, before);
    CHECK_FLOAT(points[0][2].x, 2.0F);
    CHECK_FLOAT(normals[0][2].y, 2.0F);
    CHECK_FLOAT(points[1][1].x, 11.0F);
    CHECK_FLOAT(points[1][0].x, 10.0F);
    CHECK_FLOAT(normals[1][0].y, 10.0F);
}

TEST(no_welds)
{
    setup_playing(MOTION_LOOP);
    motion_weld(&work, motion);
    CHECK_INT(motion->weld_mode, PLAYER_WELDING);
    posed_action = NULL;
    motion_weld(&work, motion);
    CHECK_PTR(posed_action, &actions[0]);
}

#if !defined(_WIN64) && !defined(__LP64__)
/* a blend of three nodes, made as one entry gives way to another and freed
 * whole as it ends, time after time */
TEST(a_blend_of_more_nodes_leaves_nothing_behind)
{
    static NJS_MKEY_F moved[2][2] = {
        {{0, {0.0F, 0.0F, 0.0F}}, {9, {9.0F, 0.0F, 0.0F}}},
        {{0, {20.0F, 0.0F, 0.0F}}, {9, {29.0F, 0.0F, 0.0F}}}};
    int i, j, kept = 0;

    for (j = 0; j < 2; j++) {
        setup();
        for (i = 0; i < 2; i++) {
            nodes[i].child = &nodes[i + 1];
        }
        for (i = 0; i < 2; i++) {
            static NJS_MDATA2 three[2][3];
            static NJS_MDATA3 three_scaled[2][3];

            memset(three[i], 0, sizeof three[i]);
            memset(three_scaled[i], 0, sizeof three_scaled[i]);
            if (j == 0) {
                three[i][2].p[0] = moved[i];
                three[i][2].nb[0] = 2;
                motions[i].mdata = three[i];
            } else {
                three_scaled[i][2].p[0] = moved[i];
                three_scaled[i][2].nb[0] = 2;
                motions[i].mdata = three_scaled[i];
                motions[i].type |= NJD_MTYPE_SCL_2;
                motions[i].inp_fn = 3;
            }
            entries[i].nodes = 3;
            entries[i].blend = 0.25F;
        }
        steps(2);
        for (i = 0; i < 6; i++) {
            motion->wanted = !(i & 1);
            steps(12);
            CHECK_INT(motion->state, MOTION_LOOP);
            CHECK_INT(motion->current, !(i & 1));
            if (i == 0) {
                kept = blocks;
            }
            CHECK_INT(blocks, kept);
        }
        motion->state = MOTION_FREE;
        steps(1);
        CHECK_PTR(motion->blend, NULL);
        CHECK_INT(blocks, 1); /* the motion itself */
    }
}
#endif
