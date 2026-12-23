/* the run's script: play --script FILE plays FILE's lines at their vsyncs,
 * so a run can hold the pad, move the player, write what the game's state is
 * and keep a picture, with no one at the pad. a line is a time and a command:
 *
 *   TIME COMMAND [ARGUMENTS]
 *
 * TIME is a count of vsyncs from the run's start, or +N, N vsyncs after the
 * line before. after a line "stage" alone, a count is from the first step of
 * the run's first stage, which a script that starts in an act counts by.
 * @ is the vsync player 0 reaches the point a steer line gave, or gives it
 * up, and @+N is N vsyncs after: the lines after count from there. a line
 * that opens with # is a comment. the commands:
 *
 *   pad [NAMES] [X Y]  hold the buttons named, of a b x y start up down left
 *                      right l r, and the stick at X and Y, each from -128
 *                      to 127 and 0 where none is given. up is Y below 0.
 *                      the pad holds until the next pad line
 *   tap NAMES [N]      the pad's buttons with those too for N vsyncs, 4
 *                      where none is given
 *   steer X Z [REACH] [NAMES]  the stick held toward the point of the
 *                      world, by the camera's angle at each scan, until
 *                      player 0 is within REACH of it across x and z, 20
 *                      where none is given, with the buttons named held. the
 *                      stick then rests. a point not reached in STEER_MOST
 *                      vsyncs is given up, and the script says so
 *   warp X Y Z         player 0 stands at the point, with no speed
 *   move DX DY DZ      player 0 moves by that much, keeping its speed
 *   state              a line of player 0's state
 *   watch N            a line of it every N vsyncs, 0 for none
 *   floor              the floor under player 0, as ground_below finds it
 *   tasks [REACH]      each task with a work within REACH of player 0,
 *                      every task where none is given
 *   world              the collision world's objects as the last list left
 *                      them, which a player's step makes round the player
 *   peek NAME [N]      the first N 32-bit words, 1 where none is given, of
 *                      the game's object NAME, a static's too, in hex
 *   poke NAME VALUE [I]  write VALUE, a 32-bit word, as the I-th word of
 *                      the game's object NAME, 0 where none is given: a
 *                      state a script can't reach by the pad, such as a
 *                      boss's health
 *   event N            the event numbered N plays once player 0 is there and
 *                      no other event plays, or as the act plays it by
 *                      itself, and the run ends after it
 *   flag N             turns on the story's flag N, as progress.h numbers
 *                      them
 *   trace N            1 writes a line for each voice and each music the
 *                      game asks of its streams, and 0 none
 *   shot NAME          the next picture as NAME.png under --shots DIR
 *   say WORDS          the words
 *   quit               the run's end
 *
 * each line the script writes goes to stderr after "sa1: script: ". the
 * game's records are read here by the SH-4's layout, which marks.py keeps
 * them in: a task holds the host's pointers, and its work, its motion and a
 * player's record hold 32-bit ones (engine/tools/marks.py's LAYOUTS) */
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "names.h"
#include "native.h"

/* the game's records, as the slice lays them out */
struct point {
    float x, y, z;
};

struct turns {
    int32_t x, y, z;
};

struct work {
    int8_t mode, submode;
    uint8_t id, tick;
    int16_t flags, timer;
    uint8_t vars[12];
    struct turns ang;
    struct point pos, scl;
    uint32_t collision, event;
};

struct motion {
    uint32_t record;
    struct point speed, accel;
};

struct task {
    struct task *next, *prev, *parent, *child;
    void *step, *draw, *destructor, *placement;
    struct work *work;
    struct motion *motion;
    void *force, *extra;
};

struct player {
    float action_speed;
    int16_t upgrades, effects, jump_steps, launch_steps, underwater_steps,
        idle_steps, last_flags, target_count, path_point;
    uint8_t unk_16[2];
    float path_distance, level;
    struct point nudge, accel, speed, wall_normal, ground_normal;
    uint32_t ground_flags, last_ground_flags, contact, held, ground_task, mouth,
        ground_object;
};

