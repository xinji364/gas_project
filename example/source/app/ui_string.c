#include "ui_string.h"
#include "flash_manager.h"
#include "sdk_data.h"
#include "gui_includes.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
extern  char *szLogo[];

#define UI_GASNAME_DEBUG 0
#ifndef SENSOR_LIFE_DEBUG
#define SENSOR_LIFE_DEBUG 0
#endif
#ifndef LIFE_LOG_ENABLE
#define LIFE_LOG_ENABLE 0
#endif

static void ui_sync_twa_stel_optional_flags(void)
{
    OptionalSet_t opt;
    uint8_t enabled = 1u; /* default keep legacy behavior when optional set is absent */

    if (Flash_Read_OptionalSet(&opt) == 0)
    {
        enabled = (opt.twa_enable != 0u) ? 1u : 0u;
    }

    if (enabled)
    {
        g_sysFlag |= (SYS_TWA | SYS_STEL);
    }
    else
    {
        g_sysFlag &= ~(SYS_TWA | SYS_STEL);
    }
}





/* =========================================================
 * 功能说明
 * ========================================================= */

/**
 * 功能说明
 * 功能说明
 * 功能说明
 */
//static void ui_str_from_flash(char *dst, size_t dst_len,
//                               uint8_t *src, size_t src_len)
//{
//    if (dst_len == 0)
//        return;

//    if (Flash_Is_All_FF(src, src_len) || src[0] == 0x00)
//    {
//        dst[0] = '\0';
//        return;
//    }

//    size_t n = (src_len < (dst_len - 1)) ? src_len : (dst_len - 1);
//    memcpy(dst, src, n);
//    dst[n] = '\0';
//}

/**
 * 功能说明
 *
 * 功能说明
 * 功能说明
 *
 * 功能说明
 */
static const char *ui_pick_lang_from_pair(
    char *buf,
    size_t buf_size,
    uint8_t lang)
{
    char *sep = NULL;
    size_t sep_len = 0u;
    char *tail = NULL;

    for (size_t i = 0; buf[i] != '\0'; i++)
    {
        unsigned char c0 = (unsigned char)buf[i];

        if (c0 == ',')
        {
            sep = &buf[i];
            sep_len = 1u;
            break;
        }

        /* UTF-8 full-width comma: EF BC 8C */
        if (c0 == 0xEFu &&
            (unsigned char)buf[i + 1] == 0xBCu &&
            ((unsigned char)buf[i + 2] == 0x8Cu))
        {
            sep = &buf[i];
            sep_len = 3u;
            break;
        }
    }

    if (!sep)
    {
        return buf;
    }

    if (lang == 0u)
    {
        size_t len = (size_t)(sep - buf);
        if (len >= buf_size)
            len = buf_size - 1u;

        buf[len] = '\0';
        return buf;
    }

    tail = sep + sep_len;

    while (*tail == ' ' || *tail == '\t')
    {
        tail++;
    }

    if (*tail == '\0')
    {
        return buf;
    }

    return tail;
}

static uint8_t ui_gas_name_valid(const char *name)
{
    if (name == NULL || name[0] == '\0')
        return 0u;
    if ((name[0] == '-') && (name[1] == '-') && (name[2] == '-') && (name[3] == '\0'))
        return 0u;
    if (strcmp(name, "GAS") == 0)
        return 0u;
    if (strcmp(name, "未命名") == 0)
        return 0u;
    return 1u;
}

static char ui_ascii_upper(char c)
{
    if (c >= 'a' && c <= 'z')
        return (char)(c - 'a' + 'A');
    return c;
}

static uint8_t ui_token_is_eto(const char *p)
{
    if (p == NULL)
        return 0u;

    if (p[0] == '\0' || p[1] == '\0' || p[2] == '\0')
        return 0u;

    return (uint8_t)((ui_ascii_upper(p[0]) == 'E') &&
                     (ui_ascii_upper(p[1]) == 'T') &&
                     (ui_ascii_upper(p[2]) == 'O') &&
                     ((p[3] == '\0') || (p[3] == ' ') || (p[3] == '\t') ||
                      (p[3] == ',') || (p[3] == ';') || (p[3] == '|') || (p[3] == '/') ||
                      (p[3] == ']') || (p[3] == ')')));
}

static void ui_safe_copy_text(char *dst, uint16_t dst_size, const char *src)
{
    char tmp[GAS_NAME_SIZE];

    if (dst == NULL || dst_size == 0u)
        return;

    if (src == NULL)
    {
        dst[0] = '\0';
        return;
    }

    memset(tmp, 0, sizeof(tmp));
    (void)snprintf(tmp, sizeof(tmp), "%s", src);
    (void)snprintf(dst, dst_size, "%s", tmp);
}

