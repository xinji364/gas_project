#ifndef __UI_STRING_H__
#define __UI_STRING_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 功能说明 */

/* 功能说明 */
#define GAS_NAME_UI_LEN     20
#define BRAND_NAME_UI_LEN   24
/* 功能说明 */
#define GAS_NAME_BUILTIN_COUNT   (sizeof(gc_szGapName) / sizeof(gc_szGapName[0]))

/* 功能说明 */
#define GAS_NAME_FLASH_MAX       6

/* 功能说明 */
#define GAS_NAME_TOTAL_COUNT     (GAS_NAME_BUILTIN_COUNT + GAS_NAME_FLASH_MAX)
#define AUTO_SAVE_TIME_SEC   (5 * 60) // 功能说明
/* 功能说明 */

/**
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 * 功能说明
 *   4) "GAS"
 *
 * 功能说明
 *
 * 功能说明
 *
 * @note
 * 功能说明
 * 功能说明
 * 功能说明
 */

const char *UI_GetGasNameByIndex(uint8_t index);
uint8_t GasName_HasEtoTag(const char *name);
void GasName_RemoveEtoTag(const char *src, char *dst, uint16_t dst_size);
void UI_GetChannelNameText(uint8_t ch, char *buf, uint16_t buf_len);
void UI_GetChannelGasNameOnlyText(uint8_t ch, char *buf, uint16_t buf_len);
void UI_GetAlarmRecordChannelNameText(uint8_t ch, const char *record_gas_name, char *buf, uint16_t buf_len);
/**
 * 功能说明
 *
 * 功能说明
 * 功能说明
 * 功能说明
 *
 * 功能说明
 *
 * @note
 * 功能说明
 */
const char *UI_GetBrandName(void);
void gas_sensor_sync_all_to_ui(void);
void sys_param_sync_to_ui(void);
void GuiPassword_SyncFromSystemSetting(void);
void SystemSetting_SaveRtcTimeToFlash(void);
void SystemSetting_AutoSaveTime_1s(void);
void SensorLife_Init(void);
bool SensorLife_IsExpired(uint8_t ch);
int SensorLife_ExtendFromNow(uint8_t ch);
int SensorLife_ExtendExpiredAllFromNow(void);
#ifdef __cplusplus
}
#endif

#endif /* __UI_STRING_H__ */

