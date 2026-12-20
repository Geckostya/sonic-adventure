/* each character's play and clear counts, and the play history in flash
 * memory, src/system/history.c. the test's flash library records each call */
#include <string.h>

#include "check.h"

#include "system/history.c"

static struct {
    int inits, autos, plays, synchs, reads;
    void *work[4];
    Uint32 auto_count;
    Uint8 mode, est, carry;
    Uint8 *param;
    UFS_AllPlayHistory history;
} flash;

Bool ufInitSystem(void *work1, void *work2, void *work3, void *work4)
{
    flash.inits++;
    flash.work[0] = work1;
    flash.work[1] = work2;
    flash.work[2] = work3;
    flash.work[3] = work4;
    return TRUE;
}

Bool ufAutoSynch(Uint32 count)
{
    flash.autos++;
    flash.auto_count = count;
    return TRUE;
}

Sint32 ufPlayTime(Uint8 mode, Uint8 est, Uint8 carry, Uint8 param[32])
{
    flash.plays++;
    flash.mode = mode;
    flash.est = est;
    flash.carry = carry;
    flash.param = param;
    return 1;
}

Bool ufSynch(void)
{
    flash.synchs++;
    return TRUE;
}

Bool ufReadAllHead(Uint8 *id, UFS_AllPlayHistory *history)
{
    (void)id;
    flash.reads++;
    *history = flash.history;
    return 1;
}

static int read_count(int character, int offset)
{
    int i = character * HISTORY_SIZE + offset;

    return (history_counts[i] << 8) | history_counts[i + 1];
}

static void set_count(int character, int offset, int count)
{
    int i = character * HISTORY_SIZE + offset;

    history_counts[i] = count >> 8;
    history_counts[i + 1] = count & 0xff;
}

TEST(init_starts_the_library_turns_synchs_off_and_counts_neither)
{
    history_init();
    CHECK_INT(flash.inits, 1);
    CHECK_PTR(flash.work[0], history_work1);
    CHECK_PTR(flash.work[1], history_work2);
    CHECK_PTR(flash.work[2], WORK_AREA);
    CHECK_PTR(flash.work[3], WORK_AREA + UFD_WORK3_SIZ);
    CHECK_INT(flash.autos, 1);
    CHECK_INT(flash.auto_count, 0);
    CHECK_INT(flash.plays, 1);
    CHECK_INT(flash.mode, UFD_PLAY);
    CHECK_INT(flash.est, 0xff);
    CHECK_INT(flash.carry, 0xff);
    CHECK_PTR(flash.param, NULL);
    CHECK_INT(flash.synchs, 0);
}

TEST(write_records_the_time_and_synchs)
{
    history_write();
    CHECK_INT(flash.plays, 1);
    CHECK_INT(flash.mode, UFD_PLAY);
    CHECK_INT(flash.synchs, 1);
    CHECK_INT(flash.inits, 0);
}

TEST(restart_starts_the_library_alone)
{
    history_restart();
    CHECK_INT(flash.inits, 1);
    CHECK_PTR(flash.work[2], WORK_AREA);
    CHECK_INT(flash.autos, 0);
    CHECK_INT(flash.plays, 0);
}

TEST(counts_start_at_zero_for_every_character)
{
    int i;

    for (i = 0; i < HISTORY_CHARACTERS * HISTORY_SIZE; i++) {
        CHECK_INT(history_counts[i], 0);
    }
}

TEST(a_play_adds_one_big_endian_to_its_character_alone)
{
    int c;

    history_count_play(3);
    CHECK_INT(read_count(3, HISTORY_PLAYS), 1);
    CHECK_INT(history_counts[3 * HISTORY_SIZE], 0);
    CHECK_INT(history_counts[3 * HISTORY_SIZE + 1], 1);
    for (c = 0; c < HISTORY_CHARACTERS; c++) {
        CHECK_INT(read_count(c, HISTORY_CLEARS), 0);
        if (c != 3) {
            CHECK_INT(read_count(c, HISTORY_PLAYS), 0);
        }
    }
}

TEST(a_clear_adds_to_the_clear_count_alone)
{
    history_count_clear(0);
    history_count_clear(0);
    CHECK_INT(read_count(0, HISTORY_CLEARS), 2);
    CHECK_INT(read_count(0, HISTORY_PLAYS), 0);
}

