/* src/save/card.c: a memory card and a disc of the test's own, and what
 * the saves, the files, the light and its editor do with them */
#include <stdio.h>
#include <stdlib.h>

#include "check.h"
#include "fakes/dreamcast_memory.h"

#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

/* the console's symbols for two members, which the host doesn't need */
#define __asm__(...)
#include "save/card.c"
#undef __asm__

/* the card: its files by name, for one drive. a command runs until buStat
 * has said busy busy_for times, and only then takes its bytes */
struct file {
    char name[16];
    int drive, blocks;
    Uint8 data[16384];
};
static struct file files[8];
static int file_count, busy_for = 3, busy_left, polls;
static int find_at, find_drive;
static Bool save_refused, load_refused, header_refused, ready;
static BUS_BACKUPFILEHEADER header_seen;
static Sint32 flag_seen, saves_made, loads_made, asked_blocks;
static BUS_TIME time_seen;
static const void *saving_from;
static void *loading_to;
static int moving, moving_blocks;
static char icon[16] = "icon";

static struct file *file_named(int drive, const char *name)
{
    int i;

    for (i = 0; i < file_count; i++) {
        if (files[i].drive == drive && strncmp(files[i].name, name, 12) == 0) {
            return &files[i];
        }
    }
    return NULL;
}

static struct file *add_file(int drive, const char *name)
{
    struct file *file = file_named(drive, name);

    if (file == NULL) {
        CHECK(file_count < 8);
        file = &files[file_count++];
        strcpy(file->name, name);
        file->drive = drive;
    }
    return file;
}

static void finish(void)
{
    struct file *file = &files[moving];

    if (saving_from != NULL) {
        memcpy(file->data, saving_from, moving_blocks * 512);
        file->blocks = moving_blocks;
        saving_from = NULL;
    }
    if (loading_to != NULL) {
        memcpy(loading_to, file->data, moving_blocks * 512);
        loading_to = NULL;
    }
}

Sint32 buStat(Sint32 drive)
{
    CHECK_INT(drive, save_drive);
    polls++;
    if (busy_left > 0) {
        busy_left--;
        return -1;
    }
    finish();
    return 0;
}

Sint32 buIsReady(Sint32 drive)
{
    CHECK_INT(drive, save_drive);
    return ready;
}

static int init_drives;

Sint32 buInit(Sint32 capacity, Sint32 drives, void *work, BU_INITCALLBACK func)
{
    CHECK_INT(capacity, 15);
    CHECK(work != NULL);
    init_drives = drives;
    func();
    return 0;
}

static int disables;

void buDisableServer(void)
{
    disables++;
}

static BU_COMPLETECALLBACK complete_seen;
static BU_PROGRESSCALLBACK progress_seen;

void buSetCompleteCallback(BU_COMPLETECALLBACK func)
{
    complete_seen = func;
}

void buSetProgressCallback(BU_PROGRESSCALLBACK func)
{
    progress_seen = func;
}

static Sint32 info_result;

Sint32 buGetDiskInfo(Sint32 drive, BUS_DISKINFO *info)
{
    memset(info, 0, sizeof *info);
    info->free_blocks = 100 + drive;
    return info_result;
}

Sint32 buFindNextFile(Sint32 drive, char *name)
{
    for (; find_at < file_count; find_at++) {
        if (files[find_at].drive == drive) {
            strcpy(name, files[find_at++].name);
            return 0;
        }
    }
    return -1;
}

Sint32 buFindFirstFile(Sint32 drive, char *name)
{
    find_at = 0;
    find_drive = drive;
    return buFindNextFile(drive, name);
}

Sint32 buCalcBackupFileSize(Uint32 icons, Uint32 visual, Uint32 size)
{
    CHECK_INT(visual, BUD_VISUALTYPE_NONE);
    if (header_refused) {
        return BUD_ERR_INVALID_PARAM;
    }
    return (128 + (icons * 512) + size + 511) / 512;
}

Sint32 buMakeBackupFileImage(void *image, const BUS_BACKUPFILEHEADER *header)
{
    int start = 128 + (header->icon_num * 512);
    int blocks = (start + header->save_size + 511) / 512;

    header_seen = *header;
    memset(image, 0, blocks * 512);
    memcpy((char *)image + start, header->save_data, header->save_size);
    return blocks;
}

Sint32 buSaveFile(Sint32 drive, const char *name, const void *from,
                  Uint32 blocks, BUS_TIME *time, Uint32 flag)
{
    CHECK_INT(busy_left, 0);
    if (save_refused) {
        return BUD_ERR_DISK_FULL;
    }
    moving = add_file(drive, name) - files;
    saving_from = from;
    moving_blocks = blocks;
    time_seen = *time;
    flag_seen = flag;
    busy_left = busy_for;
    saves_made++;
    return 0;
}

Sint32 buGetFileSize(Sint32 drive, const char *name)
{
    struct file *file = file_named(drive, name);

    return file != NULL ? file->blocks : -251;
}

Sint32 buLoadFile(Sint32 drive, const char *name, void *to, Uint32 blocks)
{
    struct file *file = file_named(drive, name);

    CHECK_INT(busy_left, 0);
    loads_made++;
    asked_blocks = blocks;
    if (file == NULL || load_refused) {
        return BUD_ERR_FILE_NOT_FOUND;
    }
    moving = file - files;
    loading_to = to;
    moving_blocks = blocks;
    busy_left = busy_for;
    return 0;
}

Sint32 syRtcGetDate(SYS_RTC_DATE *date)
{
    date->year = 1999;
    date->month = 9;
    date->day = 8;
    date->hour = 7;
    date->minute = 6;
    date->second = 5;
    date->dayofweek = 3;
    return 0;
}

/* the saves */

static Bool sums_good = TRUE;

Bool save_check_all(struct save *save)
{
    CHECK_PTR(save, card_buffer + 128 + 1024);
    return sums_good;
}

/* the disc */

static struct {
    const char *name;
    int size;
    Uint8 fill;
} disc[4];
static char opened[4][16];
static int open_count, close_count, read_sectors, reading;
static void *read_dest;

GDFS gdFsOpen(const char *name, GDFS_DIRREC directory)
{
    int i;

    CHECK(open_count < 4);
    strcpy(opened[open_count++], name);
    for (i = 0; i < 4; i++) {
        if (disc[i].name != NULL && strcmp(disc[i].name, name) == 0) {
            reading = i;
            return (GDFS)&disc[i];
        }
    }
    return NULL;
}

Bool gdFsGetFileSize(GDFS file, Sint32 *size)
{
    *size = disc[reading].size;
    return TRUE;
}

void gdFsClose(GDFS file)
{
    close_count++;
}

void loader_must_read(GDFS file, const char *name, Sint32 sectors, void *dest)
{
    CHECK_STR(name, disc[reading].name);
    read_sectors = sectors;
    read_dest = dest;
    memset(dest, disc[reading].fill, disc[reading].size);
}

/* the screen */

static struct {
    Uint32 color;
    int at, step;
} letters[32];
static int letter_count;
static Uint32 text_color;

void text_set_color(Uint32 color)
{
    text_color = color;
}

void text_print_front(Int at, const char *string)
{
    CHECK(letter_count < 32);
    letters[letter_count].color = text_color;
    letters[letter_count].step = frame_step;
    letters[letter_count++].at = at;
}

static char screen[30][41];

void njPrintC(Int at, const char *string)
{
    int x = at >> 16, y = at & 0xffff;

    CHECK(y < 30);
    while (*string != 0) {
        if (x < 40) {
            screen[y][x] = *string;
        }
        x++;
        string++;
    }
}

