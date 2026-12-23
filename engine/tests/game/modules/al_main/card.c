/* modules/al_main/card.c: eight drives of the test's own, and the a-life
 * file and executable files on their cards */
#include <stdio.h>
#include <stdlib.h>

#include "check.h"
#include "fakes/dreamcast_memory.h"

#include "al_main/card.c"

#include "src/object/objects.h"

int save_drive;

/* a drive's card. a command runs until buStat has said busy busy_for times,
 * and only then moves its bytes, or fails with fails */
static struct card {
    Bool ready;
    Sint32 find; /* buFindExecFile's result */
    char exec_name[16];
    Uint8 exec[EXEC_BLOCKS * BLOCK];
    Bool has_alife;
    Uint8 alife[0x4000];
    int alife_size; /* in blocks */
    int free_blocks;
    int busy;
    Sint32 fails;
    const Uint8 *from;
    Uint8 *to;
    int bytes;
    int deletes, writes;
} cards[CARD_DRIVES];
static int busy_for;
static Sint32 load_result, save_result, delete_result;
static BU_COMPLETECALLBACK complete;
static BU_PROGRESSCALLBACK progress;
static int disables;
static struct chao records[ALIFE_RECORDS + 1];
static Uint8 file_data[CHAO_FILE_DATA_SIZE];
static BUS_BACKUPFILEHEADER header_seen;
static BUS_TIME time_seen;

/* fail_drive's status that fails, counted from 1 without the busy ones */
static int fail_drive = -1, fail_at, stats;

static void queue(int drive, const void *from, void *to, int bytes)
{
    CHECK_INT(cards[drive].bytes, 0);
    cards[drive].from = from;
    cards[drive].to = to;
    cards[drive].bytes = bytes;
    cards[drive].busy = busy_for;
}

Sint32 buStat(Sint32 drive)
{
    struct card *card = &cards[drive];

    if (card->busy > 0) {
        card->busy--;
        return BUD_STAT_BUSY;
    }
    if (drive == fail_drive && ++stats == fail_at) {
        card->bytes = 0;
        return BUD_ERR_NO_DISK;
    }
    if (card->bytes != 0) {
        int bytes = card->bytes;

        card->bytes = 0;
        if (card->fails) {
            return card->fails;
        }
        memcpy(card->to, card->from, bytes);
    }
    return BUD_STAT_READY;
}

Sint32 buIsReady(Sint32 drive)
{
    return cards[drive].ready;
}

Sint32 buInit(Sint32 capacity, Sint32 drives, void *work, BU_INITCALLBACK func)
{
    CHECK_INT(capacity, BUD_CAPACITY_1MB);
    CHECK_INT(drives, BUD_USE_DRIVE_ALL);
    CHECK_PTR(work, card_work);
    func();
    return 0;
}

void buDisableServer(void)
{
    disables++;
}

void buSetCompleteCallback(BU_COMPLETECALLBACK func)
{
    complete = func;
}

void buSetProgressCallback(BU_PROGRESSCALLBACK func)
{
    progress = func;
}

Sint32 buIsExistFile(Sint32 drive, const char *name)
{
    CHECK_STR(name, "SONICADV_ALF");
    return cards[drive].has_alife ? BUD_ERR_OK : BUD_ERR_FILE_NOT_FOUND;
}

Sint32 buLoadFileEx(Sint32 drive, const char *name, void *to, Uint32 start,
                    Uint32 blocks)
{
    Uint8 *file;

    if (load_result != BUD_ERR_OK) {
        return load_result;
    }
    if (strcmp(name, "SONICADV_ALF") == 0) {
        CHECK_INT((start + blocks), cards[drive].alife_size);
        file = cards[drive].alife;
    } else {
        CHECK_STR(name, cards[drive].exec_name);
        file = cards[drive].exec;
    }
    queue(drive, file + (start * BLOCK), to, blocks * BLOCK);
    return BUD_ERR_OK;
}

