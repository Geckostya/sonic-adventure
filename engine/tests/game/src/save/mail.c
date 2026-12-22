/* src/save/mail.c: the pages written for the browser, each decoded again,
 * and the internet settings they need */
#include <stddef.h>
#include <stdlib.h>

#include "check.h"
#include "fakes/dreamcast_memory.h"

#include "save/mail.c"

/* one page serves all four writers, each with a letter of its own */
#define PAGE_HEAD "<form "
/* each mark with one letter wrong, which none of them may be taken for */
#define NEAR_MARKS                                                             \
    " ?ailid m?ilid ma?lid mai?id mail?d maili? ?cid d?id dc?d dci?"           \
    " ?haodata c?aodata ch?odata cha?data chao?ata chaod?ta chaoda?a chaodat?"
/* and each again, after the first, which counts */
#define PAGE_TAIL "></form><!-- mailid dcid chaodata -->"
static const char page_text[] = PAGE_HEAD
    "?\"" NEAR_MARKS "><input name=\"mailid\" value=\"MMMMMMMMMMMMMMMMMMMM"
    "\"><input name=\"dcid\" value=\"DDDDDDDDDDDDDDDDDDDDDDDDD"
    "\"><input name=\"chaodata\" value=\"CCCCCCCCCCCCCCCCCCCCCC\"" PAGE_TAIL;
#define PAGE_SIZE ((int)sizeof(page_text) - 1)
#define PAGE_LETTER ((int)sizeof(PAGE_HEAD) - 1)

/* the flash, and how its calls go */
static struct isp_flash flash_image;
static int flash_init, flash_read_fails, flash_run_fails, flash_waits, packets,
    finishes;
static Uint32 packets_seen;
static int blocks;
static struct console_record console = {{1, 2, 3, 4, 5, 6, 7, 250}, {0}, 'E'};
static char written_name[16], written[8192];
static int written_size, written_kind, writes, sounds;

void *heap_alloc(int size)
{
    CHECK_INT(size % 4, 0);
    blocks++;
    return malloc(size);
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    blocks--;
    free(block);
}

Sint32 fmMngInit(Sint32 partition, void *work)
{
    CHECK_INT(partition, 2);
    CHECK(work != NULL);
    return flash_init;
}

Sint32 fmMngRead(Sint32 packet, void *buffer)
{
    CHECK(packet >= 0xc0 && packet <= 0xcb);
    if (packet == flash_read_fails) {
        return -1;
    }
    packets++;
    packets_seen |= 1U << (packet - 0xc0);
    memcpy(buffer, (char *)&flash_image + ((packet - 0xc0) * 60), 60);
    flash_waits = 2;
    return 0;
}

Sint32 fmMngExecServer(void)
{
    if (flash_waits-- > 0) {
        return FMD_STAT_RUNNING;
    }
    return packets == flash_run_fails ? FMD_STAT_ERR : FMD_STAT_COMPLETE;
}

void fmMngFinish(void)
{
    finishes++;
}

#ifdef SA_US
Sint32 kbCfgIni(Sint32 which)
{
    CHECK_INT(which, 0);
    return 0;
}
#else
void kbCfgIni(Sint32 which)
{
    CHECK_INT(which, 0);
}
#endif

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_RING);
    CHECK_INT(id | priority | volume, 0);
    sounds++;
    return 0;
}

void *kbCfgGetId(void)
{
    return &console;
}

int get_character(void)
{
    return 6;
}

int save_write_file(char *name, int size, int kind)
{
    CHECK(size < (int)sizeof written);
    strcpy(written_name, name);
    memcpy(written, WORK_AREA, size);
    written[size] = 0;
    written_size = size;
    written_kind = kind;
    writes++;
    return 0;
}

#ifdef SA_US
static char file_read[16];
static int music_asked = -5;

int loader_read_prs(char *name, void *dest)
{
    Sint32 *at = (Sint32 *)dest + 1;
    char *text = (char *)dest + 64;
    int i;

    strcpy(file_read, name);
    for (i = 0; i < 4; i++) {
        *at++ = text - (char *)dest;
        *at++ = PAGE_SIZE;
        memcpy(text, page_text, PAGE_SIZE);
        text[PAGE_LETTER] = "0123"[i];
        text += PAGE_SIZE;
    }
    return 0;
}