void njPrintH(Int at, Uint32 value, Int digits)
{
    char text[16];

    snprintf(text, sizeof text, "%0*x", (int)digits, (unsigned)value);
    njPrintC(at, text);
}

void njPrintD(Int at, Int value, Int digits)
{
    char text[16];

    snprintf(text, sizeof text, "%*d", (int)digits, (int)value);
    njPrintC(at, text);
}

static void clear_screen(void)
{
    memset(screen, ' ', sizeof screen);
}

#define CHECK_SHOWN(x, y, text)                                                \
    do {                                                                       \
        char shown_[41] = {0};                                                 \
        memcpy(shown_, &screen[y][x], strlen(text));                           \
        CHECK_STR(shown_, text);                                               \
    } while (0)

static struct {
    NJS_POINT2 points[4];
    Uint32 colors[4];
    Float pri;
} shapes[2048];
static int shape_count, line_count;

static void keep_shape(NJS_POINT2COL *shape, int points, Float pri)
{
    int i;

    CHECK(shape_count < 2048);
    for (i = 0; i < points; i++) {
        shapes[shape_count].points[i] = shape->p[i];
        shapes[shape_count].colors[i] = shape->col[i].color;
    }
    shapes[shape_count++].pri = pri;
}

void njDrawPolygon2D(NJS_POINT2COL *shape, Int count, Float pri, Uint32 attr)
{
    CHECK_INT(count, 4);
    CHECK_INT(attr, NJD_FILL);
    keep_shape(shape, 4, pri);
}

void njDrawLine2D(NJS_POINT2COL *shape, Int count, Float pri, Uint32 attr)
{
    CHECK_INT(count, 1);
    CHECK_INT(attr, NJD_TRANSPARENT);
    line_count++;
    keep_shape(shape, 2, pri);
}

/* the light */

static NJS_VECTOR shade_dir, easy_dir, main_dir;
static Float easy_diffuse, easy_ambient, main_specular, main_ambient, main_g;

void draw_set_light(Float x, Float y, Float z)
{
    shade_dir.x = x;
    shade_dir.y = y;
    shade_dir.z = z;
}

void njSetEasyLight(Float x, Float y, Float z)
{
    easy_dir.x = x;
    easy_dir.y = y;
    easy_dir.z = z;
}

void njSetEasyLightIntensity(Float diffuse, Float ambient)
{
    easy_diffuse = diffuse;
    easy_ambient = ambient;
}

void njSetEasyLightColor(Float r, Float g, Float b)
{
}

void njCreateLight(NJS_LIGHT *light, Int type)
{
    CHECK_PTR(light, &light_main);
    CHECK_INT(type, NJD_PHONG_DIR);
}

void njSetLightIntensity(NJS_LIGHT *light, Float specular, Float diffuse,
                         Float ambient)
{
    main_specular = specular;
    main_ambient = ambient;
}

void njSetLightColor(NJS_LIGHT *light, Float r, Float g, Float b)
{
    main_g = g;
}

void njSetLightAngle(NJS_LIGHT *light, Angle inner, Angle outer)
{
    CHECK(inner < outer);
}

void njSetLightDirection(NJS_LIGHT *light, Float x, Float y, Float z)
{
    main_dir.x = x;
    main_dir.y = y;
    main_dir.z = z;
}

static NJS_LIGHT *deleted[32];
static int deleted_count;

void njDeleteLight(NJS_LIGHT *light)
{
    deleted[deleted_count++] = light;
}

static NJS_MATRIX balls[32];
static int ball_count;

void njEasyDrawObject(NJS_OBJECT *object)
{
    njGetMatrix(&balls[ball_count++]);
}

/* the scene */

static PDS_PERIPHERAL pad;
static struct task_work man;
static int stage_act;
static NJS_MATRIX stack[8];

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static void set_up(void)
{
    int i;

    njInitMatrix(stack, 8, 0);
    njUnitMatrix(NULL);
    per_info[0] = &pad;
    player_work[0] = &man;
    save_disabled = FALSE;
    for (i = 0; i < 16; i++) {
        card_hex_digits[i] = "0123456789ABCDEF"[i];
    }
    card_init();
    card_drives[save_drive].mounted = 1;
    clear_screen();
}

static void fill_saves(int from)
{
    unsigned i;

    for (i = 0; i < sizeof saves; i++) {
        ((Uint8 *)saves)[i] = (Uint8)(from + (i * 7));
    }
}

static Bool saves_filled(int from)
{
    unsigned i;

    for (i = 0; i < sizeof saves; i++) {
        if (((Uint8 *)saves)[i] != (Uint8)(from + (i * 7))) {
            return FALSE;
        }
    }
    return TRUE;
}

/* the library */

TEST(the_library_starts_on_the_saves_drive)
{
    save_drive = 2;
    card_drives[1].mounted = 1;
    card_drives[7].count = 5;
    card_saving = 3;
    card_init();
    CHECK_INT(init_drives, 4);
    CHECK_INT(card_drives[1].mounted, 0);
    CHECK_INT(card_drives[7].count, 0);
    CHECK_INT(card_saving, 0);
    CHECK_INT(disables, 1);
    CHECK(complete_seen == card_complete);
    CHECK(progress_seen == card_progress);
}

TEST(a_mount_and_an_unmount_are_recorded)
{
    struct card_drive *drive = &card_drives[3];

    drive->error = 5;
    drive->op = 9;
    CHECK_INT(card_complete(3, BUD_OP_MOUNT, BUD_ERR_NO_DISK, 0), 0);
    CHECK_INT(drive->mounted, 0);
    CHECK_INT(drive->op, 0);
    info_result = -1;
    card_complete(3, BUD_OP_MOUNT, BUD_ERR_OK, 0);
    CHECK_INT(drive->mounted, 1);
    CHECK_INT(drive->info_read, 0);
    CHECK_INT(drive->error, 0);
    info_result = 0;
    card_complete(3, BUD_OP_MOUNT, BUD_ERR_OK, 0);
    CHECK_INT(drive->info_read, 1);
    CHECK_INT(drive->info.free_blocks, 103);
    CHECK_INT(card_progress(3, BUD_OP_SAVEFILE, 4, 10), 0);
    CHECK_INT(drive->count, 4);
    CHECK_INT(drive->max, 10);
    CHECK_INT(drive->op, BUD_OP_SAVEFILE);
    drive->info.free_blocks = 0;
    card_complete(3, BUD_OP_SAVEFILE, BUD_ERR_VERIFY, 0);
    CHECK_INT(drive->error, (Sint32)BUD_ERR_VERIFY);
    CHECK_INT(drive->info.free_blocks, 103);
    CHECK_INT(drive->op, 0);
    CHECK_INT(drive->count, 4);
    card_complete(3, BUD_OP_UNMOUNT, 0, 0);
    CHECK_INT(drive->mounted, 0);
    CHECK_INT(drive->info_read, 0);
    CHECK_INT(drive->count, 0);
    CHECK_INT(drive->max, 0);
    CHECK_INT(drive->info.free_blocks, 0);
    CHECK_INT(card_drives[2].mounted + card_drives[4].mounted, 0);
}

TEST(the_free_blocks_are_the_saves_drives)
{
    save_drive = 1;
    CHECK_INT(card_free_blocks(), 101);
}

/* names */

