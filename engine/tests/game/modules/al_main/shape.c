/* modules/al_main/shape.c: a Chao's own copy of its type's tree, its blend,
 * its parts and coat, its growth and its drawing */
#include "check.h"

#include "al_main/shape.c"

#include "src/object/objects.h"

#define NODES 40

struct task_work *camera_work;
static struct task_work camera;
static struct alife_chao chao;
static struct chao record;
static int blocks, allocs, fail_at;
static NJS_OBJECT nodes[SHAPE_TREES][NODES];
static NJS_MODEL models[SHAPE_TREES][NODES];
static NJS_POINT3 points[SHAPE_TREES][NODES][2];
static NJS_VECTOR normals[SHAPE_TREES][NODES][2];
static NJS_MATERIAL mats[SHAPE_TREES][NODES][2];
static NJS_MESHSET meshes[SHAPE_TREES][NODES];
static NJS_VECTOR mesh_normals[2];
static NJS_MOTION first_motion, next_motion;
static struct chao_motion_entry table[2];
static const char *drawn_by;
static Float color[4];

void *heap_alloc(int size)
{
    if (++allocs == fail_at) {
        return NULL;
    }
    blocks++;
    return malloc(size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    if (r != 0.0F) {
        color[0] = a;
        color[1] = r;
        color[2] = g;
        color[3] = b;
    }
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    note_draw(object);
}

void draw_action_link(NJS_ACTION_LINK *link, Float ratio)
{
    note_draw(link->object);
    CHECK_PTR(link->motionlink->motion[0], &first_motion);
    CHECK_PTR(link->motionlink->motion[1], &next_motion);
    CHECK_FLOAT(link->motionlink->frame[0], 2.0F);
    CHECK_FLOAT(link->motionlink->frame[1], 3.0F);
    CHECK_FLOAT(ratio, 0.25F);
    drawn_by = "link";
}

void njSimpleActionLink(NJS_ACTION_LINK *link, Float ratio)
{
    draw_action_link(link, ratio);
    drawn_by = "simple link";
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    note_draw(object);
    CHECK_PTR(motion, &first_motion);
    CHECK_FLOAT(frame, 2.0F);
    drawn_by = "motion";
}

void njSimpleDrawMotion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    draw_motion(object, motion, frame);
    drawn_by = "simple motion";
}

/* the icon's node lies 10 up in the first motion, and 30 up in the next */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_INT(node, NODE_ICON);
    CHECK_FLOAT(frame, action->motion == &first_motion ? 2.0F : 3.0F);
    njUnitMatrix(out);
    njTranslate(out, 0.0F, action->motion == &first_motion ? 10.0F : 30.0F,
                0.0F);
    return TRUE;
}

/* tree's nodes run down in a chain, with the last a sibling. all its points,
 * normals, places and colors have the value given */
static void grow_tree(int tree, Float value)
{
    static const int bare[7] = {4, 7, 28, 29, 30, 33, 34};
    int i, j;

    for (i = 0; i < NODES; i++) {
        NJS_OBJECT *node = &nodes[tree][i];
        NJS_MODEL *model = &models[tree][i];

        memset(node, 0, sizeof *node);
        memset(model, 0, sizeof *model);
        node->model = model;
        node->pos[0] = value;
        node->pos[1] = value + 1.0F;
        node->pos[2] = value + 2.0F;
        if (i < NODES - 2) {
            node->child = node + 1;
        } else if (i == NODES - 2) {
            node->sibling = node + 1;
        }
        model->points = points[tree][i];
        model->normals = normals[tree][i];
        model->nbPoint = 2;
        model->mats = mats[tree][i];
        model->nbMat = 2;
        memset(&meshes[tree][i], 0, sizeof(NJS_MESHSET));
        model->meshsets = &meshes[tree][i];
        model->nbMeshset = 1;
        meshes[tree][i].nbMesh = 2;
        meshes[tree][i].normals = mesh_normals;
        memset(mats[tree][i], 0, sizeof mats[tree][i]);
        for (j = 0; j < 2; j++) {
            place(&points[tree][i][j], value, value + 1.0F, value + 2.0F);
            place(&normals[tree][i][j], value + 3.0F, value + 4.0F,
                  value + 5.0F);
            mats[tree][i][j].diffuse.argb.r = value;
            mats[tree][i][j].diffuse.argb.g = value + 1.0F;
            mats[tree][i][j].diffuse.argb.b = value + 2.0F;
            mats[tree][i][j].diffuse.argb.a = 9;
        }
    }
    for (i = 0; i < 7; i++) {
        nodes[tree][bare[i]].model = NULL;
    }
}