void stream_request_music(int music)
{
    music_asked = music;
}

/* the card's race record: the page written last, if there is one */
static Bool on_card;

int us_save_read_file_8c011a84(char *name)
{
    CHECK_STR(name, "SONICADV_H02");
    if (!on_card) {
        return -1;
    }
    memcpy(CARD_READ_AREA, written, written_size);
    CARD_READ_AREA[written_size] = 0;
    return written_size;
}
#else
void history_read(Uint16 *times, Uint32 *starts)
{
    int i;

    for (i = 0; i < 24; i++) {
        times[i] = 0x100 + i;
    }
    for (i = 0; i < 3; i++) {
        starts[i] = 0x10203040 + i;
    }
}

static void put_page(char *page, int *size, char letter)
{
    memcpy(page, page_text, PAGE_SIZE);
    page[PAGE_LETTER] = letter;
    *size = PAGE_SIZE;
}
#endif

static void set_up(void)
{
    dreamcast_map(0x0cd00000, 0x200000);
    flash_image.first.magic = 0x41474553;
    strcpy(flash_image.first.mail, "sonic@example.com");
    strcpy(flash_image.second.mail, "tails@example.com");
#ifndef SA_US
    put_page(chao_page, &chao_page_size, '0');
    put_page(player_page, &player_page_size, '1');
    put_page(cart_page, &cart_page_size, '2');
    put_page(mission_page, &mission_page_size, '3');
#endif
}

/* the record's bytes, decoded and unscrambled */
static Uint8 record[4096];
static int record_size;

static int digit_of(char ch)
{
    const char *digits =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const char *at = strchr(digits, ch);

    CHECK(ch != 0 && at != NULL);
    return at - digits;
}

static int decode(const char *text, int length, Uint8 *to)
{
    int bits = 0, held = 0, count = 0, i;

    CHECK_INT(length % 4, 0);
    while (length > 0 && text[length - 1] == '=') {
        length--;
    }
    for (i = 0; i < length; i++) {
        held = ((held << 6) | digit_of(text[i])) & 0xffff;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            to[count++] = held >> bits;
        }
    }
    return count;
}

/* a value's end */
static const char *expect(const char *at, const char *text)
{
    CHECK(strncmp(at, text, strlen(text)) == 0);
    return at + strlen(text);
}

/* CHECK the page written: its text around the values, the values
 * themselves, and the record's head. the record is left in record */
static void check_page(char letter, const char *address, Uint32 magic)
{
    const char *at = written, *end;
    char head[] = "<form ?\"" NEAR_MARKS "><input name=\"mailid\" value=\"";
    Uint8 id[16];
    Uint32 *words = (Uint32 *)record;
    Uint32 crc = 0xffff;
    int i, bit;

    for (i = 0; i < 64; i++) {
        CHECK_INT(*at++, ' ');
    }
    head[6] = letter;
    at = expect(at, head);
    at = expect(at, address);
    at = expect(at, "\"><input name=\"dcid\" value=\"");
#ifndef SA_US
    end = strchr(at, '"') - 1;
    CHECK_INT(end - at, 12);
    CHECK_INT(decode(at, 12, id), 8);
    CHECK(memcmp(id, console.id, 8) == 0);
    at = end;
#else
    (void)id;
#endif
    at = expect(at, "E\"><input name=\"chaodata\" value=\"");
    end = strchr(at, '"');
    record_size = decode(at, end - at, record);
    at = expect(end, "\"" PAGE_TAIL);
    CHECK_INT(at - written, written_size);
    CHECK_INT(record_size % 4, 0);
    for (i = 0; i < record_size / 4; i++) {
        words[i] ^= 0x5a455441 ^ ((Uint32)i * 0x4e414e41);
    }
    for (i = 4; i < record_size; i++) {
        crc ^= record[i] << 8;
        for (bit = 0; bit < 8; bit++) {
            crc = ((crc << 1) ^ (crc & 0x8000 ? 0x1021 : 0)) & 0xffff;
        }
    }
    CHECK_INT(words[0], crc ^ 0xffff);
    CHECK_INT(words[1], magic);
#ifndef SA_US
    CHECK_INT(((struct mail_head *)record)->starts[2], 0x10203042);
    CHECK_INT(((struct mail_head *)record)->times[23], 0x117);
#endif
    CHECK_INT(sounds, writes);
    CHECK_INT(blocks, 0);
}