TEST(a_file_is_found_by_its_name)
{
    set_up();
    CHECK(card_find("SONICADV_ABC") != 0);
    add_file(1, "SONICADV_ABC");
    CHECK(card_find("SONICADV_ABC") != 0);
    add_file(0, "OTHER");
    add_file(0, "SONICADV_ABC");
    add_file(0, "LAST");
    CHECK_INT(card_find("SONICADV_ABC"), 0);
    CHECK_INT(card_find("LAST"), 0);
    CHECK_INT(save_file_exists(), FALSE);
    add_file(0, save_file_name);
    CHECK_INT(save_file_exists(), TRUE);
    save_disabled = TRUE;
    CHECK_INT(card_find("SONICADV_ABC"), -1);
    CHECK_INT(save_file_exists(), FALSE);
}

TEST(the_newest_download_has_the_highest_number)
{
    set_up();
    CHECK_INT(card_newest_download(0), -1);
    add_file(0, "SONICADV_SYS");
    add_file(0, "SONICADV_H00");
    add_file(0, "SONICBDV_FFF");
    CHECK_INT(card_newest_download(0), -1);
    add_file(0, "SONICADV_000");
    CHECK_INT(card_newest_download(0), 0);
    add_file(0, "SONICADV_1A2");
    add_file(0, "SONICADV_0FF");
    CHECK_INT(card_newest_download(0), 0x1a2);
    CHECK_INT(card_newest_download(1), -1);
    save_disabled = TRUE;
    CHECK_INT(card_newest_download(0), -1);
}

TEST(a_first_file_may_be_the_download)
{
    set_up();
    add_file(0, "SONICADV_F0E");
    add_file(0, "SONICADV_00F");
    CHECK_INT(card_newest_download(0), 0xf0e);
}

/* the saves */

TEST(the_saves_go_out_and_come_back)
{
    set_up();
    fill_saves(3);
    CHECK_INT(save_write_wait(), 0);
    CHECK_INT(stub_calls("save_store"), 1);
    CHECK_INT(busy_left, 0);
    CHECK_INT(file_count, 1);
    CHECK_STR(files[0].name, SAVE_FILE_NAME);
    CHECK_INT(files[0].blocks, 10);
    CHECK_INT(header_seen.icon_num, 2);
    CHECK_PTR(header_seen.icon_data, save_icon);
    CHECK_PTR(header_seen.icon_palette, save_palette);
    CHECK_INT(header_seen.icon_speed, 20);
    CHECK_INT(header_seen.save_size, sizeof saves);
    CHECK_STR(header_seen.vms_comment, TEXT_1);
    CHECK_STR(header_seen.btr_comment, TEXT_2);
    CHECK(memcmp(header_seen.game_name, TEXT_15, strlen(TEXT_15)) == 0);
    CHECK_INT(flag_seen, (Sint32)BUD_FLAG_VERIFY);
    CHECK_INT(time_seen.year, 1999);
    CHECK_INT(time_seen.month, 9);
    CHECK_INT(time_seen.day, 8);
    CHECK_INT(time_seen.hour, 7);
    CHECK_INT(time_seen.minute, 6);
    CHECK_INT(time_seen.second, 5);
    CHECK_INT(time_seen.dayofweek, 3);
    fill_saves(77);
    memset(card_buffer, 0, sizeof card_buffer);
    CHECK_INT(save_read(), 0);
    CHECK(saves_filled(3));
    CHECK_INT(stub_calls("save_load"), 1);
}

TEST(each_write_does_its_part_first)
{
    set_up();
    CHECK_INT(save_write(), 0);
    CHECK_INT(stub_calls("save_store"), 1);
    /* it runs on: the next waits for it */
    CHECK_INT(busy_left, busy_for);
    CHECK_INT(save_update_write(), 0);
    CHECK_INT(stub_calls("save_update"), 1);
    CHECK_INT(busy_left, busy_for);
    CHECK_INT(save_update_write_wait(), 0);
    CHECK_INT(stub_calls("save_update"), 2);
    CHECK_INT(busy_left, 0);
    CHECK_INT(save_reset_write(), 0);
    CHECK_INT(stub_calls("save_reset"), 1);
    CHECK_INT(save_reset_all_write(), 0);
    CHECK_INT(stub_calls("save_reset_all"), 1);
    CHECK_INT(saves_made, 5);
}

/* every write of the saves, each of which fails with -1 */
static int (*const writes[])(void) = {
    save_write,        save_write_wait,
    save_update_write, save_update_write_wait,
    save_reset_write,  save_reset_all_write,
};

static void check_all_fail(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        CHECK_INT(writes[i](), -1);
    }
    CHECK_INT(saves_made, 0);
}

TEST(with_saving_disabled_nothing_is_written)
{
    set_up();
    save_disabled = TRUE;
    check_all_fail();
    /* though each stores */
    CHECK_INT(stub_calls("save_store"), 2);
    CHECK_INT(stub_calls("save_update"), 2);
    CHECK_INT(stub_calls("save_reset"), 1);
    CHECK_INT(stub_calls("save_reset_all"), 1);
    CHECK_INT(save_read(), -3);
    CHECK_INT(save_read_file("A"), -1);
    CHECK_INT(save_write_file("A", 1, SAVE_FILE_CHAO), -1);
    CHECK_INT(card_write_work("A", 1), -1);
    CHECK_PTR(save_peek(), NULL);
}

TEST(a_refused_write_fails)
{
    set_up();
    save_refused = TRUE;
    check_all_fail();
    save_refused = FALSE;
    header_refused = TRUE;
    check_all_fail();
    CHECK_INT(card_notice, NOTICE_NONE);
}

TEST(a_read_needs_the_file_and_its_sums)
{
    set_up();
    fill_saves(9);
    CHECK_INT(save_read(), -1);
    CHECK_PTR(save_peek(), NULL);
    CHECK_INT(loads_made, 0);
    CHECK_INT(save_write(), 0);
    fill_saves(1);
    sums_good = FALSE;
    CHECK_INT(save_read(), -2);
    CHECK(saves_filled(1));
    CHECK_INT(stub_calls("save_load"), 0);
    /* a peek doesn't check them */
    CHECK_PTR(save_peek(), card_buffer + 1152);
    CHECK_INT(((Uint8 *)save_peek())[1], 16);
    CHECK(saves_filled(1));
    CHECK_INT(asked_blocks, 10);
}

/* the missing-card notice */

TEST(without_a_card_the_notice_holds_the_game)
{
    set_up();
    card_drives[0].mounted = 0;
    frame_step = 1;
    CHECK_INT(save_write(), -1);
    CHECK_INT(saves_made, 0);
    CHECK_INT(card_notice_busy(), 0);
    card_frame_update();
    CHECK_INT(letter_count, 2);
    CHECK_INT(letters[0].at, NJM_LOCATION(12, 5));
    CHECK_INT(letters[1].at, NJM_LOCATION(12, 6));
    CHECK_INT(letters[0].color, 0xf0f08080);
    CHECK_INT(letters[0].step, 0);
    CHECK_INT(card_notice_busy(), -1);
    card_frame_update();
    CHECK_INT(card_notice_busy(), -1);
    card_frame_update();
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(card_notice_busy(), -1);
    pad.on = PDD_DGT_TA;
    card_frame_update();
    CHECK_INT(card_notice_busy(), -1);
    pad.on = PDD_DGT_TB;
    card_frame_update();
    CHECK_INT(card_notice_busy(), 0);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(card_notice, NOTICE_CLEAR);
    card_frame_update();
    CHECK_INT(card_notice, NOTICE_NONE);
    CHECK_INT(saves_made, 0);
    CHECK_INT(letter_count, 2);
}