struct world_object {
    int32_t flags;
    void *object;
    struct task *owner;
};

/* Ninja's object and model, whose pointers are 32-bit */
struct object {
    uint32_t evalflags, model;
    float pos[3];
    int32_t ang[3];
    float scl[3];
    uint32_t child, sibling;
};

struct model {
    uint32_t points, normals;
    int32_t point_count;
    uint32_t meshsets, mats;
    uint16_t meshset_count, mat_count;
    struct point center;
    float r;
};

_Static_assert(sizeof(struct work) == 64, "a task's work is 64 bytes");
_Static_assert(sizeof(struct object) == 52, "NJS_OBJECT is 52 bytes");
_Static_assert(sizeof(struct model) == 40, "NJS_MODEL is 40 bytes");
_Static_assert(offsetof(struct player, ground_flags) == 92,
               "a player's ground flags lie 92 bytes in");

extern struct work *player_work[];
extern struct work *camera_work;
extern struct motion *player_motion[];
extern struct player *player_records[];
extern struct world_object world_objects[];
extern int16_t world_count;
extern int game_mode;
extern int16_t stage_current, act_current;
float ground_below(float x, float y, float z, struct turns *slope);
void syBtExit(void);
/* event/play.c's and progress.c's */
void event_load(int number);
void event_start(void);
int event_is_playing(int unused);
extern uint8_t event_flags[];
#define FLAG_COUNT 512

#define TASK_LEVELS 8
/* the vsyncs a steer line holds the stick for before it gives its point up */
#define STEER_MOST 1800
/* the vsyncs with no event that tell one is over */
#define EVENT_AFTER 120
/* an Angle's units to a radian */
#define ANGLE_PER_RADIAN (65536.0F / 6.2831855F)
#define GROUND_FAR 1000000.0F

static const struct {
    const char *name;
    uint32_t bit;
} buttons[] = {
    {"a", 1 << 2},     {"b", 1 << 1},  {"x", 1 << 10},   {"y", 1 << 9},
    {"start", 1 << 3}, {"up", 1 << 4}, {"down", 1 << 5}, {"left", 1 << 6},
    {"right", 1 << 7}, {"l", 1 << 17}, {"r", 1 << 16},   {"c", 1 << 0},
    {"z", 1 << 8},     {"d", 1 << 11},
};

static FILE *script;
/* the line read and not yet played, and the vsync it waits for */
static char line[512];
static unsigned long line_at;
static int line_held;
/* the vsync the times count from, and whether they wait for a stage */
static unsigned long base;
static int from_stage, stage_begun;
/* the pad the script holds, once a line has set it */
static int pad_set;
static uint32_t pad_held, tap_held;
static int pad_x, pad_y;
static unsigned long tap_until;
static unsigned long watch_every, watch_next;
/* the point a steer line holds the stick toward, while steering is set */
static int steering;
static float steer_x, steer_z, steer_reach;
static uint32_t steer_held;
static unsigned long steer_until;
/* the script's time of the line before, which +N counts from, and whether
 * the line read waits for the steer's end */
static unsigned long last;
static int line_waits;
static void (*shoot)(const char *name);
static int tracing;
/* the event an event line gave, and whether it has begun */
static int event_wanted = -1, event_begun;

void native_debug_shots(void (*take)(const char *name))
{
    shoot = take;
}

int native_debug_open(const char *path)
{
    if (!(script = fopen(path, "r"))) {
        fprintf(stderr, "sa1: no script at %s\n", path);
        exit(2);
    }
    return 1;
}

int native_debug_scripted(void)
{
    return script != NULL;
}

static void say(const char *format, ...)
{
    va_list arguments;

    fprintf(stderr, "sa1: script: %lu: ", native_vsyncs);
    va_start(arguments, format);
    vfprintf(stderr, format, arguments);
    va_end(arguments);
    fputc('\n', stderr);
    fflush(stderr);
}

