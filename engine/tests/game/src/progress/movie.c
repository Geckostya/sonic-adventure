/* MOVIE.BIN's playback, src/progress/movie.c: what movie_play sets up
 * before the overlay plays, in which order, what it puts back after, the
 * overlay's result passed on, and the dig chances list 7 costs Knuckles
 * this side keeps. on the US side, the display set up again after a movie.
 *
 * the overlay's syCacheICI goes through a P2 address made of a 32-bit
 * pointer, which the host can't call, so the case counts it itself */
#include "check.h"

#include <shinobi.h>
#include <string.h>

#undef syCacheICI
#define syCacheICI() syCacheICI_P2_()

#include "progress/movie.c"

/* the calls in order, one letter each */
static char calls[256];
static int call_count;

static void note(char call)
{
    CHECK(call_count < (int)sizeof calls - 1);
    calls[call_count++] = call;
    calls[call_count] = '\0';
}

void syCacheICI_P2_(void)
{
    note('I');
}

void stream_destroy(void)
{
    note('d');
}

static Uint32 border = 0x12345678;

void njSetBorderColor(Uint32 color)
{
    border = color;
    note('b');
}

static Sint32 back[3] = {1, 1, 1};

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    back[0] = (Sint32)col1;
    back[1] = (Sint32)col2;
    back[2] = (Sint32)col3;
    note('k');
}

void njWaitVSync(void)
{
    note('w');
}

static void (*vsync)(void);

void njSetVSyncFunction(void (*func)(void))
{
    vsync = func;
    note(func == loader_poll_drive ? 'P' : func == frame_vsync ? 'F' : '?');
}

static char read_name[32];
static void *read_to;

/* this side reads it with the loader that doesn't return from a file that
 * won't open */
int loader_must_read_file(char *name, void *dest)
{
    strcpy(read_name, name);
    read_to = dest;
    note('r');
    return 0;
}

static int played_list = -1;
static int result = 1;
/* the vsync function and request as the overlay saw them */
static void (*vsync_playing)(void);
static int request_playing;

int movie_entry(int list)
{
    played_list = list;
    vsync_playing = vsync;
    request_playing = movie_request;
    note('M');
    return result;
}

void cache_ram_restore(void)
{
    note('c');
}

void draw_model_init(void)
{
    note('m');
}

static int character;

int get_character(void)
{
    return character;
}

void knuckles_dig_lose_rings(void)
{
    note('L');
}

TEST(play_sets_up_loads_plays_and_puts_back_in_order)
{
    movie_request = 5;
    CHECK_INT(movie_play(0), 1);
    CHECK_STR(calls, "dbkwPrIMcmF");
    CHECK_INT(border, 0);
    CHECK_INT(back[0], 0);
    CHECK_INT(back[1], 0);
    CHECK_INT(back[2], 0);
    CHECK_STR(read_name, "MOVIE.BIN");
    CHECK_PTR(read_to, (void *)movie_entry);
    CHECK_INT(played_list, 0);
    CHECK(vsync_playing == loader_poll_drive);
    CHECK_INT(request_playing, 5);
    CHECK(vsync == frame_vsync);
    CHECK_INT(movie_request, 0);
}

TEST(play_passes_the_list_and_the_result_on)
{
    static const int results[] = {1, 0, -1, -100, 7};
    int list;

    for (list = 0; list <= MOVIE_SA8; list++) {
        result = results[list % 5];
        character = CHARACTER_KNUCKLES;
        CHECK_INT(movie_play(list), results[list % 5]);
        CHECK_INT(played_list, list);
        CHECK_INT(movie_request, 0);
    }
}

TEST(list_7_costs_the_dig_chances_but_for_knuckles_and_big)
{
    static const struct {
        int character;
        Bool loses;
    } characters[] = {
        {CHARACTER_SONIC, TRUE},     {CHARACTER_EGGMAN, TRUE},
        {CHARACTER_TAILS, TRUE},     {CHARACTER_KNUCKLES, FALSE},
        {CHARACTER_TIKAL, TRUE},     {CHARACTER_AMY, TRUE},
        {CHARACTER_E102, TRUE},      {CHARACTER_BIG, FALSE},
    };
    int i;

    for (i = 0; i < 8; i++) {
        call_count = 0;
        character = characters[i].character;
        movie_play(MOVIE_SA7);
        CHECK_STR(calls, characters[i].loses ? "dbkwPrIMLcmF" : "dbkwPrIMcmF");
    }
}

TEST(other_lists_cost_nothing)
{
    int list;

    character = CHARACTER_SONIC;
    for (list = 0; list <= MOVIE_SA8 + 1; list++) {
        if (list == MOVIE_SA7) {
            continue;
        }
        call_count = 0;
        movie_play(list);
        CHECK_STR(calls, "dbkwPrIMcmF");
    }
}

#ifdef SA_US
/* the US display calls, each with its arguments */
static char us_log[256];

static void us_note(const char *text)
{
    strcat(us_log, text);
}

void us_8c6087f4(void)
{
    us_note("a;");
}

void us_8c640752(void)
{
    us_note("b;");
}

void us_8c6049c0(int a, int b, int c)
{
    char text[64];

    sprintf(text, "c%d,%d,%d;", a, b, c);
    us_note(text);
}

void us_8c604dce(int a, int b, int c, int d, int e)
{
    char text[64];

    sprintf(text, "d%d,%x,%x,%x,%x;", a, b, c, d, e);
    us_note(text);
}

void us_8c6406ac(int a, int b, int c)
{
    char text[64];

    sprintf(text, "e%d,%d,%d;", a, b, c);
    us_note(text);
}

void us_8c041e60(int a, int b, int c)
{
    char text[64];

    sprintf(text, "f%d,%d,%d;", a, b, c);
    us_note(text);
}

void us_8c64075a(int a)
{
    char text[64];

    sprintf(text, "g%d;", a);
    us_note(text);
}

int us_8c7a7fe0 = 11;
int us_8c7a7fe4 = 22;
int us_8c7a7fe8 = 33;
int us_8c7a7fec = 44;

TEST(us_display_from_the_saved_mode)
{
    us_movie_8c10b8a6(0);
    CHECK_STR(us_log,
              "a;b;c11,22,33;d-1,0,4e20,0,0;e0,0,0;f0,0,0;g16;");
}

TEST(us_display_in_the_fixed_mode)
{
    static const int saved[] = {1, -1, 2};
    int i;

    for (i = 0; i < 3; i++) {
        us_log[0] = '\0';
        us_movie_8c10b8a6(saved[i]);
        CHECK_STR(us_log,
                  "a;b;c44,0,1;d-1,0,20000,0,8000;e0,0,0;f0,0,0;g16;");
    }
}
#endif