TEST(a_card_put_in_takes_the_write)
{
    set_up();
    card_drives[0].mounted = 0;
    CHECK_INT(save_write_wait(), -1);
    card_frame_update();
    card_frame_update();
    card_frame_update();
    card_drives[0].mounted = 1;
    card_frame_update();
    CHECK_INT(saves_made, 1);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(card_notice_busy(), 0);
    /* X gives up too, even with the card in */
    card_notice = NOTICE_WAIT;
    pad.on = PDD_DGT_TX;
    card_frame_update();
    CHECK_INT(saves_made, 1);
    CHECK_INT(card_notice, NOTICE_CLEAR);
}

TEST(a_finished_card_shows_no_notice)
{
    set_up();
    busy_left = 4;
    card_notice = NOTICE_WAIT;
    CHECK_INT(card_notice_busy(), -1);
    card_finish();
    CHECK_INT(busy_left, 0);
    CHECK_INT(card_notice_busy(), 0);
    card_frame_update();
    CHECK_INT(card_notice, NOTICE_WAIT);
    CHECK_INT(draw_off, FALSE);
}

TEST(a_write_shows_now_saving)
{
    int i, lit;

    set_up();
    frame_step = 1;
    card_progress(0, BUD_OP_SAVEFILE, 5, 10);
    card_frame_update();
    CHECK_INT(letter_count, 10);
    CHECK_INT(card_saving, 4);
    CHECK_INT(frame_step, 1);
    for (i = lit = 0; i < 10; i++) {
        CHECK_INT(letters[i].at, NJM_LOCATION(27 + i, 3));
        CHECK_INT(letters[i].step, 0);
        CHECK_INT(letters[i].color, i < 5 ? 0xf060a0f0 : 0xf0f0f0f0);
    }
    /* three more frames, and none for another command */
    card_progress(0, BUD_OP_LOADFILE, 5, 10);
    for (i = 3; i >= 0; i--) {
        card_frame_update();
        CHECK_INT(card_saving, i);
    }
    card_frame_update();
    CHECK_INT(card_saving, 0);
    CHECK_INT(letter_count, 10);
}

/* files */

TEST(a_file_goes_out_with_its_kinds_header)
{
    static const char *const comments[] = {TEXT_11, TEXT_3, TEXT_5, TEXT_7,
                                           TEXT_9};
    static const char *const long_comments[] = {TEXT_12, TEXT_4, TEXT_6, TEXT_8,
                                                TEXT_10};
    Uint8 *work = dreamcast_map(0x0cd00000, 0x200000);
    int kind;

    set_up();
    for (kind = 0; kind < SAVE_FILE_KINDS; kind++) {
        memset(work, 0x20 + kind, 700);
        CHECK_INT(save_write_file("MAIL", 700, kind), 0);
        CHECK_STR(header_seen.vms_comment, comments[kind]);
        CHECK_STR(header_seen.btr_comment, long_comments[kind]);
#ifdef SA_US
        CHECK_INT(header_seen.game_name[15], 'T' + kind);
#else
        CHECK_INT(header_seen.game_name[15], '3' + kind);
#endif
        CHECK_PTR(header_seen.icon_data, card_icons[kind]);
        CHECK_PTR(header_seen.icon_palette, card_palettes[kind]);
        CHECK_INT(header_seen.icon_num, kind == 0 ? 2 : 1);
        CHECK_INT(header_seen.save_size, 700);
        CHECK_INT(flag_seen, (Sint32)0x800000ff);
        CHECK_INT(time_seen.year, 1999);
        /* only an event's write runs on */
        CHECK_INT(busy_left, kind == SAVE_FILE_EVENT ? busy_for : 0);
        if (kind != SAVE_FILE_EVENT) {
            CHECK_INT(files[0].data[128 + (kind == 0 ? 1024 : 512)],
                      0x20 + kind);
        }
        while (buStat(save_drive) == -1) {
        }
    }
    save_refused = TRUE;
    CHECK_INT(save_write_file("MAIL", 700, 1), -1);
    save_refused = FALSE;
    header_refused = TRUE;
    CHECK_INT(save_write_file("MAIL", 700, 1), -1);
}

TEST(a_file_comes_back_without_its_header)
{
    Uint8 *work = dreamcast_map(0x0cd00000, 0x200000);
    int i;

    set_up();
    CHECK_INT(save_read_file("MAIL"), -1);
    for (i = 0; i < 900; i++) {
        work[i] = (Uint8)(i * 3);
    }
    CHECK_INT(save_write_file("MAIL", 900, SAVE_FILE_CART), 0);
    memset(work, 0xee, 0x200000);
    /* four blocks, less the header */
    CHECK_INT(save_read_file("MAIL"), 2048 - 640);
    for (i = 0; i < 900; i++) {
        CHECK_INT(work[i], (Uint8)(i * 3));
    }
    CHECK_INT(work[900], 0);
    CHECK_INT(work[2048 - 640], 0xee);
}

TEST(the_work_area_goes_out_whole)
{
    Uint8 *work = dreamcast_map(0x0cd00000, 0x200000);

    set_up();
    memset(work, 0x44, 1025);
    CHECK_INT(card_write_work("IMAGE", 1025), 0);
    CHECK_INT(files[0].blocks, 3);
    CHECK_INT(files[0].data[1024], 0x44);
    CHECK_INT(files[0].data[1025], 0);
    CHECK_INT(card_write_work("IMAGE", 1024), 0);
    CHECK_INT(files[0].blocks, 2);
    memset(work, 0, 1025);
    CHECK_INT(card_read_work("IMAGE"), 1024);
    CHECK_INT(work[1023], 0x44);
    load_refused = TRUE;
    CHECK_INT(card_read_work("IMAGE"), -1);
    save_refused = TRUE;
    CHECK_INT(card_write_work("IMAGE", 1024), -1);
}

TEST(xzxz_loads_a_block)
{
    set_up();
    CHECK_INT(card_read_xzxz(), 0);
    CHECK_INT(loads_made, 1);
    CHECK_INT(asked_blocks, 1);
}

/* the light's files */

TEST(the_acts_palettes_go_out_and_come_back)
{
    Uint8 *bytes = (Uint8 *)draw_palettes;
    int i;

    set_up();
    for (i = 0; i < 0x3000; i++) {
        bytes[i] = (Uint8)(i * 5);
    }
    bytes[0x3000] = 0x99;
    /* stage 9's act 2: 01001 010 */
    CHECK_INT(light_write_palettes(9, 2), 0);
    CHECK_STR(files[0].name, "SONICADV_P2A");
    CHECK_INT(files[0].blocks, 26);
    CHECK_STR(header_seen.vms_comment, "LANTERN_PALETTE");
    CHECK_INT(busy_left, 0);
    memset(card_buffer, 0, sizeof card_buffer);
    memset(draw_palettes, 0, 0x3001);
    CHECK_INT(light_read_card_palettes(9, 1), -1);
    CHECK_INT(light_read_card_palettes(9, 2), 0);
    /* only the first 18 blocks are read */
    CHECK_INT(asked_blocks, 18);
    for (i = 0; i < 0x3000; i++) {
        CHECK_INT(bytes[i], i < (18 * 512) - 640 ? (Uint8)(i * 5) : 0);
    }
    CHECK_INT(bytes[0x3000], 0);
    save_refused = TRUE;
    CHECK_INT(light_write_palettes(9, 2), -1);
    header_refused = TRUE;
    CHECK_INT(light_write_palettes(9, 2), -1);
}

