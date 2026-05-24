#include "gui_includes.h"
#include <stdio.h>

#ifndef CHANNEL_SAVE_DEBUG
#define CHANNEL_SAVE_DEBUG 0
#endif

static u8 ucGapSelect = 0;
static u8 ucChannelSelect = 0;
static u8 ucUnitSelect = 0;
static u8 ucUnitState = 0;
static uint8_t s_channelDirty[5];
static uint8_t s_saved_hint_100ms = 0;



static void gui_page17_update_buttons(void);

static void gui_page17_refresh_channel_texts(void);


#define PAGE17_RAW_SCALE 100

static int32_t page17_step_raw(uint8_t dp)
{
    if (dp == 0) return 100;
    if (dp == 1) return 10;
    return 1;
}

static int32_t page17_float_to_raw(float v)
{
    int32_t raw;

    if (v <= 0.0f)
        return 0;

    if (v >= 65535.0f)
        return (int32_t)(65535 * PAGE17_RAW_SCALE);

    raw = (int32_t)(v * (float)PAGE17_RAW_SCALE + 0.5f);
    if (raw < 0)
        raw = 0;
    if (raw > (int32_t)(65535 * PAGE17_RAW_SCALE))
        raw = (int32_t)(65535 * PAGE17_RAW_SCALE);

    return raw;
}

static float page17_raw_to_float(int32_t raw)
{
    if (raw <= 0)
        return 0.0f;

    return ((float)raw) / (float)PAGE17_RAW_SCALE;
}

static float page17_quantize_float(float v, uint8_t dp)
{
    int32_t raw = page17_float_to_raw(v);
    int32_t step = page17_step_raw(dp);
    int32_t half = step / 2;

    if (raw <= 0)
        return 0.0f;

    raw = ((raw + half) / step) * step;
    return page17_raw_to_float(raw);
}

//static void gui_page17_save_channel_to_flash(uint8_t ch)
//{
//    if (ch >= 5)
//        return;

//    GasSensor_t cfg = g_sensors[ch];

//    cfg.unit           = ucUnitSelect;
//    cfg.decimal_places = ucUnitState;

// 功能说明
//    if (ucGapSelect < GAS_NAME_BUILTIN_COUNT)
//    {
//        strncpy(cfg.gas_name,
// 功能说明
//                GAS_NAME_SIZE - 1);
//    }
// 功能说明
//    else
//    {
//        uint8_t flash_idx = ucGapSelect - GAS_NAME_BUILTIN_COUNT;
//        char buf[GAS_NAME_SIZE] = {0};

//        if (flash_idx < GAS_NAME_FLASH_MAX &&
//            Flash_Read_GasName_ByIndex(flash_idx, (uint8_t *)buf))
//        {
//            strncpy(cfg.gas_name, buf, GAS_NAME_SIZE - 1);
//        }
//        else
//        {
//            cfg.gas_name[0] = '\0';
//        }
//    }

//    cfg.gas_name[GAS_NAME_SIZE - 1] = '\0';

//    CurrentSensor_SaveOne(ch, &cfg);
//    g_sensors[ch] = cfg;
//}

static void gui_page17_save_channel_to_flash(uint8_t ch)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));
    int save_ret;
    const char *cn_name;
    const char *en_name;

    if (ch >= uiChMax || ch >= 5)
        return;

    GasSensor_t cfg = g_sensors[ch];

    uint8_t new_dp = ucUnitState;
    if (new_dp > 2)
        new_dp = 2;

    if (cfg.decimal_places != new_dp)
    {
        cfg.low_alarm  = page17_quantize_float(cfg.low_alarm, new_dp);
        cfg.high_alarm = page17_quantize_float(cfg.high_alarm, new_dp);
        cfg.twa        = page17_quantize_float(cfg.twa, new_dp);
        cfg.stel       = page17_quantize_float(cfg.stel, new_dp);
    }

    cfg.unit           = ucUnitSelect;
    cfg.decimal_places = new_dp;

    if (ucGapSelect < GAS_NAME_BUILTIN_COUNT)
    {
        cn_name = gc_szGapName[ucGapSelect][0];
        en_name = gc_szGapName[ucGapSelect][1];
        if (cn_name == NULL) cn_name = "";
        if (en_name == NULL) en_name = "";

        if (en_name[0] != '\0')
            (void)snprintf(cfg.gas_name, GAS_NAME_SIZE, "%s,%s", cn_name, en_name);
        else
            (void)snprintf(cfg.gas_name, GAS_NAME_SIZE, "%s", cn_name);
    }
    else
    {
        uint8_t flash_idx = ucGapSelect - GAS_NAME_BUILTIN_COUNT;
        char buf[GAS_NAME_SIZE] = {0};

        if (flash_idx < GAS_NAME_FLASH_MAX &&
            Flash_Read_GasName_ByIndex(flash_idx, (uint8_t *)buf))
        {
            strncpy(cfg.gas_name, buf, GAS_NAME_SIZE - 1);
        }
        else
        {
            cfg.gas_name[0] = '\0';
        }
    }

    cfg.gas_name[GAS_NAME_SIZE - 1] = '\0';

    save_ret = CurrentSensor_SaveOne(ch, &cfg);
