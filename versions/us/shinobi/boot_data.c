/* new in the US release: two words the game keeps in the system area, at
 * 0x8c008200 and 0x8c008202, across the reboot into the browser and back.
 * each is good while its mark, the bytes "AGES", stands after them, and reads
 * as 0 otherwise. the second word is the video mode the game ran in, plus 1.
 * nothing calls the first's. the names are placeholders */
#include <sg_xpt.h>

#define BOOT_MARK 0x53454741
#define FIRST_WORD (*(Sint16 *)0x8c008202)
#define FIRST_MARK (*(Uint32 *)0x8c008208)
#define SECOND_WORD (*(Sint16 *)0x8c008200)
#define SECOND_MARK (*(Uint32 *)0x8c008204)

void us_boot_word_set_8c10b9f0(Sint16 data)
{
    FIRST_WORD = data;
    FIRST_MARK = BOOT_MARK;
}

Sint16 us_boot_word_get_8c10b9fc(void)
{
    if (FIRST_MARK != BOOT_MARK) {
        return 0;
    }
    return FIRST_WORD;
}

void us_boot_data_set_8c10ba12(Sint16 data)
{
    SECOND_WORD = data;
    SECOND_MARK = BOOT_MARK;
}

Sint16 us_boot_data_get_8c10ba1e(void)
{
    if (SECOND_MARK != BOOT_MARK) {
        return 0;
    }
    return SECOND_WORD;
}
