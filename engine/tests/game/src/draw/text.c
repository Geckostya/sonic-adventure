/* src/draw/text.c: debug text. the store queues' area and the queues'
 * control registers are plain memory, so each test reads back the header and
 * the vertices a print sent, and the cells it recorded */
#include <stdio.h>

#include "check.h"

#include "draw/text.c"

#include "fakes/dreamcast_memory.h"

#define LIST_POINTER 0xa5000100U /* area 1, at 0x01000100 */
#define SENT 0xe1000100U /* where the queues write for it */
#define ROOM 0x10000

struct vertex {
    Uint32 control;
    Float x, y, w, u, v;
    Uint32 color;
    Uint32 unwritten;
};

static struct text_cell cells[TEXT_CELLS_MOST];
static int cell_count, records;
static Int cell_side;
static Float cell_w;
static Uint32 cell_color;

Int present_record(enum present_kind kind, const void *what, Int count, Int a,
                   Float b, Uint32 c)
{
    CHECK_INT(kind, PRESENT_TEXT);
    records++;
    cell_count = count;
    cell_side = a;
    cell_w = b;
    cell_color = c;
    if (count > 0) {
        memcpy(cells, what, sizeof *cells * count);
    }
    return 0;
}

static void setup(void)
{
    static PKMDWORD pointers[5];
    static Bool mapped;

    if (!mapped) {
        dreamcast_map(0xe1000000U, ROOM);
        dreamcast_map(0xff000000U, ROOM);
        mapped = TRUE;
    }
    memset((void *)0xe1000000ULL, 0, ROOM);
    pointers[KM_TRANS_POLYGON] = (PKMDWORD)(size_t)LIST_POINTER;
    _nj_vertex_buffer_.pCurrentPtr = pointers;
    _nj_context_[DEBUG_CONTEXT].GLOBALPARAMBUFFER = 0x11;
    _nj_context_[DEBUG_CONTEXT].ISPPARAMBUFFER = 0x22;
    _nj_context_[DEBUG_CONTEXT].TSPPARAMBUFFER = 0x33;
    _nj_context_[DEBUG_CONTEXT].TexturePARAMBUFFER = 0x44;
    _nj_current_texture = 5;
    frame_step = 0;
    records = cell_count = 0;
    text_style_init(NULL, 0, 0);
}

static Uint32 list_end(void)
{
    return (Uint32)(size_t)_nj_vertex_buffer_.pCurrentPtr[KM_TRANS_POLYGON];
}

static const struct vertex *vertex(int character, int corner)
{
    const struct vertex *first =
        (const struct vertex *)(size_t)(SENT + ENTRY_SIZE);

    return &first[(character * 4) + corner];
}

/* the cells read as the string they show */
static void check_cells(const char *expected)
{
    char shown[TEXT_CELLS_MOST + 1];
    int i;

    CHECK_INT(records, 1);
    CHECK_INT(cell_count, (int)strlen(expected));
    for (i = 0; i < cell_count; i++) {
        shown[i] = (char)cells[i].ch;
        CHECK_INT(cells[i].x, cells[0].x + (i * 16));
        CHECK_INT(cells[i].y, cells[0].y);
    }
    shown[i] = '\0';
    CHECK_STR(shown, expected);
    CHECK_INT(list_end(),
              LIST_POINTER + ENTRY_SIZE + (cell_count * 4 * ENTRY_SIZE));
    records = 0;
}