static const char *name_of(void *function)
{
    const struct symbol *found =
        function ? names_symbol_at((uint32_t)(uintptr_t)function) : NULL;

    return found ? found->name : function ? "?" : "-";
}

static struct work *player(void)
{
    return player_work[0];
}

static void state(void)
{
    struct work *work = player();
    struct motion *motion = player_motion[0];
    struct player *record = player_records[0];
    struct task *ground;
    uint32_t bits[3];

    if (!work) {
        say("mode %d stage %d act %d, no player", game_mode, stage_current,
            act_current);
        return;
    }
    say("pos %.4f %.4f %.4f ang %04x %04x %04x mode %d flags %04x camera %04x",
        work->pos.x, work->pos.y, work->pos.z, work->ang.x & 0xffff,
        work->ang.y & 0xffff, work->ang.z & 0xffff, work->mode,
        (uint16_t)work->flags, camera_work ? camera_work->ang.y & 0xffff : 0);
    /* the place's and the heading's own bits, which a run that must match
     * another's to the bit compares */
    memcpy(bits, &work->pos, sizeof bits);
    say("  bits %08x %08x %08x %08x", bits[0], bits[1], bits[2],
        (uint32_t)work->ang.y);
    {
        /* where a demo's recording stands, which counts the steps played,
         * and the step of the frame */
        uint32_t *next = (uint32_t *)native_symbol("recording_next");
        uint32_t *step = (uint32_t *)native_symbol("frame_step");

        if (next && step) {
            say("  recording %08x step %u", *next, *step);
        }
    }
    if (camera_work) {
        uint32_t place[3];

        memcpy(place, &camera_work->pos, sizeof place);
        say("  camera %08x %08x %08x %08x %08x %08x",
            (uint32_t)camera_work->ang.x, (uint32_t)camera_work->ang.y,
            (uint32_t)camera_work->ang.z, place[0], place[1], place[2]);
    }
    if (motion && record) {
        /* the motion's words from its speed to its drive, and the record's
         * from its level to its ground flags, for the same comparison */
        uint32_t words[20];
        char text[20 * 9 + 1];
        int i;

        memcpy(words, (const char *)motion + 0x04, 13 * 4);
        for (i = 0; i < 13; ++i) {
            sprintf(text + i * 9, " %08x", words[i]);
        }
        say("  motion%s", text);
        memcpy(words, (const char *)record + 0x1c, 18 * 4);
        for (i = 0; i < 18; ++i) {
            sprintf(text + i * 9, " %08x", words[i]);
        }
        say("  record%s", text);
        ground = native_widen(record->ground_task);
        say("  speed %.3f %.3f %.3f own %.3f %.3f %.3f ground flags %08x "
            "task %s",
            motion->speed.x, motion->speed.y, motion->speed.z, record->speed.x,
            record->speed.y, record->speed.z, record->ground_flags,
            ground ? name_of(ground->step) : "-");
    }
}

static void floor_under(void)
{
    struct work *work = player();
    struct turns slope = {0, 0, 0};
    float height;

    if (!work) {
        say("no player");
        return;
    }
    height = ground_below(work->pos.x, work->pos.y + 4.0F, work->pos.z, &slope);
    if (height <= -GROUND_FAR) {
        say("no floor under %.2f %.2f %.2f", work->pos.x, work->pos.y,
            work->pos.z);
    } else {
        say("floor at %.2f, %.2f under the player, slope %04x %04x", height,
            work->pos.y - height, slope.x & 0xffff, slope.z & 0xffff);
    }
}

static void list_task(struct task *task, int level, int depth, float reach)
{
    struct work *work = task->work, *at = player();
    float dx, dy, dz;

    if (work && at && reach > 0) {
        dx = work->pos.x - at->pos.x;
        dy = work->pos.y - at->pos.y;
        dz = work->pos.z - at->pos.z;
        if (dx * dx + dy * dy + dz * dz > reach * reach) {
            return;
        }
    }
    if (work) {
        say("  %d%*s %s at %.1f %.1f %.1f mode %d flags %04x", level, depth * 2,
            "", name_of(task->step), work->pos.x, work->pos.y, work->pos.z,
            work->mode, (uint16_t)work->flags);
    } else if (reach <= 0) {
        say("  %d%*s %s", level, depth * 2, "", name_of(task->step));
    }
}

