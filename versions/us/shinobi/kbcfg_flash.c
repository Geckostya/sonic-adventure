/* new in the US release: kbCfgIni makes the boot ROM's console record ready
 * through the boot ROM, as the JP release's does, then reads two bytes of
 * flash memory at 0x1a05e. unless both are 0xff, they replace the record's
 * bytes at 0x8c000070, which are written back from the cache. it returns
 * the boot ROM's result, 0 when the record is ready */
#include <sg_xpt.h>
#include <shinobi.h>

#define FLASH_BYTES 0x1a05e
#define RECORD_BYTES ((Uint8 *)0x8c000070)

/* the boot ROM's own kbCfgIni, which kcfg.src builds under this name for
 * the US release */
Sint32 us_kbCfgIni_low(Sint32 which);

Sint32 kbCfgIni(Sint32 which)
{
    Sint32 result;
    Uint8 bytes[2];
    Uint8 *flash;
    Uint8 *record;

    result = us_kbCfgIni_low(which);
    /* @hack spelling: flash, a pointer to bytes, which reads them through the
     * address it keeps in R14 (MOV.B @R14 at 0x8c603ba4). through bytes, SHC
     * copies the address to R5 for the reads, and the function runs 2 bytes
     * long */
    flash = bytes;
    if (syBtFlRead(FLASH_BYTES, flash, 2) == 0) {
        if (flash[0] != 0xff || flash[1] != 0xff) {
            record = RECORD_BYTES;
            *record++ = flash[0];
            *record = flash[1];
            syCacheOCWB(RECORD_BYTES, 2);
        }
    }
    return result;
}