TEST(the_acts_sources_go_out_and_come_back)
{
    set_up();
    light_sources[29].range = 5.0F;
    light_ry = 0x1234;
    light_ambient = 0.5F;
    /* stage 42's act 1: 101010 001 */
    CHECK_INT(light_write_sources(42, 1), 0);
    CHECK_STR(files[0].name, "SONICADV_SAH");
    CHECK_INT(files[0].blocks, 5);
    CHECK_STR(header_seen.vms_comment, "LANTERN_SOURCE");
    memset(&sources_file, 0, sizeof sources_file);
    CHECK_INT(light_read_card_sources(41, 1), -1);
    CHECK_INT(light_read_card_sources(42, 1), 0);
    CHECK_INT(asked_blocks, 5);
    CHECK_FLOAT(light_sources[29].range, 5.0F);
    CHECK_INT(light_ry, 0x1234);
    CHECK_FLOAT(light_ambient, 0.5F);
    save_refused = TRUE;
    CHECK_INT(light_write_sources(42, 1), -1);
    header_refused = TRUE;
    CHECK_INT(light_write_sources(42, 1), -1);
}

/* the second try spoils the wrong letter of the name */
TEST(the_second_try_looks_for_another_name)
{
    set_up();
    add_file(0, "SONICADV_P20")->blocks = 26;
    add_file(0, "SONICADV_S20")->blocks = 5;
    CHECK_INT(light_read_card_palettes(8, 1), -1);
    CHECK_INT(light_read_card_sources(8, 1), -1);
    add_file(0, "SONI0ADV_P21")->blocks = 26;
    add_file(0, "SONI0ADV_S21")->blocks = 5;
    CHECK_INT(light_read_card_palettes(8, 1), 0);
    CHECK_INT(light_read_card_sources(8, 1), 0);
}

TEST(the_discs_files_are_named_for_the_act)
{
    static const struct {
        int stage, act;
        const char *sources, *palettes;
    } cases[] = {
        {0, 0, "SL_00B.bin", "PL_00B.bin"},
        {9, 2, "SL_92B.bin", "PL_92B.bin"},
        {10, 1, "SL_A1B.bin", "PL_A1B.bin"},
        {35, 0, "SL_Z0B.bin", "PL_Z0B.bin"},
        {36, 1, "SL1A1B.bin", "PL1A1B.bin"},
        {42, 3, "SL1G3B.bin", "PL1G3B.bin"},
    };
    unsigned i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        open_count = 0;
        disc[0].name = cases[i].sources;
        disc[1].name = cases[i].palettes;
        disc[0].size = 2048;
        disc[1].size = 2049;
        CHECK_INT(light_read_disc_sources(cases[i].stage, cases[i].act), TRUE);
        CHECK_PTR(read_dest, light_sources);
        CHECK_INT(read_sectors, 1);
        CHECK_INT(light_read_disc_palettes(cases[i].stage, cases[i].act), TRUE);
        CHECK_PTR(read_dest, draw_palettes);
        CHECK_INT(read_sectors, 2);
        CHECK_INT(open_count, 2);
    }
    CHECK_INT(close_count, 12);
}

TEST(an_act_without_files_takes_the_first_acts)
{
    disc[0].name = "SL_40B.bin";
    disc[0].size = 100;
    disc[1].name = "PL_40B.bin";
    CHECK_INT(light_read_disc_sources(4, 2), TRUE);
    CHECK_STR(opened[0], "SL_42B.bin");
    CHECK_STR(opened[1], "SL_40B.bin");
    CHECK_INT(light_read_disc_palettes(4, 2), TRUE);
    CHECK_STR(opened[2], "PL_42B.bin");
    open_count = 0;
    CHECK_INT(light_read_disc_sources(5, 1), FALSE);
    CHECK_INT(light_read_disc_palettes(5, 1), FALSE);
    CHECK_INT(open_count, 4);
}

/* the act's light */

TEST(an_act_without_files_takes_a_plain_light)
{
    set_up();
    light_editor_mode = EDIT_FREE;
    light_sources[4].used = TRUE;
    light_ry = 5;
    source_list_count = 3;
    stage_act = STAGE_ACT(4, 1);
    light_load_act();
    CHECK_INT(light_editor_mode, EDIT_OFF);
    CHECK_INT(open_count, 4);
    CHECK_STR(opened[0], "SL_41B.bin");
    CHECK_STR(opened[2], "PL_41B.bin");
    CHECK_INT(light_sources[4].used, FALSE);
    CHECK_INT(source_list_count, 0);
    CHECK_FLOAT(source_range, 20.0F);
    CHECK_INT(draw_palettes[0][0], 0xffffffff);
    CHECK_INT(draw_palettes[5][511], 0xff000000);
    CHECK_INT(draw_palettes[6][0], 0);
    CHECK_VEC(shade_dir, 0.0F, -1.0F, 0.0F, 0.0F);
    CHECK_VEC(easy_dir, 0.0F, -1.0F, 0.0F, 0.0F);
    CHECK_VEC(main_dir, 0.0F, -1.0F, 0.0F, 0.0F);
    CHECK_FLOAT(easy_diffuse, 1.0F);
    CHECK_NEAR(easy_ambient, 0.35F * 1.44F, 1e-6F);
    CHECK_FLOAT(main_specular, 0.8F);
    CHECK_FLOAT(main_ambient, 0.25F);
    CHECK_FLOAT(main_g, 1.0F);
    CHECK_INT(loads_made, 0);
}

TEST(a_cards_files_light_the_act)
{
    set_up();
    ready = TRUE;
    stage_act = STAGE_ACT(4, 1);
    light_sources[2].used = TRUE;
    light_rz = 0x4000;
    light_ambient = 0.7F;
    draw_palettes[1][1] = 0x12345678;
    light_write_sources(4, 1);
    light_write_palettes(4, 1);
    light_rz = 0;
    light_sources[2].used = FALSE;
    draw_palettes[1][1] = 0;
    light_load_act();
    CHECK_INT(open_count, 0);
    CHECK_INT(light_sources[2].used, TRUE);
    CHECK_INT(draw_palettes[1][1], 0x12345678);
    CHECK_VEC(shade_dir, 1.0F, 0.0F, 0.0F, 1e-6F);
    CHECK_FLOAT(main_ambient, 0.7F);
    /* one of the two isn't enough */
    files[1].name[0] = 'X';
    light_load_act();
    CHECK_INT(open_count, 4);
    CHECK_INT(light_sources[2].used, FALSE);
}

TEST(the_light_turns_with_its_angles_and_the_view)
{
    set_up();
    light_editor_init();
    light_ry = 0x4000;
    light_rz = 0x4000;
    light_diffuse = 0.6F;
    light_g = 0.3F;
    light_apply();
    /* down, turned to +x, then to -z */
    CHECK_VEC(main_dir, 0.0F, 0.0F, -1.0F, 1e-6F);
    CHECK_VEC(easy_dir, 0.0F, 0.0F, -1.0F, 1e-6F);
    CHECK_FLOAT(easy_diffuse, 0.6F);
    CHECK_FLOAT(main_g, 0.3F);
    CHECK_INT(stub_calls("draw_take_point_lights"), 1);
    /* the view turns the easy light, and not the other */
    njTranslate(NULL, 9.0F, 9.0F, 9.0F);
    njRotateY(NULL, 0x8000);
    light_apply();
    CHECK_VEC(main_dir, 0.0F, 0.0F, -1.0F, 1e-6F);
    CHECK_VEC(easy_dir, 0.0F, 0.0F, 1.0F, 1e-6F);
    CHECK_VEC(shade_dir, 0.0F, 0.0F, 1.0F, 1e-6F);
}