/* a Chao of type at SELF, with its shape's trees at the values below */
static void begin(int type)
{
    static const Float values[SHAPE_TREES] = {100.0F, 8.0F,  72.0F,
                                              40.0F,  24.0F, 56.0F};
    int i, j;

    world_begin();
    for (i = 0; i < SHAPE_TREES; i++) {
        grow_tree(i, values[i]);
        for (j = 0; j <= CHAO_CHAOS; j++) {
            shape_trees[j][i] = nodes[i];
        }
    }
    memset(&chao, 0, sizeof chao);
    memset(&record, 0, sizeof record);
    memset(&camera, 0, sizeof camera);
    camera_work = &camera;
    camera.pos = WORK->pos;
    record.type = type;
    memset(record.parts, -1, sizeof record.parts);
    chao.record = &record;
    SELF->motion = (struct task_motion *)&chao;
    place(&WORK->scl, 1.0F, 1.0F, 1.0F);
    memset(&WORK->ang, 0, sizeof WORK->ang);
    blocks = allocs = fail_at = 0;
    out_of_view = FALSE;
    draws = 0;
    memset(color, 0, sizeof color);
}

TEST(a_shape_is_a_copy_of_its_own)
{
    int i;

    begin(CHAO_STANDARD);
    chao.scale_speed = 1.0F;
    alife_shape_init(WORK, &chao);
    CHECK_PTR(chao.texlist, &alife_chao_texlist);
    CHECK_FLOAT(chao.scale_speed, 0.0F);
    CHECK_PTR(chao.shape.objects[0], chao.shape.model);
    for (i = 0; i < NODES; i++) {
        NJS_OBJECT *copy = chao.shape.objects[i], *from = &nodes[0][i];

        CHECK(copy != from);
        CHECK_PTR(chao.shape.start[i], from);
        CHECK_PTR(chao.shape.center[i], &nodes[TREE_CENTER][i]);
        CHECK_PTR(chao.shape.swim[i], &nodes[TREE_SWIM][i]);
        CHECK_PTR(chao.shape.fly[i], &nodes[TREE_FLY][i]);
        CHECK_PTR(chao.shape.run[i], &nodes[TREE_RUN][i]);
        CHECK_PTR(chao.shape.power[i], &nodes[TREE_POWER][i]);
        CHECK_FLOAT(copy->pos[2], 102.0F);
        if (from->model == NULL) {
            CHECK_PTR(copy->model, NULL);
            continue;
        }
        CHECK(copy->model != from->model);
        CHECK(copy->model->points != from->model->points);
        CHECK(copy->model->normals != from->model->normals);
        CHECK(copy->model->mats != from->model->mats);
        CHECK(copy->model->meshsets != from->model->meshsets);
        CHECK(copy->model->meshsets->normals != mesh_normals);
        CHECK_VEC(copy->model->points[1], 100.0F, 101.0F, 102.0F, 0.0F);
        CHECK_VEC(copy->model->normals[1], 103.0F, 104.0F, 105.0F, 0.0F);
        CHECK_INT(copy->model->mats[1].diffuse.argb.g, 101);
        CHECK_INT(copy->model->mats[1].attrflags, 0);
    }
    CHECK_INT(blocks, NODES + (NODES - 7) * 6);
    alife_shape_free(WORK, &chao);
    CHECK_INT(blocks, 0);
    CHECK_PTR(chao.shape.model, NULL);
    CHECK_INT(stub_calls("fun_0c90ca28"), 1);
}

TEST(an_egg_takes_a_child_s_tree)
{
    begin(CHAO_EGG);
    shape_trees[CHAO_CHILD][TREE_START] = &nodes[TREE_RUN][38];
    shape_trees[CHAO_CHILD][TREE_POWER] = &nodes[TREE_FLY][39];
    alife_shape_init(WORK, &chao);
    CHECK_FLOAT(chao.shape.model->pos[0], 24.0F);
    CHECK_PTR(chao.shape.start[1], &nodes[TREE_RUN][39]);
    CHECK_PTR(chao.shape.power[0], &nodes[TREE_FLY][39]);
    tree_free(chao.shape.model);
    CHECK_INT(blocks, 0);
}