TEST(a_print_sends_the_header_and_a_strip_a_character)
{
    const Uint32 *header = (const Uint32 *)(size_t)SENT;
    const struct vertex *v;

    setup();
    text_print(NJM_LOCATION(2, 3), "A");
    CHECK_INT(header[0], 0x11);
    CHECK_INT(header[1], 0x22);
    CHECK_INT(header[2], 0x33);
    CHECK_INT(header[3], 0x44);
    CHECK_INT(QACR0, 0x04);
    CHECK_INT(QACR1, 0x04);
    CHECK_INT(_nj_current_texture, (Uint32)NO_TEXTURE);
    /* 'A' is column 1 of row 4 */
    v = vertex(0, 0);
    CHECK_INT(v->control, KM_VERTEXPARAM_NORMAL);
    CHECK_FLOAT(v->x, 33.0F);
    CHECK_FLOAT(v->y, 48.0F);
    CHECK_FLOAT(v->w, TEXT_INV_W);
    CHECK_FLOAT(v->u, 0.0625F + FONT_INSET);
    CHECK_FLOAT(v->v, 0.25F + FONT_INSET);
    CHECK_INT(v->color, TEXT_COLOR);
    CHECK_INT(v->unwritten, 0);
    v = vertex(0, 1);
    CHECK_INT(v->control, KM_VERTEXPARAM_NORMAL);
    CHECK_FLOAT(v->x, 28.0F);
    CHECK_FLOAT(v->y, 64.0F);
    CHECK_FLOAT(v->v, 0.3125F);
    v = vertex(0, 2);
    CHECK_INT(v->control, KM_VERTEXPARAM_NORMAL);
    CHECK_FLOAT(v->x, 52.0F);
    CHECK_FLOAT(v->y, 48.0F);
    CHECK_FLOAT(v->u, 0.125F);
    v = vertex(0, 3);
    CHECK_INT(v->control, KM_VERTEXPARAM_ENDOFSTRIP);
    CHECK_FLOAT(v->x, 47.0F);
    CHECK_FLOAT(v->y, 64.0F);
    CHECK_FLOAT(v->u, 0.125F);
    CHECK_FLOAT(v->v, 0.3125F);
    check_cells("A");
    CHECK_FLOAT(cell_w, TEXT_INV_W);
    CHECK_INT(cell_side, 16);
}

TEST(a_front_print_differs_by_its_depth_alone)
{
    struct vertex plain[8];
    int i;

    setup();
    text_print(NJM_LOCATION(1, 1), "x0");
    memcpy(plain, vertex(0, 0), sizeof plain);
    setup();
    text_print_front(NJM_LOCATION(1, 1), "x0");
    check_cells("x0");
    CHECK_FLOAT(cell_w, FRONT_INV_W);
    for (i = 0; i < 8; i++) {
        CHECK_FLOAT(plain[i].w, TEXT_INV_W);
        CHECK_FLOAT(vertex(0, i)->w, FRONT_INV_W);
        plain[i].w = FRONT_INV_W;
    }
    CHECK_MEM(vertex(0, 0), plain, sizeof plain);
}

TEST(a_zero_draws_as_the_fonts_o)
{
    setup();
    text_print(0, "0O");
    CHECK_FLOAT(vertex(0, 0)->u, vertex(1, 0)->u);
    CHECK_FLOAT(vertex(0, 0)->v, vertex(1, 0)->v);
    check_cells("0O"); /* though it's recorded as it was given */
}

TEST(size_and_color)
{
    setup();
    text_set_size(8);
    text_set_color(0xff112233);
    text_print(NJM_LOCATION(2, 3), "ab");
    CHECK_FLOAT(vertex(0, 0)->x, 17.0F);
    CHECK_FLOAT(vertex(0, 0)->y, 24.0F);
    CHECK_FLOAT(vertex(1, 0)->x, 25.0F);
    CHECK_FLOAT(vertex(0, 3)->x, 23.0F);
    CHECK_INT(vertex(1, 3)->color, 0xff112233);
    CHECK_INT(cell_side, 8);
    CHECK_INT(cell_color, 0xff112233);
    text_exit();
}

TEST(an_empty_print_sends_the_header_alone)
{
    setup();
    text_print(0, "");
    CHECK_INT(records, 1);
    CHECK_INT(cell_count, 0);
    CHECK_INT(list_end(), LIST_POINTER + ENTRY_SIZE);
}

TEST(a_row_past_the_most_cells_records_none)
{
    char row[TEXT_CELLS_MOST + 2];

    setup();
    memset(row, 'm', sizeof row);
    row[TEXT_CELLS_MOST] = '\0';
    text_print(0, row);
    CHECK_INT(cell_count, TEXT_CELLS_MOST);
    row[TEXT_CELLS_MOST] = 'm';
    row[TEXT_CELLS_MOST + 1] = '\0';
    text_print(0, row);
    CHECK_INT(cell_count, -1);
    text_print(0, "m"); /* and the next starts over */
    CHECK_INT(cell_count, 1);
}

TEST(a_frames_later_steps_print_nothing)
{
    setup();
    frame_step = 1;
    text_print(0, "a");
    text_print_front(0, "a");
    text_print_number(0, 1, 1);
    text_print_binary(0, 1, 1);
    text_print_hex(0, 1, 1);
    text_print_float(0, 1.0F, 1);
    text_printf(0, "%d", 1);
    CHECK_INT(records, 0);
    CHECK_INT(list_end(), LIST_POINTER);
    CHECK_INT(_nj_current_texture, 5);
}