#if CHANNEL_SAVE_DEBUG
    PrintfToUart(M0P_UART2,
                 "[ChannelSave] ch=%u display=%u before_runtime=%s gapIndex=%u\r\n",
                 (unsigned)ch, (unsigned)(ch + 1u), g_sensors[ch].gas_name, (unsigned)ucGapSelect);
    PrintfToUart(M0P_UART2,
                 "[ChannelSave] ch=%u display=%u save_gas_name=%s ret=%d\r\n",
                 (unsigned)ch, (unsigned)(ch + 1u), cfg.gas_name, save_ret);
#endif
    if (save_ret == 0)
    {
        g_sensors[ch] = cfg;
    }

    g_struParam.struChannel[ch].gapIndex  = ucGapSelect;
    g_struParam.struChannel[ch].unitIndex = ucUnitSelect;
    g_struParam.struChannel[ch].dotState  = new_dp;
}

static const char *szGapName[] = {
    "气体名称",
    "Gap Name",
};

static const char *szUnit[] = {
    "单位",
    "Unit",
};

static const char *szDecimal[] = {
    "小数点",
    "szDecimal",
};

static const char *szSaveExit[] = {
    "保存/退出",
    "Save/Exit",
};

static const char *szPrevious[] = {
    "上一页",
    "Previous",
};

static const char *szNext[] = {
    "下一页",
    "Next",
};

static const char *szConfirm[] = {
    "确认",
    "Confirm",
};

static const char *szSave[] = {
    "保存",
    "Save",
};

static const char *szSaved[] = {
    "已保存",
    "Saved",
};

static const char *szExit[] = {
    "退出",
    "Exit",
};

enum
{
    PAGE17_TXT_WARN = 1,
    PAGE17_IMG_POWER,
    PAGE17_TXT_GAP,
    PAGE17_TXT_UNIT,
    PAGE17_TXT_DECIMAL,
    PAGE17_BTN_PERVIOUS,
    PAGE17_BTN_CONFIRM,
    PAGE17_BTN_NEXT,
    PAGE17_TXT_TIME,
    PAGE17_TXT_CHANNEL,
    PAGE17_TXT_GAP_NAME,
    PAGE17_TXT_UNIT_NAME,
    PAGE17_TXT_DECIMAL_NAME,
    PAGE17_TXT_SAVE_EXIT,
};

static void gui_page17_refresh_channel_texts(void)
{
    char name_buf[32];
    char channel_title[32];
    const char *gas_name;

    UI_GetChannelNameText(ucChannelSelect, channel_title, sizeof(channel_title));
    tjc_txt_set_text_with_id(PAGE17_TXT_CHANNEL, "%s", channel_title);

    UI_GetChannelGasNameOnlyText(ucChannelSelect, name_buf, sizeof(name_buf));

    if ((g_struParam.struChannel[ucChannelSelect].channelState != 0u) &&
        (g_sensors[ucChannelSelect].channel_enable != 0u))
    {
        gas_name = UI_GetGasNameByIndex(ucGapSelect);
        if (gas_name != NULL && gas_name[0] != '\0' &&
            !((gas_name[0] == '-') && (gas_name[1] == '-') && (gas_name[2] == '-') && (gas_name[3] == '\0')))
        {
            (void)snprintf(name_buf, sizeof(name_buf), "%s", gas_name);
        }
    }

    tjc_txt_set_text_with_id(PAGE17_TXT_GAP_NAME, "%s", name_buf);
}