Sint32 buMakeBackupFileImage(void *image, const BUS_BACKUPFILEHEADER *header)
{
    int start = 128 + (header->icon_num * BLOCK);
    int blocks = (start + header->save_size + BLOCK - 1) / BLOCK;

    header_seen = *header;
    CHECK(blocks * BLOCK <= (int)sizeof alife_image);
    memcpy((char *)image + start, header->save_data, header->save_size);
    return blocks;
}

Sint32 buSaveFile(Sint32 drive, const char *name, const void *from,
                  Uint32 blocks, BUS_TIME *time, Uint32 flag)
{
    CHECK_STR(name, "SONICADV_ALF");
    CHECK_INT(flag, BUD_FLAG_VERIFY | BUD_FLAG_COPYDISABLE);
    if (save_result != BUD_ERR_OK) {
        return save_result;
    }
    time_seen = *time;
    cards[drive].has_alife = TRUE;
    cards[drive].alife_size = blocks;
    cards[drive].writes++;
    queue(drive, from, cards[drive].alife, blocks * BLOCK);
    return BUD_ERR_OK;
}

Sint32 buGetDiskFree(Sint32 drive, Sint32 type)
{
    return cards[drive].free_blocks;
}

Sint32 buFindExecFile(Sint32 drive, char *name)
{
    if (cards[drive].find == BUD_ERR_OK) {
        strcpy(name, cards[drive].exec_name);
    }
    return cards[drive].find;
}

Sint32 buDeleteFile(Sint32 drive, const char *name)
{
    CHECK_STR(name, cards[drive].exec_name);
    cards[drive].deletes++;
    return delete_result;
}

Sint32 buSaveExecFile(Sint32 drive, const char *name, const void *from,
                      Uint32 blocks, BUS_TIME *time, Uint32 flag)
{
    CHECK_STR(name, "SONICADV__VM");
    CHECK_PTR(from, SET_AREA_1);
    CHECK_INT(blocks, 128);
    strcpy(cards[drive].exec_name, name);
    cards[drive].find = BUD_ERR_OK;
    cards[drive].writes++;
    time_seen = *time;
    queue(drive, from, cards[drive].exec, blocks * BLOCK);
    return BUD_ERR_OK;
}

Sint32 buRewriteExecFile(Sint32 drive, const char *name, const void *from,
                         Uint32 start, Uint32 blocks)
{
    CHECK_STR(name, cards[drive].exec_name);
    CHECK_INT(blocks, 1);
    cards[drive].writes++;
    queue(drive, from, cards[drive].exec + (start * BLOCK), BLOCK);
    return BUD_ERR_OK;
}

Sint32 syRtcGetDate(SYS_RTC_DATE *date)
{
    date->year = 1999;
    date->month = 9;
    date->day = 8;
    date->hour = 7;
    date->minute = 6;
    date->second = 5;
    date->dayofweek = 4;
    return 0;
}

struct chao *chao_get_records(void)
{
    return records;
}

Uint8 *chao_get_file_data(void)
{
    return file_data;
}

int card_admit_type(Uint8 *type)
{
    *type &= 127;
    return *type <= CHAO_EGG || *type == CHAO_PARTNER;
}

void chao_breed(struct chao *first, struct chao *second, struct chao *child)
{
    memset(child, 0, sizeof *child);
    child->name[0] = first->name[0];
    child->name[1] = second->name[0];
}

static void begin(void)
{
    int i;

    world_begin();
    memset(cards, 0, sizeof cards);
    memset(card_menu_drives, 0, sizeof card_menu_drives);
    memset(records, 0, sizeof records);
    memset(file_data, 0, sizeof file_data);
    for (i = 0; i < CARD_DRIVES; i++) {
        cards[i].find = BUD_ERR_FILE_NOT_FOUND;
        cards[i].free_blocks = 200;
    }
    save_drive = 2;
    busy_for = 3;
    load_result = save_result = delete_result = BUD_ERR_OK;
    disables = 0;
    world_log[0] = 0;
}

/* give drive's card an executable file with its Chao in block, and the mark */
static struct chao *add_exec(int drive, int block)
{
    struct card *card = &cards[drive];
    struct exec_block *head = (struct exec_block *)card->exec;
    struct chao *chao = (struct chao *)(card->exec + (block * BLOCK));