uint8_t GasName_HasEtoTag(const char *name)
{
    const char *last_delim = NULL;
    const char *p;
    const char *token;

    if (name == NULL || name[0] == '\0')
        return 0u;

    /* Find the last ASCII comma or Chinese comma (UTF-8 EF BC 8C) */
    p = name;
    while (*p != '\0')
    {
        if (*p == ',')
        {
            last_delim = p;
            p++;
        }
        else if ((unsigned char)*p == 0xEFu &&
                 *(p + 1) != '\0' && (unsigned char)*(p + 1) == 0xBCu &&
                 *(p + 2) != '\0' && (unsigned char)*(p + 2) == 0x8Cu)
        {
            last_delim = p;
            p += 3;
        }
        else
        {
            p++;
        }
    }

    if (last_delim == NULL)
        return 0u;

    token = last_delim + 1;
    if ((unsigned char)*last_delim == 0xEFu)
        token = last_delim + 3;

    while (*token == ' ' || *token == '\t')
        token++;

    return ui_token_is_eto(token);
}

void GasName_RemoveEtoTag(const char *src, char *dst, uint16_t dst_size)
{
    const char *last_delim = NULL;
    const char *p;
    const char *token;
    size_t copy_len;

    if (dst == NULL || dst_size == 0u)
        return;

    if (src == NULL || src[0] == '\0')
    {
        dst[0] = '\0';
        return;
    }

    /* Find the last ASCII or Chinese comma */
    p = src;
    while (*p != '\0')
    {
        if (*p == ',')
        {
            last_delim = p;
            p++;
        }
        else if ((unsigned char)*p == 0xEFu &&
                 *(p + 1) != '\0' && (unsigned char)*(p + 1) == 0xBCu &&
                 *(p + 2) != '\0' && (unsigned char)*(p + 2) == 0x8Cu)
        {
            last_delim = p;
            p += 3;
        }
        else
        {
            p++;
        }
    }

    /* No delimiter → copy as-is */
    if (last_delim == NULL)
    {
        ui_safe_copy_text(dst, dst_size, src);
        return;
    }

    /* Check if last segment is ETO */
    token = last_delim + 1;
    if ((unsigned char)*last_delim == 0xEFu)
        token = last_delim + 3;

    while (*token == ' ' || *token == '\t')
        token++;

    if (!ui_token_is_eto(token))
    {
        ui_safe_copy_text(dst, dst_size, src);
        return;
    }

    /* Copy up to (not including) the last delimiter */
    copy_len = (size_t)(last_delim - src);
    if (copy_len >= dst_size)
        copy_len = dst_size - 1u;
    memcpy(dst, src, copy_len);
    dst[copy_len] = '\0';

    /* Strip trailing whitespace */
    while (copy_len > 0u && (dst[copy_len - 1u] == ' ' || dst[copy_len - 1u] == '\t'))
    {
        dst[--copy_len] = '\0';
    }

    /* Safety: should never empty a valid name, but guard anyway */
    if (dst[0] == '\0')
    {
        ui_safe_copy_text(dst, dst_size, src);
    }
}

/* =========================================================
 * 功能说明
 * ========================================================= */

/**
 * 功能说明
 */
const char *UI_GetGasNameByIndex(uint8_t index)
{
    static char buf[GAS_NAME_SIZE];

    memset(buf, 0, sizeof(buf));

    /* 功能说明 */
    if (index < GAS_NAME_BUILTIN_COUNT)
    {
        uint8_t lang = g_struParam.ucLanguage;

        if (lang < 2)
            return gc_szGapName[index][lang];
        else
            return gc_szGapName[index][0];
    }

    /* 功能说明 */
    uint8_t flash_idx = index - GAS_NAME_BUILTIN_COUNT;

    if (flash_idx < GAS_NAME_FLASH_MAX)
    {
        /* 功能说明 */
        if (Flash_Read_GasName_ByIndex(flash_idx, (uint8_t *)buf))
        {
            /* 功能说明 */
            const char *name = ui_pick_lang_from_pair(
                buf,
                sizeof(buf),
                g_struParam.ucLanguage
            );
            GasName_RemoveEtoTag(name, buf, sizeof(buf));
            if (buf[0] == '\0')
                ui_safe_copy_text(buf, sizeof(buf), name);
            return buf;
        }

        /* 功能说明 */
        if (Flash_Read_Last_GasName((uint8_t *)buf))
        {
            const char *name = ui_pick_lang_from_pair(
                buf,
                sizeof(buf),
                g_struParam.ucLanguage
            );
            GasName_RemoveEtoTag(name, buf, sizeof(buf));
            if (buf[0] == '\0')
                ui_safe_copy_text(buf, sizeof(buf), name);
            return buf;
        }
    }

    /* 功能说明 */
    return "---";
}