/* a copy that runs out of heap gives back all it took */
TEST(a_copy_without_room_gives_all_back)
{
    int i;

    begin(CHAO_STANDARD);
    for (i = 1; i <= 7; i++) {
        allocs = 0;
        fail_at = i;
        CHECK_PTR(tree_copy(&nodes[0][39]), NULL);
        CHECK_INT(blocks, 0);
    }
    /* a child without room drops out alone */
    allocs = 0;
    fail_at = 8;
    {
        NJS_OBJECT *copy = tree_copy(&nodes[0][37]);

        CHECK(copy != NULL);
        CHECK_PTR(copy->child, NULL);
        tree_free(copy);
        CHECK_INT(blocks, 0);
    }
    /* without materials, the meshsets leak */
    models[0][39].mats = NULL;
    allocs = 0;
    fail_at = 6;
    CHECK_PTR(tree_copy(&nodes[0][39]), NULL);
    CHECK_INT(blocks, 1);
    /* and a model of nothing copies as one */
    memset(&models[0][39], 0, sizeof(NJS_MODEL));
    allocs = blocks = fail_at = 0;
    tree_free(tree_copy(&nodes[0][39]));
    CHECK_INT(allocs, 2);
    CHECK_INT(blocks, 0);
}

/* the texture of COAT_NODES for a record's flags and jewel */
static int coated(int flags, int jewel)
{
    static const int covered[14] = COAT_NODES;
    int i, j, texture;

    begin(CHAO_STANDARD);
    record.flags = flags;
    record.jewel = jewel;
    alife_shape_init(WORK, &chao);
    texture = chao.shape.objects[1]->model->mats[0].attr_texId;
    for (i = 0; i < NODES; i++) {
        Bool in = FALSE;
        NJS_MODEL *model = chao.shape.objects[i]->model;

        for (j = 0; covered[j] != -1; j++) {
            in |= covered[j] == i;
        }
        for (j = 0; model != NULL && j < 2; j++) {
            CHECK_INT(model->mats[j].attr_texId, in ? texture : 0);
            CHECK_INT(model->mats[j].attrflags,
                      in && texture ? NJD_FLAG_USE_ENV : 0);
        }
    }
    alife_shape_free(WORK, &chao);
    return texture;
}

TEST(a_shape_wears_its_coat)
{
    CHECK_INT(coated(0, 1), 0);
    CHECK_INT(coated(CHAO_JEWEL, 0), 217);
    CHECK_INT(coated(CHAO_JEWEL, 3), 220);
    CHECK_INT(coated(CHAO_JEWEL, 4), 217);
    CHECK_INT(coated(CHAO_JEWEL | CHAO_GOLD, 1), 158);
    CHECK_INT(coated(CHAO_JEWEL | CHAO_PAL, 1), 161);
    CHECK_INT(coated(CHAO_GOLD | CHAO_PAL, 0), 158);
}

/* the x of node's first point once blended */
static Float blended(int node, Float h_pos, Float v_pos, Float growth)
{
    begin(CHAO_STANDARD);
    record.h_pos = h_pos;
    record.v_pos = v_pos;
    record.growth = growth;
    alife_shape_init(WORK, &chao);
    alife_shape_blend(WORK, &chao);
    CHECK_NEAR(chao.shape.objects[node]->model->points[1].y,
               chao.shape.objects[node]->model->points[0].x + 1.0F, 1e-3F);
    CHECK_NEAR(chao.shape.objects[node]->model->normals[1].z,
               chao.shape.objects[node]->model->points[0].x + 5.0F, 1e-3F);
    return chao.shape.objects[node]->model->points[0].x;
}

TEST(a_shape_blends_by_leans_and_growth)
{
    /* the trees: 100 at growth 0, 8 at the center, and 24 run, 56 power,
     * 40 fly, 72 swim */
    CHECK_NEAR(blended(1, 0.0F, 0.0F, 0.0F), 100.0F, 1e-3F);
    CHECK_NEAR(blended(1, 0.0F, 0.0F, 1.0F), 8.0F, 1e-2F);
    CHECK_NEAR(blended(1, 1.0F, 0.0F, 1.0F), 24.0F, 1e-2F);
    CHECK_NEAR(blended(1, -1.0F, 0.0F, 1.0F), 56.0F, 1e-2F);
    CHECK_NEAR(blended(1, 0.0F, 1.0F, 1.0F), 40.0F, 1e-2F);
    CHECK_NEAR(blended(1, 0.0F, -1.0F, 1.0F), 72.0F, 1e-2F);
    CHECK_NEAR(blended(1, 0.5F, 0.5F, 1.0F), 20.0F, 1e-3F);
    CHECK_NEAR(blended(1, 0.75F, -0.25F, 1.0F), 21.0F, 1e-3F);
    CHECK_NEAR(blended(1, 0.5F, 0.5F, 0.5F), 60.0F, 1e-3F);
    /* leans and growth past 1 go on past the trees */
    CHECK_NEAR(blended(1, 1.5F, 0.0F, 1.0F), 32.0F, 1e-2F);
    CHECK_NEAR(blended(1, 0.5F, 0.5F, 1.5F), -20.0F, 1e-3F);
}