    card->find = BUD_ERR_OK;
    strcpy(card->exec_name, "SOMEBODY__VM");
    memcpy(head->mark.text, "CHAO ACCEPT", 12);
    head->mark.chao_offset = (block * BLOCK) + 0x20;
    chao[0].type = CHAO_RUN;
    chao[0].name[0] = 'R';
    chao[1].type = CHAO_EGG;
    chao[1].name[0] = 'E';
    return chao;
}

static void settle(int drive)
{
    while (buStat(drive) == BUD_STAT_BUSY) {
        ;
    }
}

TEST(a_record_fills_a_block)
{
    CHECK_INT(sizeof(struct chao), BLOCK);
}

TEST(a_start_clears_each_drive)
{
    int i;

    begin();
    memset(card_menu_drives, 1, sizeof card_menu_drives);
    cards[1].ready = cards[7].ready = TRUE;
    CHECK_INT(card_drives_start(), 1);
    CHECK_INT(disables, 1);
    CHECK_PTR(complete, drive_complete);
    CHECK_PTR(progress, drive_progress);
    CHECK_INT(card_count, 2);
    for (i = 0; i < CARD_DRIVES; i++) {
        struct card_menu_drive *drive = &card_menu_drives[i];

        CHECK_INT(drive->was_present, 0);
        CHECK_INT(drive->present, i == 1 || i == 7);
        CHECK_INT(drive->error, 0);
        CHECK_INT(drive->exec_marked, 0);
        CHECK_INT(drive->chao.type, CHAO_NOTHING);
        CHECK_INT(drive->egg.type, CHAO_NOTHING);
    }
    cards[1].ready = FALSE;
    card_drives_refresh();
    CHECK_INT(card_count, 1);
    CHECK_INT(card_menu_drives[1].was_present, 1);
    CHECK_INT(card_menu_drives[1].present, 0);
    CHECK_INT(card_menu_drives[7].was_present, 1);
    card_drives_end();
    CHECK_INT(stub_calls("card_init"), 1);
}

TEST(the_library_s_callbacks_keep_each_drive)
{
    struct card_menu_drive *drive = &card_menu_drives[3];

    begin();
    CHECK_INT(drive_progress(3, 9, 5, 12), BUD_CBRET_OK);
    CHECK_INT(drive->op, 9);
    CHECK_INT(drive->count, 5);
    CHECK_INT(drive->max, 12);
    CHECK_INT(drive_complete(3, BUD_OP_LOADFILE, BUD_ERR_VERIFY, 0),
              BUD_CBRET_OK);
    CHECK_INT(drive->error, (Sint32)BUD_ERR_VERIFY);
    CHECK_INT(drive->op, 0);
    CHECK_INT(drive->count, 5);
    drive_complete(3, BUD_OP_MOUNT, BUD_ERR_UNFORMAT, 0);
    CHECK_INT(drive->present, 0);
    CHECK_INT(drive->error, (Sint32)BUD_ERR_VERIFY);
    drive_complete(3, BUD_OP_MOUNT, BUD_ERR_OK, 0);
    CHECK_INT(drive->present, 1);
    CHECK_INT(drive->was_present, 0);
    CHECK_INT(drive->error, 0);
    drive_progress(3, 9, 5, 12);
    drive_complete(3, BUD_OP_UNMOUNT, BUD_ERR_OK, 0);
    CHECK_INT(drive->present, 0);
    CHECK_INT(drive->was_present, 1);
    CHECK_INT(drive->count | drive->max | drive->op, 0);
    CHECK_INT(card_menu_drives[2].op, 0);
}

TEST(a_wait_ends_on_a_failure)
{
    static const Sint32 failures[] = {
        BUD_ERR_INVALID_PARAM, BUD_ERR_NO_DISK,        BUD_ERR_UNFORMAT,
        BUD_ERR_DISK_FULL,     BUD_ERR_FILE_NOT_FOUND, BUD_ERR_CANNOT_OPEN,
        BUD_ERR_ACCESS_DENIED, BUD_ERR_VERIFY,         BUD_ERR_ILLEGAL_DISK,
        BUD_ERR_UNKNOWN_DISK,
    };
    int i;

    for (i = 0; i < 10; i++) {
        CHECK_INT(keep_waiting(failures[i]), 0);
    }
    CHECK_INT(keep_waiting(BUD_STAT_BUSY), 1);
    CHECK_INT(keep_waiting(BUD_ERR_BUSY), 1);
}