void UI_GetChannelNameText(uint8_t ch, char *buf, uint16_t buf_len)
{
    uint8_t ui_ch_count;
    const char *gas_name;
    const char *gap_name;
    char runtime_buf[GAS_NAME_SIZE];
    const char *final_name = NULL;

    if (buf == NULL || buf_len == 0u)
        return;

    ui_ch_count = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    if (ch >= ui_ch_count || ch >= CURRENT_SENSOR_COUNT)
    {
        (void)snprintf(buf, buf_len, "%u未启用", (unsigned)(ch + 1u));
        return;
    }

    if ((g_struParam.struChannel[ch].channelState == 0u) || (g_sensors[ch].channel_enable == 0u))
    {
        (void)snprintf(buf, buf_len, "%u未启用", (unsigned)(ch + 1u));
        return;
    }

    memset(runtime_buf, 0, sizeof(runtime_buf));
    memcpy(runtime_buf, g_sensors[ch].gas_name, sizeof(runtime_buf));
    runtime_buf[sizeof(runtime_buf) - 1u] = '\0';

    gas_name = ui_pick_lang_from_pair(runtime_buf, sizeof(runtime_buf), g_struParam.ucLanguage);
    if (ui_gas_name_valid(gas_name))
    {
        GasName_RemoveEtoTag(gas_name, runtime_buf, sizeof(runtime_buf));
        if (runtime_buf[0] == '\0')
            ui_safe_copy_text(runtime_buf, sizeof(runtime_buf), gas_name);
        final_name = runtime_buf;
    }
    else
    {
        if (g_struParam.struChannel[ch].gapIndex < GAS_NAME_BUILTIN_COUNT)
            gap_name = gc_szGapName[g_struParam.struChannel[ch].gapIndex][0];
        else
            gap_name = UI_GetGasNameByIndex(g_struParam.struChannel[ch].gapIndex);

        if (ui_gas_name_valid(gap_name))
        {
            GasName_RemoveEtoTag(gap_name, runtime_buf, sizeof(runtime_buf));
            if (runtime_buf[0] == '\0')
                ui_safe_copy_text(runtime_buf, sizeof(runtime_buf), gap_name);
            final_name = runtime_buf;
        }
    }

    if (final_name == NULL)
    {
        (void)snprintf(buf, buf_len, "%u未命名", (unsigned)(ch + 1u));
#if UI_GASNAME_DEBUG
        PrintfToUart(M0P_UART2, "[GasNameCheck] ch=%u runtime=%s gapIndex=%u gapName=%s finalDisplay=%s\r\n",
                     (unsigned)(ch + 1u), runtime_buf, g_struParam.struChannel[ch].gapIndex,
                     UI_GetGasNameByIndex(g_struParam.struChannel[ch].gapIndex), buf);
#endif
        return;
    }

    (void)snprintf(buf, buf_len, "%u%s", (unsigned)(ch + 1u), final_name);
#if UI_GASNAME_DEBUG
    PrintfToUart(M0P_UART2, "[GasNameCheck] ch=%u runtime=%s gapIndex=%u gapName=%s finalDisplay=%s\r\n",
                 (unsigned)(ch + 1u), runtime_buf, g_struParam.struChannel[ch].gapIndex,
                 UI_GetGasNameByIndex(g_struParam.struChannel[ch].gapIndex), buf);
#endif
}

