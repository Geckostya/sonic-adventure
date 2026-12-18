/* console sound setting, stereo or mono */
#include <sg_xpt.h>
#include <shinobi.h>

/* the sound mode's byte, SM, in the copy of the console settings that
 * syBtCfgSet reads and writes in low memory */
#define CFG_SOUND_MODE (*(char *)0x8c00007e)
#ifdef SA_US
/* syCfg 1.14 reads the language byte as well, and fields of the console's
 * ID record from the boot ROM */
#define CFG_LANGUAGE (*(char *)0x8c00007d)
#include <string.h>
/* US-only (0x8c603b84): 0 when flash holds a valid console ID record */
Sint32 us_flash_id_8c603b84(Sint32 which);
static char *get_id(void);
static Sint32 check_id(Uint8 *id);
Sint32 syCfgGetBroadcast(Sint32 *broadcast);
Sint32 syCfgDigit(Sint32 c);
#endif

void *sygCfgBufAddr = NULL;
char *sygCfgBuild = "\nsyCfg Ver 1.00 Build:Sep 28 1998 14:59:49\n";

Sint32 syCfgInit(void *work)
{
    if (work == NULL) {
        return SYD_CFG_NG;
    }
    sygCfgBufAddr = work;
    return SYD_CFG_OK;
}

Sint32 syCfgExit(void)
{
    sygCfgBufAddr = NULL;
    return SYD_CFG_OK;
}

Sint32 syCfgSetSoundMode(Sint32 mode)
{
    Sint32 result;

    if (sygCfgBufAddr == NULL) {
        return SYD_CFG_NG;
    }
    if (mode != SYD_CFG_STEREO && mode != SYD_CFG_MONO) {
        return SYD_CFG_NG;
    }
    CFG_SOUND_MODE = mode;
    result = syBtCfgSet(SYD_BT_CFGWRT_SM, sygCfgBufAddr);
    if (result == SYD_BT_CFG_ERR) {
        return SYD_CFG_NG;
    }
    return SYD_CFG_OK;
}

Sint32 syCfgGetSoundMode(Sint32 *mode)
{
    Sint32 result;
    char setting;

    if (mode == NULL) {
        return SYD_CFG_NG;
    }
    /* a failure past the NULL test leaves *mode SYD_CFG_STEREO */
    *mode = SYD_CFG_STEREO;
    if (sygCfgBufAddr == NULL) {
        return SYD_CFG_NG;
    }
    result = syBtCfgSet(SYD_BT_CFGINI, sygCfgBufAddr);
    if (result == SYD_BT_CFG_ERR) {
        return SYD_CFG_NG;
    }
    setting = CFG_SOUND_MODE;
    if (setting == SYD_CFG_STEREO) {
        *mode = SYD_CFG_STEREO;
    } else if (setting == SYD_CFG_MONO) {
        *mode = SYD_CFG_MONO;
    } else {
        return SYD_CFG_NG;
    }
    return SYD_CFG_OK;
}

#ifdef SA_US
/* the console ID's country character into *country, '0' when there is no
 * ID */
Sint32 syCfgGetCountry(Sint32 *country)
{
    char *id;

    if (country == NULL) {
        return SYD_CFG_NG;
    }
    *country = '0';
    id = get_id();
    if (id == NULL) {
        return SYD_CFG_NG;
    }
    *country = id[10];
    return SYD_CFG_OK;
}

Sint32 syCfgDigit(Sint32 c)
{
    return c - '0';
}

Sint32 syCfgGetLanguage(Sint32 *language)
{
    Sint32 result;
    char setting;
    Sint32 broadcast;

    if (language == NULL) {
        return SYD_CFG_NG;
    }
    *language = 0;
    if (sygCfgBufAddr == NULL) {
        return SYD_CFG_NG;
    }
    result = syBtCfgSet(SYD_BT_CFGINI, sygCfgBufAddr);
    if (result == SYD_BT_CFG_ERR) {
        return SYD_CFG_NG;
    }
    setting = CFG_LANGUAGE;
    if (setting == -1) {
        syCfgGetBroadcast(&broadcast);
        if (broadcast == -1) {
            *language = 1;
        } else {
            *language = syCfgDigit(broadcast);
        }
    } else {
        *language = setting;
    }
    return SYD_CFG_OK;
}

Sint32 syCfgGetBroadcast(Sint32 *broadcast)
{
    char *id;

    if (broadcast == NULL) {
        return SYD_CFG_NG;
    }
    *broadcast = 0;
    id = get_id();
    if (id == NULL) {
        return SYD_CFG_NG;
    }
    *broadcast = id[11];
    return SYD_CFG_OK;
}

Sint32 syCfgGetRegion(Sint32 *region)
{
    char *id;

    if (region == NULL) {
        return SYD_CFG_NG;
    }
    *region = '0';
    id = get_id();
    if (id == NULL) {
        return SYD_CFG_NG;
    }
    *region = id[12];
    return SYD_CFG_OK;
}

/* copy the console ID's 6 bytes to buf: 1 when its check bytes agree, 2 when
 * they don't, 0 for no buf */
Sint32 syCfgGetConsoleId(void *buf)
{
    char *id;
    Sint32 result;

    if (buf == NULL) {
        return 0;
    }
    result = us_flash_id_8c603b84(0);
    id = kbCfgGetId();
    /* the US build keeps id in a frame slot */
    if (0) {
        (void)&id;
    }
    memcpy(buf, id + 2, 6);
    if (check_id((Uint8 *)id)) {
        result = 1;
    } else {
        result = 2;
    }
    return result;
}

static char *get_id(void)
{
    Sint32 result;

    result = us_flash_id_8c603b84(0);
    if (result != 0) {
        return NULL;
    }
    return kbCfgGetId();
}

/* 1 when the ID's byte 1 is the sum of its 6 bytes from byte 2, and byte 0
 * that sum's complement */
static Sint32 check_id(Uint8 *id)
{
    /* @hack registers (found by the permuter): sum as a register variable
     * and the copy s compared first, so the compare and NOT use a second
     * extu.b copy of sum in r5 as US does */
    Uint8 sum_check;
    register int sum;
    Uint8 check;
    int s;
    int total;
    int i;

    check = id[0];
    sum_check = id[1];
    total = 0;
    /* @hack spelling: total = total + id[i + 2], not +=, which keeps i and
     * reads at i + 2 + id each pass (0x8c5ff4e0); through +=, the loop
     * steps a pointer to the end of the bytes and the function is 62 bytes,
     * not 70 */
    for (i = 0; i < 6; i++) {
        total = total + id[i + 2];
    }
    sum = (Uint8)total;
    if ((s = (Uint8)sum) == sum_check && (Uint8)~s == check) {
        return 1;
    }
    return 0;
}
#endif