TEST(the_alife_file_comes_back_as_saved)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        file_data[0] = 1;
        file_data[CHAO_FILE_DATA_SIZE - 1] = 2;
        records[0].name[0] = 'A';
        records[ALIFE_RECORDS - 1].name[0] = 'Z';
        records[ALIFE_RECORDS].name[0] = 'x';
        CHECK_INT((i ? alife_save_wait : alife_save)(), 1);
        CHECK_INT(cards[2].bytes == 0, i);
        settle(2);
        CHECK_INT(cards[2].alife_size, 28);
        CHECK_INT(header_seen.icon_num, 3);
        CHECK_INT(header_seen.icon_speed, 6);
        CHECK_PTR(header_seen.icon_palette, alife_palette);
        CHECK_PTR(header_seen.icon_data, alife_icon);
        CHECK_INT(time_seen.year, 1999);
        CHECK_INT(time_seen.month, 9);
        CHECK_INT(time_seen.day, 8);
        CHECK_INT(time_seen.hour, 7);
        CHECK_INT(time_seen.minute, 6);
        CHECK_INT(time_seen.second, 5);
        CHECK_INT(time_seen.dayofweek, 4);
        memset(file_data, 0, sizeof file_data);
        memset(records, 0, sizeof records);
        CHECK_INT(alife_load(), 1);
        CHECK_INT(file_data[0], 1);
        CHECK_INT(file_data[CHAO_FILE_DATA_SIZE - 1], 2);
        CHECK_INT(records[0].name[0], 'A');
        CHECK_INT(records[ALIFE_RECORDS - 1].name[0], 'Z');
        CHECK_INT(records[ALIFE_RECORDS].name[0], 0);
    }
}

TEST(a_load_that_fails_changes_nothing)
{
    begin();
    file_data[0] = 9;
    CHECK_INT(alife_load(), 0);
    cards[2].has_alife = TRUE;
    cards[2].alife_size = 28;
    load_result = BUD_ERR_BUSY;
    CHECK_INT(alife_load(), 0);
    load_result = BUD_ERR_OK;
    cards[2].fails = BUD_ERR_VERIFY;
    CHECK_INT(alife_load(), 0);
    CHECK_INT(file_data[0], 9);
}

TEST(a_new_alife_file_needs_its_room)
{
    int i;

    for (i = 0; i < 2; i++) {
        int (*save)(void) = i ? alife_save_wait : alife_save;

        begin();
        cards[2].free_blocks = 27;
        CHECK_INT(save(), 0);
        CHECK_INT(cards[2].writes, 0);
        cards[2].free_blocks = 28;
        CHECK_INT(save(), 1);
        settle(2);
        cards[2].free_blocks = 0; /* a file there already takes none */
        CHECK_INT(save(), 1);
        settle(2);
        CHECK_INT(cards[2].writes, 2);
        save_result = BUD_ERR_BUSY;
        CHECK_INT(save(), 0);
        cards[2].has_alife = FALSE;
        cards[2].free_blocks = 28;
        CHECK_INT(save(), 0);
    }
}

TEST(a_waited_save_tells_of_a_failed_write)
{
    begin();
    cards[2].fails = BUD_ERR_VERIFY;
    CHECK_INT(alife_save_wait(), 0);
    CHECK(cards[2].has_alife);
    CHECK_INT(alife_save_wait(), 0);
    CHECK_INT(alife_save(), 1); /* it doesn't wait to know */
}

/* each access to a card's executable file */
static int read_it(Sint32 drive)
{
    static struct chao chao;

    return card_read_chao(drive, &chao);
}

static int read_egg_it(Sint32 drive)
{
    static struct chao chao;

    return fun_0c9023ac(drive, &chao);
}

