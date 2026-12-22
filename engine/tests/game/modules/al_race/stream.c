/* modules/al_race/stream.c: streams whose textures run */
#include "check.h"

#include "al_race/stream.c"

#include "things.h"

static NJS_MESHSET meshset;
static NJS_MODEL model;
static NJS_OBJECT object;
static NJS_COLOR uvs[4];
static int nears;

void scenery_place(struct task_work *work, NJS_OBJECT *of)
{
    CHECK_PTR(of, &object);
}

int meshset_count_points(NJS_MESHSET *of)
{
    CHECK_PTR(of, &meshset);
    return 3;
}

void sound_keep_near(int se, void *owner, NJS_POINT3 *pos,
                     const struct sound_falloff *falloff)
{
    CHECK_INT(se, SE_STREAM);
    CHECK_PTR(pos, &((struct task *)owner)->work->pos);
    nears++;
}

/* a stream whose texture runs step units a step, after count steps */
static struct stream *run(int step, int count)
{
    static struct stream_kind kind;
    int i;

    world_begin();
    added = 0;
    object.model = &model;
    model.meshsets = &meshset;
    meshset.vertuv = uvs;
    for (i = 0; i < 4; i++) {
        uvs[i].tex.u = 5;
        uvs[i].tex.v = 100 * i;
    }
    kind.object = &object;
    kind.step = step;
    scenery_add(&stream_desc, &kind);
    for (i = 0; i < count; i++) {
        race_stream_step(thing(0));
    }
    return STREAM(thing(0));
}

TEST(a_stream_s_texture_runs_and_wraps)
{
    CHECK_INT(run(10, 1)->offset, 10);
    CHECK_INT(uvs[0].tex.v, 10);
    CHECK_INT(uvs[2].tex.v, 210);
    CHECK_INT(uvs[3].tex.v, 300);
    CHECK_INT(uvs[1].tex.u, 5);
    CHECK_INT(nears, 1);
    CHECK_INT(run(10, 26)->offset, 4);
    CHECK_INT(uvs[1].tex.v, 104);
    CHECK_INT(run(64, 4)->offset, 0);
    CHECK_INT(uvs[1].tex.v, 100);
    CHECK_INT(run(-10, 1)->offset, 246);
    CHECK_INT(uvs[1].tex.v, 346);
    CHECK_INT(run(-10, 2)->offset, 236);
    CHECK_INT(run(-128, 2)->offset, 0);
}

TEST(a_stream_draws_on_a_frame_s_first_step)
{
    run(1, 1);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &object);
    frame_step = 1;
    race_stream_step(thing(0));
    CHECK_INT(draws, 1);
    CHECK_INT(uvs[0].tex.v, 2);
}