void UI_GetChannelGasNameOnlyText(uint8_t ch, char *buf, uint16_t buf_len)
{
    uint8_t ui_ch_count;
    const char *gas_name;
    const char *gap_name;
    char runtime_buf[GAS_NAME_SIZE];
    const char *final_name = NULL;

    if (buf == NULL || buf_len == 0u)
        return;

    ui_ch_count = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    if (ch >= ui_ch_count || ch >= CURRENT_SENSOR_COUNT)
    {
        (void)snprintf(buf, buf_len, "%s", "未启用");
        return;
    }

    if ((g_struParam.struChannel[ch].channelState == 0u) || (g_sensors[ch].channel_enable == 0u))
    {
        (void)snprintf(buf, buf_len, "%s", "未启用");
        return;
    }

    memset(runtime_buf, 0, sizeof(runtime_buf));
    memcpy(runtime_buf, g_sensors[ch].gas_name, sizeof(runtime_buf));
    runtime_buf[sizeof(runtime_buf) - 1u] = '\0';

    gas_name = ui_pick_lang_from_pair(runtime_buf, sizeof(runtime_buf), g_struParam.ucLanguage);
    if (ui_gas_name_valid(gas_name))
    {
        GasName_RemoveEtoTag(gas_name, runtime_buf, sizeof(runtime_buf));
        if (runtime_buf[0] == '\0')
            ui_safe_copy_text(runtime_buf, sizeof(runtime_buf), gas_name);
        final_name = runtime_buf;
    }
    else
    {
        if (g_struParam.struChannel[ch].gapIndex < GAS_NAME_BUILTIN_COUNT)
            gap_name = gc_szGapName[g_struParam.struChannel[ch].gapIndex][0];
        else
            gap_name = UI_GetGasNameByIndex(g_struParam.struChannel[ch].gapIndex);

        if (ui_gas_name_valid(gap_name))
        {
            GasName_RemoveEtoTag(gap_name, runtime_buf, sizeof(runtime_buf));
            if (runtime_buf[0] == '\0')
                ui_safe_copy_text(runtime_buf, sizeof(runtime_buf), gap_name);
            final_name = runtime_buf;
        }
    }

    if (final_name == NULL)
    {
        (void)snprintf(buf, buf_len, "%s", "未命名");
#if UI_GASNAME_DEBUG
        PrintfToUart(M0P_UART2, "[GasNameCheck] ch=%u runtime=%s gapIndex=%u gapName=%s finalDisplay=%s\r\n",
                     (unsigned)(ch + 1u), runtime_buf, g_struParam.struChannel[ch].gapIndex,
                     UI_GetGasNameByIndex(g_struParam.struChannel[ch].gapIndex), buf);
#endif
        return;
    }

    (void)snprintf(buf, buf_len, "%s", final_name);
#if UI_GASNAME_DEBUG
    PrintfToUart(M0P_UART2, "[GasNameCheck] ch=%u runtime=%s gapIndex=%u gapName=%s finalDisplay=%s\r\n",
                 (unsigned)(ch + 1u), runtime_buf, g_struParam.struChannel[ch].gapIndex,
                 UI_GetGasNameByIndex(g_struParam.struChannel[ch].gapIndex), buf);
#endif
}

void UI_GetAlarmRecordChannelNameText(uint8_t ch, const char *record_gas_name, char *buf, uint16_t buf_len)
{
    const char *final_name = NULL;
    char runtime_buf[GAS_NAME_SIZE];
    const char *gap_name;
    uint8_t ui_ch_count;

    if (buf == NULL || buf_len == 0u)
        return;

    ui_ch_count = (uint8_t)(sizeof(g_struParam.struChannel) / sizeof(g_struParam.struChannel[0]));

    if (record_gas_name != NULL && record_gas_name[0] != '\0')
    {
        GasName_RemoveEtoTag(record_gas_name, runtime_buf, sizeof(runtime_buf));
        if (runtime_buf[0] == '\0')
            ui_safe_copy_text(runtime_buf, sizeof(runtime_buf), record_gas_name);
        final_name = runtime_buf;
    }
    else if (ch < ui_ch_count && ch < CURRENT_SENSOR_COUNT)
    {
        memset(runtime_buf, 0, sizeof(runtime_buf));
        memcpy(runtime_buf, g_sensors[ch].gas_name, sizeof(runtime_buf));
        runtime_buf[sizeof(runtime_buf) - 1u] = '\0';

        final_name = ui_pick_lang_from_pair(runtime_buf, sizeof(runtime_buf), g_struParam.ucLanguage);
        if (ui_gas_name_valid(final_name))
        {
            GasName_RemoveEtoTag(final_name, runtime_buf, sizeof(runtime_buf));
            if (runtime_buf[0] == '\0')
                ui_safe_copy_text(runtime_buf, sizeof(runtime_buf), final_name);
            final_name = runtime_buf;
        }
        else
        {
            if (g_struParam.struChannel[ch].gapIndex < GAS_NAME_BUILTIN_COUNT)
                gap_name = gc_szGapName[g_struParam.struChannel[ch].gapIndex][0];
            else
                gap_name = UI_GetGasNameByIndex(g_struParam.struChannel[ch].gapIndex);

            if (ui_gas_name_valid(gap_name))
            {
                GasName_RemoveEtoTag(gap_name, runtime_buf, sizeof(runtime_buf));
                if (runtime_buf[0] == '\0')
                    ui_safe_copy_text(runtime_buf, sizeof(runtime_buf), gap_name);
                final_name = runtime_buf;
            }
            else
            {
                final_name = NULL;
            }
        }
    }

    if (final_name == NULL || final_name[0] == '\0')
    {
        (void)snprintf(buf, buf_len, "%u未命名", (unsigned)(ch + 1u));
        return;
    }

    (void)snprintf(buf, buf_len, "%u%s", (unsigned)(ch + 1u), final_name);
}


