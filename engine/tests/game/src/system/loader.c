/* reads from the disc, src/system/loader.c: a file's whole sectors, the
 * files every stage reads and where each goes, a character's set and
 * camera files and Sonic's in their place, the last story's sets, the
 * motions, PRS files through the work area, the reads the game can't go on
 * without and how each failure ends, the drive's polling, and the queue of
 * background reads.
 *
 * the disc is a fake GD file system: every file opens unless the case names
 * it missing, and each read is logged by where it goes. the game calls
 * syCacheICI through a P2 address made of a 32-bit pointer, which the host
 * can't call, so the case counts syCacheICI_P2_ itself */
#include "check.h"

#include <setjmp.h>
#include <shinobi.h>
#include <string.h>

#undef syCacheICI
#define syCacheICI() syCacheICI_P2_()

#include "system/loader.c"

/* ---- the disc ----------------------------------------------------------- */

struct disc_file {
    char name[40];
    Sint32 size;
    Sint32 read_error; /* gdFsRead's result for this file */
};

#define DISC_FILES 64
static struct disc_file disc[DISC_FILES];
static int disc_count;
/* names that won't open, and an open that fails on the nth call */
static const char *missing[8];
static int missing_count;
static int fail_open_at = -1;
static int opens;
static Bool size_fails;
static Sint32 default_size = 5000;

static char log_text[4096];

static void log_add(const char *text)
{
    strncat(log_text, text, sizeof log_text - strlen(log_text) - 1);
}

static const char *area_name(const void *dest)
{
    static const struct {
        const void *at;
        const char *name;
    } areas[] = {
        {MODULE_AREA, "MODULE"},    {FIELD_AREA, "FIELD"},
        {TIKAL_AREA, "TIKAL"},      {EXTRA_AREA, "EXTRA"},
        {MOTION_AREA, "MOTION"},    {SONIC_BOARD_AREA, "SBOARD"},
        {TAILS_BOARD_AREA, "TBOARD"}, {WORK_AREA, "WORK"},
        {SET_AREA_0, "SET0"},       {SET_AREA_1, "SET1"},
        {SET_AREA_2, "SET2"},       {SET_AREA_3, "SET3"},
        {SET_AREA_4, "SET4"},       {SET_AREA_5, "SET5"},
        {CAMERA_AREA_0, "CAM0"},    {CAMERA_AREA_1, "CAM1"},
        {CAMERA_AREA_2, "CAM2"},    {CAMERA_AREA_3, "CAM3"},
        {CAMERA_AREA_4, "CAM4"},    {CAMERA_AREA_5, "CAM5"},
    };
    int i;

    for (i = 0; i < (int)(sizeof areas / sizeof areas[0]); i++) {
        if (areas[i].at == dest) {
            return areas[i].name;
        }
    }
    return "?";
}

static struct disc_file *disc_find(const char *name)
{
    int i;

    for (i = 0; i < disc_count; i++) {
        if (strcmp(disc[i].name, name) == 0) {
            return &disc[i];
        }
    }
    if (disc_count == DISC_FILES) {
        return &disc[0];
    }
    strcpy(disc[disc_count].name, name);
    disc[disc_count].size = default_size;
    return &disc[disc_count++];
}

static void disc_size(const char *name, Sint32 size)
{
    disc_find(name)->size = size;
}

static GDFS open_handles[32];
static int closes;
static GDFS closed[32];

GDFS gdFsOpen(const char *fname, GDFS_DIRREC gf_dirrec)
{
    int i;
    int call = opens++;

    (void)gf_dirrec;
    if (log_text[0] != '\0') {
        log_add(" ");
    }
    log_add(fname);
    for (i = 0; i < missing_count; i++) {
        if (strcmp(missing[i], fname) == 0) {
            log_add("!");
            return NULL;
        }
    }
    if (call == fail_open_at) {
        log_add("!");
        return NULL;
    }
    open_handles[call & 31] = (GDFS)disc_find(fname);
    return open_handles[call & 31];
}

Bool gdFsGetFileSize(GDFS gdfs, Sint32 *fsize)
{
    if (size_fails) {
        return FALSE;
    }
    *fsize = ((struct disc_file *)gdfs)->size;
    return TRUE;
}

struct read_call {
    GDFS file;
    Sint32 sectors;
    void *dest;
};
static struct read_call reads[64];
static int read_count;
/* results for the reads in turn, past which they read GDD_ERR_OK */
static Sint32 read_results[8];
static int read_results_count;

Sint32 gdFsRead(GDFS gdfs, Sint32 nsct, void *buf)
{
    struct read_call call = {gdfs, nsct, buf};
    int index = read_count++;
    Sint32 result;

    reads[index & 63] = call;
    if (buf != WORK_AREA) {
        log_add("@");
        log_add(area_name(buf));
    }
    result = index < read_results_count ? read_results[index]
                                        : ((struct disc_file *)gdfs)->read_error;
    /* the file system calls its error callback, the game's
     * loader_note_error, with each error */
    if (result != GDD_ERR_OK) {
        loader_note_error(NULL, result);
    }
    return result;
}

static struct read_call requests[16];
static int request_count;

Sint32 gdFsReqRd32(GDFS gdfs, Sint32 nsct, void *buf)
{
    struct read_call call = {gdfs, nsct, buf};

    requests[request_count++ & 15] = call;
    return GDD_ERR_OK;
}

