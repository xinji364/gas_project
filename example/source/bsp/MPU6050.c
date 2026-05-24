/* 功能说明 */
/* 功能说明 */

#include <math.h> // 功能说明
#include "MPU6050.h"
#include "ddl.h"
#include "gpio.h"
#include "i2c.h"
#include "wdt.h"

/* 功能说明 */
#ifndef MPU6050_DEBUG
#define MPU6050_DEBUG  0
#endif

#if MPU6050_DEBUG
#include <uart_printf.h>
#endif

#define I2C_IRQ_TIMEOUT   50000u // 功能说明
#define I2C_RETRY_MAX     3

static int I2C_WaitIrqTimeout(M0P_I2C_TypeDef* I2CX)
{
    uint32_t to = I2C_IRQ_TIMEOUT;
    while (0 == I2C_GetIrq(I2CX))
    {
        if (--to == 0)
            return 0;   // timeout
    }
    return 1;
}


/* 功能说明 */



/* 功能说明 */
Filter_t AccX_Filter = {0};
Filter_t AccY_Filter = {0};
Filter_t AccZ_Filter = {0};

/* 功能说明 */
static uint8_t fall_cooldown = 0;

/* 功能说明 */
static volatile uint8_t g_fall_event = 0;
/* 跌倒确认待上报标志，避免 confirmed 在1s任务前被覆盖 */
static volatile uint8_t fall_confirm_pending = 0;

/* 功能说明 */
static int16_t g_gyro_bias_x = 0;
static int16_t g_gyro_bias_y = 0;
static int16_t g_gyro_bias_z = 0;
static uint8_t g_gyro_calibrated = 0;
static float g_acc_scale = 16384.0f; // 功能说明

/* 功能说明 */
void MPU6050_CalibrateAccScale(void)
{
    int16_t ax, ay, az, gx, gy, gz;
    float sum = 0;

    for (int i = 0; i < 100; i++)
    {
        MPU6050_GetData(&ax, &ay, &az, &gx, &gy, &gz);
        float mag = sqrtf((float)ax*ax + (float)ay*ay + (float)az*az);
        sum += mag;
        if ((i % 10) == 0)
        {
            Wdt_Feed();
        }
        delay1ms(10);
    }

    g_acc_scale = sum / 100.0f; // 功能说明

#if MPU6050_DEBUG
    PrintfToUart(M0P_UART2,
        "[MPU] Acc scale calibrated: %.1f LSB/g\r\n",
        g_acc_scale);
#endif
}

/* 功能说明 */
/* 功能说明 */
static float GetAccMagnitude_g(int16_t ax, int16_t ay, int16_t az)
{
    float fax = (float)ax;
    float fay = (float)ay;
    float faz = (float)az;
    return sqrtf(fax*fax + fay*fay + faz*faz) / g_acc_scale;
}


/* 功能说明 */
/* 功能说明 */
static float GetGyroMagnitude_dps(int16_t gx, int16_t gy, int16_t gz)
{
    float fgx = (float)gx;
    float fgy = (float)gy;
    float fgz = (float)gz;

    return sqrtf(fgx * fgx + fgy * fgy + fgz * fgz) / 16.4f;
}

/* 功能说明 */
/* 功能说明 */
float MPU6050_GetAccMagnitude(int16_t ax, int16_t ay, int16_t az)
{
    return GetAccMagnitude_g(ax, ay, az);
}

/* 功能说明 */

/* 功能说明 */
/* 功能说明 */
int16_t MovingAverageFilter(Filter_t* filter, int16_t newValue)
{
    filter->buffer[filter->index] = newValue;
    filter->index = (filter->index + 1) % FILTER_SIZE;

    int32_t sum = 0;
    for (uint8_t i = 0; i < FILTER_SIZE; i++)
        sum += filter->buffer[i];

    return (int16_t)(sum / FILTER_SIZE);
}

/* 功能说明 */