static int write_it(Sint32 drive)
{
    static struct chao chao;

    return card_write_chao(drive, &chao);
}

static int write_egg_it(Sint32 drive)
{
    static struct chao chao;

    return card_write_egg(drive, &chao);
}

TEST(an_executable_file_without_the_mark_is_refused)
{
    static int (*const accesses[7])(Sint32) = {
        read_it,      read_egg_it,     card_delete_exec, write_it,
        write_egg_it, card_clear_chao, fun_0c902760,
    };
    int i;

    for (i = 0; i < 7; i++) {
        begin();
        add_exec(4, 30);
        CHECK_INT(accesses[i](4), 1);
        settle(4);
        cards[4].writes = cards[4].deletes = 0;
        cards[4].exec[0x1e0 + 11] = '!'; /* over the mark's NUL */
        CHECK_INT(accesses[i](4), 0);
        cards[4].exec[0x1e0 + 11] = 0;
        cards[4].exec[0x1e0] = 'c';
        CHECK_INT(accesses[i](4), 0);
        cards[4].exec[0x1e0] = 'C';
        cards[4].fails = BUD_ERR_NO_DISK;
        CHECK_INT(accesses[i](4), 0);
        cards[4].fails = 0;
        cards[4].find = BUD_ERR_NO_DISK;
        CHECK_INT(accesses[i](4), 0);
        CHECK_INT(cards[4].writes | cards[4].deletes, 0);
        CHECK_INT(cards[4].bytes, 0);
    }
}

TEST(a_card_s_chao_and_egg_are_read_and_written_in_place)
{
    struct chao *kept, read, chao;

    begin();
    kept = add_exec(4, 30);
    CHECK_INT(card_read_chao(4, &read), 1);
    settle(4);
    CHECK_INT(read.name[0], 'R');
    CHECK_INT(fun_0c9023ac(4, &read), 1);
    settle(4);
    CHECK_INT(read.name[0], 'E');
    memset(&chao, 0, sizeof chao);
    chao.name[0] = 'N';
    CHECK_INT(card_write_chao(4, &chao), 1);
    settle(4);
    CHECK_INT(kept[0].name[0], 'N');
    CHECK_INT(kept[1].name[0], 'E');
    chao.name[0] = 'M';
    CHECK_INT(card_write_egg(4, &chao), 1);
    settle(4);
    CHECK_INT(kept[0].name[0], 'N');
    CHECK_INT(kept[1].name[0], 'M');
    CHECK_INT(card_clear_chao(4), 1);
    settle(4);
    CHECK_INT(kept[0].type, CHAO_NOTHING);
    CHECK_STR(kept[0].name, "DUMMY");
    CHECK_INT(kept[0].skills.swim, 160);
    CHECK_INT(kept[0].skills.power, 490);
    CHECK_INT(kept[1].name[0], 'M');
    kept[0].name[0] = 'K';
    CHECK_INT(fun_0c902760(4), 1);
    settle(4);
    CHECK_INT(kept[0].name[0], 'K');
    CHECK_STR(kept[1].name, "DUMMY");
    CHECK_INT(kept[1].type, CHAO_NOTHING);
}

TEST(a_file_is_deleted_or_not)
{
    begin();
    CHECK_INT(card_delete_exec(1), 0);
    add_exec(1, 24);
    CHECK_INT(card_delete_exec(1), 1);
    delete_result = BUD_ERR_BUSY;
    CHECK_INT(card_delete_exec(1), 0);
    CHECK_INT(cards[1].deletes, 2);
}

/* a card without a file: its new one holds what the write gives, at the
 * blocks the gardens' executable keeps */
