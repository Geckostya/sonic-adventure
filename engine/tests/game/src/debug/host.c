/* src/debug/host.c: the requests between the game and the development host.
 * the fake host answers a game request after some waits for the vsync */
#include "check.h"

#include "debug/host.c"

static int waits, waits_wanted;
static Sint32 answer;
static struct host_request seen; /* the request as the host found it */
static struct task tasks[PLAYER_COUNT];
static struct task_work works[PLAYER_COUNT];
static struct task_work camera;
static struct task_work editor;
static int captures;

void njWaitVSync(void)
{
    waits++;
    CHECK(waits <= waits_wanted);
    CHECK_INT(game_request.pending, TRUE);
    if (waits == waits_wanted) {
        seen.code = game_request.code;
        seen.args[0] = game_request.args[0];
        seen.args[1] = game_request.args[1];
        seen.args[2] = game_request.args[2];
        game_request.args[0] = answer;
        game_request.pending = FALSE;
    }
}

struct task *player_get_task(Uint8 player)
{
    return tasks[player].work != NULL ? &tasks[player] : NULL;
}

void njFrameBufferBmp(char *bmp, char *buffer)
{
    CHECK_PTR(bmp, CAPTURE_BMP);
    CHECK_PTR(buffer, CAPTURE_BUFFER);
    captures++;
}

KMSTATUS kmfSetTimeOutCount(KMDWORD vertex, KMDWORD render)
{
    CHECK_INT(vertex, 1);
    CHECK_INT(render, 1);
    return KMSTATUS_SUCCESS;
}

static void setup(void)
{
    waits = captures = 0;
    waits_wanted = 3;
    answer = 0;
    memset(&seen, 0, sizeof seen);
    memset(tasks, 0, sizeof tasks);
    memset(works, 0, sizeof works);
    memset(&camera, 0, sizeof camera);
    memset(&editor, 0, sizeof editor);
    camera_work = &camera;
    editor_work = &editor;
    edit_mode = 0;
    host_init();
}

static void serve(enum host_code code)
{
    host_request.code = code;
    host_request.pending = TRUE;
    host_serve_request();
    CHECK_INT(host_request.pending, FALSE);
}

TEST(init_empties_both_requests)
{
    int i;

    host_request.pending = game_request.pending = TRUE;
    host_request.code = HOST_SAVE_EDITOR;
    game_request.args[7] = 9;
    setup();
    CHECK_INT(host_request.code, HOST_NONE);
    CHECK_INT(host_request.pending, FALSE);
    CHECK_INT(game_request.pending, FALSE);
    for (i = 0; i < REQUEST_ARGS; i++) {
        CHECK_INT(host_request.args[i], 0);
        CHECK_INT(game_request.args[i], 0);
    }
    CHECK_INT(snapshot_in.unk_d8, 0xc3a000);
    CHECK_INT(snapshot_out.unk_d8, 0xc3a000);
}

TEST(a_load_waits_for_the_answer)
{
    static char name[] = "A.BIN";
    static char dest[4];

    setup();
    answer = 1234;
    CHECK_INT(host_load_file(name, dest), 1234);
    CHECK_INT(waits, 3);
    CHECK_INT(seen.code, GAME_LOAD_FILE);
    CHECK_INT(seen.args[0], (Sint32)(size_t)name);
    CHECK_INT(seen.args[1], (Sint32)(size_t)dest);
}

TEST(a_save_names_its_bytes)
{
    static char src[4];

    setup();
    waits_wanted = 1; /* it waits once even for a ready host */
    host_save_file("B.BIN", src, 4);
    CHECK_INT(waits, 1);
    CHECK_INT(seen.code, GAME_SAVE_FILE);
    CHECK_INT(seen.args[1], (Sint32)(size_t)src);
    CHECK_INT(seen.args[2], 4);
}

TEST(the_two_unnamed_requests)
{
    setup();
    fun_8c010a9e(1, 2, 3);
    CHECK_INT(seen.code, GAME_REQUEST_3);
    CHECK_INT(seen.args[0], 1);
    CHECK_INT(seen.args[1], 2);
    CHECK_INT(seen.args[2], 3);
    waits = 0;
    answer = -5;
    CHECK_INT(fun_8c010ae4(77), -5);
    CHECK_INT(seen.code, GAME_REQUEST_4);
    CHECK_INT(seen.args[0], 77);
}

TEST(nothing_pending_serves_nothing)
{
    setup();
    host_request.code = HOST_CAPTURE_SCREEN;
    host_serve_request();
    CHECK_INT(captures, 0);
    serve(HOST_CAPTURE_SCREEN);
    CHECK_INT(captures, 1);
    serve(HOST_NONE);
    serve((enum host_code)99); /* a code it doesn't know is just cleared */
    CHECK_INT(captures, 1);
}

TEST(the_snapshot_step_copies_out_the_camera_and_players)
{
    struct task task = {0};

    setup();
    host_snapshot_each_step(&task);
    tasks[0].work = &works[0];
    tasks[PLAYER_COUNT - 1].work = &works[PLAYER_COUNT - 1];
    camera.pos.y = 5.0F;
    camera.ang.z = 0x100;
    works[0].pos.x = 1.0F;
    works[PLAYER_COUNT - 1].ang.y = -7;
    snapshot_out.players[1].pos[0] = 9.0F;
    snapshot_out.players[1].ang[2] = 9;
    task.step(&task);
    CHECK_FLOAT(snapshot_out.camera.pos[1], 5.0F);
    CHECK_INT(snapshot_out.camera.ang[2], 0x100);
    CHECK_FLOAT(snapshot_out.players[0].pos[0], 1.0F);
    CHECK_INT(snapshot_out.players[PLAYER_COUNT - 1].ang[1], -7);
    /* an empty slot reads as zeros */
    CHECK_FLOAT(snapshot_out.players[1].pos[0], 0.0F);
    CHECK_INT(snapshot_out.players[1].ang[2], 0);
}

