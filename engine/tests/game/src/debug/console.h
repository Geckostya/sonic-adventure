/* the console the debug screens print on, and the pads that work them.
 * include it after the game's .c */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define PRINTS 512

static struct printed {
    int column, row;
    char text[64];
    Uint32 color;
} printed[PRINTS];
static int prints;
static Uint32 print_color;
static PDS_PERIPHERAL pads[4];

static void console_put(Int loc, const char *text)
{
    struct printed *print = &printed[prints++];

    CHECK(prints <= PRINTS);
    print->column = loc >> 16;
    print->row = loc & 0xffff;
    print->color = print_color;
    snprintf(print->text, sizeof print->text, "%s", text);
}

void njPrintC(Int loc, const char *s)
{
    console_put(loc, s);
}

void njPrintColor(Uint32 c)
{
    print_color = c;
}

void njPrintH(Int loc, Uint32 val, Int digit)
{
    char text[32];

    snprintf(text, sizeof text, "%0*x", (int)digit, (unsigned)val);
    console_put(loc, text);
}

void njPrintD(Int loc, Int val, Int digit)
{
    char text[32];

    snprintf(text, sizeof text, "%*d", (int)digit, (int)val);
    console_put(loc, text);
}

void njPrintF(Int loc, Float val, Int digit)
{
    char text[32];

    snprintf(text, sizeof text, "%.*f", (int)digit, val);
    console_put(loc, text);
}

void njPrint(Int loc, const char *fmt, ...)
{
    char text[64];
    va_list args;

    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    console_put(loc, text);
}

static const struct printed *console_find(int column, int row)
{
    static const struct printed nothing = {0, 0, "", 0};
    int i;

    for (i = prints - 1; i >= 0; i--) {
        if (printed[i].column == column && printed[i].row == row) {
            return &printed[i];
        }
    }
    return &nothing;
}

/* the text last printed at a place since console_clear, or "" */
#define CHECK_SHOWN(column, row, expected)                                     \
    CHECK_STR(console_find(column, row)->text, expected)
#define CHECK_SHOWN_IN(column, row, expected)                                  \
    CHECK_INT(console_find(column, row)->color, expected)

static inline void console_clear(void)
{
    prints = 0;
}

/* pad port's buttons held and just pressed */
static inline void pad_put(int port, Uint32 on, Uint32 press)
{
    int i;

    for (i = 0; i < 4; i++) {
        per_info[i] = &pads[i];
    }
    pads[port].on = on | press;
    pads[port].press = press;
}