/**
// 功能说明
// */
const char *UI_GetBrandName(void)
{
    static char brand_buf[BRAND_NAME_SIZE];
    BrandName_t brand;

    memset(&brand, 0, sizeof(brand));
    memset(brand_buf, 0, sizeof(brand_buf));

    Flash_Read_Brand(&brand);

    /* 功能说明 */
//    PrintfToUart(M0P_UART0,
//        "[DBG] brand.raw = '%s'\r\n",
//        brand.name);

    if (!Flash_Is_All_FF((uint8_t *)&brand, sizeof(brand)) &&
        brand.name[0] != '\0')
    {
        strncpy(
            brand_buf,
            (const char *)brand.name,
            sizeof(brand_buf) - 1
        );
    }
    else
    {
        strncpy(
            brand_buf,
            szLogo[g_struParam.ucLanguage],
            sizeof(brand_buf) - 1
        );
    }

    /* 功能说明 */
//    PrintfToUart(M0P_UART0,
//        "[DBG] brand.buf(before) = '%s', lang=%d\r\n",
//        brand_buf,
//        g_struParam.ucLanguage);

    const char *ret = ui_pick_lang_from_pair(
        brand_buf,
        sizeof(brand_buf),
        g_struParam.ucLanguage
    );

// 功能说明
//    PrintfToUart(M0P_UART0,
//        "[DBG] brand.ret = '%s'\r\n",
//        ret);

				
    return ret;
}

static void ui_split_name_pair_local(
    const char *src,
    char *cn,
    size_t cn_sz,
    char *en,
    size_t en_sz)
{
    size_t i = 0u;
    size_t sep_pos = (size_t)-1;
    size_t sep_len = 0u;
    size_t n = 0u;
    size_t l = 0u;
    size_t r = 0u;

    if (cn_sz > 0u) cn[0] = '\0';
    if (en_sz > 0u) en[0] = '\0';
    if (!src) return;

    while (src[i] != '\0')
    {
        unsigned char c0 = (unsigned char)src[i];

        if (c0 == ',')
        {
            sep_pos = i;
            sep_len = 1u;
            break;
        }

        /* UTF-8 full-width comma: EF BC 8C */
        if (c0 == 0xEFu &&
            (unsigned char)src[i + 1] == 0xBCu &&
            (unsigned char)src[i + 2] == 0x8Cu)
        {
            sep_pos = i;
            sep_len = 3u;
            break;
        }

        i++;
    }

    if (sep_pos == (size_t)-1)
    {
        strncpy(cn, src, cn_sz - 1u);
        cn[cn_sz - 1u] = '\0';
        return;
    }

    /* left part -> cn (trim ASCII spaces/tabs) */
    l = 0u;
    r = sep_pos;
    while (l < r && (src[l] == ' ' || src[l] == '\t')) l++;
    while (r > l && (src[r - 1u] == ' ' || src[r - 1u] == '\t')) r--;
    n = r - l;
    if (n >= cn_sz) n = cn_sz - 1u;
    if (n > 0u) memcpy(cn, &src[l], n);
    cn[n] = '\0';

    /* right part -> en (trim ASCII spaces/tabs) */
    l = sep_pos + sep_len;
    while (src[l] == ' ' || src[l] == '\t') l++;
    r = l;
    while (src[r] != '\0') r++;
    while (r > l && (src[r - 1u] == ' ' || src[r - 1u] == '\t')) r--;
    n = r - l;
    if (n >= en_sz) n = en_sz - 1u;
    if (n > 0u) memcpy(en, &src[l], n);
    en[n] = '\0';
}

static uint8_t ui_name_match_local(const char *a, const char *b)
{
    char a_cn[GAS_NAME_SIZE], a_en[GAS_NAME_SIZE];
    char b_cn[GAS_NAME_SIZE], b_en[GAS_NAME_SIZE];
    char a_clean[GAS_NAME_SIZE];
    char b_clean[GAS_NAME_SIZE];

    if (!a || !b) return 0u;
    if (strcmp(a, b) == 0) return 1u;

    GasName_RemoveEtoTag(a, a_clean, sizeof(a_clean));
    GasName_RemoveEtoTag(b, b_clean, sizeof(b_clean));
    if (a_clean[0] == '\0')
        ui_safe_copy_text(a_clean, sizeof(a_clean), a);
    if (b_clean[0] == '\0')
        ui_safe_copy_text(b_clean, sizeof(b_clean), b);
    if (strcmp(a_clean, b_clean) == 0) return 1u;

    a = a_clean;
    b = b_clean;

    ui_split_name_pair_local(a, a_cn, sizeof(a_cn), a_en, sizeof(a_en));
    ui_split_name_pair_local(b, b_cn, sizeof(b_cn), b_en, sizeof(b_en));

    if (a_cn[0] && b_cn[0] && strcmp(a_cn, b_cn) == 0) return 1u;
    if (a_en[0] && b_en[0] && strcmp(a_en, b_en) == 0) return 1u;
    if (a_cn[0] && b_en[0] && strcmp(a_cn, b_en) == 0) return 1u;
    if (a_en[0] && b_cn[0] && strcmp(a_en, b_cn) == 0) return 1u;

    if (a_cn[0] && strcmp(a_cn, b) == 0) return 1u;
    if (a_en[0] && strcmp(a_en, b) == 0) return 1u;
    if (b_cn[0] && strcmp(b_cn, a) == 0) return 1u;
    if (b_en[0] && strcmp(b_en, a) == 0) return 1u;

    return 0u;
}