TEST(a_restore_moves_the_camera_and_the_players_there)
{
    setup();
    tasks[1].work = &works[1];
    snapshot_in.camera.pos[2] = 3.0F;
    snapshot_in.camera.ang[0] = 11;
    snapshot_in.players[1].pos[1] = 4.0F;
    snapshot_in.players[1].ang[1] = 12;
    snapshot_in.players[2].pos[1] = 6.0F;
    serve(HOST_RESTORE_SNAPSHOT);
    CHECK_FLOAT(camera.pos.z, 3.0F);
    CHECK_INT(camera.ang.x, 11);
    CHECK_FLOAT(works[1].pos.y, 4.0F);
    CHECK_INT(works[1].ang.y, 12);
    CHECK_FLOAT(works[2].pos.y, 0.0F);
}

TEST(the_editor_goes_out_and_back_only_while_open)
{
    setup();
    memset((void *)&editor_snapshot, 0, sizeof editor_snapshot);
    editor_kind = 21;
    editor.pos.x = 1.5F;
    editor.scl.z = 2.5F;
    editor.ang.y = 0x18000; /* its low 16 bits, signed */
    serve(HOST_SAVE_EDITOR);
    CHECK_INT(editor_snapshot.kind, 0);
    edit_mode = 1;
    serve(HOST_SAVE_EDITOR);
    CHECK_INT(editor_snapshot.kind, 21);
    CHECK_FLOAT(editor_snapshot.pos.x, 1.5F);
    editor_kind = 0;
    memset(&editor, 0, sizeof editor);
    edit_mode = 2;
    serve(HOST_RESTORE_EDITOR);
    CHECK_INT(editor_kind, 0);
    edit_mode = 1;
    serve(HOST_RESTORE_EDITOR);
    CHECK_INT(editor_kind, 21);
    CHECK_FLOAT(editor.pos.x, 1.5F);
    CHECK_FLOAT(editor.scl.z, 2.5F);
    CHECK_INT(editor.ang.y, -0x8000);
}

/* a different number in each field, from base */
static void fill(struct task_work *work, int base)
{
    work->pos.x = (Float)base;
    work->pos.y = (Float)(base + 1);
    work->pos.z = (Float)(base + 2);
    work->ang.x = base + 3;
    work->ang.y = base + 4;
    work->ang.z = base + 5;
    work->scl.x = (Float)(base + 6);
    work->scl.y = (Float)(base + 7);
    work->scl.z = (Float)(base + 8);
}

static void check_filled(struct task_work *work, int base)
{
    CHECK_FLOAT(work->pos.x, (Float)base);
    CHECK_FLOAT(work->pos.y, (Float)(base + 1));
    CHECK_FLOAT(work->pos.z, (Float)(base + 2));
    CHECK_INT(work->ang.x, base + 3);
    CHECK_INT(work->ang.y, base + 4);
    CHECK_INT(work->ang.z, base + 5);
}

static void check_place(volatile struct snapshot_place *place, int base)
{
    int i;

    for (i = 0; i < 3; i++) {
        CHECK_FLOAT(place->pos[i], (Float)(base + i));
        CHECK_INT(place->ang[i], base + 3 + i);
    }
}

TEST(every_field_goes_out_and_back)
{
    int i;

    setup();
    fill(&camera, 1000);
    for (i = 0; i < PLAYER_COUNT; i++) {
        tasks[i].work = &works[i];
        fill(&works[i], 10 * (i + 1));
    }
    host_take_snapshot();
    check_place(&snapshot_out.camera, 1000);
    for (i = 0; i < PLAYER_COUNT; i++) {
        check_place(&snapshot_out.players[i], 10 * (i + 1));
    }
    snapshot_in = snapshot_out;
    memset(works, 0, sizeof works);
    memset(&camera, 0, sizeof camera);
    serve(HOST_RESTORE_SNAPSHOT);
    check_filled(&camera, 1000);
    for (i = 0; i < PLAYER_COUNT; i++) {
        check_filled(&works[i], 10 * (i + 1));
    }
    memset(tasks, 0, sizeof tasks); /* nobody there: all zeros */
    memset((void *)&snapshot_out.players, 0xff, sizeof snapshot_out.players);
    host_take_snapshot();
    for (i = 0; i < 6 * PLAYER_COUNT; i++) {
        CHECK_INT(((volatile Sint32 *)&snapshot_out.players)[i], 0);
    }
    edit_mode = 1;
    fill(&editor, 500);
    serve(HOST_SAVE_EDITOR);
    memset(&editor, 0, sizeof editor);
    serve(HOST_RESTORE_EDITOR);
    check_filled(&editor, 500);
    CHECK_FLOAT(editor.scl.x, 506.0F);
    CHECK_FLOAT(editor.scl.y, 507.0F);
    CHECK_FLOAT(editor.scl.z, 508.0F);
}