void gdFsClose(GDFS gdfs)
{
    closed[closes++ & 31] = gdfs;
}

/* gdFsGetStat's results in turn; past them, stat */
static Sint32 stats[8];
static int stat_count;
static int stat_calls;
static Sint32 stat = GDD_STAT_COMPLETE;

Sint32 gdFsGetStat(GDFS gdfs)
{
    int call = stat_calls++;

    (void)gdfs;
    return call < stat_count ? stats[call] : stat;
}

static int stops;

Sint32 gdFsStopRd(GDFS gdfs)
{
    (void)gdfs;
    stops++;
    return GDD_ERR_OK;
}

static Sint32 drive_stat = 0x01;
static int drive_requests;

Sint32 gdFsGetDrvStat(void)
{
    return drive_stat;
}

Sint32 gdFsReqDrvStat(void)
{
    drive_requests++;
    return 0;
}

/* ---- the rest of the console -------------------------------------------- */

static void *decoded_from;
static int decodes;

Sint32 prs_decompress(void *from, void *to)
{
    decoded_from = from;
    decodes++;
    log_add(">");
    log_add(area_name(to));
    return 0x1234;
}

static void *written_back;
static Uint32 written_size;

void syCacheOCWB(void *address, Uint32 size)
{
    written_back = address;
    written_size = size;
}

static int icache_clears;

void syCacheICI_P2_(void)
{
    icache_clears++;
}

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static int character;

int get_character(void)
{
    return character;
}

/* the ways the game ends: the boot ROM, and port_stop's stop */
static jmp_buf ended;
static int exits;
static int system_exits;
static char stop_what[32];
static char stop_name[40];
static Uint32 stop_number;
static int frames;
static int card_updates;

void sbExitSystem(void)
{
    system_exits++;
}

void syBtExit(void)
{
    exits++;
    longjmp(ended, 1);
}

void port_stop(const char *what, const char *name, Uint32 number)
{
    strcpy(stop_what, what);
    strcpy(stop_name, name != NULL ? name : "");
    stop_number = number;
    longjmp(ended, 2);
}

/* a card save that ends after a few frames */
void card_frame_update(void)
{
    card_updates++;
}

void frame_wait(void)
{
    if (++frames == 3) {
        card_saving = 0;
    }
}

/* how call ended: 0 when it returned, 1 at the boot ROM, 2 at port_stop */
#define ENDS(call)                                                             \
    ({                                                                         \
        int how_ = setjmp(ended);                                              \
        if (how_ == 0) {                                                       \
            call;                                                              \
        }                                                                      \
        how_;                                                                  \
    })

/* ---- whole files -------------------------------------------------------- */

TEST(read_file_takes_whole_sectors)
{
    static const struct {
        Sint32 size;
        Sint32 sectors;
    } sizes[] = {{0, 0},    {1, 1},    {2047, 1}, {2048, 1},
                 {2049, 2}, {4096, 2}, {4097, 3}, {0x1fffff, 1024}};
    int i;

    for (i = 0; i < 8; i++) {
        read_count = 0;
        disc_size("a.bin", sizes[i].size);
        CHECK_INT(loader_read_file("a.bin", SET_AREA_0), 0);
        CHECK_INT(reads[0].sectors, sizes[i].sectors);
        CHECK_PTR(reads[0].dest, SET_AREA_0);
    }
    CHECK_INT(SECTORS(2049), 2);
    CHECK_INT(SECTORS(0), 0);
}

TEST(read_file_closes_its_file)
{
    CHECK_INT(loader_read_file("a.bin", SET_AREA_0), 0);
    CHECK_INT(closes, 1);
    CHECK_PTR(closed[0], open_handles[0]);
    CHECK_PTR(loader_file, open_handles[0]);
}

TEST(read_file_that_wont_open)
{
    missing[missing_count++] = "a.bin";
    CHECK_INT(loader_read_file("a.bin", SET_AREA_0), -1);
    CHECK_INT(read_count, 0);
    CHECK_INT(closes, 0);
}

TEST(read_file_whose_size_query_fails)
{
    /* this side returns as a failed open does, and closes the file */
    size_fails = TRUE;
    CHECK_INT(loader_read_file("a.bin", SET_AREA_0), -1);
    CHECK_INT(read_count, 0);
    CHECK_INT(closes, 1);
}

TEST(read_file_that_fails_to_read_stops_the_game)
{
    disc_find("a.bin")->read_error = -1;
    CHECK_INT(ENDS(loader_read_file("a.bin", SET_AREA_0)), 2);
    CHECK_STR(stop_what, "READ");
    CHECK_STR(stop_name, "a.bin");
    CHECK_INT(stop_number, 0xffffffffU);
}

TEST(file_size)
{
    disc_size("a.bin", 12345);
    CHECK_INT(loader_file_size("a.bin"), 12345);
    CHECK_INT(closes, 1);
    disc_size("a.bin", 0);
    CHECK_INT(loader_file_size("a.bin"), 0);
    size_fails = TRUE;
    CHECK_INT(loader_file_size("a.bin"), -1);
    CHECK_INT(closes, 3);
    missing[missing_count++] = "b.bin";
    CHECK_INT(loader_file_size("b.bin"), -1);
    CHECK_INT(closes, 3);
}

/* ---- PRS files ---------------------------------------------------------- */