static void list_children(struct task *task, int level, int depth, float reach)
{
    int count = 0;

    for (struct task *child = task->child; child && count < 4096;
         child = child->next, count++) {
        list_task(child, level, depth, reach);
        list_children(child, level, depth + 1, reach);
    }
}

static void tasks(float reach)
{
    struct task **levels = (struct task **)native_symbol("task_levels");
    int count = 0;

    if (!levels) {
        say("no task_levels among the program's names");
        return;
    }
    say("tasks%s:", reach > 0 ? " near the player" : "");
    for (int level = 0; level < TASK_LEVELS; level++) {
        for (struct task *task = levels[level]; task && count < 8192;
             task = task->next, count++) {
            list_task(task, level, 0, reach);
            list_children(task, level, 1, reach);
        }
    }
}

static void world(void)
{
    say("the world lists %d objects:", world_count);
    for (int i = 0; i < world_count && i < 1024; i++) {
        struct world_object *entry = &world_objects[i];
        struct object *object = entry->object;
        struct model *model = object ? native_widen(object->model) : NULL;

        say("  %08x %s at %.1f %.1f %.1f, model %d points %u meshsets r %.1f",
            (uint32_t)entry->flags,
            entry->owner ? name_of(entry->owner->step) : "land",
            object ? object->pos[0] : 0, object ? object->pos[1] : 0,
            object ? object->pos[2] : 0, model ? model->point_count : -1,
            model ? model->meshset_count : 0, model ? model->r : 0);
    }
}

static uint32_t named(char *names, int *x, int *y, long *count)
{
    uint32_t held = 0;
    int numbers = 0;
    long number[2] = {0, 0};

    for (char *word = strtok(names, " \t\r\n"); word;
         word = strtok(NULL, " \t\r\n")) {
        char *end;
        long n = strtol(word, &end, 10);
        size_t i;

        if (end != word && !*end) {
            if (numbers < 2) {
                number[numbers++] = n;
            }
            continue;
        }
        for (i = 0; i < sizeof buttons / sizeof buttons[0]; i++) {
            if (!strcmp(word, buttons[i].name)) {
                held |= buttons[i].bit;
                break;
            }
        }
        if (i == sizeof buttons / sizeof buttons[0]) {
            say("no button named %s", word);
        }
    }
    if (x && y) {
        *x = (int)number[0];
        *y = (int)number[1];
    }
    if (count) {
        *count = numbers ? number[0] : 4;
    }
    return held;
}