TEST(each_node_blends_its_own_way)
{
    static const int shaped[14] = {1, 15, 20, 22, 18, 25, 3,
                                   6, 9,  11, 13, 27, 36, 38};
    int child, i, j;

    for (child = 0; child < 2; child++) {
        begin(child ? CHAO_CHILD : CHAO_STANDARD);
        record.h_pos = record.v_pos = record.growth = 0.5F;
        alife_shape_init(WORK, &chao);
        alife_shape_blend(WORK, &chao);
        for (i = 0; i < NODES; i++) {
            NJS_OBJECT *node = chao.shape.objects[i];
            Bool in = FALSE, placed;

            for (j = 0; j < (child ? 12 : 14); j++) {
                in |= shaped[j] == i;
            }
            if (node->model != NULL) {
                CHECK_NEAR(node->model->points[1].z, in ? 62.0F : 102.0F,
                           1e-3F);
                CHECK_INT(node->model->mats[1].diffuse.argb.g,
                          in && i != NODE_MOUTH ? 61 : 101);
                CHECK_INT(node->model->mats[1].diffuse.argb.a, 9);
            }
            placed = i == 0 || i == 2 || i == 4 || i == 5 || i == 7 || i == 8 ||
                     i == 10 || i == 12 || i == 14 || i == 16 || i == 19 ||
                     i == 21 || i == 23 || i == 26 || (i >= 28 && i <= 31) ||
                     (i >= 33 && i <= 35) || i == 37;
            CHECK_NEAR(node->pos[0], placed ? 60.0F : 100.0F, 1e-3F);
            CHECK_NEAR(node->pos[1], placed ? 61.0F : 101.0F, 1e-3F);
            CHECK_NEAR(node->pos[2], placed ? 62.0F : 102.0F, 1e-3F);
        }
        CHECK_INT(chao.icon.red, 60);
        CHECK_INT(chao.icon.green, 61);
        CHECK_INT(chao.icon.blue, 62);
        CHECK_INT(chao.icon.alpha, 255);
    }
}

TEST(a_blend_s_colors_stay_in_range)
{
    int i;

    begin(CHAO_STANDARD);
    for (i = 0; i < 2; i++) {
        mats[TREE_CENTER][1][i].diffuse.argb.r = 200;
        mats[TREE_RUN][1][i].diffuse.argb.r = 255;
        mats[TREE_CENTER][1][i].diffuse.argb.g = 50;
        mats[TREE_RUN][1][i].diffuse.argb.g = 0;
    }
    record.h_pos = 1.5F;
    record.growth = 1.5F;
    alife_shape_init(WORK, &chao);
    alife_shape_blend(WORK, &chao);
    CHECK_INT(chao.icon.red, 255);
    CHECK_INT(chao.icon.green, 0);
    /* a black egg's Chao is dark all over */
    record.flags = CHAO_BEGG;
    alife_shape_blend(WORK, &chao);
    CHECK_INT(chao.icon.red, 85);
    CHECK_INT(chao.icon.blue, 85);
    CHECK_INT(chao.shape.objects[38]->model->mats[1].diffuse.argb.g, 85);
}

static NJS_OBJECT part[2][CHAO_PART_SLOTS], part_child[2][CHAO_PART_SLOTS];
static NJS_MODEL part_model[2][CHAO_PART_SLOTS];
static NJS_MATERIAL part_mats[2][CHAO_PART_SLOTS][3];

/* animal kind 4's parts, one to a slot, for a child at 0 and an adult at 1 */
static void begin_parts(int type)
{
    int i, adult;

    begin(type);
    alife_shape_init(WORK, &chao);
    memset(part_mats, 7, sizeof part_mats);
    for (adult = 0; adult < 2; adult++) {
        for (i = 0; i < CHAO_PART_SLOTS; i++) {
            part[adult][i].model = &part_model[adult][i];
            part[adult][i].child = &part_child[adult][i];
            part_child[adult][i].model = &part_model[adult][i];
            part_model[adult][i].mats = part_mats[adult][i];
            part_model[adult][i].nbMat = 2;
            (adult ? adult_part_objects : child_part_objects)[4][i][1] =
                &part[adult][i];
        }
    }
    memset(record.parts, 4, sizeof record.parts);
}