TEST(the_first_and_last_characters_count)
{
    history_count_play(0);
    history_count_play(HISTORY_CHARACTERS - 1);
    history_count_clear(HISTORY_CHARACTERS - 1);
    CHECK_INT(read_count(0, HISTORY_PLAYS), 1);
    CHECK_INT(read_count(HISTORY_CHARACTERS - 1, HISTORY_PLAYS), 1);
    CHECK_INT(read_count(HISTORY_CHARACTERS - 1, HISTORY_CLEARS), 1);
}

TEST(characters_out_of_range_change_nothing)
{
    static const int outside[] = {-1, HISTORY_CHARACTERS, 100, -2147483647 - 1,
                                  2147483647};
    Uint8 before[sizeof history_counts];
    int i;

    memset(history_counts, 0x5a, sizeof history_counts);
    memcpy(before, history_counts, sizeof before);
    for (i = 0; i < 5; i++) {
        history_count_play(outside[i]);
        history_count_clear(outside[i]);
    }
    CHECK_MEM(history_counts, before, sizeof before);
}

TEST(a_count_carries_into_its_high_byte)
{
    set_count(2, HISTORY_PLAYS, 0x00ff);
    history_count_play(2);
    CHECK_INT(read_count(2, HISTORY_PLAYS), 0x0100);
    set_count(2, HISTORY_CLEARS, 0x12ff);
    history_count_clear(2);
    CHECK_INT(read_count(2, HISTORY_CLEARS), 0x1300);
}

TEST(a_count_stops_at_0xffff)
{
    set_count(1, HISTORY_PLAYS, 0xfffd);
    history_count_play(1);
    CHECK_INT(read_count(1, HISTORY_PLAYS), 0xfffe);
    history_count_play(1);
    CHECK_INT(read_count(1, HISTORY_PLAYS), 0xffff);
    set_count(1, HISTORY_CLEARS, 0xfffe);
    history_count_clear(1);
    CHECK_INT(read_count(1, HISTORY_CLEARS), 0xffff);
}

TEST(a_count_at_0xffff_wraps_to_zero_as_shipped)
{
    /* the cap is tested after the add has wrapped */
    set_count(4, HISTORY_PLAYS, 0xffff);
    history_count_play(4);
    CHECK_INT(read_count(4, HISTORY_PLAYS), 0);
    set_count(4, HISTORY_CLEARS, 0xffff);
    history_count_clear(4);
    CHECK_INT(read_count(4, HISTORY_CLEARS), 0);
}

TEST(the_fifth_byte_is_never_written)
{
    int c;

    memset(history_counts, 0xa5, sizeof history_counts);
    for (c = 0; c < HISTORY_CHARACTERS; c++) {
        set_count(c, HISTORY_PLAYS, 0);
        set_count(c, HISTORY_CLEARS, 0);
        history_count_play(c);
        history_count_clear(c);
        CHECK_INT(history_counts[c * HISTORY_SIZE + 4], 0xa5);
    }
}

TEST(read_copies_the_times_and_starts_of_the_record)
{
    Uint16 times[PLAY_TIMES + 1];
    Uint32 starts[4];
    int i;

    for (i = 0; i < PLAY_TIMES; i++) {
        flash.history.PlayTime[i] = (Uint16)(0x100 * i + 0xff - i);
    }
    flash.history.FirstStartTime = 0x01020304;
    flash.history.PrevStartTime = 0xfffffffe;
    flash.history.StartCount = 0xffff;
    times[PLAY_TIMES] = 0xdead;
    starts[3] = 0xbeef;
    history_read(times, starts);
    CHECK_INT(flash.inits, 1);
    CHECK_INT(flash.reads, 1);
    for (i = 0; i < PLAY_TIMES; i++) {
        CHECK_INT(times[i], 0x100 * i + 0xff - i);
    }
    CHECK_INT(starts[0], 0x01020304);
    CHECK_INT(starts[1], 0xfffffffe);
    CHECK_INT(starts[2], 0xffff);
    /* nothing past the 24 times and 3 starts */
    CHECK_INT(times[PLAY_TIMES], 0xdead);
    CHECK_INT(starts[3], 0xbeef);
}