static SensorLife_t g_sensor_life[5];

void SensorLife_Init(void)
{
    uint16_t year;
    uint8_t  month;
    uint8_t  day;

    /* 读取当前日期，作为寿命默认起始时间 */
    DS1302_GetDateEx(&year, &month, &day);

    for (uint8_t ch = 0; ch < 5; ch++)
    {
        Flash_Read_SensorLife(ch, &g_sensor_life[ch]);

        /* 若寿命数据异常（未初始化/非法），回填默认寿命并重算到期日 */
        if (g_sensor_life[ch].start_year < 2000U ||
            g_sensor_life[ch].start_year > 2099U ||
            g_sensor_life[ch].expiry_year < 2000U ||
            g_sensor_life[ch].expiry_year > 2099U)
        {
            /* 默认起始日期使用当前 RTC 日期 */
            g_sensor_life[ch].start_year  = year;
            g_sensor_life[ch].start_month = month;
            g_sensor_life[ch].start_day   = day;

            g_sensor_life[ch].life_year = 0U;

            SensorLife_CalcExpiry(&g_sensor_life[ch]);

            Flash_Save_SensorLife(ch, &g_sensor_life[ch]);
        }
				
#if SENSOR_LIFE_DEBUG && LIFE_LOG_ENABLE
        /* 启动时输出每路寿命摘要，便于排查到期逻辑 */
        SensorLife_t *life = &g_sensor_life[ch];
        PrintfToUart(M0P_UART2, "CH%u: expiry=%u-%02u-%02u | expired=%s\r\n",
                    ch + 1, life->expiry_year, life->expiry_month, life->expiry_day,
                    SensorLife_IsExpired(ch) ? "YES" : "NO");
#endif
    }
}



bool SensorLife_IsExpired(uint8_t ch)
{
    if (ch >= 5)
        return false;

    uint16_t cur_year;
    uint8_t  cur_month;
    uint8_t  cur_day;

    /* 读取当前日期并与到期日期比较 */
    DS1302_GetDateEx(&cur_year, &cur_month, &cur_day);

    SensorLife_t *life = &g_sensor_life[ch];

    /* 逐级比较 年->月->日，判断是否已到期 */
    if (cur_year > life->expiry_year)
        return true;
    if (cur_year < life->expiry_year)
        return false;

    if (cur_month > life->expiry_month)
        return true;
    if (cur_month < life->expiry_month)
        return false;

    if (cur_day >= life->expiry_day)
        return true;

    return false;
}

int SensorLife_ExtendFromNow(uint8_t ch)
{
    SensorLife_t life;
    SensorLife_t verify;
    GasSensor_t sensor_before;
    uint16_t year;
    uint8_t month;
    uint8_t day;

    if (ch >= 5u)
        return -1;

    memset(&life, 0, sizeof(life));
    memset(&verify, 0, sizeof(verify));
    memset(&sensor_before, 0, sizeof(sensor_before));

    sensor_before = g_sensors[ch];
    Flash_Read_SensorLife(ch, &life);
    DS1302_GetDateEx(&year, &month, &day);

    life.start_year = year;
    life.start_month = month;
    life.start_day = day;
    SensorLife_CalcExpiry(&life);

    if (Flash_Save_SensorLife_Safe(ch, &life) != 0)
        return -2;

    Flash_Read_SensorLife(ch, &verify);

    if (memcmp(&life, &verify, sizeof(SensorLife_t)) != 0)
        return -3;

    if ((sensor_before.channel_enable != g_sensors[ch].channel_enable) ||
        (sensor_before.work_enable != g_sensors[ch].work_enable) ||
        (sensor_before.alarm_enable != g_sensors[ch].alarm_enable) ||
        (sensor_before.range != g_sensors[ch].range) ||
        (sensor_before.low_alarm != g_sensors[ch].low_alarm) ||
        (sensor_before.high_alarm != g_sensors[ch].high_alarm) ||
        (sensor_before.decimal_places != g_sensors[ch].decimal_places))
    {
        PrintfToUart(M0P_UART2, "[LIFE][BUG] gas runtime state changed after save ch=%u\r\n", (uint8_t)(ch + 1u));
    }

    g_sensor_life[ch] = life;
    return 0;
}

