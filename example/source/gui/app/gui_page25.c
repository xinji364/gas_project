#include "gui_includes.h"

static u8 inPswd[4] = {0};
static u8 cmfPswd[4] = {0};
static u8 pswdType = 0;

static const char *szPswdSet[] = {
    "密码修改",
    "Change Password",
};

static const char *szNewPswd[] = {
    "输入新密码",
    "Enter the new password",
};

static const char *szCfmPswd[] = {
    "确认新密码",
    "Confirm new password",
};

static const char *szAdd[] = {
    "增加",
    "Add",
};

static const char *szSelect[] = {
    "选择",
    "Select",
};

static const char *szMinus[] = {
    "减少",
    "Minus",
};

static const char *szPswdDiff[] = {
    "密码不一致",
    "Entered passwords differ",
};

enum
{
    PAGE25_TXT_WARN = 1,
    PAGE25_IMG_POWER,
    PAGE25_TXT_PSWDSET,
    PAGE25_TXT_IMPORT_PSWD,
    PAGE25_TXT_CONFIRM_PSWD,
    PAGE25_BTN_ADD,
    PAGE25_BTN_SELECT,
    PAGE25_BTN_MINUS,
    PAGE25_TXT_TIME,
    PAGE25_DATA_1_PSWD1,
    PAGE25_DATA_1_PSWD2,
    PAGE25_DATA_1_PSWD3,
    PAGE25_DATA_1_PSWD4,
    PAGE25_DATA_2_PSWD1,
    PAGE25_DATA_2_PSWD2,
    PAGE25_DATA_2_PSWD3,
    PAGE25_DATA_2_PSWD4,
    PAGE25_TXT_WARN_INFO,
};