TEST(parts_take_their_nodes)
{
    static const int children[9] = {19, 21, 35, 37, 2, 5, 8, 10, 12};
    int adult, i;

    for (adult = 0; adult < 2; adult++) {
        begin_parts(adult ? CHAO_SWIM : CHAO_CHILD);
        alife_shape_set_parts(WORK, &chao);
        CHECK_PTR(chao.shape.objects[28]->model, &part_model[adult][0]);
        CHECK_PTR(chao.shape.objects[29]->model, &part_model[adult][1]);
        /* the second horn takes the first one's */
        CHECK_PTR(chao.shape.objects[30]->model, &part_model[adult][1]);
        CHECK_PTR(chao.shape.objects[33]->model, NULL);
        for (i = 0; i < 9; i++) {
            CHECK_PTR(chao.shape.objects[children[i]]->child,
                      &part_child[adult][i + 3]);
        }
        for (i = 0; i < CHAO_PART_SLOTS; i++) {
            CHECK_INT(part_mats[adult][i][1].diffuse.argb.r, i == 2 ? 7 : 255);
            CHECK_INT(part_mats[adult][i][1].diffuse.argb.g, i == 2 ? 7 : 255);
            CHECK_INT(part_mats[adult][i][1].diffuse.argb.b, i == 2 ? 7 : 255);
            CHECK_INT(part_mats[adult][i][1].diffuse.argb.a, 7);
            CHECK_INT(part_mats[adult][i][2].diffuse.argb.r, 7);
            CHECK_INT(part_mats[!adult][i][0].diffuse.argb.r, 7);
        }
        /* the parts go back to their lender before the shape is freed */
        alife_shape_free(WORK, &chao);
        CHECK_INT(blocks, 0);
    }
}

TEST(a_slot_may_stay_bare)
{
    begin_parts(CHAO_CHAOS);
    alife_shape_set_parts(WORK, &chao);
    CHECK_PTR(chao.shape.objects[28]->model, NULL);
    CHECK_PTR(chao.shape.objects[19]->child, chao.shape.objects[20]);
    record.type = CHAO_RUN;
    adult_part_objects[4][0][1] = NULL;
    adult_part_objects[4][3][1] = NULL;
    record.parts[CHAO_PART_HORN] = -1;
    record.parts[CHAO_PART_TAIL] = -1;
    alife_shape_set_parts(WORK, &chao);
    CHECK_PTR(chao.shape.objects[28]->model, NULL);
    CHECK_PTR(chao.shape.objects[29]->model, NULL);
    CHECK_PTR(chao.shape.objects[19]->child, chao.shape.objects[20]);
    CHECK_PTR(chao.shape.objects[21]->child, &part_child[1][4]);
    CHECK_PTR(chao.shape.objects[12]->child, chao.shape.objects[13]);
}

TEST(the_highest_race_won_shows)
{
    static NJS_MODEL won[5];
    static NJS_OBJECT *const worn[5] = {&dat_0ca51fc8, &dat_0ca5189c,
                                        &dat_0ca52348, &dat_0ca52188,
                                        &dat_0ca51b8c};
    int i;

    begin(CHAO_STANDARD);
    alife_shape_init(WORK, &chao);
    for (i = 0; i < 5; i++) {
        worn[i]->model = &won[i];
    }
    alife_shape_set_wins(WORK, &chao);
    CHECK_PTR(chao.shape.objects[34]->model, NULL);
    CHECK_FLOAT(chao.shape.objects[34]->scl[0], 0.3F);
    CHECK_FLOAT(chao.shape.objects[34]->scl[1], 0.3F);
    CHECK_FLOAT(chao.shape.objects[34]->scl[2], 0.3F);
    for (i = 0; i < 5; i++) {
        record.race_wins = 1 << i;
        alife_shape_set_wins(WORK, &chao);
        CHECK_PTR(chao.shape.objects[34]->model, &won[i]);
        record.race_wins = (2 << i) - 1;
        alife_shape_set_wins(WORK, &chao);
        CHECK_PTR(chao.shape.objects[34]->model, &won[i]);
    }
}

TEST(a_squash_springs_back)
{
    int i;

    begin(CHAO_STANDARD);
    WORK->scl.y = 0.5F;
    alife_squash_step(WORK, &chao);
    CHECK_NEAR(chao.scale_speed, 0.14F, 1e-6F);
    CHECK_NEAR(WORK->scl.y, 0.64F, 1e-6F);
    CHECK_NEAR(WORK->scl.x, 1.36F, 1e-6F);
    alife_squash_step(WORK, &chao);
    CHECK_NEAR(chao.scale_speed, 0.14F * 0.85F + 0.36F * 0.28F, 1e-6F);
    for (i = 0; i < 200; i++) {
        alife_squash_step(WORK, &chao);
    }
    CHECK_NEAR(WORK->scl.y, 1.0F, 1e-4F);
}