/* the settings */

TEST(the_settings_are_found_by_either_mark)
{
    set_up();
    CHECK_INT(save_isp_found(), TRUE);
    CHECK_INT(packets, 12);
    CHECK_INT(packets_seen, 0xfff);
    CHECK_INT(finishes, 1);
    CHECK_INT(blocks, 0);
    flash_image.first.magic = 0;
    CHECK_INT(save_isp_found(), FALSE);
    flash_image.second.magic = 0x41474553;
    CHECK_INT(save_isp_found(), TRUE);
    CHECK_INT(blocks, 0);
}

TEST(a_flash_call_that_fails_finds_none)
{
    set_up();
    flash_init = -1;
    CHECK_INT(save_isp_found(), FALSE);
    CHECK_INT(packets, 0);
    flash_init = 0;
    flash_read_fails = 0xcb;
    CHECK_INT(save_isp_found(), FALSE);
    CHECK_INT(packets, 11);
    flash_read_fails = 0;
    packets = 0;
    flash_run_fails = 12;
    CHECK_INT(save_isp_found(), FALSE);
    CHECK_INT(packets, 12);
    CHECK_INT(finishes, 0);
    CHECK_INT(blocks, 0);
}

/* the encoding */

TEST(letters_and_digits_are_told_from_the_rest)
{
    static const char yes[] = "AZaz09Mm5", no[] = "@[`{/: _\0";
    int i;

    for (i = 0; yes[i] != 0; i++) {
        CHECK_INT(mail_is_alnum(yes[i]), TRUE);
    }
    for (i = 0; i < 9; i++) {
        CHECK_INT(mail_is_alnum(no[i]), FALSE);
    }
}

TEST(base64_pads_to_four)
{
    static const struct {
        const char *from, *text;
    } cases[] = {
        {"f", "Zg=="},
        {"fo", "Zm8="},
        {"foo", "Zm9v"},
        {"foob", "Zm9vYg=="},
        {"fooba", "Zm9vYmE="},
        {"foobar", "Zm9vYmFy"},
        {"\xff\xfe\xfb", "//77"},
        {"\xff\xfe\xfb?>~", "//77Pz5+"},
    };
    char text[16];
    unsigned i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        memset(text, 0, sizeof text);
        CHECK_INT(base64_encode(text, (const Uint8 *)cases[i].from,
                                strlen(cases[i].from)),
                  (int)strlen(cases[i].text));
        CHECK_STR(text, cases[i].text);
    }
    CHECK_INT(base64_encode(text, (const Uint8 *)"", 0), 0);
}

TEST(the_crc_is_ccitts_inverted)
{
    CHECK_INT(mail_crc(9, (const Uint8 *)"123456789"), 0xd64e);
    CHECK_INT(mail_crc(0, NULL), 0);
}

/* the pages */

TEST(a_chaos_page_carries_it)
{
    static struct chao chao;

    set_up();
    memset(&chao, 0x5a, sizeof chao);
    chao.type = 3;
    CHECK_INT(save_write_chao_mail(9, &chao), TRUE);
    CHECK_STR(written_name, "SONICADV_H00");
    CHECK_INT(written_kind, SAVE_FILE_CHAO);
    check_page('0', "sonic@example.com", 0xcdacb521);
    CHECK_INT(record_size, 68 + sizeof chao);
    CHECK(memcmp(record + 68, &chao, sizeof chao) == 0);
}