en_result_t I2C_MasterReadData(M0P_I2C_TypeDef* I2CX,
                               uint8_t u8Addr,
                               uint8_t *pu8Data,
                               uint32_t u32Len)
{
    en_result_t enRet = Error;
    uint8_t u8i = 0, u8State;
    uint8_t retry = 0;

    I2C_SetFunc(I2CX, I2cStart_En);

    while (1)
    {
        if (!I2C_WaitIrqTimeout(I2CX))
        {
            I2C_SetFunc(I2CX, I2cStop_En);
            return Error;
        }

        u8State = I2C_GetState(I2CX);

        switch (u8State)
        {
            case 0x08:  /* START */
                I2C_ClearFunc(I2CX, I2cStart_En);
                I2C_WriteByte(I2CX, I2C_SLAVEADDR);
                break;

            case 0x18:  /* SLA+W ACK */
                I2C_WriteByte(I2CX, u8Addr);
                break;

            case 0x28:  /* REG ADDR OK */
                I2C_SetFunc(I2CX, I2cStart_En);
                break;

            case 0x10:  /* RESTART */
                I2C_ClearFunc(I2CX, I2cStart_En);
                I2C_WriteByte(I2CX, (uint8_t)(I2C_SLAVEADDR | 0x01));
                break;

            case 0x40:  /* SLA+R ACK */
                if (u32Len > 1)
                    I2C_SetFunc(I2CX, I2cAck_En);
                break;

            case 0x50:  /* DATA ACK */
                pu8Data[u8i++] = I2C_ReadByte(I2CX);
                if (u8i == (uint8_t)(u32Len - 1))
                    I2C_ClearFunc(I2CX, I2cAck_En);
                break;

            case 0x58:  /* LAST DATA */
                pu8Data[u8i++] = I2C_ReadByte(I2CX);
                I2C_SetFunc(I2CX, I2cStop_En);
                enRet = Ok;
                goto exit;

            case 0x38:  /* 浠茶涓㈠け */
            case 0x48:  /* SLA+R NACK */
                if (++retry > I2C_RETRY_MAX)
                {
                    I2C_SetFunc(I2CX, I2cStop_En);
                    goto exit;
                }
                I2C_SetFunc(I2CX, I2cStart_En);
                break;

            default:
                I2C_SetFunc(I2CX, I2cStop_En);
                goto exit;
        }

        I2C_ClearIrq(I2CX);
    }

exit:
    I2C_ClearIrq(I2CX);
    return enRet;
}

en_result_t I2C_MasterWriteData(M0P_I2C_TypeDef* I2CX,
                                uint8_t u8Addr,
                                uint8_t *pu8Data,
                                uint32_t u32Len)
{
    en_result_t enRet = Error;
    uint8_t u8i = 0, u8State;
    uint8_t retry = 0;

    I2C_SetFunc(I2CX, I2cStart_En);

    while (1)
    {
        if (!I2C_WaitIrqTimeout(I2CX))
        {
            I2C_SetFunc(I2CX, I2cStop_En);
            return Error;
        }

        u8State = I2C_GetState(I2CX);

        switch (u8State)
        {
            case 0x08:  /* START */
                I2C_ClearFunc(I2CX, I2cStart_En);
                I2C_WriteByte(I2CX, I2C_SLAVEADDR);
                break;

            case 0x18:  /* SLA+W ACK */
                I2C_WriteByte(I2CX, u8Addr);
                break;

            case 0x28:  /* DATA ACK */
                if (u8i < u32Len)
                {
                    I2C_WriteByte(I2CX, pu8Data[u8i++]);
                }
                else
                {
                    I2C_SetFunc(I2CX, I2cStop_En);
                    enRet = Ok;
                    goto exit;
                }
                break;

            case 0x20:  /* SLA+W NACK */
            case 0x30:  /* DATA NACK */
            case 0x38:  /* 浠茶涓㈠け */
                if (++retry > I2C_RETRY_MAX)
                {
                    I2C_SetFunc(I2CX, I2cStop_En);
                    goto exit;
                }
                I2C_SetFunc(I2CX, I2cStart_En);
                break;

            default:
                I2C_SetFunc(I2CX, I2cStop_En);
                goto exit;
        }

        I2C_ClearIrq(I2CX);
    }

exit:
    I2C_ClearIrq(I2CX);
    return enRet;
}

/* 功能说明 */

uint8_t MPU6050_ReadReg(uint8_t reg)
{
    uint8_t data = 0;

    /* 功能说明 */
    if (I2C_MasterWriteData(M0P_I2C0, reg, NULL, 0) != Ok) return 0;
    if (I2C_MasterReadData (M0P_I2C0, reg, &data, 1) != Ok) return 0;

    return data;
}

void MPU6050_WriteReg(uint8_t reg, uint8_t data)
{
    /* 功能说明 */
    (void)I2C_MasterWriteData(M0P_I2C0, reg, &data, 1);
}

/* 功能说明 */

int MPU6050_ReadBytes(uint8_t startReg, uint8_t* buf, uint8_t len)
{
    if (I2C_MasterWriteData(M0P_I2C0, startReg, NULL, 0) != Ok) return 0;
    if (I2C_MasterReadData (M0P_I2C0, startReg, buf, len) != Ok) return 0;
    return 1;
}