/**  @fn void gui_page17_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
static void gui_page17_update_buttons(void)
{
    if (PAGE17_TXT_SAVE_EXIT == (PAGE17_TXT_CHANNEL + ucItemSelect))
    {
        tjc_txt_set_text_with_id(PAGE17_BTN_PERVIOUS,
            (s_saved_hint_100ms > 0) ? szSaved[g_struParam.ucLanguage] : szSave[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE17_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
        tjc_txt_set_text_with_id(PAGE17_BTN_NEXT, szExit[g_struParam.ucLanguage]);
        return;
    }

    tjc_txt_set_text_with_id(PAGE17_BTN_PERVIOUS, szPrevious[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE17_BTN_CONFIRM, szConfirm[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE17_BTN_NEXT, szNext[g_struParam.ucLanguage]);
}
void gui_page17_run(void)
{
    uint8_t uiChMax = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    if (uiChMax == 0)
        return;

    if (ucChannelSelect >= uiChMax)
        ucChannelSelect = (uint8_t)(uiChMax - 1);

    if (s_saved_hint_100ms > 0)
    {
        s_saved_hint_100ms--;
        if (s_saved_hint_100ms == 0 && PAGE17_TXT_SAVE_EXIT == (PAGE17_TXT_CHANNEL + ucItemSelect))
            gui_page17_update_buttons();
    }

    /* 功能说明 */
    if (mid_key_read_1())
    {
        /* 功能说明 */
        if (PAGE17_TXT_SAVE_EXIT == (PAGE17_TXT_CHANNEL + ucItemSelect))
        {
            if (ucChannelSelect < uiChMax && ucChannelSelect < 5)
            {
                if (s_channelDirty[ucChannelSelect])
                {
                    gui_page17_save_channel_to_flash(ucChannelSelect);
                    s_channelDirty[ucChannelSelect] = 0;
                }

                s_saved_hint_100ms = 10u;
            }

            gui_page17_update_buttons();
            return;
        }

        /* 功能说明 */
        if (ucItemSelect == 0)
        {
            if (ucChannelSelect > 0)
                ucChannelSelect--;

            if (ucChannelSelect >= uiChMax)
                ucChannelSelect = (uint8_t)(uiChMax - 1);

            ucGapSelect  = g_struParam.struChannel[ucChannelSelect].gapIndex;
            ucUnitSelect = g_struParam.struChannel[ucChannelSelect].unitIndex;
            ucUnitState  = g_struParam.struChannel[ucChannelSelect].dotState;
        }
        /* 功能说明 */
        else if (ucItemSelect == 1)
        {
            if (ucGapSelect > 0)
            {
                ucGapSelect--;
                s_channelDirty[ucChannelSelect] = 1;
            }
        }
        /* 功能说明 */
        else if (ucItemSelect == 2)
        {
            if (ucUnitSelect > 0)
            {
                ucUnitSelect--;
                s_channelDirty[ucChannelSelect] = 1;
            }
        }
        /* 功能说明 */
        else if (ucItemSelect == 3)
        {
            uint8_t stateMax = sizeof(gc_szState) / sizeof(gc_szState[0]);
            if (ucUnitState + 1 < stateMax)
            {
                ucUnitState++;
                s_channelDirty[ucChannelSelect] = 1;
            }
        }

        /* 功能说明 */
        gui_page17_refresh_channel_texts();

        tjc_txt_set_text_with_id(PAGE17_TXT_UNIT_NAME,
            "%s", gc_szUnit[ucUnitSelect]);

        tjc_txt_set_text_with_id(PAGE17_TXT_DECIMAL_NAME,
            "%s", gc_szState[ucUnitState][g_struParam.ucLanguage]);

        gui_page17_update_buttons();
    }

    /* 功能说明 */
    if (mid_key_read_3())
    {
        /* 功能说明 */
        if (PAGE17_TXT_SAVE_EXIT == (PAGE17_TXT_CHANNEL + ucItemSelect))
        {
            gui_set_page(6);
            gui_page6_config();
            return;
        }

        /* 功能说明 */
        if (ucItemSelect == 0)
        {
            if (ucChannelSelect + 1 < uiChMax)
                ucChannelSelect++;

            if (ucChannelSelect >= uiChMax)
                ucChannelSelect = (uint8_t)(uiChMax - 1);

            ucGapSelect  = g_struParam.struChannel[ucChannelSelect].gapIndex;
            ucUnitSelect = g_struParam.struChannel[ucChannelSelect].unitIndex;
            ucUnitState  = g_struParam.struChannel[ucChannelSelect].dotState;
        }
        /* 功能说明 */
        else if (ucItemSelect == 2)
        {
            uint8_t unitMax = sizeof(gc_szUnit) / sizeof(gc_szUnit[0]);
            if (ucUnitSelect + 1 < unitMax)
            {
                ucUnitSelect++;
                s_channelDirty[ucChannelSelect] = 1;
            }
        }
        /* 功能说明 */
        else if (ucItemSelect == 3)
        {
            if (ucUnitState > 0)
            {
                ucUnitState--;
                s_channelDirty[ucChannelSelect] = 1;
            }
        }
         else if (ucItemSelect == 1) // 功能说明
    {
        if (ucGapSelect + 1 < GAS_NAME_TOTAL_COUNT)
        {
            ucGapSelect++;
            s_channelDirty[ucChannelSelect] = 1;
        }
    }
        /* 功能说明 */
        gui_page17_refresh_channel_texts();

        tjc_txt_set_text_with_id(PAGE17_TXT_UNIT_NAME,
            "%s", gc_szUnit[ucUnitSelect]);

        tjc_txt_set_text_with_id(PAGE17_TXT_DECIMAL_NAME,
            "%s", gc_szState[ucUnitState][g_struParam.ucLanguage]);

        gui_page17_update_buttons();
    }

    /* 功能说明 */
    if (mid_key_read_2())
    {
        tjc_set_bco((PAGE17_TXT_CHANNEL + ucItemSelect), TJC_COLOR_BLACK);
        ucItemSelect = (ucItemSelect + 1) %
            (PAGE17_TXT_SAVE_EXIT - PAGE17_TXT_CHANNEL + 1);
        tjc_set_bco((PAGE17_TXT_CHANNEL + ucItemSelect), TJC_COLOR_RED);
        gui_page17_update_buttons();
    }
}