TEST(a_players_page_carries_the_save_in_play)
{
    set_up();
    memset(&saves[1], 0x33, sizeof saves[1]);
    save_slot = 1;
    /* the second set of settings */
    flash_image.chosen = 1;
    CHECK_INT(save_write_player_mail(0), TRUE);
    CHECK_STR(written_name, "SONICADV_H01");
    CHECK_INT(written_kind, SAVE_FILE_RECORD);
    check_page('1', "tails@example.com", 0xc3ddbdb3);
    CHECK_INT(record_size, 68 + sizeof saves[1]);
    CHECK(memcmp(record + 68, &saves[1], sizeof saves[1]) == 0);
}

TEST(a_missions_page_carries_its_values)
{
    struct values_mail *mail = (struct values_mail *)record;

    set_up();
    CHECK_INT(save_write_mission_mail(0, 1234, 5678), TRUE);
    CHECK_STR(written_name, "SONICADV_H03");
    CHECK_INT(written_kind, SAVE_FILE_EVENT);
    check_page('3', "sonic@example.com", 0xb5d8b4dd);
    CHECK_INT(record_size, 80);
    CHECK_INT(mail->values[0], 1234);
    CHECK_INT(mail->values[1], 5678);
    CHECK_INT(mail->values[2], 6);
}

/* act 4, character 5, 2 minutes and 30 seconds */
#define RACE 0x1e020504

TEST(a_races_page_carries_its_values)
{
    struct values_mail *mail = (struct values_mail *)record;

    set_up();
    CHECK_INT(save_write_cart_mail(0, RACE, 45), TRUE);
    CHECK_STR(written_name, "SONICADV_H02");
    CHECK_INT(written_kind, SAVE_FILE_CART);
    check_page('2', "sonic@example.com", 0xb6b1c421);
    CHECK_INT(mail->values[0], 4);
    CHECK_INT(mail->values[1], (2 * 3600) + (30 * 60) + 45);
    CHECK_INT(mail->values[2], 5);
#ifndef SA_US
    CHECK_INT(record_size, 80);
#endif
}

TEST(an_address_may_fill_its_room)
{
    static char full[49];

    set_up();
    memset(full, 'a', 48);
    memcpy(flash_image.first.mail, full, 48);
    ((char *)&flash_image)[offsetof(struct isp_flash, first.mail) + 48] = 'b';
    save_write_mission_mail(0, 1, 2);
    check_page('3', full, 0xb5d8b4dd);
    flash_image.first.mail[0] = 0;
    save_write_mission_mail(0, 1, 2);
    check_page('3', "", 0xb5d8b4dd);
}

TEST(without_settings_no_page_is_written)
{
    static struct chao chao;

    set_up();
    flash_image.first.magic = 0;
    CHECK_INT(save_write_chao_mail(0, &chao), FALSE);
    CHECK_INT(save_write_player_mail(0), FALSE);
    CHECK_INT(save_write_cart_mail(0, RACE, 0), FALSE);
    CHECK_INT(save_write_mission_mail(0, 1, 1), FALSE);
    CHECK_INT(writes, 0);
    CHECK_INT(sounds, 0);
    CHECK_INT(blocks, 0);
}

#ifdef SA_US
TEST(the_us_reads_its_pages_by_the_language)
{
    set_up();
    us_language_8c754bfc = 0;
    music_current = 12;
    save_write_mission_mail(0, 1, 1);
    CHECK_STR(file_read, "bro_jap.prs");
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(stub_calls("stream_reset"), 1);
    CHECK_INT(music_asked, 12);
    us_language_8c754bfc = 3;
    music_current = -1;
    music_asked = -5;
    save_write_mission_mail(0, 1, 1);
    CHECK_STR(file_read, "bro_usa.prs");
    CHECK_INT(stub_calls("stream_reset"), 2);
    CHECK_INT(music_asked, -5);
}