/* a Chao whose record may grow toward its own leans, in a copied shape */
static void begin_growing(int type)
{
    begin(type);
    alife_shape_init(WORK, &chao);
    allocs = 0;
    chao.shape.objects[0]->pos[0] = -1.0F;
}

/* TRUE when a step has blended the shape again */
static Bool grew(void)
{
    Bool again;

    chao.shape.objects[0]->pos[0] = -1.0F;
    alife_grow_step(WORK, &chao);
    again = chao.shape.objects[0]->pos[0] != -1.0F;
    return again;
}

TEST(a_record_steps_toward_its_chao)
{
    begin_growing(CHAO_STANDARD);
    CHECK(!grew());
    chao.h_pos = 0.01F;
    CHECK(grew());
    CHECK_FLOAT(record.h_pos, 0.003F);
    chao.h_pos = -1.0F;
    CHECK(grew());
    CHECK_NEAR(record.h_pos, 0.0F, 1e-7F);
    record.h_pos = chao.h_pos = 0.0F;
    chao.v_pos = 1.0F;
    CHECK(grew());
    CHECK_FLOAT(record.v_pos, 0.003F);
    chao.v_pos = -1.0F;
    CHECK(grew());
    /* a lean closer than a step rises and falls back */
    chao.v_pos = 0.001F;
    record.v_pos = 0.0F;
    CHECK(grew());
    CHECK_NEAR(record.v_pos, 0.0F, 1e-7F);
    CHECK(grew());
}

TEST(a_record_s_leans_are_kept_in_bounds)
{
    begin_growing(CHAO_STANDARD);
    record.h_pos = chao.h_pos = 2.0F;
    record.v_pos = chao.v_pos = -2.0F;
    grew();
    CHECK_FLOAT(record.h_pos, 1.503F);
    CHECK_FLOAT(record.v_pos, -1.503F);
    record.h_pos = -9.0F;
    record.v_pos = 9.0F;
    chao.h_pos = -1.5F;
    chao.v_pos = 1.5F;
    CHECK(!grew());
    CHECK_FLOAT(record.h_pos, -1.5F);
    CHECK_FLOAT(record.v_pos, 1.5F);
}

TEST(a_tick_of_growth_pays_out_the_points)
{
    begin_growing(CHAO_CHILD);
    record.flags = CHAO_GROWTH_DUE | CHAO_PAL;
    record.points.swim = 25;
    record.points.fly = 5;
    record.points.run = 10;
    record.skills.run = 10;
    record.points.power = 1;
    CHECK(grew());
    CHECK_INT(record.flags, CHAO_PAL);
    CHECK_FLOAT(chao.growth, 0.008F);
    CHECK_FLOAT(record.growth, 0.003F);
    CHECK_INT(record.skills.swim, 10);
    CHECK_INT(record.points.swim, 25);
    CHECK_INT(record.skills.fly, 10);
    CHECK_INT(record.points.fly, 10);
    CHECK_INT(record.skills.run, 10);
    CHECK_INT(record.skills.power, 10);
    CHECK_INT(record.points.power, 10);
    CHECK_NEAR(chao.v_pos, 0.0F, 1e-7F);
    CHECK_NEAR(chao.h_pos, -0.0015F, 1e-7F);
    record.points.run = 0;
    record.points.swim = record.skills.swim;
    record.points.power = 10;
    record.flags = CHAO_GROWTH_DUE;
    record.type = CHAO_RUN;
    grew();
    CHECK_INT(record.points.run, 10);
    CHECK_NEAR(chao.growth, 0.012F, 1e-6F);
    /* without a tick nothing is paid */
    record.points.swim = 900;
    grew();
    CHECK_INT(record.skills.swim, 10);
}

TEST(growth_stops_at_its_bound)
{
    begin_growing(CHAO_STANDARD);
    chao.growth = 1.499F;
    record.growth = 1.4F;
    record.flags = CHAO_GROWTH_DUE;
    CHECK(grew());
    CHECK_FLOAT(chao.growth, 1.5F);
    CHECK_NEAR(record.growth, 1.403F, 1e-6F);
    /* a drop comes at once, and shows only at the next blend */
    chao.growth = 0.5F;
    CHECK(!grew());
    CHECK_FLOAT(record.growth, 0.5F);
}