int SensorLife_ExtendExpiredAllFromNow(void)
{
    uint8_t ch;
    int changed = 0;
    uint8_t changed_mask = 0u;
    SensorLife_t all_life[5];
    uint16_t year;
    uint8_t month;
    uint8_t day;
    int rc;

    memset(all_life, 0, sizeof(all_life));
    DS1302_GetDateEx(&year, &month, &day);

    for (ch = 0u; ch < 5u; ch++)
    {
        Flash_Read_SensorLife(ch, &all_life[ch]);
    }

    for (ch = 0u; ch < 5u; ch++)
    {
        if (!SensorLife_IsExpired(ch))
            continue;

        all_life[ch].start_year = year;
        all_life[ch].start_month = month;
        all_life[ch].start_day = day;
        SensorLife_CalcExpiry(&all_life[ch]);
        changed_mask |= (uint8_t)(1u << ch);
        changed++;
    }

    if (changed <= 0)
    {
        return 0;
    }

    rc = Flash_Save_SensorLife_Multi(all_life, 5u);
    if (rc != 0)
    {
        return -1;
    }

    for (ch = 0u; ch < 5u; ch++)
    {
        g_sensor_life[ch] = all_life[ch];
        if ((changed_mask & (uint8_t)(1u << ch)) == 0u)
        {
            continue;
        }
        PrintfToUart(M0P_UART2, "[LIFE] ch=%u extend life from now\r\n", (uint8_t)(ch + 1u));
    }

    return changed;
}