void MPU6050_GetData(int16_t *AccX, int16_t *AccY, int16_t *AccZ,
                     int16_t *GyroX, int16_t *GyroY, int16_t *GyroZ)
{
    uint8_t buf[14];

    /* 功能说明 */
    if (!MPU6050_ReadBytes(MPU6050_ACCEL_XOUT_H, buf, 14))
        return;

    /* 功能说明 */
    *AccX = MovingAverageFilter(&AccX_Filter, (int16_t)((buf[0]  << 8) | buf[1]));
    *AccY = MovingAverageFilter(&AccY_Filter, (int16_t)((buf[2]  << 8) | buf[3]));
    *AccZ = MovingAverageFilter(&AccZ_Filter, (int16_t)((buf[4]  << 8) | buf[5]));

/* 功能说明 */
/* 功能说明 */
    int16_t gx = (int16_t)((buf[8]  << 8) | buf[9]);
    int16_t gy = (int16_t)((buf[10] << 8) | buf[11]);
    int16_t gz = (int16_t)((buf[12] << 8) | buf[13]);

    if (g_gyro_calibrated)
    {
        gx = (int16_t)(gx - g_gyro_bias_x);
        gy = (int16_t)(gy - g_gyro_bias_y);
        gz = (int16_t)(gz - g_gyro_bias_z);
    }

    *GyroX = gx;
    *GyroY = gy;
    *GyroZ = gz;
}

/* 功能说明 */

/* 功能说明 */
/* 功能说明 */
void MPU6050_CalibrateGyro(void)
{
    int32_t sx = 0, sy = 0, sz = 0;
    int16_t ax, ay, az, gx, gy, gz;

#if MPU6050_DEBUG
    PrintfToUart(M0P_UART2, "[MPU] Gyro calibrating... keep still 1s\r\n");
#endif

    /* 功能说明 */
    for (uint8_t i = 0; i < 100; i++)
    {
        MPU6050_GetData(&ax, &ay, &az, &gx, &gy, &gz);
        sx += gx;
        sy += gy;
        sz += gz;
        if ((i % 10u) == 0u)
        {
            Wdt_Feed();
        }
        delay1ms(10);
    }

    g_gyro_bias_x = (int16_t)(sx / 100);
    g_gyro_bias_y = (int16_t)(sy / 100);
    g_gyro_bias_z = (int16_t)(sz / 100);

    g_gyro_calibrated = 1;

#if MPU6050_DEBUG
    PrintfToUart(M0P_UART2,
        "[MPU] Gyro bias: x=%d y=%d z=%d\r\n",
        g_gyro_bias_x, g_gyro_bias_y, g_gyro_bias_z);
#endif
}

/* 功能说明 */

void MPU6050_Init(void)
{
    /* 功能说明 */
    stc_gpio_cfg_t stcGpioCfg;
    DDL_ZERO_STRUCT(stcGpioCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    /* 功能说明 */
    stcGpioCfg.enDir       = GpioDirOut;
    stcGpioCfg.enOD        = GpioOdEnable;
    stcGpioCfg.enPu        = GpioPuEnable;
    stcGpioCfg.enPd        = GpioPdDisable;
    stcGpioCfg.bOutputVal  = TRUE;

    Gpio_Init(GpioPortB, GpioPin6, &stcGpioCfg); /* SCL */
    Gpio_Init(GpioPortB, GpioPin7, &stcGpioCfg); /* SDA */

    Gpio_SetAfMode(GpioPortB, GpioPin6, GpioAf1); /* I2C0 SCL */
    Gpio_SetAfMode(GpioPortB, GpioPin7, GpioAf1); /* I2C0 SDA */

    /* 功能说明 */
    stc_i2c_cfg_t stcI2cCfg;
    DDL_ZERO_STRUCT(stcI2cCfg);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralI2c0, TRUE);

    stcI2cCfg.u32Pclk       = Sysctrl_GetPClkFreq();
    stcI2cCfg.u32Baud       = 100000;         /* 100kHz */
    stcI2cCfg.enMode        = I2cMasterMode;
    stcI2cCfg.u8SlaveAddr   = 0;              /* 涓绘満妯″紡涓嶄娇鐢?*/
    stcI2cCfg.bGc           = FALSE;

    I2C_Init(M0P_I2C0, &stcI2cCfg);

    /* 功能说明 */
    MPU6050_WriteReg(MPU6050_PWR_MGMT_1,   0x01);
    MPU6050_WriteReg(MPU6050_PWR_MGMT_2,   0x00);
    MPU6050_WriteReg(MPU6050_SMPLRT_DIV,   0x09);
    MPU6050_WriteReg(MPU6050_CONFIG,       0x06);
    MPU6050_WriteReg(MPU6050_GYRO_CONFIG,  0x18); /* 卤2000 dps */
    MPU6050_WriteReg(MPU6050_ACCEL_CONFIG, 0x00); /* 卤2g */

/* 功能说明 */
/* 功能说明 */
    MPU6050_CalibrateGyro();
		MPU6050_CalibrateAccScale(); 

}