/**  @fn void gui_page25_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page25_run(void)
{
    if (mid_key_read_3()) // 功能说明
    {
        if (0 == ucItemSelect)
        {
            if (0 == inPswd[0])
                return;
            inPswd[0]--;
            tjc_int_set_value(PAGE25_DATA_1_PSWD1, inPswd[0]);
        }
        else if (1 == ucItemSelect)
        {
            if (0 == inPswd[1])
                return;
            inPswd[1]--;
            tjc_int_set_value(PAGE25_DATA_1_PSWD2, inPswd[1]);
        }
        else if (2 == ucItemSelect)
        {
            if (0 == inPswd[2])
                return;
            inPswd[2]--;
            tjc_int_set_value(PAGE25_DATA_1_PSWD3, inPswd[2]);
        }
        else if (3 == ucItemSelect) // 功能说明
        {
            if (0 == inPswd[3])
                return;
            inPswd[3]--;
            tjc_int_set_value(PAGE25_DATA_1_PSWD4, inPswd[3]);
        }
        else if (4 == ucItemSelect) // 功能说明
        {
            if (0 == cmfPswd[0])
                return;
            cmfPswd[0]--;
            tjc_int_set_value(PAGE25_DATA_2_PSWD1, cmfPswd[0]);
        }
        else if (5 == ucItemSelect) // 功能说明
        {
            if (0 == cmfPswd[1])
                return;
            cmfPswd[1]--;
            tjc_int_set_value(PAGE25_DATA_2_PSWD2, cmfPswd[1]);
        }
        else if (6 == ucItemSelect) // 功能说明
        {
            if (0 == cmfPswd[2])
                return;
            cmfPswd[2]--;
            tjc_int_set_value(PAGE25_DATA_2_PSWD3, cmfPswd[2]);
        }
        else if (7 == ucItemSelect) // 功能说明
        {
            if (0 == cmfPswd[3])
                return;
            cmfPswd[3]--;
            tjc_int_set_value(PAGE25_DATA_2_PSWD4, cmfPswd[3]);
        }
    }
    if (mid_key_read_1()) // 功能说明
    {
        if (0 == ucItemSelect)
        {
            if (9 == inPswd[0])
                return;
            inPswd[0]++;
            tjc_int_set_value(PAGE25_DATA_1_PSWD1, inPswd[0]);
        }
        else if (1 == ucItemSelect)
        {
            if (9 == inPswd[1])
                return;
            inPswd[1]++;
            tjc_int_set_value(PAGE25_DATA_1_PSWD2, inPswd[1]);
        }
        else if (2 == ucItemSelect)
        {
            if (9 == inPswd[2])
                return;
            inPswd[2]++;
            tjc_int_set_value(PAGE25_DATA_1_PSWD3, inPswd[2]);
        }
        else if (3 == ucItemSelect) // 功能说明
        {
            if (9 == inPswd[3])
                return;
            inPswd[3]++;
            tjc_int_set_value(PAGE25_DATA_1_PSWD4, inPswd[3]);
        }
        else if (4 == ucItemSelect) // 功能说明
        {
            if (9 == cmfPswd[0])
                return;
            cmfPswd[0]++;
            tjc_int_set_value(PAGE25_DATA_2_PSWD1, cmfPswd[0]);
        }
        else if (5 == ucItemSelect) // 功能说明
        {
            if (9 == cmfPswd[1])
                return;
            cmfPswd[1]++;
            tjc_int_set_value(PAGE25_DATA_2_PSWD2, cmfPswd[1]);
        }
        else if (6 == ucItemSelect) // 功能说明
        {
            if (9 == cmfPswd[2])
                return;
            cmfPswd[2]++;
            tjc_int_set_value(PAGE25_DATA_2_PSWD3, cmfPswd[2]);
        }
        else if (7 == ucItemSelect) // 功能说明
        {
            if (9 == cmfPswd[3])
                return;
            cmfPswd[3]++;
            tjc_int_set_value(PAGE25_DATA_2_PSWD4, cmfPswd[3]);
        }
    }
    if (mid_key_read_2()) // 功能说明
    {
        tjc_set_bco((PAGE25_DATA_1_PSWD1 + ucItemSelect), TJC_COLOR_BLACK);
        if (PAGE25_DATA_2_PSWD4 == (PAGE25_DATA_1_PSWD1 + ucItemSelect))
        {
            if (0 == memcmp(inPswd, cmfPswd, 4)) // 功能说明
            {
                PasswordIndex_t idx = PASSWORD_NORMAL_MENU;

                if (pswdType == 0)
                    idx = PASSWORD_NORMAL_MENU;
                else if (pswdType == 1)
                    idx = PASSWORD_ADV_MENU;
                else if (pswdType == 2)
                    idx = PASSWORD_FACTORY;
                else if (pswdType == 3)
                    idx = PASSWORD_WORK_MODE;

                SystemSetting_SetPassword(idx, inPswd);
                GuiPassword_SyncFromSystemSetting();
            }
            else // 功能说明
            {
                tjc_txt_set_text_with_id(PAGE25_TXT_WARN_INFO, szPswdDiff[g_struParam.ucLanguage]);
                delay1ms(2000);
                // 功能说明
            }
            // 功能说明
            gui_set_page(5);
            gui_page5_config();
            return;
        }
        ucItemSelect++;
        tjc_set_bco((PAGE25_DATA_1_PSWD1 + ucItemSelect), TJC_COLOR_RED);
    }
}

/**  @fn void gui_page25_config(u8 PswdType)
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page25_config(u8 type)
{
    CALENDAR_T struCal;
    if_rtc_get(&struCal);
    ucItemSelect = 0;
    pswdType = type;
    memset(inPswd, 0, sizeof(inPswd));
    memset(cmfPswd, 0, sizeof(cmfPswd));
    tjc_set_bco(PAGE25_DATA_1_PSWD1, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE25_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE25_TXT_PSWDSET, szPswdSet[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE25_TXT_IMPORT_PSWD, szNewPswd[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE25_TXT_CONFIRM_PSWD, szCfmPswd[g_struParam.ucLanguage]);
    tjc_int_set_value(PAGE25_DATA_1_PSWD1, 0);
    tjc_int_set_value(PAGE25_DATA_1_PSWD2, 0);
    tjc_int_set_value(PAGE25_DATA_1_PSWD3, 0);
    tjc_int_set_value(PAGE25_DATA_1_PSWD4, 0);
    tjc_int_set_value(PAGE25_DATA_2_PSWD1, 0);
    tjc_int_set_value(PAGE25_DATA_2_PSWD2, 0);
    tjc_int_set_value(PAGE25_DATA_2_PSWD3, 0);
    tjc_int_set_value(PAGE25_DATA_2_PSWD4, 0);
    tjc_txt_set_text_with_id(PAGE25_BTN_ADD, szAdd[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE25_BTN_SELECT, szSelect[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE25_BTN_MINUS, szMinus[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE25_TXT_WARN_INFO, "");
}