TEST(the_us_keeps_the_best_race_of_each)
{
    struct race_mail *mail = (struct race_mail *)record;

    set_up();
    save_write_cart_mail(0, RACE, 45);
    CHECK_INT(writes, 1);
    check_page('2', "sonic@example.com", 0xb6b1c421);
    CHECK_INT(record_size, sizeof(struct race_mail));
    CHECK_INT(mail->races[5][4].minutes, 2);
    CHECK_INT(mail->races[5][4].seconds, 30);
    CHECK_INT(mail->races[5][4].frames[0], 45);
    CHECK_INT(mail->races[0][0].minutes, 59);
    CHECK_INT(mail->races[7][5].seconds, 59);
    CHECK_INT(mail->races[7][5].frames[0], 99);
    on_card = TRUE;
    /* as fast, or slower */
    CHECK_INT(save_write_cart_mail(0, RACE, 45), TRUE);
    CHECK_INT(save_write_cart_mail(0, RACE, 46), TRUE);
    CHECK_INT(writes, 1);
    CHECK_INT(blocks, 0);
    /* faster */
    save_write_cart_mail(0, RACE, 44);
    CHECK_INT(writes, 2);
    /* another act's first keeps this one */
    save_write_cart_mail(0, 0x0a010500, 7);
    CHECK_INT(writes, 3);
    check_page('2', "sonic@example.com", 0xb6b1c421);
    CHECK_INT(mail->races[5][4].frames[0], 44);
    CHECK_INT(mail->races[5][0].minutes, 1);
    CHECK_INT(mail->races[5][0].seconds, 10);
    CHECK_INT(mail->values[1], 3600 + 600 + 7);
}

/* a race the card holds as 0 counts as unset */
TEST(the_us_writes_over_a_race_of_no_time)
{
    set_up();
    save_write_cart_mail(0, 0x00000504, 0);
    on_card = TRUE;
    save_write_cart_mail(0, RACE, 0);
    CHECK_INT(writes, 2);
}

/* an old race of a minute, a second or a frame alone is still a race */
TEST(the_us_keeps_the_shortest_races)
{
    static const struct {
        int race, frames;
    } olds[] = {{0x00010504, 0},
                {0x01000504, 0},
                {0x00000504, 1},
                {0x01000504, 60},
                {0x3c010504, 0}};
    unsigned i;

    for (i = 0; i < sizeof olds / sizeof olds[0]; i++) {
        set_up();
        on_card = FALSE;
        writes = 0;
        save_write_cart_mail(0, olds[i].race, olds[i].frames);
        CHECK_INT(writes, 1);
        on_card = TRUE;
        CHECK_INT(save_write_cart_mail(0, RACE, 45), TRUE);
        CHECK_INT(writes, 1);
    }
}

/* the table comes back from the card as it went, whatever memory holds */
TEST(the_us_reads_the_whole_table_back)
{
    static struct race_mail before;
    struct race_mail *mail = (struct race_mail *)record;
    int i, j;

    set_up();
    save_write_cart_mail(0, RACE, 45);
    /* give every byte of the table a value of its own */
    check_page('2', "sonic@example.com", 0xb6b1c421);
    on_card = TRUE;
    save_write_cart_mail(0, 0x01010000, 1);
    check_page('2', "sonic@example.com", 0xb6b1c421);
    before = *mail;
    memset(&race_mail, 0xa5, sizeof race_mail);
    save_write_cart_mail(0, 0x01010001, 1);
    check_page('2', "sonic@example.com", 0xb6b1c421);
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 6; j++) {
            if (i != 0 || j != 1) {
                CHECK(memcmp(&before.races[i][j], &mail->races[i][j],
                             sizeof before.races[i][j]) == 0);
            }
        }
    }
}

TEST(the_us_decodes_base64)
{
    static const struct {
        const char *text, *to;
        int size;
    } cases[] = {
        {"AZaz", "\x01\x96\xb3", 3},
        {"09+/", "\xd3\xdf\xbf", 3},
        {"Zg==", "f", 1},
        {"Zm8=AAAA", "fo", 2},
        {"Zg\0AAAA", "f", 1},
        {"Z!Z!", "\x64\x06\x40", 3}, /* any other letter is an A */
        {"5YBt", "\xe5\x80\x6d", 3},
        {"", "", 0},
    };
    Uint8 to[8];
    unsigned i;
    int j;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        memset(to, 0x77, sizeof to);
        base64_decode((char *)cases[i].text, to);
        for (j = 0; j < 8; j++) {
            CHECK_INT(to[j], j < cases[i].size ? (Uint8)cases[i].to[j] : 0x77);
        }
    }
}
#endif