static void number(Int value, Int digits, const char *expected)
{
    setup();
    text_print_number(0, value, digits);
    check_cells(expected);
}

TEST(numbers)
{
    number(0, 1, "0");
    number(7, 3, "007");
    number(1234567890, 10, "1234567890");
    number(987654321, 9, "987654321");
    number(-42, 4, "-0042");
    /* a leading digit past 9 shows as 0, and the digits below it still show */
    number(1234, 3, "034");
    number(1234, 2, "04");
    number(1234, 1, "4");
    number(2147483647, 10, "2147483647");
}

/* each digit of a number, in a field of each width */
TEST(numbers_of_every_width)
{
    char expected[12];
    Int value = 0;
    int digits;

    for (digits = 1; digits <= 9; digits++) {
        value = (value * 10) + 9; /* the most a field holds */
        snprintf(expected, sizeof expected, "%0*d", digits, value);
        number(value, digits, expected);
        snprintf(expected, sizeof expected, "%0*d", digits + 1, value);
        number(value, digits + 1, expected);
        snprintf(expected, sizeof expected, "%0*d", digits + 1, value + 1);
        number(value + 1, digits + 1, expected);
    }
    number(100, 2, "00"); /* a 10 shows as 0, not as the next character */
}

TEST(each_printer_starts_at_its_place)
{
    int i;

    for (i = 0; i < 5; i++) {
        setup();
        text_set_size(8);
        switch (i) {
        case 0:
            text_print_number(NJM_LOCATION(3, 5), 1, 1);
            break;
        case 1:
            text_print_binary(NJM_LOCATION(3, 5), 1, 1);
            break;
        case 2:
            text_print_hex(NJM_LOCATION(3, 5), 1, 1);
            break;
        case 3:
            text_print_float(NJM_LOCATION(3, 5), 1.0F, 1);
            break;
        case 4:
            text_printf(NJM_LOCATION(3, 5), "%d", 1);
            break;
        }
        CHECK_INT(cells[0].x, 24);
        CHECK_INT(cells[0].y, 40);
        CHECK_INT(cells[0].ch, '1');
    }
}

TEST(a_number_past_ten_digits_repeats_the_billions)
{
    /* each digit past the tenth divides by a billion, as the tenth does */
    number(2000000005, 12, "200000000005");
}

TEST(no_digits_print_nothing)
{
    setup();
    text_print_number(0, 5, 0);
    CHECK_INT(cell_count, 0);
    text_print_binary(0, 5, 0);
    CHECK_INT(cell_count, 0);
    text_print_hex(0, 5, -1);
    CHECK_INT(cell_count, 0);
}

TEST(binary_and_hex)
{
    setup();
    text_print_binary(0, 0x5, 4);
    check_cells("0101");
    setup();
    text_print_binary(0, 0x80000001U, 32);
    check_cells("10000000000000000000000000000001");
    setup();
    text_print_hex(0, 0xdeadbeefU, 8);
    check_cells("DEADBEEF");
    setup();
    text_print_hex(0, 0x1234, 2);
    check_cells("34");
}

TEST(floats_pad_to_their_digits)
{
    setup();
    text_print_float(0, 1.5F, 3);
    check_cells("001.50000");
    setup();
    text_print_float(0, -12.25F, 2);
    check_cells("-12.25000");
    setup();
    text_print_float(0, 0.0F, 1);
    check_cells("0.00000");
}

TEST(printf_formats)
{
    setup();
    text_printf(NJM_LOCATION(1, 0), "%s=%d", "hp", -3);
    CHECK_INT(cells[0].x, 16);
    check_cells("hp=-3");
}

TEST(cells_send_again_as_they_were_printed)
{
    struct text_cell again[3];
    struct vertex sent[12];
    Int side;
    Float w;
    Uint32 color;

    setup();
    text_set_size(20);
    text_set_color(0xff00ff00);
    text_print_front(NJM_LOCATION(1, 2), "a0z");
    memcpy(sent, vertex(0, 0), sizeof sent);
    memcpy(again, cells, sizeof again);
    side = cell_side;
    w = cell_w;
    color = cell_color;
    setup();
    text_draw_cells(again, 3, side, w, color);
    CHECK_MEM(vertex(0, 0), sent, sizeof sent);
    CHECK_FLOAT(text_size, TEXT_SIZE); /* the style goes back */
    CHECK_INT(text_color, TEXT_COLOR);
    setup();
    text_draw_cells(again, 3, side, TEXT_INV_W, color);
    CHECK_FLOAT(vertex(0, 0)->w, TEXT_INV_W);
}