static void play_line(char *command)
{
    char *rest = command + strcspn(command, " \t\r\n");
    struct work *work = player();
    float x, y, z;

    if (*rest) {
        *rest++ = 0;
    }
    if (!strcmp(command, "pad")) {
        pad_held = named(rest, &pad_x, &pad_y, NULL);
        pad_set = 1;
    } else if (!strcmp(command, "tap")) {
        long count;

        tap_held = named(rest, NULL, NULL, &count);
        tap_until = native_vsyncs + (unsigned long)(count > 0 ? count : 4);
        pad_set = 1;
    } else if (!strcmp(command, "steer")) {
        int used = 0;
        float reach = 20.0F;

        if (sscanf(rest, "%f %f%n", &steer_x, &steer_z, &used) < 2) {
            say("steer takes X Z");
        } else {
            int more = 0;

            if (sscanf(rest + used, "%f%n", &reach, &more) == 1) {
                used += more;
            }
            steer_reach = reach;
            steer_held = named(rest + used, NULL, NULL, NULL);
            steer_until = native_vsyncs + STEER_MOST;
            steering = 1;
            pad_set = 1;
        }
    } else if (!strcmp(command, "warp") || !strcmp(command, "move")) {
        if (sscanf(rest, "%f %f %f", &x, &y, &z) != 3) {
            say("%s takes X Y Z", command);
        } else if (!work) {
            say("no player to %s", command);
        } else if (command[0] == 'w') {
            struct motion *motion = player_motion[0];
            struct player *record = player_records[0];

            work->pos = (struct point){x, y, z};
            if (motion) {
                motion->speed = (struct point){0, 0, 0};
            }
            if (record) {
                record->speed = (struct point){0, 0, 0};
            }
            say("warped to %.2f %.2f %.2f", x, y, z);
        } else {
            work->pos.x += x;
            work->pos.y += y;
            work->pos.z += z;
        }
    } else if (!strcmp(command, "state")) {
        state();
    } else if (!strcmp(command, "watch")) {
        watch_every = strtoul(rest, NULL, 10);
        watch_next = native_vsyncs;
    } else if (!strcmp(command, "peek")) {
        char name[128];
        int count = 1;

        if (sscanf(rest, "%127s %d", name, &count) < 1) {
            say("peek takes NAME");
        } else {
            uint32_t *words = (uint32_t *)native_symbol(name);
            char text[16 * 9 + 1] = "";

            if (!words) {
                say("no object named %s", name);
            } else {
                for (int i = 0; i < count && i < 16; i++) {
                    snprintf(text + 9 * i, 10, " %08x", words[i]);
                }
                say("%s:%s", name, text);
            }
        }
    } else if (!strcmp(command, "event")) {
        event_wanted = atoi(rest);
        event_begun = 0;
    } else if (!strcmp(command, "flag")) {
        int flag = atoi(rest);

        if (flag < 0 || flag >= FLAG_COUNT) {
            say("flag takes 0 to %d", FLAG_COUNT - 1);
        } else {
            event_flags[flag] = 1;
        }
    } else if (!strcmp(command, "poke")) {
        char name[128];
        long value;
        int index = 0;

        if (sscanf(rest, "%127s %li %d", name, &value, &index) < 2) {
            say("poke takes NAME VALUE");
        } else {
            uint32_t *words = (uint32_t *)native_symbol(name);

            if (!words) {
                say("no object named %s", name);
            } else {
                words[index] = (uint32_t)value;
                say("%s[%d] = %08x", name, index, words[index]);
            }
        }
    } else if (!strcmp(command, "trace")) {
        tracing = atoi(rest);
    } else if (!strcmp(command, "floor")) {
        floor_under();
    } else if (!strcmp(command, "tasks")) {
        tasks(strtof(rest, NULL));
    } else if (!strcmp(command, "world")) {
        world();
    } else if (!strcmp(command, "shot")) {
        rest[strcspn(rest, " \t\r\n")] = 0;
        if (!shoot) {
            say("shot %s: the run keeps no pictures, which --shots DIR asks "
                "for",
                rest);
        } else {
            shoot(rest);
            say("shot %s", rest);
        }
    } else if (!strcmp(command, "say")) {
        rest[strcspn(rest, "\r\n")] = 0;
        say("%s", rest);
    } else if (!strcmp(command, "quit")) {
        say("quit");
        syBtExit();
    } else {
        say("no command %s", command);
    }
}

/* read the next line that holds a command into line, and its time into
 * line_at. it returns 0 at the script's end */
static int next_line(void)
{
    while (fgets(line, sizeof line, script)) {
        char *at = line + strspn(line, " \t");
        char *end;
        unsigned long count;

        if (*at == '#' || *at == '\r' || *at == '\n' || !*at) {
            continue;
        }
        if (!strncmp(at, "stage", 5) && !at[5 + strspn(at + 5, " \t\r\n")]) {
            from_stage = 1;
            last = 0;
            continue;
        }
        line_waits = *at == '@';
        at += line_waits;
        count = strtoul(at + (*at == '+'), &end, 10);
        if (end == at + (*at == '+') && !line_waits) {
            fprintf(stderr, "sa1: script: a line with no time: %s", line);
            exit(2);
        }
        /* a line that waits takes its time as the steer ends */
        line_at = line_waits ? count : *at == '+' ? last + count : count;
        if (!line_waits) {
            last = line_at;
        }
        memmove(line, end + strspn(end, " \t"),
                strlen(end + strspn(end, " \t")) + 1);
        return 1;
    }
    fclose(script);
    script = NULL;
    return 0;
}

