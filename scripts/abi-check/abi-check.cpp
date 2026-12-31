#include <cstdint>
#include <cstddef>
#include <cstdio>
#include "fm.h"
namespace k {
#include "kernel-fm_rds.h"
struct fm_tune_parm {
	unsigned char err;
	unsigned char band;
	unsigned char space;
	unsigned char hilo;
	unsigned char deemphasis;
	unsigned short freq;		/* IN/OUT parameter */
};
struct fm_seek_parm {
	unsigned char err;
	unsigned char band;
	unsigned char space;
	unsigned char hilo;
	unsigned char seekdir;
	unsigned char seekth;
	unsigned short freq;		/* IN/OUT parameter */
};
struct fm_softmute_tune_t {
	signed int rssi;		/* RSSI of current channel */
	unsigned short freq;		/* current frequency */
	signed int valid;		/* current channel is valid(true) or not(false) */
};
struct fm_desense_check_t {
	signed int freq;
	signed int rssi;
};
struct fm_cqi_req {
	unsigned short ch_num;
	signed int buf_size;
	signed char *cqi_buf;
};
struct fm_hw_info {
	signed int chip_id;		/* chip ID, eg. 6620 */
	signed int eco_ver;		/* chip ECO version, eg. E3 */
	signed int rom_ver;		/* FM DSP rom code version, eg. V2 */
	signed int patch_ver;	/* FM DSP patch version, eg. 1.11 */
	signed int reserve;
};
}
#define K_FM_IOCTL_ANA_SWITCH _IOWR(FM_IOC_MAGIC, 30, int32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_ANA_SWITCH == K_FM_IOCTL_ANA_SWITCH, "FM_IOCTL_ANA_SWITCH");
#endif
#define K_FM_IOCTL_CQI_GET _IOWR(FM_IOC_MAGIC, 39, k::fm_cqi_req*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_CQI_GET == K_FM_IOCTL_CQI_GET, "FM_IOCTL_CQI_GET");
#endif
#define K_FM_IOCTL_DESENSE_CHECK _IOWR(FM_IOC_MAGIC, 64, k::fm_desense_check_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_DESENSE_CHECK == K_FM_IOCTL_DESENSE_CHECK, "FM_IOCTL_DESENSE_CHECK");
#endif
#define K_FM_IOCTL_GETCHIPID _IOWR(FM_IOC_MAGIC, 10, uint16_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_GETCHIPID == K_FM_IOCTL_GETCHIPID, "FM_IOCTL_GETCHIPID");
#endif
#define K_FM_IOCTL_GETCURPAMD _IOWR(FM_IOC_MAGIC, 14, uint16_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_GETCURPAMD == K_FM_IOCTL_GETCURPAMD, "FM_IOCTL_GETCURPAMD");
#endif
#define K_FM_IOCTL_GETRSSI _IOWR(FM_IOC_MAGIC, 7, int32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_GETRSSI == K_FM_IOCTL_GETRSSI, "FM_IOCTL_GETRSSI");
#endif
#define K_FM_IOCTL_GET_HW_INFO _IOWR(FM_IOC_MAGIC, 40, k::fm_hw_info*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_GET_HW_INFO == K_FM_IOCTL_GET_HW_INFO, "FM_IOCTL_GET_HW_INFO");
#endif
#define K_FM_IOCTL_IS_DESE_CHAN _IOWR(FM_IOC_MAGIC, 42, int32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_IS_DESE_CHAN == K_FM_IOCTL_IS_DESE_CHAN, "FM_IOCTL_IS_DESE_CHAN");
#endif
#define K_FM_IOCTL_IS_FM_POWERED_UP _IOWR(FM_IOC_MAGIC, 24, uint32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_IS_FM_POWERED_UP == K_FM_IOCTL_IS_FM_POWERED_UP, "FM_IOCTL_IS_FM_POWERED_UP");
#endif
#define K_FM_IOCTL_MUTE _IOWR(FM_IOC_MAGIC, 6, uint32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_MUTE == K_FM_IOCTL_MUTE, "FM_IOCTL_MUTE");
#endif
#define K_FM_IOCTL_POWERDOWN _IOWR(FM_IOC_MAGIC, 1, int32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_POWERDOWN == K_FM_IOCTL_POWERDOWN, "FM_IOCTL_POWERDOWN");
#endif
#define K_FM_IOCTL_POWERUP _IOWR(FM_IOC_MAGIC, 0, k::fm_tune_parm*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_POWERUP == K_FM_IOCTL_POWERUP, "FM_IOCTL_POWERUP");
#endif
#define K_FM_IOCTL_PRE_SEARCH _IOWR(FM_IOC_MAGIC, 45, int32_t)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_PRE_SEARCH == K_FM_IOCTL_PRE_SEARCH, "FM_IOCTL_PRE_SEARCH");
#endif
#define K_FM_IOCTL_RDS_ONOFF _IOWR(FM_IOC_MAGIC, 18, uint16_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_RDS_ONOFF == K_FM_IOCTL_RDS_ONOFF, "FM_IOCTL_RDS_ONOFF");
#endif
#define K_FM_IOCTL_RDS_SUPPORT _IOWR(FM_IOC_MAGIC, 19, int32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_RDS_SUPPORT == K_FM_IOCTL_RDS_SUPPORT, "FM_IOCTL_RDS_SUPPORT");
#endif
#define K_FM_IOCTL_RESTORE_SEARCH _IOWR(FM_IOC_MAGIC, 46, int32_t)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_RESTORE_SEARCH == K_FM_IOCTL_RESTORE_SEARCH, "FM_IOCTL_RESTORE_SEARCH");
#endif
#define K_FM_IOCTL_SEEK _IOWR(FM_IOC_MAGIC, 3, k::fm_seek_parm*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_SEEK == K_FM_IOCTL_SEEK, "FM_IOCTL_SEEK");
#endif
#define K_FM_IOCTL_SETVOL _IOWR(FM_IOC_MAGIC, 4, uint32_t*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_SETVOL == K_FM_IOCTL_SETVOL, "FM_IOCTL_SETVOL");
#endif
#define K_FM_IOCTL_SOFT_MUTE_TUNE _IOWR(FM_IOC_MAGIC, 63, k::fm_softmute_tune_t*)	/*for soft mute tune */
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_SOFT_MUTE_TUNE == K_FM_IOCTL_SOFT_MUTE_TUNE, "FM_IOCTL_SOFT_MUTE_TUNE");
#endif
#define K_FM_IOCTL_TUNE _IOWR(FM_IOC_MAGIC, 2, k::fm_tune_parm*)
#ifdef QUINTUS_FM_ABI
static_assert(FM_IOCTL_TUNE == K_FM_IOCTL_TUNE, "FM_IOCTL_TUNE");
#endif
#ifdef QUINTUS_FM_ABI
static_assert(sizeof(fm_tune_parm) == sizeof(k::fm_tune_parm), "fm_tune_parm");
static_assert(offsetof(fm_tune_parm, err) == offsetof(k::fm_tune_parm, err), "fm_tune_parm.err");
static_assert(offsetof(fm_tune_parm, band) == offsetof(k::fm_tune_parm, band), "fm_tune_parm.band");
static_assert(offsetof(fm_tune_parm, space) == offsetof(k::fm_tune_parm, space), "fm_tune_parm.space");
static_assert(offsetof(fm_tune_parm, hilo) == offsetof(k::fm_tune_parm, hilo), "fm_tune_parm.hilo");
static_assert(offsetof(fm_tune_parm, deemphasis) == offsetof(k::fm_tune_parm, deemphasis), "fm_tune_parm.deemphasis");
static_assert(offsetof(fm_tune_parm, freq) == offsetof(k::fm_tune_parm, freq), "fm_tune_parm.freq");
static_assert(sizeof(fm_seek_parm) == sizeof(k::fm_seek_parm), "fm_seek_parm");
static_assert(offsetof(fm_seek_parm, err) == offsetof(k::fm_seek_parm, err), "fm_seek_parm.err");
static_assert(offsetof(fm_seek_parm, band) == offsetof(k::fm_seek_parm, band), "fm_seek_parm.band");
static_assert(offsetof(fm_seek_parm, space) == offsetof(k::fm_seek_parm, space), "fm_seek_parm.space");
static_assert(offsetof(fm_seek_parm, hilo) == offsetof(k::fm_seek_parm, hilo), "fm_seek_parm.hilo");
static_assert(offsetof(fm_seek_parm, seekdir) == offsetof(k::fm_seek_parm, seekdir), "fm_seek_parm.seekdir");
static_assert(offsetof(fm_seek_parm, seekth) == offsetof(k::fm_seek_parm, seekth), "fm_seek_parm.seekth");
static_assert(offsetof(fm_seek_parm, freq) == offsetof(k::fm_seek_parm, freq), "fm_seek_parm.freq");
static_assert(sizeof(fm_softmute_tune_t) == sizeof(k::fm_softmute_tune_t), "fm_softmute_tune_t");
static_assert(offsetof(fm_softmute_tune_t, rssi) == offsetof(k::fm_softmute_tune_t, rssi), "fm_softmute_tune_t.rssi");
static_assert(offsetof(fm_softmute_tune_t, freq) == offsetof(k::fm_softmute_tune_t, freq), "fm_softmute_tune_t.freq");
static_assert(offsetof(fm_softmute_tune_t, valid) == offsetof(k::fm_softmute_tune_t, valid), "fm_softmute_tune_t.valid");
static_assert(sizeof(fm_desense_check_t) == sizeof(k::fm_desense_check_t), "fm_desense_check_t");
static_assert(offsetof(fm_desense_check_t, freq) == offsetof(k::fm_desense_check_t, freq), "fm_desense_check_t.freq");
static_assert(offsetof(fm_desense_check_t, rssi) == offsetof(k::fm_desense_check_t, rssi), "fm_desense_check_t.rssi");
static_assert(sizeof(fm_cqi_req) == sizeof(k::fm_cqi_req), "fm_cqi_req");
static_assert(offsetof(fm_cqi_req, ch_num) == offsetof(k::fm_cqi_req, ch_num), "fm_cqi_req.ch_num");
static_assert(offsetof(fm_cqi_req, buf_size) == offsetof(k::fm_cqi_req, buf_size), "fm_cqi_req.buf_size");
static_assert(offsetof(fm_cqi_req, cqi_buf) == offsetof(k::fm_cqi_req, cqi_buf), "fm_cqi_req.cqi_buf");
static_assert(sizeof(fm_hw_info) == sizeof(k::fm_hw_info), "fm_hw_info");
static_assert(offsetof(fm_hw_info, chip_id) == offsetof(k::fm_hw_info, chip_id), "fm_hw_info.chip_id");
static_assert(offsetof(fm_hw_info, eco_ver) == offsetof(k::fm_hw_info, eco_ver), "fm_hw_info.eco_ver");
static_assert(offsetof(fm_hw_info, rom_ver) == offsetof(k::fm_hw_info, rom_ver), "fm_hw_info.rom_ver");
static_assert(offsetof(fm_hw_info, patch_ver) == offsetof(k::fm_hw_info, patch_ver), "fm_hw_info.patch_ver");
static_assert(offsetof(fm_hw_info, reserve) == offsetof(k::fm_hw_info, reserve), "fm_hw_info.reserve");
static_assert(sizeof(RDSData_Struct) == sizeof(k::rds_t), "RDSData_Struct");
static_assert(offsetof(RDSData_Struct, CT) == offsetof(k::rds_t, CT), "RDSData_Struct.CT");
static_assert(offsetof(RDSData_Struct, RDSFlag) == offsetof(k::rds_t, RDSFlag), "RDSData_Struct.RDSFlag");
static_assert(offsetof(RDSData_Struct, PI) == offsetof(k::rds_t, PI), "RDSData_Struct.PI");
static_assert(offsetof(RDSData_Struct, Switch_TP) == offsetof(k::rds_t, Switch_TP), "RDSData_Struct.Switch_TP");
static_assert(offsetof(RDSData_Struct, PTY) == offsetof(k::rds_t, PTY), "RDSData_Struct.PTY");
static_assert(offsetof(RDSData_Struct, AF_Data) == offsetof(k::rds_t, AF_Data), "RDSData_Struct.AF_Data");
static_assert(offsetof(RDSData_Struct, AFON_Data) == offsetof(k::rds_t, AFON_Data), "RDSData_Struct.AFON_Data");
static_assert(offsetof(RDSData_Struct, Radio_Page_Code) == offsetof(k::rds_t, Radio_Page_Code), "RDSData_Struct.Radio_Page_Code");
static_assert(offsetof(RDSData_Struct, Program_Item_Number_Code) == offsetof(k::rds_t, Program_Item_Number_Code), "RDSData_Struct.Program_Item_Number_Code");
static_assert(offsetof(RDSData_Struct, Extend_Country_Code) == offsetof(k::rds_t, Extend_Country_Code), "RDSData_Struct.Extend_Country_Code");
static_assert(offsetof(RDSData_Struct, Language_Code) == offsetof(k::rds_t, Language_Code), "RDSData_Struct.Language_Code");
static_assert(offsetof(RDSData_Struct, PS_Data) == offsetof(k::rds_t, PS_Data), "RDSData_Struct.PS_Data");
static_assert(offsetof(RDSData_Struct, PS_ON) == offsetof(k::rds_t, PS_ON), "RDSData_Struct.PS_ON");
static_assert(offsetof(RDSData_Struct, RT_Data) == offsetof(k::rds_t, RT_Data), "RDSData_Struct.RT_Data");
static_assert(offsetof(RDSData_Struct, event_status) == offsetof(k::rds_t, event_status), "RDSData_Struct.event_status");
static_assert(offsetof(RDSData_Struct, gc) == offsetof(k::rds_t, gc), "RDSData_Struct.gc");
#endif
int main() {
    printf("FM_IOCTL_ANA_SWITCH %08lx %08lx present\n", (unsigned long)FM_IOCTL_ANA_SWITCH, (unsigned long)K_FM_IOCTL_ANA_SWITCH);
    printf("FM_IOCTL_CQI_GET %08lx %08lx present\n", (unsigned long)FM_IOCTL_CQI_GET, (unsigned long)K_FM_IOCTL_CQI_GET);
    printf("FM_IOCTL_DESENSE_CHECK %08lx %08lx present\n", (unsigned long)FM_IOCTL_DESENSE_CHECK, (unsigned long)K_FM_IOCTL_DESENSE_CHECK);
    printf("FM_IOCTL_GETCHIPID %08lx %08lx present\n", (unsigned long)FM_IOCTL_GETCHIPID, (unsigned long)K_FM_IOCTL_GETCHIPID);
    printf("FM_IOCTL_GETCURPAMD %08lx %08lx present\n", (unsigned long)FM_IOCTL_GETCURPAMD, (unsigned long)K_FM_IOCTL_GETCURPAMD);
    printf("FM_IOCTL_GETRSSI %08lx %08lx present\n", (unsigned long)FM_IOCTL_GETRSSI, (unsigned long)K_FM_IOCTL_GETRSSI);
    printf("FM_IOCTL_GET_HW_INFO %08lx %08lx present\n", (unsigned long)FM_IOCTL_GET_HW_INFO, (unsigned long)K_FM_IOCTL_GET_HW_INFO);
    printf("FM_IOCTL_IS_DESE_CHAN %08lx %08lx present\n", (unsigned long)FM_IOCTL_IS_DESE_CHAN, (unsigned long)K_FM_IOCTL_IS_DESE_CHAN);
    printf("FM_IOCTL_IS_FM_POWERED_UP %08lx %08lx present\n", (unsigned long)FM_IOCTL_IS_FM_POWERED_UP, (unsigned long)K_FM_IOCTL_IS_FM_POWERED_UP);
    printf("FM_IOCTL_MUTE %08lx %08lx present\n", (unsigned long)FM_IOCTL_MUTE, (unsigned long)K_FM_IOCTL_MUTE);
    printf("FM_IOCTL_POWERDOWN %08lx %08lx present\n", (unsigned long)FM_IOCTL_POWERDOWN, (unsigned long)K_FM_IOCTL_POWERDOWN);
    printf("FM_IOCTL_POWERUP %08lx %08lx present\n", (unsigned long)FM_IOCTL_POWERUP, (unsigned long)K_FM_IOCTL_POWERUP);
    printf("FM_IOCTL_PRE_SEARCH %08lx %08lx present\n", (unsigned long)FM_IOCTL_PRE_SEARCH, (unsigned long)K_FM_IOCTL_PRE_SEARCH);
    printf("FM_IOCTL_RDS_ONOFF %08lx %08lx present\n", (unsigned long)FM_IOCTL_RDS_ONOFF, (unsigned long)K_FM_IOCTL_RDS_ONOFF);
    printf("FM_IOCTL_RDS_SUPPORT %08lx %08lx present\n", (unsigned long)FM_IOCTL_RDS_SUPPORT, (unsigned long)K_FM_IOCTL_RDS_SUPPORT);
    printf("FM_IOCTL_RESTORE_SEARCH %08lx %08lx present\n", (unsigned long)FM_IOCTL_RESTORE_SEARCH, (unsigned long)K_FM_IOCTL_RESTORE_SEARCH);
    printf("FM_IOCTL_SEEK %08lx %08lx absent\n", (unsigned long)FM_IOCTL_SEEK, (unsigned long)K_FM_IOCTL_SEEK);
    printf("FM_IOCTL_SETVOL %08lx %08lx present\n", (unsigned long)FM_IOCTL_SETVOL, (unsigned long)K_FM_IOCTL_SETVOL);
    printf("FM_IOCTL_SOFT_MUTE_TUNE %08lx %08lx present\n", (unsigned long)FM_IOCTL_SOFT_MUTE_TUNE, (unsigned long)K_FM_IOCTL_SOFT_MUTE_TUNE);
    printf("FM_IOCTL_TUNE %08lx %08lx present\n", (unsigned long)FM_IOCTL_TUNE, (unsigned long)K_FM_IOCTL_TUNE);
    printf("Tune=%zu RDS=%zu\n", sizeof(fm_tune_parm), sizeof(RDSData_Struct));
}
