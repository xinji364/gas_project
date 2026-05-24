#include "gui_includes.h"

static u8 ucPage = 0;
static u8 ucItem = 0;
static u8 errNum = 0;
u8 pswd[4] = {0, 0, 0, 0};

static const char *szEnterCode[] = {
    "输入密码",
    "Code Enter",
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

enum
{
    PAGE27_TXT_WARN = 1,
    PAGE27_IMG_POWER,
    PAGE27_DATA_PSWD1,
    PAGE27_DATA_PSWD2,
    PAGE27_DATA_PSWD3,
    PAGE27_DATA_PSWD4,
    PAGE27_TXT_TOPIC,
    PAGE27_TXT_TIME,
    PAGE27_BTN_ADD,
    PAGE27_BTN_SELECT,
    PAGE27_BTN_MINUS,
};

// 功能说明
static void gui_page27_clear_password(void)
{
    memset(pswd, 0, sizeof(pswd));
    tjc_int_set_value(PAGE27_DATA_PSWD1, pswd[0]);
    tjc_int_set_value(PAGE27_DATA_PSWD2, pswd[1]);
    tjc_int_set_value(PAGE27_DATA_PSWD3, pswd[2]);
    tjc_int_set_value(PAGE27_DATA_PSWD4, pswd[3]);
}

static uint8_t gui_page27_check_sys_password(PasswordIndex_t idx)
{
    if (idx >= PASSWORD_COUNT)
        return 0;

    if (!g_sys.password_valid[idx])
        return 0;

    return (memcmp(g_sys.password[idx], pswd, 4) == 0) ? 1 : 0;
}

///** 
// 功能说明
// 功能说明
// 功能说明
// */
//static void gui_page27_password_success(u8 target_page, void (*config_func)(void))
//{
//    gui_set_page(target_page);
//    if (config_func) {
//        config_func();
//    }
//    gui_page27_clear_password();
//}

///** 
// 功能说明
// */
//static void gui_page27_password_failed(void)
//{
//    errNum++;
//    ucItemSelect = -1;
//    gui_page27_clear_password();
//    
// 功能说明
//    if (errNum >= 3) {
//        gui_set_page(4);
//        gui_page4_config();
//        gui_page27_clear_password();
//    }
//}

/**  @fn void gui_page27_run(UI_BTN_T *pBtn)
 * 功能说明
 * 功能说明
 * 功能说明
 *  @return none
 */
void gui_page27_run(void)
{
    GuiKeyEvent_t key_evt = Gui_Key_ReadArbitrated();

    if (key_evt == GUI_KEY_LEFT) // 功能说明
    {
        if (0 == ucItemSelect)
        {
            if (9 == pswd[0])
                return;
            pswd[0]++;
            tjc_int_set_value(PAGE27_DATA_PSWD1, pswd[0]);
        }
        else if (1 == ucItemSelect)
        {
            if (9 == pswd[1])
                return;
            pswd[1]++;
            tjc_int_set_value(PAGE27_DATA_PSWD2, pswd[1]);
        }
        else if (2 == ucItemSelect)
        {
            if (9 == pswd[2])
                return;
            pswd[2]++;
            tjc_int_set_value(PAGE27_DATA_PSWD3, pswd[2]);
        }
        else if (3 == ucItemSelect) // 功能说明
        {
            if (9 == pswd[3])
                return;
            pswd[3]++;
            tjc_int_set_value(PAGE27_DATA_PSWD4, pswd[3]);
        }
    }
    if (key_evt == GUI_KEY_RIGHT) // 功能说明
    {
        if (0 == ucItemSelect)
        {
            if (0 == pswd[0])
                return;
            pswd[0]--;
            tjc_int_set_value(PAGE27_DATA_PSWD1, pswd[0]);
        }
        else if (1 == ucItemSelect)
        {
            if (0 == pswd[1])
                return;
            pswd[1]--;
            tjc_int_set_value(PAGE27_DATA_PSWD2, pswd[1]);
        }
        else if (2 == ucItemSelect)
        {
            if (0 == pswd[2])
                return;
            pswd[2]--;
            tjc_int_set_value(PAGE27_DATA_PSWD3, pswd[2]);
        }
        else if (3 == ucItemSelect) // 功能说明
        {
            if (0 == pswd[3])
                return;
            pswd[3]--;
            tjc_int_set_value(PAGE27_DATA_PSWD4, pswd[3]);
        }
    }
    if (key_evt == GUI_KEY_MID) // 功能说明
    {
        tjc_set_bco((PAGE27_DATA_PSWD1 + ucItemSelect), TJC_COLOR_BLACK);
        if (3 == ucItemSelect)
        {
            // 功能说明
            if (4 == ucPage)
            {
                // 功能说明

                if (gui_page27_check_sys_password(PASSWORD_NORMAL_MENU))
                {
                    gui_set_page(5);
                    gui_page5_config();
									memset(pswd, 0, sizeof(pswd)); // 功能说明
                    return;
                }
                // 功能说明
                else if (gui_page27_check_sys_password(PASSWORD_ADV_MENU))
                {
                    gui_set_page(6);
                    gui_page6_config();
									memset(pswd, 0, sizeof(pswd)); // 功能说明
                    return;
                }
                else
                {
                    errNum++;
                    ucItemSelect = -1;
                }
            }
            else if ((5 == ucPage) || (6 == ucPage))
            {
                if (PSWD_MANAGE == ucItem) // 功能说明
                {
                    if (gui_page27_check_sys_password(PASSWORD_NORMAL_MENU)) // 功能说明
                    {
                        gui_set_page(25);
                        gui_page25_config(0);
									memset(pswd, 0, sizeof(pswd));
                        return;
                    }
                    else if (gui_page27_check_sys_password(PASSWORD_ADV_MENU)) // 功能说明
                    {
                        gui_set_page(25);
                        gui_page25_config(1);
									memset(pswd, 0, sizeof(pswd));
                        return;
                    }
                    else if (gui_page27_check_sys_password(PASSWORD_WORK_MODE)) // 功能说明
                    {
                        gui_set_page(25);
                        gui_page25_config(3);
									memset(pswd, 0, sizeof(pswd));
                        return;
                    }
                    else
                    {
                        errNum++;
                        ucItemSelect = -1;
                    }
                }
                else if (RESTORE == ucItem) // 功能说明
                {
                    if (gui_page27_check_sys_password(PASSWORD_FACTORY))
                    {
                        gui_set_page(23);
                        gui_page23_config();
									memset(pswd, 0, sizeof(pswd));
                        return;
                    }
                    else
                    {
                        errNum++;
                        ucItemSelect = -1;
                    }
                }
                else if (WORKMODE == ucItem) // 功能说明
                {
                    if (gui_page27_check_sys_password(PASSWORD_WORK_MODE))
                    {
                        gui_set_page(18);
                        gui_page18_config();
									memset(pswd, 0, sizeof(pswd));
                        return;
                    }
                    else
                    {
                        errNum++;
                        ucItemSelect = -1;
                    }
                }
            }
            // gui_set_page(ucPage);
        }
        ucItemSelect++;
        tjc_set_bco((PAGE27_DATA_PSWD1 + ucItemSelect), TJC_COLOR_RED);
        if (errNum >= 3) // 功能说明
        {
            gui_set_page(4);
            gui_page4_config();
						memset(pswd, 0, sizeof(pswd)); // 功能说明
            return;
        }
    }
}

void gui_page27_config(u8 page, u8 ItemId)
{
    ucPage = page;
    ucItem = ItemId;
    ucItemSelect = 0;
    errNum = 0;

    if (RESTORE == ItemId)
    {
        g_ucFactoryResetFromPage = (page == 6) ? 6 : 5;
    }

    CALENDAR_T struCal;
    if_rtc_get(&struCal);
		
		gui_page27_clear_password();
	
    tjc_set_bco(PAGE27_DATA_PSWD1, TJC_COLOR_RED);
    tjc_txt_set_text_with_id(PAGE27_TXT_TIME, "%02d:%02d", struCal.hour, struCal.minute);
    tjc_txt_set_text_with_id(PAGE27_TXT_TOPIC, szEnterCode[g_struParam.ucLanguage]);
    tjc_int_set_value(PAGE27_DATA_PSWD1, pswd[0]);
    tjc_int_set_value(PAGE27_DATA_PSWD2, pswd[1]);
    tjc_int_set_value(PAGE27_DATA_PSWD3, pswd[2]);
    tjc_int_set_value(PAGE27_DATA_PSWD4, pswd[3]);
    tjc_txt_set_text_with_id(PAGE27_BTN_ADD, szAdd[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE27_BTN_SELECT, szSelect[g_struParam.ucLanguage]);
    tjc_txt_set_text_with_id(PAGE27_BTN_MINUS, szMinus[g_struParam.ucLanguage]);
}