TEST(read_prs_through_the_work_area)
{
    disc_size("x.PRS", 4096);
    CHECK_INT(loader_read_prs("x.PRS", MODULE_AREA), 0);
    CHECK_PTR(reads[0].dest, WORK_AREA);
    CHECK_INT(reads[0].sectors, 2);
    CHECK_PTR(decoded_from, WORK_AREA);
    CHECK_STR(log_text, "x.PRS>MODULE");
    /* the decoded bytes go back to RAM before the instruction cache clears */
    CHECK_PTR(written_back, MODULE_AREA);
    CHECK_INT(written_size, 0x1234);
    CHECK_INT(icache_clears, 1);
}

TEST(read_prs_that_wont_open)
{
    missing[missing_count++] = "x.PRS";
    CHECK_INT(loader_read_prs("x.PRS", MODULE_AREA), -1);
    CHECK_INT(decodes, 0);
    CHECK_PTR(written_back, NULL);
    /* the cache clears either way */
    CHECK_INT(icache_clears, 1);
}

TEST(must_reads_return_0)
{
    CHECK_INT(loader_must_read_prs("x.PRS", MODULE_AREA), 0);
    CHECK_INT(loader_must_read_file("a.bin", SET_AREA_0), 0);
}

TEST(must_read_prs_that_wont_open_stops_the_game)
{
    missing[missing_count++] = "x.PRS";
    CHECK_INT(ENDS(loader_must_read_prs("x.PRS", MODULE_AREA)), 2);
    CHECK_STR(stop_what, "OPEN");
    CHECK_STR(stop_name, "x.PRS");
    CHECK_INT(stop_number, 0);
}

TEST(must_read_file_that_wont_open_stops_the_game)
{
    missing[missing_count++] = "a.bin";
    CHECK_INT(ENDS(loader_must_read_file("a.bin", SET_AREA_0)), 2);
    CHECK_STR(stop_what, "OPEN");
    CHECK_STR(stop_name, "a.bin");
}

/* ---- reads the game can't go on without ---------------------------------- */

static GDFS file_of(const char *name)
{
    return (GDFS)disc_find(name);
}

TEST(must_read_once_it_reads)
{
    loader_must_read_tries(file_of("a.bin"), "a.bin", 3, SET_AREA_2, 4);
    CHECK_INT(read_count, 1);
    CHECK_INT(reads[0].sectors, 3);
    CHECK_PTR(reads[0].dest, SET_AREA_2);
    CHECK_INT(stat_calls, 0);
}

TEST(must_read_tries_again_from_the_same_sector)
{
    read_results[0] = -2;
    read_results[1] = -2;
    read_results_count = 2;
    loader_must_read_tries(file_of("a.bin"), "a.bin", 3, SET_AREA_2, 3);
    CHECK_INT(read_count, 3);
    CHECK_INT(reads[2].sectors, 3);
    CHECK_PTR(reads[2].dest, SET_AREA_2);
}

TEST(must_read_that_fails_every_try)
{
    read_results[0] = -2;
    read_results[1] = -3;
    read_results_count = 2;
    CHECK_INT(ENDS(loader_must_read_tries(file_of("a.bin"), "a.bin", 3,
                                          SET_AREA_2, 2)),
              2);
    CHECK_INT(read_count, 2);
    CHECK_STR(stop_what, "READ");
    /* the last try's error */
    CHECK_INT(stop_number, (Uint32)-3);
}

TEST(must_read_with_one_try)
{
    read_results[0] = -2;
    read_results_count = 1;
    CHECK_INT(ENDS(loader_must_read(file_of("a.bin"), "a.bin", 1, SET_AREA_2)),
              2);
    CHECK_INT(read_count, 1);
}

TEST(must_read_with_no_tries_fails_without_reading)
{
    CHECK_INT(ENDS(loader_must_read_tries(file_of("a.bin"), "a.bin", 1,
                                          SET_AREA_2, 0)),
              2);
    CHECK_INT(read_count, 0);
    CHECK_INT(stop_number, GDD_ERR_OK);
}

TEST(failed_read_still_running_is_stopped)
{
    static const Sint32 running[] = {GDD_STAT_READ, GDD_STAT_BUSY};
    int i;

    for (i = 0; i < 2; i++) {
        stops = 0;
        stat_calls = 0;
        read_count = 0;
        stats[0] = running[i];
        stats[1] = GDD_STAT_COMPLETE;
        stat_count = 2;
        read_results[0] = -2;
        read_results_count = 1;
        loader_must_read_tries(file_of("a.bin"), "a.bin", 1, SET_AREA_0, 2);
        CHECK_INT(stops, 1);
        CHECK_INT(read_count, 2);
    }
}

TEST(failed_read_that_has_ended_isnt_stopped)
{
    static const Sint32 ended_stats[] = {GDD_STAT_IDLE, GDD_STAT_COMPLETE,
                                         GDD_STAT_SEEK, GDD_STAT_ERR,
                                         GDD_STAT_FATAL};
    int i;

    for (i = 0; i < 5; i++) {
        stops = 0;
        stat_calls = 0;
        read_count = 0;
        stat = ended_stats[i];
        read_results[0] = -2;
        read_results_count = 1;
        loader_must_read_tries(file_of("a.bin"), "a.bin", 1, SET_AREA_0, 2);
        CHECK_INT(stops, 0);
        CHECK_INT(stat_calls, 1);
    }
}