TEST(a_model_is_tested_against_the_first_source)
{
    static NJS_MODEL model;

    set_up();
    model.center.x = 10.0F;
    model.r = 5.0F;
    source_list[0] = 3;
    light_sources[3].touch_pos.x = 10.0F;
    light_sources[3].touch_pos.y = 2.0F;
    light_sources[3].touch_pos.z = 25.0F;
    light_sources[3].range = 8.0F;
    CHECK_INT(light_place_point_and_test(&model), 0);
    source_list_count = 1;
    CHECK_INT(light_place_point_and_test(&model), 0);
    njTranslate(NULL, 1.0F, 2.0F, 13.0F);
    CHECK_INT(light_place_point_and_test(&model), 1);
    CHECK_FLOAT(light_point_x, 11.0F);
    CHECK_FLOAT(light_point_y, 2.0F);
    CHECK_FLOAT(light_point_z, 13.0F);
    /* just touching isn't enough */
    light_sources[3].touch_pos.x = 11.0F;
    light_sources[3].touch_pos.z = 26.0F;
    CHECK_INT(light_place_point_and_test(&model), 0);
}

/* the editor */

TEST(the_closed_editor_only_makes_the_palettes_opaque)
{
    set_up();
    draw_palettes[5][511] = 0x00123456;
    draw_palettes[6][0] = 0x00123456;
    light_sources[7].used = TRUE;
    CHECK_INT(light_editor_exec(), 0);
    CHECK_INT(draw_palettes[5][511], 0xff123456);
    CHECK_INT(draw_palettes[6][0], 0x00123456);
    CHECK_INT(deleted_count, 1);
    CHECK_PTR(deleted[0], &source_lights[7]);
    CHECK_INT(source_count, 1);
    pad.on = PDD_DGT_TA;
    CHECK_INT(light_editor_exec(), -1);
    CHECK_INT(deleted_count, 1);
    light_editor_mode = EDIT_ENV;
    CHECK_INT(light_editor_exec(), 0);
}

TEST(the_free_editor_shows_its_new_source)
{
    set_up();
    light_editor_mode = EDIT_FREE;
    light_sources[1].used = light_sources[2].used = TRUE;
    source_range = 20.0F;
    source_rate = 1.5F;
    source_r = -1.0F;
    source_b = 0.5F;
    light_editor_row = 1;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[FREE]  RD RT R  G  B");
    CHECK_SHOWN(7, 27, "002/01e 14");
    CHECK_SHOWN(27, 27, "7f");
    CHECK_SHOWN(18, 25, "__");
    CHECK_FLOAT(source_rate, 1.0F);
    light_editor_row = 2;
    light_editor_exec();
    CHECK_FLOAT(source_r, 0.0F);
    light_editor_row = 5;
    source_range = -3.0F;
    light_editor_exec();
    CHECK_INT(light_editor_row, 0);
    CHECK_FLOAT(source_range, 0.0F);
    light_editor_row = -1;
    source_b = 7.0F;
    light_editor_exec();
    CHECK_INT(light_editor_row, 4);
    CHECK_FLOAT(source_b, 1.0F);
    source_b = -7.0F;
    light_editor_exec();
    CHECK_FLOAT(source_b, 0.0F);
    light_editor_row = 3;
    source_g = 2.0F;
    light_editor_exec();
    CHECK_FLOAT(source_g, 1.0F);
    source_g = -2.0F;
    light_editor_exec();
    CHECK_FLOAT(source_g, 0.0F);
}

TEST(the_slave_editor_has_a_row_fewer)
{
    set_up();
    light_editor_mode = EDIT_SLAVE;
    light_editor_row = 4;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[SLAVE] RD RT R  G  B");
    CHECK_INT(light_editor_row, 0);
    light_editor_row = -1;
    light_editor_exec();
    CHECK_INT(light_editor_row, 3);
}

TEST(the_acts_light_is_kept_in_bounds)
{
    Float *const strengths[] = {&light_r,       &light_g,
                                &light_b,       &light_specular,
                                &light_diffuse, &light_ambient};
    int i;

    set_up();
    light_editor_mode = EDIT_ENV;
    light_ry = 0x4000;
    light_rz = 0x1000;
    light_ambient = 0.5F;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[ENV]   RY RZ R  G  B  SP DI AM");
    CHECK_SHOWN(15, 27, "40 10 00 00 00 00 00 7f");
    CHECK_INT(light_ry, 0x4000);
    light_ry = 0x12345;
    light_editor_exec();
    CHECK_INT(light_ry, 0x2345);
    light_editor_row = 1;
    light_rz = -1;
    light_editor_exec();
    CHECK_INT(light_rz, 0xffff);
    for (i = 0; i < 6; i++) {
        light_editor_row = i + 2;
        *strengths[i] = 1.25F;
        light_editor_exec();
        CHECK_FLOAT(*strengths[i], 1.0F);
        *strengths[i] = -0.25F;
        light_editor_exec();
        CHECK_FLOAT(*strengths[i], 0.0F);
        *strengths[i] = 0.5F;
        light_editor_exec();
        CHECK_FLOAT(*strengths[i], 0.5F);
    }
    light_editor_row = 8;
    light_editor_exec();
    CHECK_INT(light_editor_row, 0);
    light_editor_row = -1;
    light_editor_exec();
    CHECK_INT(light_editor_row, 7);
}

TEST(the_file_editor_lists_both_cards)
{
    set_up();
    add_file(0, "ONE");
    add_file(1, "FAR");
    add_file(0, "TWO");
    light_editor_mode = EDIT_FILE;
    light_editor_row = 3;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[FILE] LOAD<- ->SAVE");
    CHECK_SHOWN(6, 3, "- SLOT 1 -");
    CHECK_SHOWN(5, 4, "FREE:100BLK");
    CHECK_SHOWN(5, 5, "ONE");
    CHECK_SHOWN(5, 6, "TWO");
    CHECK_SHOWN(21, 3, "- SLOT 2 -");
    CHECK_SHOWN(20, 4, "FREE:101BLK");
    CHECK_SHOWN(20, 5, "FAR");
    CHECK_SHOWN(20, 6, "   ");
    CHECK_INT(light_editor_row, 0);
    CHECK_SHOWN(15, 25, "  ");
    light_editor_choice = CHOICE_RIGHT;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[SAVE]   ->SURE");
    light_editor_choice = CHOICE_LEFT;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[LOAD] SURE<-");
    CHECK_INT(light_editor_choice, CHOICE_LEFT);
    CHECK_INT(saves_made + loads_made, 0);
}

TEST(the_host_editors_ask)
{
    set_up();
    add_file(0, "ONE");
    light_editor_mode = EDIT_VMS_TO_PC;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[VMS->PC] ->PC");
    CHECK_SHOWN(5, 5, "ONE");
    light_editor_choice = CHOICE_RIGHT;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[VMS->PC] ->SURE");
    light_editor_mode = EDIT_PC_TO_VMS;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[PC->VMS] ->SURE");
    CHECK_SHOWN(15, 25, "__");
    light_editor_choice = CHOICE_NONE;
    light_editor_exec();
    CHECK_SHOWN(7, 26, "[PC->VMS] ->VMS");
    /* no mode of its own */
    light_editor_mode = 6;
    light_editor_row = -1;
    light_editor_exec();
    CHECK_INT(light_editor_row, 2);
}