/* a Chao to draw: distance from the camera, and its record's and own flags */
static void begin_drawing(Float distance, int flags, Bool blend)
{
    begin(CHAO_STANDARD);
    camera.pos.z += distance;
    record.flags = flags;
    chao.flags = CHAO_SHAPE_SHOWN;
    chao.shape.model = nodes[0];
    chao.scale = 0.5F;
    chao.motion.table = table;
    chao.motion.next = 1;
    chao.motion.frame = 2.0F;
    chao.motion.next_frame = 3.0F;
    chao.motion.ratio = 0.25F;
    chao.motion.flags = blend ? MOTION_BLEND : 0;
    chao.icon.red = 51;
    chao.icon.green = 102;
    chao.icon.blue = 255;
    table[0].motion = &first_motion;
    table[1].motion = &next_motion;
    table[1].blend = 0.5F;
    table[1].end = 3;
    place(&WORK->scl, 2.0F, 3.0F, 9.0F);
    drawn_by = "none";
}

static void draw_as(Bool show)
{
    if (show) {
        alife_chao_show(WORK, &chao);
    } else {
        alife_chao_draw(SELF);
    }
    CHECK_POPPED();
}

TEST(a_coat_draws_with_its_environment)
{
    static const struct {
        int flags;
        const char *plain, *blend;
    } coats[7] = {
        {0, "simple motion", "simple link"},
        {CHAO_BEGG, "simple motion", "simple link"},
        {CHAO_JEWEL, "motion", "link"},
        {CHAO_JEWEL | CHAO_BEGG, "motion", "link"},
        {CHAO_GOLD, "motion", "link"},
        {CHAO_PAL, "motion", "link"},
        {CHAO_PAL | CHAO_BEGG, "simple motion", "simple link"},
    };
    int i, show, far;

    for (show = 0; show < 2; show++) {
        for (i = 0; i < 7; i++) {
            /* a coat shows its own shape at any distance */
            for (far = 0; far < 2; far++) {
                Bool own = !far || i >= 2;

                begin_drawing(far ? 500.0F : 0.0F, coats[i].flags, FALSE);
                draw_as(show);
                CHECK_INT(draws, 1);
                CHECK_STR(drawn_by, coats[i].plain);
                CHECK_PTR(drawn[0].what, own ? nodes[0] : &alife_far_object);
                CHECK_FLOAT(chao.icon.pos.y, 10.0F);
                begin_drawing(far ? 500.0F : 0.0F, coats[i].flags, TRUE);
                draw_as(show);
                CHECK_STR(drawn_by, own ? coats[i].blend : "simple motion");
                CHECK_PTR(drawn[0].what, own ? nodes[0] : &alife_far_object);
                CHECK_FLOAT(chao.icon.pos.y, 15.0F);
            }
        }
    }
}

/* what draws at a distance */
static const void *seen_at(Bool show, Float distance, Bool blend)
{
    begin_drawing(distance, 0, blend);
    draw_as(show);
    if (drawn[0].what != nodes[0]) {
        CHECK_FLOAT(color[0], 0.0F);
        CHECK_NEAR(color[1], 0.2F, 1e-6F);
        CHECK_NEAR(color[2], 0.4F, 1e-6F);
        CHECK_NEAR(color[3], 1.0F, 1e-6F);
    }
    return drawn[0].what;
}

TEST(a_far_chao_draws_simpler)
{
    int show, blend;

    for (show = 0; show < 2; show++) {
        Float further = show ? 0.0F : 10.0F;

        for (blend = 0; blend < 2; blend++) {
            CHECK_PTR(seen_at(show, 95.0F + further, blend), nodes[0]);
            CHECK_PTR(seen_at(show, 95.5F + further, blend),
                      &alife_middle_object);
            CHECK_PTR(seen_at(show, 115.0F + further, blend),
                      &alife_middle_object);
            CHECK_PTR(seen_at(show, 115.5F + further, blend),
                      &alife_far_object);
            begin_drawing(500.0F, 0, blend);
            chao.flags |= CHAO_NO_FAR_TREES;
            draw_as(show);
            CHECK_PTR(drawn[0].what, nodes[0]);
        }
    }
}