void gas_sensor_sync_all_to_ui(void) // 将 g_sensors 镜像到 UI 参数结构
{
	for (uint8_t i = 0; i < 5 ; i++)
    {
        float v;

        v = g_sensors[i].low_alarm;
        if (v < 0.0f) v = 0.0f;
        if (v > 65535.0f) v = 65535.0f;
        g_struParam.struChannel[i].struGap.lowWarn = (u16)(v + 0.5f);

        v = g_sensors[i].high_alarm;
        if (v < 0.0f) v = 0.0f;
        if (v > 65535.0f) v = 65535.0f;
        g_struParam.struChannel[i].struGap.highWarn = (u16)(v + 0.5f);

        v = g_sensors[i].range;
        if (v < 0.0f) v = 0.0f;
        if (v > 65535.0f) v = 65535.0f;
        g_struParam.struChannel[i].struGap.Range = (u16)(v + 0.5f);

        v = g_sensors[i].twa;
        if (v < 0.0f) v = 0.0f;
        if (v > 65535.0f) v = 65535.0f;
        g_struParam.struChannel[i].struGap.TWA = (u16)(v + 0.5f);

        v = g_sensors[i].stel;
        if (v < 0.0f) v = 0.0f;
        if (v > 65535.0f) v = 65535.0f;
        g_struParam.struChannel[i].struGap.STEL = (u16)(v + 0.5f);

        if (g_sensors[i].unit < (sizeof(gc_szUnit) / sizeof(gc_szUnit[0])))
        {
            g_struParam.struChannel[i].unitIndex = g_sensors[i].unit;
        }

        if (g_sensors[i].decimal_places < (sizeof(gc_szState) / sizeof(gc_szState[0])))
        {
            g_struParam.struChannel[i].dotState = g_sensors[i].decimal_places;
        }

				if (g_sensors[i].gas_name[0] != '\0')
				{
						uint8_t found = 0;

						/* =====================================================
						 * 功能说明
						 * ===================================================== */
						for (uint8_t gi = 0; gi < GAS_NAME_BUILTIN_COUNT; gi++)
						{
								if ((gc_szGapName[gi][1] &&
										 ui_name_match_local(gc_szGapName[gi][1], g_sensors[i].gas_name)) ||
										(gc_szGapName[gi][0] &&
										 ui_name_match_local(gc_szGapName[gi][0], g_sensors[i].gas_name)))
								{
										g_struParam.struChannel[i].gapIndex = gi;
										found = 1;
										break;
								}
						}

						/* =====================================================
						 * 功能说明
						 * ===================================================== */
						if (!found)
						{
								char buf[GAS_NAME_SIZE];

								for (uint8_t fi = 0; fi < GAS_NAME_FLASH_MAX; fi++)
								{
										memset(buf, 0, sizeof(buf));

										if (!Flash_Read_GasName_ByIndex(fi, (uint8_t *)buf))
												continue;

										/* 功能说明 */
										if (ui_name_match_local(buf, g_sensors[i].gas_name))
										{
												g_struParam.struChannel[i].gapIndex =
														(uint8_t)(GAS_NAME_BUILTIN_COUNT + fi);
												found = 1;
												break;
										}
								}
						}

						/* =====================================================
						 * 功能说明
						 * ===================================================== */
						if (!found)
						{
								/* 功能说明 */
								g_struParam.struChannel[i].gapIndex = 0;
						}
				}

        g_struParam.struChannel[i].alarmMode = g_sensors[i].alarm_enable ? 1 : 0;
        g_struParam.struChannel[i].channelState = g_sensors[i].channel_enable ? 1 : 0;

        if (g_sensors[i].flag_updown == 0)
        {
            g_struParam.struChannel[i].workModeIndex = WORK_MODE_DOWN;
        }
        else if (g_sensors[i].flag_updown == 1)
        {
            g_struParam.struChannel[i].workModeIndex = WORK_MODE_UP;
        }
        else if (g_sensors[i].flag_updown == 2)
        {
            g_struParam.struChannel[i].workModeIndex = WORK_MODE_OXYGEN;
        }
        else if (g_sensors[i].flag_updown < (uint8_t)(sizeof(gc_szWorkMode) / sizeof(gc_szWorkMode[0])))
        {
            g_struParam.struChannel[i].workModeIndex = g_sensors[i].flag_updown;
        }
				
				
    }
		
		
}	
void sys_param_sync_to_ui(void)
{
    ui_sync_twa_stel_optional_flags();

		switch (g_sys.backlight_mode)
    {
        case BACKLIGHT_ALWAYS_ON:
            g_struParam.backLightTime = 0;
            break;
        case BACKLIGHT_15_SEC:
            g_struParam.backLightTime = 15;
            break;
        case BACKLIGHT_25_SEC_POWER_OFF:
            g_struParam.backLightTime = 30;
            break;
        default:
            g_struParam.backLightTime = 0;
            break;
    }

    if_set_light_time(g_struParam.backLightTime);

    g_struParam.ucVoiceAlarmState = g_sys.voice_alarm_enable ? 1 : 0;

    g_struParam.ucFallAlarmState = g_sys.fall_alarm_enable ? 1 : 0;
    g_struParam.ucLanguage = g_sys.language;
	     CALENDAR_T cal;

    /* 功能说明 */
    cal.year   = g_sys.year;
    cal.month  = g_sys.month;
    cal.day    = g_sys.day;
    cal.hour   = g_sys.hour;
    cal.minute = g_sys.minute;
    cal.second = g_sys.second;

// 功能说明
//    if (cal.year < 2000 || cal.year > 2099)
//    {
// 功能说明
//        cal.year   = 2024;
//        cal.month  = 1;
//        cal.day    = 1;
//        cal.hour   = 12;
//        cal.minute = 0;
//        cal.second = 0;
//    }

    

    /* 功能说明 */
    DS1302_SetDate(
        (uint8_t)(cal.year % 100),
        cal.month,
        cal.day,
        cal.week);

    DS1302_SetTime(
        cal.hour,
        cal.minute,
        cal.second);
	
}



void SystemSetting_AutoSaveTime_1s(void)
{
    static uint16_t sec_cnt = 0;

    sec_cnt++;

    if (sec_cnt >= AUTO_SAVE_TIME_SEC)
    {
        sec_cnt = 0;
        SystemSetting_SaveRtcTimeToFlash();
    }
}
void SystemSetting_SaveRtcTimeToFlash(void)
{
    CALENDAR_T cal;

    /* 功能说明 */
    if (if_rtc_get(&cal) != 0)
        return;
//    PrintfToUart(M0P_UART0,
//    "RTC %02u:%02u:%02u\r\n",
//    cal.hour, cal.minute, cal.second);
    /* 功能说明 */
    if (  cal.month < 1  || cal.month > 12   ||
        cal.day   < 1  || cal.day   > 31)
    {
        return; // 功能说明
    }

    /* 功能说明 */
    if (g_sys.year   == cal.year &&
        g_sys.month  == cal.month &&
        g_sys.day    == cal.day &&
        g_sys.hour   == cal.hour &&
        g_sys.minute == cal.minute &&
        g_sys.second == cal.second)
    {
        return;
    }

    SystemSetting_SetTime(
        cal.year,
        cal.month,
        cal.day,
        cal.hour,
        cal.minute,
        cal.second);
}