void native_debug_asked(const char *what, int number)
{
    if (tracing) {
        say("%s %d", what, number);
    }
}

void native_debug_stage_step(void)
{
    if (!stage_begun) {
        stage_begun = 1;
        if (from_stage || !script) {
            base = native_vsyncs;
        }
        if (script) {
            say("the first stage steps, stage %d act %d", stage_current,
                act_current);
        }
    }
}

/* the stick toward the steer's point, as pad.c reads it: the stick's angle
 * less the camera's is the heading, whose cosine goes along x and whose sine
 * along z */
static void steer(void)
{
    struct work *work = player();
    float dx, dz, heading;

    if (!work) {
        return;
    }
    dx = steer_x - work->pos.x;
    dz = steer_z - work->pos.z;
    if (dx * dx + dz * dz <= steer_reach * steer_reach) {
        say("reached %.1f %.1f, at %.2f %.2f %.2f", steer_x, steer_z,
            work->pos.x, work->pos.y, work->pos.z);
        steering = 0;
    } else if (native_vsyncs >= steer_until) {
        say("gave up %.1f %.1f, at %.2f %.2f %.2f", steer_x, steer_z,
            work->pos.x, work->pos.y, work->pos.z);
        steering = 0;
    }
    if (!steering) {
        pad_x = pad_y = 0;
        pad_held = 0;
        return;
    }
    heading = atan2f(dz, dx);
    if (camera_work) {
        heading += (float)(camera_work->ang.y & 0xffff) / ANGLE_PER_RADIAN;
    }
    pad_x = (int)(127.0F * cosf(heading));
    pad_y = (int)(127.0F * sinf(heading));
    pad_held = steer_held;
}

/* whether player 0 is in play and no event has played for EVENT_AFTER vsyncs,
 * as one event may start another */
static int resting(void)
{
    static unsigned long since;
    /* play.c's event_current, a static */
    const int *current = (const int *)native_symbol("event_current");

    if (!player() || !camera_work || event_is_playing(0)) {
        since = native_vsyncs;
        /* the act may play the event wanted by itself */
        event_begun |= event_is_playing(0) && current && *current == event_wanted;
    }
    return native_vsyncs - since >= EVENT_AFTER;
}

/* begin the event an event line gave, and end the run after it */
static void play_event(void)
{
    if (!resting()) {
        return;
    }
    if (event_begun) {
        say("event %d is over", event_wanted);
        syBtExit();
    } else {
        say("event %d", event_wanted);
        event_begun = 1;
        event_load(event_wanted);
        event_start();
    }
}

/* play each line whose time has come, then give pad what the script's pad
 * holds */
void native_debug_scan(void *record)
{
    struct native_pad *pad = record;

    while (script || line_held) {
        if (!line_held && !next_line()) {
            break;
        }
        line_held = 1;
        if (from_stage && !stage_begun) {
            break;
        }
        if (line_waits && steering) {
            break;
        }
        if (line_waits) {
            line_at += native_vsyncs - base;
            last = line_at;
            line_waits = 0;
        }
        if (native_vsyncs < base + line_at) {
            break;
        }
        line_held = 0;
        play_line(line);
    }
    if (steering) {
        steer();
    }
    if (event_wanted >= 0) {
        play_event();
    }
    if (watch_every && native_vsyncs >= watch_next) {
        watch_next = native_vsyncs + watch_every;
        state();
    }
    if (pad_set && pad) {
        uint32_t held = pad_held | (native_vsyncs < tap_until ? tap_held : 0);

        /* pads.c finds the presses and releases from what the pad held */
        pad->on = held;
        pad->off = ~held;
        pad->x1 = (int16_t)pad_x;
        pad->y1 = (int16_t)pad_y;
    }
}