TEST(read_that_wont_stop_stops_the_game)
{
    static const Sint32 running[] = {GDD_STAT_READ, GDD_STAT_BUSY};
    int i;

    for (i = 0; i < 2; i++) {
        stat = running[i];
        read_results[0] = -7;
        read_results_count = 1;
        read_count = 0;
        CHECK_INT(ENDS(loader_must_read_tries(file_of("a.bin"), "a.bin", 1,
                                              SET_AREA_0, 3)),
                  2);
        CHECK_STR(stop_what, "READ RUNS ON");
        CHECK_INT(stop_number, (Uint32)-7);
        CHECK_INT(read_count, 1);
    }
}

TEST(opened_tray_ends_the_tries_and_leaves_for_the_boot_rom)
{
    static const Sint32 errors[] = {GDD_ERR_TRAYOPEND, GDD_ERR_UNITATTENT};
    int i;

    for (i = 0; i < 2; i++) {
        loader_error_flag = FALSE;
        read_count = 0;
        exits = 0;
        read_results[0] = errors[i];
        read_results_count = 1;
        CHECK_INT(ENDS(loader_must_read_tries(file_of("a.bin"), "a.bin", 1,
                                              SET_AREA_0, 5)),
                  1);
        CHECK_INT(read_count, 1);
        CHECK_INT(loader_error_flag, TRUE);
        CHECK_INT(system_exits, i + 1);
        CHECK_INT(exits, 1);
    }
}

TEST(failure_at_an_open_drive_leaves_for_the_boot_rom)
{
    drive_stat = GDD_DRVSTAT_OPEN;
    CHECK_INT(ENDS(loader_failed("OPEN", "a.bin", 0)), 1);
    CHECK_INT(loader_error_flag, TRUE);
    CHECK_INT(exits, 1);
}

TEST(failure_waits_out_a_card_save)
{
    loader_error_flag = TRUE;
    card_saving = 1;
    drive_stat = 0x01;
    CHECK_INT(ENDS(loader_failed("READ", "a.bin", -2)), 1);
    /* three frames, the card's and the main loop's, then out */
    CHECK_INT(frames, 3);
    CHECK_INT(card_updates, 3);
    CHECK_INT(exits, 1);
}

/* ---- the drive ---------------------------------------------------------- */

TEST(note_error_flags_a_tray_or_a_new_disc)
{
    static const Sint32 others[] = {GDD_ERR_OK, -1, -22, -24, -32, -34, 5};
    int i;

    for (i = 0; i < 7; i++) {
        loader_note_error(NULL, others[i]);
        CHECK_INT(loader_error_flag, FALSE);
    }
    loader_note_error(NULL, GDD_ERR_TRAYOPEND);
    CHECK_INT(loader_error_flag, TRUE);
    loader_error_flag = FALSE;
    loader_note_error(NULL, GDD_ERR_UNITATTENT);
    CHECK_INT(loader_error_flag, TRUE);
    /* nothing clears it */
    loader_note_error(NULL, GDD_ERR_OK);
    CHECK_INT(loader_error_flag, TRUE);
}