TEST(a_chao_stands_and_spins_in_place)
{
    int show;

    for (show = 0; show < 2; show++) {
        begin_drawing(0.0F, 0, FALSE);
        draw_as(show);
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
        CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-6F);
        CHECK_VEC(drawn[0].y, 0.0F, 1.5F, 0.0F, 1e-6F);
        /* a half turn about a point 2.5 up puts its feet 5 up */
        begin_drawing(0.0F, 0, FALSE);
        chao.spin = 0x8000;
        draw_as(show);
        CHECK_VEC(drawn[0].at, 10.0F, 25.0F, 30.0F, 1e-4F);
        begin_drawing(0.0F, 0, FALSE);
        chao.unk_080 = 0x4000;
        draw_as(show);
        CHECK_VEC(drawn[0].at, 10.0F, 22.5F, 27.5F, 1e-4F);
        begin_drawing(0.0F, 0, FALSE);
        WORK->ang.z = 0x4000;
        WORK->ang.y = 0x4000;
        draw_as(show);
        CHECK_VEC(drawn[0].y, -1.5F, 0.0F, 0.0F, 1e-5F);
        CHECK_VEC(drawn[0].x, 0.0F, -1.0F, 0.0F, 1e-5F);
    }
}

/* alife_chao_show steps the squash and the blend, and alife_chao_draw
 * neither */
TEST(only_a_show_steps_the_chao)
{
    begin_drawing(0.0F, 0, TRUE);
    draw_as(FALSE);
    CHECK_FLOAT(WORK->scl.y, 3.0F);
    CHECK_FLOAT(chao.motion.ratio, 0.25F);
    CHECK_INT(stub_calls("alife_icon_draw"), 1);
    CHECK_INT(stub_calls("alife_icon_step"), 0);
    CHECK_INT(stub_calls("chao_name_draw"), 1);
    draw_as(TRUE);
    CHECK_NEAR(WORK->scl.y, 2.44F, 1e-5F);
    CHECK_VEC(drawn[1].y, 0.0F, 1.5F, 0.0F, 1e-6F);
    CHECK_FLOAT(chao.motion.ratio, 0.75F);
    CHECK_INT(chao.motion.flags, MOTION_BLEND);
    CHECK_INT(stub_calls("alife_icon_step"), 1);
    CHECK_INT(stub_calls("chao_name_step"), 1);
    chao.motion.ratio = 0.25F;
    table[1].blend = 0.8F;
    draw_as(TRUE);
    CHECK_FLOAT(chao.motion.ratio, 0.0F);
    CHECK_INT(chao.motion.flags, MOTION_CHANGED);
    CHECK_FLOAT(chao.motion.frame, 3.0F);
    CHECK_INT(chao.motion.current, 1);
    CHECK_INT(chao.motion.end, 3);
    CHECK_FLOAT(chao.motion.rate, 1.0F);
}

TEST(a_chao_out_of_view_draws_nothing)
{
    int show;

    for (show = 0; show < 2; show++) {
        begin_drawing(0.0F, 0, TRUE);
        out_of_view = TRUE;
        draw_as(show);
        CHECK_INT(draws, 0);
        CHECK_FLOAT(chao.motion.ratio, 0.25F);
        /* though a show still springs */
        CHECK_NEAR(WORK->scl.y, show ? 2.44F : 3.0F, 1e-5F);
        CHECK_INT(stub_calls("chao_name_step") + stub_calls("chao_name_draw"),
                  0);
    }
}

TEST(a_cocoon_covers_its_chao)
{
    int show, blend;

    for (show = 0; show < 2; show++) {
        for (blend = 0; blend < 2; blend++) {
            begin_drawing(0.0F, 0, blend);
            chao.flags |= CHAO_IN_COCOON;
            chao.cocoon_scale = 2.0F;
            chao.cocoon_alpha = 0.75F;
            WORK->ang.y = 0x4000;
            WORK->ang.x = 0x1000;
            draw_as(show);
            CHECK_INT(draws, 2);
            CHECK_PTR(drawn[1].what, &alife_cocoon_object);
            CHECK_VEC(drawn[1].at, 10.0F, 20.0F, 30.0F, 1e-5F);
            CHECK_VEC(drawn[1].x, -2.9F, 0.0F, 0.0F, 1e-5F);
            CHECK_VEC(drawn[1].y, 0.0F, 2.9F, 0.0F, 1e-5F);
            CHECK_FLOAT(color[0], -0.25F);
            CHECK_FLOAT(color[1], 1.0F);
            CHECK_FLOAT(chao.icon.pos.y, 0.0F);
            /* and may show alone */
            begin_drawing(0.0F, 0, blend);
            chao.flags = CHAO_IN_COCOON;
            draw_as(show);
            CHECK_INT(draws, 1);
            CHECK_PTR(drawn[0].what, &alife_cocoon_object);
        }
    }
    CHECK_INT(stub_calls("alife_icon_step") + stub_calls("alife_icon_draw"), 0);
}