TEST(the_free_editor_draws_the_sources_near_him)
{
    set_up();
    man.pos.x = 100.0F;
    man.pos.y = 20.0F;
    source_range = 10.0F;
    light_sources[0].used = light_sources[5].used = light_sources[6].used =
        TRUE;
    light_sources[0].pos.x = 899.0F;
    light_sources[0].pos.y = 20.0F;
    light_sources[0].range = 5.0F;
    light_sources[5].pos.x = 900.0F;
    light_sources[5].pos.y = 20.0F;
    light_sources[6].pos.x = 100.0F;
    light_sources[6].pos.z = -700.0F;
    light_sources[6].range = 50.0F;
    light_sources[8].range = 50.0F;
    light_editor_draw();
    CHECK_INT(ball_count, 0);
    light_editor_mode = EDIT_FREE;
    light_editor_draw();
#ifdef SA_US
    CHECK_INT(ball_count, 0);
#else
    CHECK_INT(ball_count, 3);
    CHECK_FLOAT(balls[0][12], 100.0F);
    CHECK_FLOAT(balls[0][13], 20.0F);
    CHECK_FLOAT(balls[0][0], 2.0F);
    CHECK_FLOAT(balls[1][12], 899.0F);
    CHECK_FLOAT(balls[1][5], 1.0F);
    CHECK_FLOAT(balls[2][14], -700.0F);
    CHECK_FLOAT(balls[2][10], 10.0F);
#endif
}

TEST(taken_buttons_are_hidden_from_the_game)
{
    PDS_PERIPHERAL *record = &pad_records[0];

    set_up();
    pad.on = pad.press = record->on = record->old = record->press = 0xff;
    pad.x1 = pad.y1 = record->x1 = record->y1 = 9;
    pad.l = pad.r = record->l = record->r = 9;
    pad.x2 = record->x2 = 9;
    editor_take_buttons(0, 0x0f);
    CHECK_INT(pad.on, 0xff);
    CHECK_INT(pad.press, 0xf0);
    CHECK_INT(record->on, 0xf0);
    CHECK_INT(record->old, 0xf0);
    CHECK_INT(record->press, 0xf0);
    CHECK_INT(pad.x1 + pad.y1 + record->x1 + record->y1, 0);
    CHECK_INT(pad.l + pad.r + record->l + record->r, 0);
    CHECK_INT(pad.x2, 9);
}

/* the palette editor */

/* passes with the buttons held, the first of them pressing them */
static void hold(Uint32 buttons, int passes)
{
    pad.press = buttons & ~pad.on;
    pad.on = buttons;
    while (passes-- > 0) {
        light_editor_exec();
        pad.press = 0;
        shape_count = 0;
    }
}

static void open_palettes(void)
{
    set_up();
    light_editor_mode = EDIT_PALETTE;
}

TEST(x_picks_the_palette_and_its_column)
{
    int i;

    open_palettes();
    for (i = 1; i < 6; i++) {
        hold(PDD_DGT_TX, 1);
        hold(PDD_DGT_TX | PDD_DGT_KR, 3);
        CHECK_INT(palette_bank, i);
    }
    CHECK_SHOWN(1, 27, "BASE05");
    hold(PDD_DGT_TX, 1);
    hold(PDD_DGT_TX | PDD_DGT_KR, 1);
    CHECK_INT(palette_bank, 0);
    hold(PDD_DGT_TX | PDD_DGT_KL, 1);
    CHECK_INT(palette_column, 1);
    CHECK_SHOWN(1, 27, "SPEC00");
    hold(PDD_DGT_TX, 1);
    hold(PDD_DGT_TX | PDD_DGT_KL, 1);
    CHECK_INT(palette_column, 0);
    palette_bank = -1;
    hold(PDD_DGT_TX, 1);
    CHECK_INT(palette_bank, 5);
    CHECK_INT(palette_entry, 0);
}

TEST(a_held_direction_moves_the_cursor_after_a_wait)
{
    open_palettes();
    hold(PDD_DGT_KR, 1);
    CHECK_INT(palette_entry, 8);
    hold(PDD_DGT_KR, 7);
    CHECK_INT(palette_entry, 8);
    hold(PDD_DGT_KR, 1);
    CHECK_INT(palette_entry, 16);
    hold(PDD_DGT_KR, 2);
    CHECK_INT(palette_entry, 32);
    hold(0, 1);
    hold(PDD_DGT_KR | PDD_DGT_TR, 1);
    CHECK_INT(palette_entry, 33);
    hold(0, 1);
    hold(PDD_DGT_KL | PDD_DGT_TR, 1);
    CHECK_INT(palette_entry, 32);
    CHECK_INT(palette_mark, 32);
}

TEST(the_cursor_wraps)
{
    open_palettes();
    hold(PDD_DGT_KL, 1);
    CHECK_INT(palette_entry, 255);
    hold(0, 1);
    hold(PDD_DGT_KL, 1);
    CHECK_INT(palette_entry, 248);
    hold(0, 1);
    hold(PDD_DGT_KR, 1);
    CHECK_INT(palette_entry, 0);
    hold(0, 1);
    palette_entry = 255;
    hold(PDD_DGT_KL | PDD_DGT_TR, 1);
    CHECK_INT(palette_entry, 254);
}

TEST(up_and_down_change_the_held_channels)
{
    open_palettes();
    palette_entry = 2;
    draw_palettes[0][4] = 0xff102030;
    draw_palettes[0][6] = 0xff102030;
    hold(PDD_DGT_TA | PDD_DGT_KU, 1);
    CHECK_INT(draw_palettes[0][4], 0xff182030);
    hold(PDD_DGT_TA | PDD_DGT_KU, 7);
    CHECK_INT(draw_palettes[0][4], 0xff182030);
    hold(PDD_DGT_TA | PDD_DGT_KU, 2);
    CHECK_INT(draw_palettes[0][4], 0xff282030);
    hold(PDD_DGT_TY, 1);
    hold(PDD_DGT_TY | PDD_DGT_KD | PDD_DGT_TR, 1);
    CHECK_INT(draw_palettes[0][4], 0xff281f30);
    hold(PDD_DGT_TB, 1);
    hold(PDD_DGT_TB | PDD_DGT_KD, 1);
    CHECK_INT(draw_palettes[0][4], 0xff281f28);
    /* right does nothing while a channel is held */
    hold(PDD_DGT_TB | PDD_DGT_KR, 1);
    CHECK_INT(palette_entry, 2);
    CHECK_INT(draw_palettes[0][6], 0xff102030);
    CHECK_INT(draw_palettes[0][5], 0xff000000);
}

TEST(a_channel_stops_at_its_ends)
{
    open_palettes();
    palette_column = 1;
    draw_palettes[0][1] = 0xff04fb80;
    hold(PDD_DGT_TA | PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_KU, 1);
    CHECK_INT(draw_palettes[0][1], 0xff0cff88);
    hold(PDD_DGT_TA | PDD_DGT_TY | PDD_DGT_TB, 1);
    draw_palettes[0][1] = 0xff0403fb;
    hold(PDD_DGT_TA | PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_KD, 1);
    CHECK_INT(draw_palettes[0][1], 0xff0000f3);
    hold(PDD_DGT_TA | PDD_DGT_TB, 1);
    draw_palettes[0][1] = 0xfffb0403;
    hold(PDD_DGT_TA | PDD_DGT_TB | PDD_DGT_KD, 1);
    CHECK_INT(draw_palettes[0][1], 0xfff30400);
    hold(PDD_DGT_TA | PDD_DGT_TB, 1);
    draw_palettes[0][1] = 0xfffb04fb;
    hold(PDD_DGT_TA | PDD_DGT_TB | PDD_DGT_KU, 1);
    CHECK_INT(draw_palettes[0][1], 0xffff04ff);
    CHECK_INT(draw_palettes[0][0], 0xff000000);
}