TEST(a_card_without_a_file_gets_the_gardens_executable)
{
    struct chao chao, *made;

    begin();
    dreamcast_map(0x0cb70000, 0x10000);
    memset(&chao, 0, sizeof chao);
    chao.name[0] = 'N';
    chao.type = CHAO_FLY;
    made = (struct chao *)(cards[0].exec + (24 * BLOCK));
    CHECK_INT(card_read_chao(0, &chao), 0);
    CHECK_INT(fun_0c9023ac(0, &chao), 0);
    cards[0].free_blocks = 127;
    CHECK_INT(card_write_chao(0, &chao), 0);
    CHECK_INT(card_write_egg(0, &chao), 0);
    CHECK_INT(card_clear_chao(0), 0);
    CHECK_INT(fun_0c902760(0), 0);
    cards[0].free_blocks = 128;
    CHECK_INT(card_write_chao(0, &chao), 1);
    settle(0);
    CHECK_INT(made[0].name[0], 'N');
    CHECK_INT(made[1].name[0], 0);
    cards[0].find = BUD_ERR_FILE_NOT_FOUND;
    CHECK_INT(card_write_egg(0, &chao), 1);
    settle(0);
    CHECK_INT(made[0].type, CHAO_NOTHING);
    CHECK_INT(made[0].name[0], 0);
    CHECK_INT(made[1].name[0], 'N');
    cards[0].find = BUD_ERR_FILE_NOT_FOUND;
    CHECK_INT(card_clear_chao(0), 1);
    settle(0);
    CHECK_STR(made[0].name, "DUMMY");
    made[0].name[0] = 0;
    cards[0].find = BUD_ERR_FILE_NOT_FOUND;
    CHECK_INT(fun_0c902760(0), 1);
    settle(0);
    CHECK_STR(made[0].name, "DUMMY");
}

/* the executable in memory keeps the last egg written to a new file, so
 * the next card's new file gets a copy of the egg */
TEST(a_new_file_carries_the_last_card_s_egg)
{
    struct chao egg, chao;

    begin();
    dreamcast_map(0x0cb70000, 0x10000);
    memset(&egg, 0, sizeof egg);
    memset(&chao, 0, sizeof chao);
    egg.type = CHAO_EGG;
    chao.type = CHAO_RUN;
    card_write_egg(0, &egg);
    settle(0);
    card_write_chao(1, &chao);
    settle(1);
    CHECK_INT(((struct chao *)(cards[1].exec + (24 * BLOCK)))->type, CHAO_RUN);
    CHECK_INT(((struct chao *)(cards[1].exec + (25 * BLOCK)))->type, CHAO_EGG);
}

TEST(a_new_card_shows_its_chao_and_egg)
{
    struct card_menu_drive *drive = &card_menu_drives[5];
    struct chao *kept;

    begin();
    kept = add_exec(5, 40);
    kept[0].type |= 128;
    cards[5].ready = TRUE;
    card_drives_refresh();
    card_drives_take_changes();
    CHECK_INT(drive->was_present, 1);
    CHECK_INT(drive->arrived, 1);
    CHECK_INT(drive->exec_marked, 1);
    CHECK_INT(drive->chao.type, CHAO_RUN);
    CHECK_INT(drive->chao.name[0], 'R');
    CHECK_INT(drive->egg.type, CHAO_EGG);
    CHECK_INT(card_menu_drives[4].arrived, 0);
    CHECK_LOG("%s", "");
    card_drives_take_changes();
    CHECK_INT(drive->arrived, 0);
    CHECK_INT(drive->chao.type, CHAO_RUN);
    cards[5].ready = FALSE;
    card_drives_refresh();
    card_drives_take_changes();
    CHECK_LOG("sound %d;", SE_MENU_CLOSE);
    CHECK_INT(drive->was_present, 0);
    CHECK_INT(drive->exec_marked, 0);
    CHECK_INT(drive->chao.type, CHAO_NOTHING);
    CHECK_INT(drive->egg.type, CHAO_NOTHING);
    card_drives_take_changes();
    CHECK_LOG("%s", "");
}