TEST(poll_drive_asks_again_while_open_or_busy)
{
    static const struct {
        Sint32 stat;
        int asks;
    } stats_table[] = {{GDD_DRVSTAT_OPEN, 1}, {GDD_DRVSTAT_BUSY, 1},
                       {0x01, 0},           {0x02, 0},
                       {0x05, 0},           {0x07, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        drive_requests = 0;
        drive_stat = stats_table[i].stat;
        loader_poll_drive();
        CHECK_INT(drive_requests, stats_table[i].asks);
    }
    CHECK_INT(exits, 0);
}

TEST(poll_drive_leaves_after_an_error_unless_a_card_saves)
{
    loader_error_flag = TRUE;
    card_saving = 1;
    drive_stat = GDD_DRVSTAT_OPEN;
    loader_poll_drive();
    CHECK_INT(exits, 0);
    CHECK_INT(drive_requests, 1);
    card_saving = 0;
    CHECK_INT(ENDS(loader_poll_drive()), 1);
    CHECK_INT(system_exits, 1);
    CHECK_INT(drive_requests, 1);
}

/* ---- a stage's files ---------------------------------------------------- */

static void check_stage(int stage, const char *expected)
{
    log_text[0] = '\0';
    stage_act = (Uint16)STAGE_ACT(stage, 0);
    loader_read_stage_files();
    CHECK_STR(log_text, expected);
}

#define SET3(s, a, b, c)                                                       \
    "set" a s ".bin@SET0 set" b s ".bin@SET1 set" c s ".bin@SET2"
#define CAM3(s, a, b, c)                                                       \
    "cam" a s ".bin@CAM0 cam" b s ".bin@CAM1 cam" c s ".bin@CAM2"
#define ACTION_STAGE(prs, n)                                                   \
    prs ">MODULE " SET3("S", n "00", n "01", n "02") " "                       \
        CAM3("S", n "00", n "01", n "02")
#define FOUR_ACTS(prs, n)                                                      \
    prs ">MODULE " SET3("S", n "00", n "01", n "02") " set" n "03S.bin@SET3 "  \
        CAM3("S", n "00", n "01", n "02") " cam" n "03S.bin@CAM3"
#define SIX(kind, s, n, area)                                                  \
    kind n "0" s ".bin@" area "0 " kind n "1" s ".bin@" area "1 " kind n       \
         "2" s ".bin@" area "2 " kind n "3" s ".bin@" area "3 " kind n "4" s   \
         ".bin@" area "4 " kind n "5" s ".bin@" area "5"

TEST(action_stages)
{
    check_stage(STAGE_BEACH, ACTION_STAGE("stg01.PRS", "01"));
    check_stage(STAGE_WINDY, ACTION_STAGE("stg02.PRS", "02"));
    check_stage(STAGE_TWINKLE, ACTION_STAGE("stg03.PRS", "03"));
    check_stage(STAGE_HIGHWAY, ACTION_STAGE("stg04.PRS", "04"));
    check_stage(STAGE_MOUNTAIN, ACTION_STAGE("stg05.PRS", "05"));
    check_stage(STAGE_SKY_DECK, ACTION_STAGE("stg06.PRS", "06"));
    check_stage(STAGE_RUIN, ACTION_STAGE("stg07.PRS", "07"));
    check_stage(STAGE_ICECAP, FOUR_ACTS("stg08.PRS", "08"));
    check_stage(STAGE_CASINO, FOUR_ACTS("stg09.PRS", "09"));
    check_stage(STAGE_FINAL, FOUR_ACTS("stg10.PRS", "10"));
    check_stage(STAGE_SHELTER, FOUR_ACTS("stg12.PRS", "12"));
}

TEST(practice_stage)
{
    check_stage(STAGE_PRACTICE, "stg00.PRS>MODULE set0000S.bin@SET0 "
                                "set0001S.bin@SET1 cam0000S.bin@CAM0");
}

TEST(boss_stages)
{
#ifdef SA_US
    check_stage(STAGE_CHAOS0,
                "b_chaos0.PRS>MODULE set1500S.bin@SET0 cam0000S.bin@CAM0");
#else
    check_stage(STAGE_CHAOS0,
                "b_chaos0.PRS>MODULE set1500S.bin@SET0 camb000S.bin@CAM0");
#endif
    check_stage(STAGE_CHAOS2,
                "b_chaos2.PRS>MODULE set1600S.bin@SET0 cam0000S.bin@CAM0");
    check_stage(STAGE_CHAOS4,
                "b_chaos4.PRS>MODULE set1700S.bin@SET0 cam0000S.bin@CAM0");
    check_stage(STAGE_CHAOS6, "b_chaos6.PRS>MODULE set1800S.bin@SET0 "
                              "set1801S.bin@SET1 cam0000S.bin@CAM0");
    check_stage(STAGE_CHAOS7, "b_chaos7.PRS>MODULE set1900S.bin@SET0 "
                              "cam1900S.bin@CAM0 TIKAL_PROG.PRS>TIKAL");
    check_stage(STAGE_EGGMOBILE1,
                "b_egm1.PRS>MODULE setegm1S.bin@SET0 cam0000S.bin@CAM0");
    check_stage(STAGE_EGGMOBILE2,
                "b_egm2.PRS>MODULE setegm2S.bin@SET0 cam0000S.bin@CAM0");
    check_stage(STAGE_EGGMOBILE3,
                "b_egm3.PRS>MODULE setegm3S.bin@SET0 cam0000S.bin@CAM0");
    check_stage(STAGE_EGGMANROBO,
                "b_robo.PRS>MODULE setzeroS.bin@SET0 cam0000S.bin@CAM0");
    check_stage(STAGE_E101,
                "b_e101.PRS>MODULE sete101S.bin@SET0 cam0000S.bin@CAM0");
    check_stage(STAGE_E101_R,
                "b_e101_r.PRS>MODULE sete101rS.bin@SET0 cam0000S.bin@CAM0");
}

TEST(adventure_fields)
{
    static const int squares[] = {STAGE_STATION_SQUARE, STAGE_STATION_SQUARE_2,
                                  STAGE_STATION_SQUARE_3};
    int i;

    for (i = 0; i < 3; i++) {
        check_stage(squares[i], "adv00.PRS>MODULE " SIX("set", "S", "SS0",
                                                        "SET") " " SIX("cam", "S", "SS0", "CAM"));
    }
    check_stage(STAGE_EGG_CARRIER,
                "adv01obj.PRS>MODULE adv0100.PRS>FIELD " SIX(
                    "set", "S", "EC0", "SET") " " SIX("cam", "S", "EC0", "CAM"));
    check_stage(STAGE_EGG_CARRIER_INSIDE,
                "adv01obj.PRS>MODULE adv0130.PRS>FIELD " SIX(
                    "set", "S", "EC3", "SET") " " SIX("cam", "S", "EC3", "CAM"));
    check_stage(STAGE_MYSTIC_RUINS,
                "adv02.PRS>MODULE set" "MR00S.bin@SET0 setMR01S.bin@SET1 "
                "setMR02S.bin@SET2 setMR03S.bin@SET3 camMR00S.bin@CAM0 "
                "camMR01S.bin@CAM1 camMR02S.bin@CAM2 camMR03S.bin@CAM3 "
                "FOG_MR02.bin@CAM5");
    check_stage(STAGE_PAST, "adv03.PRS>MODULE setPast00S.bin@SET0 "
                            "setPast01S.bin@SET1 setPast02S.bin@SET2 "
                            "camPast00S.bin@CAM0 camPast01S.bin@CAM1 "
                            "camPast02S.bin@CAM2 TIKAL_PROG.PRS>TIKAL");
}

TEST(mini_games)
{
    check_stage(STAGE_CART, "minicart.PRS>MODULE " SIX("set", "S", "MCart0",
                                                       "SET") " " SIX("cam", "S", "MCart0", "CAM"));
    check_stage(STAGE_SHOOTING1, "shooting.PRS>MODULE shtpath1.PRS>EXTRA "
                                 "setSht1S.bin@SET0 camSht1S.bin@CAM0");
    check_stage(STAGE_SHOOTING2, "shooting.PRS>MODULE shtpath2.PRS>EXTRA "
                                 "setSht2S.bin@SET0 camSht2S.bin@CAM0");
}

#define BOARD_FILES(s)                                                         \
    "setSBoard00" s ".bin@SET0 setSBoard01" s ".bin@SET1 camSBoard00" s        \
    ".bin@CAM0 camSBoard01" s ".bin@CAM1"

TEST(sand_hill_reads_the_board_motions_for_sonic_and_tails)
{
    character = CHARACTER_SONIC;
    check_stage(STAGE_SUNABOARD, "sboard.PRS>MODULE s_sbmot.PRS>SBOARD "
                                 "m_sbmot.PRS>TBOARD " BOARD_FILES("S"));
    character = CHARACTER_TAILS;
    check_stage(STAGE_SUNABOARD, "sboard.PRS>MODULE s_sbmot.PRS>SBOARD "
                                 "m_sbmot.PRS>TBOARD " BOARD_FILES("M"));
    character = CHARACTER_KNUCKLES;
    check_stage(STAGE_SUNABOARD, "sboard.PRS>MODULE " BOARD_FILES("K"));
}

#ifdef SA_US
#define LCD_FOR(english) ((english) ? "samp_lcd.PRS" : "samp_lcd_j.PRS")
#else
#define LCD_FOR(english) "samp_lcd.PRS"
#endif

static void check_garden(int stage, const char *garden, int english)
{
    char expected[256];

#ifdef SA_US
    us_language_8c754bfc = english;
#endif
    strcpy(expected, "al_main.PRS>MODULE ");
    strcat(expected, LCD_FOR(english));
    strcat(expected, ">SET1 al_garden0");
    strcat(expected, garden);
    strcat(expected, ".PRS>EXTRA setGarden0");
    strcat(expected, garden);
    strcat(expected, "S.bin@SET0 camGarden0");
    strcat(expected, garden);
    strcat(expected, "S.bin@CAM0");
    check_stage(stage, expected);
}

TEST(gardens_by_language)
{
    int english;

    for (english = 0; english < 3; english++) {
        check_garden(STAGE_ALIFE_SS, "0", english);
        check_garden(STAGE_ALIFE_EG, "1", english);
        check_garden(STAGE_ALIFE_MR, "2", english);
    }
}

TEST(chao_race)
{
    check_stage(STAGE_ALIFE_RACE,
                "al_main.PRS>MODULE al_race.PRS>EXTRA setAL_Race00S.bin@SET0 "
                "setAL_Race01S.bin@SET1 camAL_Race00S.bin@CAM0 "
                "camAL_Race01S.bin@CAM1");
}

TEST(only_the_stage_byte_picks_the_files)
{
    log_text[0] = '\0';
    stage_act = STAGE_ACT(STAGE_CHAOS2, 0xff);
    loader_read_stage_files();
    CHECK_STR(log_text,
              "b_chaos2.PRS>MODULE set1600S.bin@SET0 cam0000S.bin@CAM0");
}

TEST(each_characters_set_and_camera_files)
{
    static const char *suffixes[CHARACTER_COUNT] = {"S",  "EG", "M", "K",
                                                    "TI", "A",  "E", "B"};
    int c;

    for (c = 0; c < CHARACTER_COUNT; c++) {
        char expected[128];

        character = c;
        strcpy(expected, "b_chaos4.PRS>MODULE set1700");
        strcat(expected, suffixes[c]);
        strcat(expected, ".bin@SET0 cam0000");
        strcat(expected, suffixes[c]);
        strcat(expected, ".bin@CAM0");
        check_stage(STAGE_CHAOS4, expected);
    }
}

TEST(last_story_reads_its_own_sets_but_the_characters_cameras)
{
    last_story = TRUE;
    character = CHARACTER_KNUCKLES;
    check_stage(STAGE_CHAOS4,
                "b_chaos4.PRS>MODULE set1700L.bin@SET0 cam0000K.bin@CAM0");
}

TEST(missing_set_and_camera_files_read_sonics)
{
    character = CHARACTER_BIG;
    missing[missing_count++] = "set1700B.bin";
    missing[missing_count++] = "cam0000B.bin";
    check_stage(STAGE_CHAOS4, "b_chaos4.PRS>MODULE set1700B.bin! "
                              "set1700S.bin@SET0 cam0000B.bin! "
                              "cam0000S.bin@CAM0");
}

TEST(missing_last_story_set_reads_sonics)
{
    last_story = TRUE;
    missing[missing_count++] = "set1700L.bin";
    check_stage(STAGE_CHAOS4, "b_chaos4.PRS>MODULE set1700L.bin! "
                              "set1700S.bin@SET0 cam0000S.bin@CAM0");
}

TEST(missing_sonics_file_too_is_left_unread)
{
    character = CHARACTER_AMY;
    missing[missing_count++] = "set1700A.bin";
    missing[missing_count++] = "set1700S.bin";
    check_stage(STAGE_CHAOS4, "b_chaos4.PRS>MODULE set1700A.bin! "
                              "set1700S.bin! cam0000A.bin@CAM0");
}

TEST(missing_stage_program_stops_the_game)
{
    missing[missing_count++] = "stg01.PRS";
    stage_act = STAGE_ACT(STAGE_BEACH, 0);
    CHECK_INT(ENDS(loader_read_stage_files()), 2);
    CHECK_STR(stop_what, "OPEN");
    CHECK_STR(stop_name, "stg01.PRS");
}

TEST(missing_fog_stops_the_game)
{
    missing[missing_count++] = "FOG_MR02.bin";
    stage_act = STAGE_ACT(STAGE_MYSTIC_RUINS, 0);
    CHECK_INT(ENDS(loader_read_stage_files()), 2);
    CHECK_STR(stop_name, "FOG_MR02.bin");
}

/* ---- motions ------------------------------------------------------------ */

TEST(each_characters_motions)
{
    static const struct {
        int character;
        const char *log;
    } motions[] = {
        {CHARACTER_SONIC, "s_mot.PRS>MOTION"},
        {CHARACTER_TAILS, "s_mot.PRS>MOTION"},
        {CHARACTER_KNUCKLES, "k_mot.PRS>MOTION"},
        {CHARACTER_AMY, "a_mot.PRS>MOTION"},
        {CHARACTER_E102, "e_mot.PRS>MOTION"},
        {CHARACTER_BIG, "b_mot.PRS>MOTION"},
    };
    int i;

    for (i = 0; i < 6; i++) {
        log_text[0] = '\0';
        loader_read_character_motions(motions[i].character);
        CHECK_STR(log_text, motions[i].log);
    }
}

TEST(missing_motions_stop_the_game)
{
    missing[missing_count++] = "k_mot.PRS";
    CHECK_INT(ENDS(loader_read_character_motions(CHARACTER_KNUCKLES)), 2);
    CHECK_STR(stop_name, "k_mot.PRS");
}

/* ---- loader_read_alloc -------------------------------------------------- */

TEST(read_alloc_reads_into_a_block_of_whole_sectors)
{
    Uint8 *memory;

    disc_size("a.bin", 2049);
    memory = loader_read_alloc("a.bin", 77);
    CHECK(memory != NULL);
    CHECK_PTR(reads[0].dest, memory);
    CHECK_INT(reads[0].sectors, 2);
    /* the whole sectors are this side's: ASan finds any overrun */
    memset(memory, 0x5a, 2 * SECTOR_SIZE);
    loader_free(memory);
}

TEST(read_alloc_of_a_missing_file)
{
    missing[missing_count++] = "a.bin";
    CHECK_PTR(loader_read_alloc("a.bin", 0), NULL);
    CHECK_INT(read_count, 0);
}

TEST(read_alloc_whose_size_query_fails)
{
    size_fails = TRUE;
    CHECK_PTR(loader_read_alloc("a.bin", 0), NULL);
    CHECK_INT(read_count, 0);
}

TEST(read_alloc_whose_read_wont_open)
{
    /* the size query opens it, the read doesn't */
    fail_open_at = 1;
    CHECK_PTR(loader_read_alloc("a.bin", 0), NULL);
    CHECK_INT(opens, 2);
    CHECK_INT(read_count, 0);
}

TEST(read_alloc_of_an_empty_file)
{
    void *memory;

    disc_size("a.bin", 0);
    memory = loader_read_alloc("a.bin", 0);
    CHECK_INT(reads[0].sectors, 0);
    loader_free(memory);
}

/* ---- the read queue ----------------------------------------------------- */

static Uint8 dests[17][32] __attribute__((aligned(32)));

TEST(queue_starts_empty)
{
    read_queue_init();
    CHECK_INT(read_queue_selected_slot(), 0);
    read_queue_serve();
    CHECK_INT(opens, 0);
    CHECK_INT(read_queue_selected_slot(), 0);
}

TEST(queue_holds_16)
{
    char name[32];
    int i;

    read_queue_init();
    for (i = 0; i < 16; i++) {
        sprintf(name, "f%d.bin", i);
        CHECK_INT(read_queue_add(name, dests[i]), TRUE);
    }
    CHECK_INT(read_queue_add("full.bin", dests[16]), FALSE);
    CHECK_INT(read_queue_selected_slot(), 0);
    CHECK_STR(read_queue[15].name, "f15.bin");
}

TEST(queue_takes_a_31_character_name)
{
    static const char longest[] = "abcdefghijklmnopqrstuvwxyz01234";

    read_queue_init();
    CHECK_INT((int)strlen(longest), 31);
    read_queue_add((char *)longest, dests[0]);
    CHECK_STR(read_queue[0].name, longest);
}

TEST(serve_starts_the_lowest_waiting_read)
{
    read_queue_init();
    disc_size("a.bin", 4097);
    read_queue_add("a.bin", dests[0]);
    read_queue_add("b.bin", dests[1]);
    read_queue_serve();
    CHECK_INT(read_queue_selected_slot(), 1);
    CHECK_STR(log_text, "a.bin");
    CHECK_INT(request_count, 1);
    CHECK_INT(requests[0].sectors, 3);
    CHECK_PTR(requests[0].dest, dests[0]);
    CHECK_INT(read_queue[0].state, READ_READING);
    CHECK_INT(read_queue[1].state, READ_WAITING);
}

TEST(serve_waits_while_the_read_runs)
{
    read_queue_init();
    read_queue_add("a.bin", dests[0]);
    read_queue_add("b.bin", dests[1]);
    read_queue_serve();
    stat = GDD_STAT_READ;
    read_queue_serve();
    read_queue_serve();
    CHECK_INT(opens, 1);
    CHECK_INT(closes, 0);
    CHECK_INT(read_queue_selected_slot(), 1);
}

TEST(serve_moves_on_once_the_read_ends)
{
    static const Sint32 endings[] = {GDD_STAT_COMPLETE, GDD_STAT_IDLE,
                                     GDD_STAT_BUSY, GDD_STAT_FATAL};
    int i;

    for (i = 0; i < 4; i++) {
        log_text[0] = '\0';
        closes = 0;
        request_count = 0;
        read_queue_init();
        read_queue_add("a.bin", dests[0]);
        read_queue_add("b.bin", dests[1]);
        stat = GDD_STAT_READ;
        read_queue_serve();
        stat = endings[i];
        read_queue_serve();
        /* a's slot is free, and b starts in the same call */
        CHECK_INT(closes, 1);
        CHECK_INT(read_queue[0].state, READ_FREE);
        CHECK_INT(read_queue_selected_slot(), 2);
        CHECK_STR(log_text, "a.bin b.bin");
        CHECK_PTR(requests[1].dest, dests[1]);
    }
}

TEST(serve_with_nothing_more_to_read)
{
    read_queue_init();
    read_queue_add("a.bin", dests[0]);
    read_queue_serve();
    read_queue_serve();
    CHECK_INT(read_queue_selected_slot(), 0);
    CHECK_INT(closes, 1);
    read_queue_serve();
    CHECK_INT(closes, 1);
}

TEST(serve_starts_a_failed_read_again)
{
    read_queue_init();
    disc_size("a.bin", 100);
    read_queue_add("a.bin", dests[3]);
    read_queue_serve();
    stat = GDD_STAT_ERR;
    read_queue_serve();
    CHECK_INT(closes, 1);
    CHECK_STR(log_text, "a.bin a.bin");
    CHECK_INT(request_count, 2);
    CHECK_INT(requests[1].sectors, 1);
    CHECK_PTR(requests[1].dest, dests[3]);
    CHECK_INT(read_queue_selected_slot(), 1);
    CHECK_INT(read_queue[0].state, READ_READING);
}

TEST(serve_whose_retry_wont_open)
{
    read_queue_init();
    read_queue_add("a.bin", dests[0]);
    read_queue_add("b.bin", dests[1]);
    read_queue_serve();
    stat = GDD_STAT_ERR;
    missing[missing_count++] = "a.bin";
    read_queue_serve();
    CHECK_INT(request_count, 1);
    CHECK_INT(read_queue_selected_slot(), 1);
    /* b waits */
    CHECK_INT(read_queue[1].state, READ_WAITING);
}

TEST(serve_whose_open_fails_drops_the_read_next_call)
{
    read_queue_init();
    missing[missing_count++] = "a.bin";
    read_queue_add("a.bin", dests[0]);
    read_queue_add("b.bin", dests[1]);
    read_queue_serve();
    CHECK_INT(read_queue_selected_slot(), 1);
    CHECK_INT(request_count, 0);
    CHECK_INT(read_queue[0].state, READ_WAITING);
    read_queue_serve();
    CHECK_INT(read_queue[0].state, READ_FREE);
    CHECK_INT(read_queue_selected_slot(), 2);
    CHECK_INT(request_count, 1);
}

TEST(serve_takes_free_slots_in_order)
{
    read_queue_init();
    read_queue_add("a.bin", dests[0]);
    read_queue_add("b.bin", dests[1]);
    read_queue_add("c.bin", dests[2]);
    read_queue_serve();
    read_queue_serve();
    /* a's slot is free again: a new read takes it, ahead of c */
    read_queue_add("d.bin", dests[3]);
    CHECK_STR(read_queue[0].name, "d.bin");
    read_queue_serve();
    CHECK_INT(read_queue_selected_slot(), 1);
    CHECK_STR(log_text, "a.bin b.bin d.bin");
}

TEST(cancel_drops_every_read_and_closes_the_selected)
{
    read_queue_init();
    read_queue_add("a.bin", dests[0]);
    read_queue_add("b.bin", dests[1]);
    read_queue_serve();
    read_queue_cancel();
    CHECK_INT(closes, 1);
    CHECK_PTR(closed[0], read_queue_file);
    CHECK_INT(read_queue_selected_slot(), 0);
    CHECK_INT(read_queue[0].state, READ_FREE);
    CHECK_INT(read_queue[1].state, READ_FREE);
    read_queue_serve();
    CHECK_INT(opens, 1);
}

TEST(cancel_with_none_selected_closes_nothing)
{
    read_queue_init();
    read_queue_add("a.bin", dests[0]);
    read_queue_cancel();
    CHECK_INT(closes, 0);
    CHECK_INT(read_queue[0].state, READ_FREE);
}
