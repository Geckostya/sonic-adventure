/* modules/al_race/race_path.c: the course, the ways beside it, its target */
#include "check.h"

#include "al_race/race_path.c"

#include "src/smoke/smoke.h"

/* straight ways along x, each at its own z: what is nearest is plain */
static struct path_point points[3][2];
static struct path ways[3];
struct path *race_paths[3] = {&ways[0], &ways[1], &ways[2]};
static int kind;
static struct race_path path;

int race_get_kind(int *to)
{
    if (kind < 0) {
        return 0;
    }
    *to = kind;
    return 1;
}

static Float offset(struct path *way)
{
    return way->points[0].pos.x;
}

Float path_find_nearest(struct path *way, NJS_POINT3 *pos, NJS_POINT3 *nearest,
                        Float *along)
{
    Float at = pos->x - offset(way);
    Float beyond;

    if (at < 0.0F) {
        at = 0.0F;
    } else if (at > way->length) {
        at = way->length;
    }
    *along = at;
    beyond = pos->x - offset(way) - at;
    return fabsf(pos->z - way->points[0].pos.z) + fabsf(beyond);
}

Bool path_sample(struct path *way, struct path_sample *sample)
{
    if (sample->distance > way->length) {
        return FALSE;
    }
    sample->pos.x = offset(way) + sample->distance;
    sample->pos.y = 0.0F;
    sample->pos.z = way->points[0].pos.z;
    return TRUE;
}

static void way(int i, Float x, Float length, Float z)
{
    ways[i].count = 2;
    ways[i].length = length;
    ways[i].points = points[i];
    points[i][0].pos.x = x;
    points[i][1].pos.x = x + length;
    points[i][0].pos.z = points[i][1].pos.z = z;
}

/* the course runs 1000; one way by it from 100 to 300, one from 500 to 800 */
static void begin(void)
{
    smoke_boot();
    way(0, 100.0F, 200.0F, 50.0F);
    way(1, 500.0F, 300.0F, 50.0F);
    way(2, 0.0F, 1000.0F, 0.0F);
    race_path_init(&path, race_paths, 2, 900.0F);
}

static struct race_path_position locate(int of, Float x, Float z, int mode)
{
    struct race_path_position position;
    NJS_POINT3 point = {0};

    point.x = x;
    point.z = z;
    kind = of;
    race_path_locate(&path, &point, &position, mode);
    return position;
}

TEST(each_way_s_span_lies_along_the_course)
{
    begin();
    CHECK_FLOAT(path.spans[0].start, 100.0F);
    CHECK_FLOAT(path.spans[0].end, 300.0F);
    CHECK_FLOAT(path.spans[1].start, 500.0F);
    CHECK_FLOAT(path.spans[1].end, 800.0F);
    CHECK_PTR(race_path_course(&path), &ways[2]);
    race_path_free(&path);
    CHECK_PTR(path.spans, NULL);
    race_path_free(&path);
}

TEST(a_kind_allows_its_ways)
{
    static const int first[] = {2, 0, 2, 2, 0}, second[] = {2, 2, 1, 1, 2};
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        CHECK_PTR(locate(i, 200.0F, 40.0F, LOCATE_ALL).path, &ways[first[i]]);
        CHECK_PTR(locate(i, 600.0F, 40.0F, LOCATE_ALL).path, &ways[second[i]]);
        CHECK_PTR(locate(i, 200.0F, 40.0F, LOCATE_SKIP_FIRST).path, &ways[2]);
        CHECK_PTR(locate(i, 600.0F, 40.0F, LOCATE_SKIP_FIRST).path,
                  &ways[i >= 2 ? 1 : 2]);
    }
    CHECK_PTR(locate(-1, 200.0F, 40.0F, LOCATE_ALL).path, &ways[0]);
}

TEST(a_place_has_both_distances)
{
    struct race_path_position position;

    begin();
    position = locate(4, 200.0F, 40.0F, LOCATE_ALL);
    CHECK_FLOAT(position.along, 100.0F);
    CHECK_FLOAT(position.distance, 200.0F);
    position = locate(4, 200.0F, 10.0F, LOCATE_ALL);
    CHECK_PTR(position.path, &ways[2]);
    CHECK_FLOAT(position.along, 200.0F);
    /* as near to both: the way beside it */
    CHECK_PTR(locate(4, 200.0F, 25.0F, LOCATE_ALL).path, &ways[0]);
}

TEST(the_last_ten_of_a_way_are_the_course_s)
{
    begin();
    CHECK_PTR(locate(1, 290.0F, 45.0F, LOCATE_ALL).path, &ways[0]);
    CHECK_PTR(locate(1, 290.5F, 45.0F, LOCATE_ALL).path, &ways[2]);
}

/* and in the last kind, past the first way's end, the second is never tried
 * by a racer who may take the first */
TEST(past_the_first_way_the_second_is_lost)
{
    begin();
    CHECK_PTR(locate(4, 600.0F, 45.0F, LOCATE_ALL).path, &ways[2]);
    CHECK_PTR(locate(4, 600.0F, 45.0F, LOCATE_SKIP_FIRST).path, &ways[1]);
    CHECK_PTR(locate(3, 600.0F, 45.0F, LOCATE_ALL).path, &ways[1]);
}

TEST(the_target_lies_along_the_course)
{
    NJS_POINT3 point = {861.0F, 500.0F, 0.0F};

    begin();
    CHECK_INT(race_path_at_target(&path, &point), 1); /* at any height */
    point.x = 860.0F;
    CHECK_INT(race_path_at_target(&path, &point), 0);
    CHECK_INT(race_path_get_target(&path, &point), 1);
    CHECK_FLOAT(point.x, 900.0F);
    race_path_set_target(&path, 1000.5F);
    CHECK_INT(race_path_get_target(&path, &point), 0);
    CHECK_FLOAT(point.x, 0.0F);
    CHECK_INT(race_path_at_target(&path, &point), 1);
    race_path_set_target(&path, 10.0F);
    CHECK_INT(race_path_at_target(&path, &point), 1);
    point.x = 77.0F;
    CHECK_FLOAT(race_path_distance(&path, &point), 77.0F);
}