void gui_page17_config(void)
{
    CALENDAR_T struCal;
    s_saved_hint_100ms = 0;
    if_rtc_get(&struCal);

    for (uint8_t i = 0; i < 5; i++)
        s_channelDirty[i] = 0;

    ucItemSelect    = 0;
    ucChannelSelect = 0;

    ucGapSelect  = g_struParam.struChannel[0].gapIndex;
    ucUnitSelect = g_struParam.struChannel[0].unitIndex;
    ucUnitState  = g_struParam.struChannel[0].dotState;

    tjc_set_bco(PAGE17_TXT_CHANNEL, TJC_COLOR_RED);

    tjc_txt_set_text_with_id(
        PAGE17_TXT_TIME,
        "%02d:%02d",
        struCal.hour,
        struCal.minute
    );

    gui_page17_refresh_channel_texts();

    tjc_txt_set_text_with_id(PAGE17_TXT_GAP, "%s", szGapName[g_struParam.ucLanguage]);

    gui_page17_refresh_channel_texts();

    tjc_txt_set_text_with_id(PAGE17_TXT_UNIT, "%s", szUnit[g_struParam.ucLanguage]);

    tjc_txt_set_text_with_id(
        PAGE17_TXT_UNIT_NAME,
        "%s",
        gc_szUnit[ucUnitSelect]
    );

    tjc_txt_set_text_with_id(PAGE17_TXT_DECIMAL, "%s", szDecimal[g_struParam.ucLanguage]);

    tjc_txt_set_text_with_id(
        PAGE17_TXT_DECIMAL_NAME,
        "%s",
        gc_szState[ucUnitState][g_struParam.ucLanguage]
    );

    tjc_txt_set_text_with_id(PAGE17_TXT_SAVE_EXIT, "%s", szSaveExit[g_struParam.ucLanguage]);

    gui_page17_update_buttons();
}