TEST(a_new_card_with_no_file_to_take_is_empty)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        cards[0].ready = cards[7].ready = TRUE;
        if (i > 0) {
            add_exec(0, 24);
        }
        if (i == 2) {
            cards[0].exec[0x1e0] = 0;
        }
        add_exec(7, 24);
        memset(&card_menu_drives[0].chao, 0, 2 * sizeof(struct chao));
        card_menu_drives[0].exec_marked = 1;
        card_drives_refresh();
        card_drives_take_changes();
        CHECK_INT(card_menu_drives[0].arrived, 1);
        CHECK_INT(card_menu_drives[0].exec_marked, i == 1);
        CHECK_INT(card_menu_drives[0].chao.type,
                  i == 1 ? CHAO_RUN : CHAO_NOTHING);
        CHECK_INT(card_menu_drives[0].egg.type,
                  i == 1 ? CHAO_EGG : CHAO_NOTHING);
        CHECK_INT(card_menu_drives[7].chao.type, CHAO_RUN); /* it goes on */
    }
}

TEST(a_slot_empties_at_a_type_it_cannot_hold)
{
    struct chao *kept;

    begin();
    kept = add_exec(0, 24);
    kept[0].type = 60;
    kept[1].type = CHAO_RUN; /* no egg */
    kept = add_exec(1, 24);
    kept[1].type = 60;
    cards[0].ready = cards[1].ready = TRUE;
    card_drives_refresh();
    card_drives_take_changes();
    CHECK_INT(card_menu_drives[0].exec_marked, 1);
    CHECK_INT(card_menu_drives[0].chao.type, CHAO_NOTHING);
    CHECK_INT(card_menu_drives[0].egg.type, CHAO_NOTHING);
    CHECK_INT(card_menu_drives[1].chao.type, CHAO_RUN);
    CHECK_INT(card_menu_drives[1].egg.type, CHAO_NOTHING);
}

TEST(a_partner_in_the_egg_s_slot_breeds)
{
    struct chao *kept;

    begin();
    kept = add_exec(0, 24);
    kept[1].type = CHAO_PARTNER;
    kept[1].name[0] = 'P';
    cards[0].ready = TRUE;
    card_drives_refresh();
    card_drives_take_changes();
    CHECK_INT(card_menu_drives[0].egg.type, CHAO_EGG);
    CHECK_STR(card_menu_drives[0].egg.name, "RP");
    CHECK_INT(cards[0].writes, 1);
    CHECK_INT(kept[1].type, CHAO_EGG);
    CHECK_STR(kept[1].name, "RP");
    CHECK_INT(kept[0].type, CHAO_RUN);
}

/* a wait that fails drops the later drives till the next call */
TEST(a_failed_wait_leaves_the_later_drives)
{
    begin();
    add_exec(0, 24);
    add_exec(1, 24);
    cards[0].ready = cards[1].ready = TRUE;
    card_drives_refresh();
    card_menu_drives[0].chao.type = CHAO_NOTHING;
    cards[0].fails = BUD_ERR_NO_DISK;
    card_drives_take_changes();
    CHECK_INT(card_menu_drives[0].exec_marked, 0); /* no mark was read */
    CHECK_INT(card_menu_drives[1].chao.type, CHAO_RUN);
}

TEST(a_failed_load_ends_the_call)
{
    int i;

    for (i = 2; i <= 4; i++) {
        begin();
        add_exec(0, 24)[1].type = CHAO_PARTNER;
        add_exec(1, 24);
        cards[0].ready = cards[1].ready = TRUE;
        card_drives_refresh();
        fail_at = i;
        stats = 0;
        busy_for = 0;
        cards[0].fails = 0;
        fail_drive = 0;
        card_drives_take_changes();
        fail_drive = -1;
        CHECK_INT(card_menu_drives[0].was_present, 1);
        CHECK_INT(card_menu_drives[0].exec_marked, 1);
        CHECK_INT(card_menu_drives[1].arrived, 0);
        CHECK_INT(card_menu_drives[1].was_present, 0);
        /* the next call takes in the later drive, but not the first's rest */
        card_drives_take_changes();
        CHECK_INT(card_menu_drives[1].chao.type, CHAO_RUN);
        CHECK_INT(card_menu_drives[0].arrived, 0);
    }
}

/* it polls a ready drive for as long as it stays ready */
TEST(the_unused_wait_ends_only_on_a_failure)
{
    begin();
    fail_at = 50;
    stats = 0;
    fail_drive = 2;
    CHECK_INT(fun_0c90288c(), 0);
    CHECK_INT(stats, 50);
}