TEST(l_changes_every_entry)
{
    open_palettes();
    palette_bank = 1;
    palette_entry = 9;
    hold(PDD_DGT_TL | PDD_DGT_TB | PDD_DGT_KU, 1);
    CHECK_INT(draw_palettes[1][0], 0xff000008);
    CHECK_INT(draw_palettes[1][510], 0xff000008);
    CHECK_INT(draw_palettes[1][511], 0xff000000);
    CHECK_INT(draw_palettes[0][0], 0xff000000);
    CHECK_INT(draw_palettes[2][0], 0xff000000);
}

TEST(a_marked_run_blends_as_start_is_let_go)
{
    open_palettes();
    draw_palettes[0][16] = 0xff000080;
    draw_palettes[0][32] = 0xff804000;
    palette_entry = 8;
    hold(PDD_DGT_ST, 1);
    hold(PDD_DGT_ST | PDD_DGT_KR, 1);
    CHECK_INT(palette_entry, 16);
    CHECK_INT(palette_mark, 8);
    CHECK_SHOWN(2, 22, "08>10");
    CHECK_INT(draw_palettes[0][24], 0xff000000);
    hold(0, 1);
    CHECK_INT(draw_palettes[0][16], 0xff000080);
    CHECK_INT(draw_palettes[0][18], 0xff100870);
    CHECK_INT(draw_palettes[0][24], 0xff402040);
    CHECK_INT(draw_palettes[0][32], 0xff804000);
    CHECK_INT(draw_palettes[0][34], 0xff000000);
    CHECK_INT(draw_palettes[0][25], 0xff000000);
    CHECK_INT(palette_mark, 16);
}

TEST(a_run_marked_backwards_blends_the_same)
{
    open_palettes();
    draw_palettes[0][16] = 0xff000080;
    draw_palettes[0][32] = 0xff804000;
    palette_entry = 16;
    hold(PDD_DGT_ST, 1);
    hold(PDD_DGT_ST | PDD_DGT_KL, 1);
    hold(0, 1);
    CHECK_INT(draw_palettes[0][24], 0xff402040);
    CHECK_INT(draw_palettes[0][32], 0xff804000);
    CHECK_INT(palette_mark, 8);
}

TEST(a_channel_held_drops_the_marked_run)
{
    open_palettes();
    draw_palettes[0][32] = 0xff804000;
    palette_entry = 8;
    hold(PDD_DGT_ST, 1);
    hold(PDD_DGT_ST | PDD_DGT_KR, 1);
    hold(PDD_DGT_TA, 1);
    CHECK_INT(draw_palettes[0][24], 0xff000000);
    CHECK_INT(palette_mark, 16);
}

TEST(a_blend_keeps_the_first_alpha)
{
    CHECK_INT(palette_blend(BLEND_LINEAR, 0x20ff0010, (int)0xff00ff10, 0.5F),
              0x207f7f10);
    CHECK_INT(palette_blend(BLEND_LINEAR, 0x20ff0010, (int)0xff00ff11, 1.0F),
              0x2000ff11);
}

TEST(the_palette_is_drawn_with_its_curves)
{
    open_palettes();
    draw_palettes[0][0] = 0xff204080;
    draw_palettes[0][2] = 0xffff0000;
    pad.on = 0;
    light_editor_exec();
    CHECK_INT(line_count, 3 * 255);
    CHECK_INT(shape_count, 9 + (4 * 255));
    CHECK_SHOWN(3, 24, "R:20");
    CHECK_SHOWN(3, 25, "G:40");
    CHECK_SHOWN(3, 26, "B:80");
    CHECK_SHOWN(1, 23, "LINIER");
    CHECK_FLOAT(shapes[0].points[0].x, 110.0F);
    CHECK_FLOAT(shapes[0].points[1].x, 626.0F);
    CHECK_FLOAT(shapes[0].points[1].y, 450.0F);
    CHECK_FLOAT(shapes[0].points[3].x, 110.0F);
    CHECK_FLOAT(shapes[0].points[2].y, 368.0F);
    CHECK_INT(shapes[0].colors[2], 0xffc0c0c0);
    /* the cursor's band */
    CHECK_FLOAT(shapes[5].points[0].x, 112.0F);
    CHECK_FLOAT(shapes[5].points[1].x, 113.0F);
    /* red's first line, from a level of 0x20 to one of 0xff */
    CHECK_FLOAT(shapes[6].points[0].x, 112.0F);
    CHECK_FLOAT(shapes[6].points[0].y, 440.0F);
    CHECK_FLOAT(shapes[6].points[1].x, 114.0F);
    CHECK_FLOAT(shapes[6].points[1].y, 385.0F);
    CHECK_INT(shapes[6].colors[1], 0xffff0000);
    /* the strip, an entry to the next */
    CHECK_INT(shapes[shape_count - 255].colors[0], 0xff204080);
    CHECK_INT(shapes[shape_count - 255].colors[3], 0xffff0000);
    CHECK_FLOAT(shapes[shape_count - 254].points[1].x, 114.0F);
    CHECK_INT(shapes[shape_count - 254].colors[1], 0xffff0000);
    CHECK_INT(shapes[shape_count - 254].colors[2], 0xff000000);
    CHECK_FLOAT(shapes[shape_count - 1].points[2].x, 622.0F);
    shape_count = 0;
    pad.on = PDD_DGT_ST;
    light_editor_exec();
    CHECK_INT(shape_count, 11 + (4 * 255));
}

/* everything drawn and written since the last look, as one number */
static Uint32 picture(void)
{
    Uint32 hash = 2166136261U;
    int i, j;

    for (i = 0; i < shape_count; i++) {
        for (j = 0; j < 4; j++) {
            hash = (hash ^ (Uint32)(int)(shapes[i].points[j].x * 8.0F)) *
                   16777619U;
            hash = (hash ^ (Uint32)(int)(shapes[i].points[j].y * 8.0F)) *
                   16777619U;
            hash = (hash ^ shapes[i].colors[j]) * 16777619U;
        }
        hash = (hash ^ (Uint32)(int)(shapes[i].pri * 64.0F)) * 16777619U;
    }
    for (i = 0; i < 30; i++) {
        for (j = 0; j < 41; j++) {
            hash = (hash ^ (Uint8)screen[i][j]) * 16777619U;
        }
    }
    shape_count = 0;
    memset(shapes, 0, sizeof shapes);
    clear_screen();
    return hash;
}

/* each box, line, color and letter of the palettes' editor: plain, on the
 * other column and another entry, and with a run marked */
TEST(the_palettes_picture_keeps_its_fingerprint)
{
    int i;

    open_palettes();
    for (i = 0; i < DRAW_PALETTE_ENTRIES * 2; i++) {
        draw_palettes[0][i] = 0xff000000 | (Uint32)((i * 0x010305) & 0xffffff);
    }
    picture();
    pad.on = 0;
    light_editor_exec();
    CHECK_INT(picture(), 0xafa82cb0);
    palette_entry = 37;
    palette_column = 1;
    light_editor_exec();
    CHECK_INT(picture(), 0x4678b1);
    palette_entry = 60;
    hold(PDD_DGT_ST, 1);
    CHECK_INT(picture(), 0x15cfc4d1);
}