/* 功能说明 */

/* 功能说明 */
/* 功能说明 */
void MPU6050_FallDetect_100ms(void)
{
    #define SAMPLE_N        10      // 10ms * 10 = 100ms
    #define ACC_DIFF_MIN    1.5f // 功能说明
    #define ENERGY_TH       300.0f // 功能说明

    static float acc_buf[SAMPLE_N];
    static float gyro_buf[SAMPLE_N];
    static uint8_t idx = 0;

    int16_t ax, ay, az, gx, gy, gz;
    float acc, gyro;
    float acc_diff = 0, gyro_diff = 0;
    float energy;

    /* 已确认但尚未被 1s 任务消费时，不再被后续样本覆盖 */
    if (fall_state == FALL_CONFIRMED)
    {
        return;
    }

    MPU6050_GetData(&ax, &ay, &az, &gx, &gy, &gz);
    acc  = GetAccMagnitude_g(ax, ay, az);
    gyro = GetGyroMagnitude_dps(gx, gy, gz);

    acc_buf[idx]  = acc;
    gyro_buf[idx] = gyro;
    idx++;

    if (idx < SAMPLE_N) return;
    idx = 0;

    /* 功能说明 */
    for (int i = 1; i < SAMPLE_N; i++)
    {
        acc_diff  += fabsf(acc_buf[i]  - acc_buf[i-1]);
        gyro_diff += fabsf(gyro_buf[i] - gyro_buf[i-1]);
    }

    /* 功能说明 */
    if (acc_diff < ACC_DIFF_MIN)
    {
#if MPU6050_DEBUG
        PrintfToUart(M0P_UART2,
            "[MPU] acc螖=%.2f gyro螖=%.1f -> ROTATE ONLY\r\n",
            acc_diff, gyro_diff);
#endif
        return;
    }

    energy = acc_diff * gyro_diff;

#if MPU6050_DEBUG
    PrintfToUart(M0P_UART2,
        "[MPU] acc螖=%.2f gyro螖=%.1f energy=%.1f\r\n",
        acc_diff, gyro_diff, energy);
#endif

    if (energy > ENERGY_TH)
    {
        fall_state = FALL_CONFIRMED;
        fall_confirm_pending = 1;
#if MPU6050_DEBUG
        PrintfToUart(M0P_UART2,
            "[FALL] ENERGY TRIGGER state=%u cooldown=%u\r\n",
            (unsigned)fall_state,
            (unsigned)fall_cooldown);
#endif
    }
}





/* 功能说明 */
/* 功能说明 */
void Fall_Alarm_1s_Task(void)
{
    if (fall_cooldown > 0)
        fall_cooldown--;

#if MPU6050_DEBUG
    PrintfToUart(M0P_UART2,
        "[FALL] TASK state=%u cooldown=%u event=%u pending=%u\r\n",
        (unsigned)fall_state,
        (unsigned)fall_cooldown,
        (unsigned)g_fall_event,
        (unsigned)fall_confirm_pending);
#endif

    if ((fall_state == FALL_CONFIRMED || fall_confirm_pending) && fall_cooldown == 0)
    {
        g_fall_event = 1; // 功能说明
        fall_cooldown = 10; // 功能说明
        fall_state = FALL_IDLE;
        fall_confirm_pending = 0;

#if MPU6050_DEBUG
        PrintfToUart(M0P_UART2, "[FALL] EVENT TRIGGERED cooldown=%u\r\n", (unsigned)fall_cooldown);
#endif
    }
    else if ((fall_state == FALL_CONFIRMED || fall_confirm_pending) && fall_cooldown != 0)
    {
#if MPU6050_DEBUG
        PrintfToUart(M0P_UART2, "[FALL] EVENT BLOCKED cooldown=%u\r\n", (unsigned)fall_cooldown);
#endif
        /* 冷却期内触发不重复上报，避免冷却结束后旧事件再次触发 */
        fall_state = FALL_IDLE;
        fall_confirm_pending = 0;
    }
}


/* 功能说明 */
/* 功能说明 */
uint8_t MPU6050_PopFallEvent(void)
{
    uint8_t v = g_fall_event;
    g_fall_event = 0;
    return v;
}

