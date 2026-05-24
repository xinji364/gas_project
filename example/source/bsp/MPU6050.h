#ifndef __MPU6050_H
#define __MPU6050_H

#if 1
#include "ddl.h"
#include "i2c.h"
#define FILTER_SIZE 5 
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_PWR_MGMT_2 0x6C
#define MPU6050_SMPLRT_DIV 0x19
#define MPU6050_CONFIG 0x1A
#define MPU6050_GYRO_CONFIG 0x1B
#define MPU6050_ACCEL_CONFIG 0x1C
#define MPU6050_ACCEL_XOUT_H 0x3B
#define MPU6050_ACCEL_XOUT_L 0x3C
#define MPU6050_ACCEL_YOUT_H 0x3D
#define MPU6050_ACCEL_YOUT_L 0x3E
#define MPU6050_ACCEL_ZOUT_H 0x3F
#define MPU6050_ACCEL_ZOUT_L 0x40
#define MPU6050_GYRO_XOUT_H 0x43
#define MPU6050_GYRO_XOUT_L 0x44
#define MPU6050_GYRO_YOUT_H 0x45
#define MPU6050_GYRO_YOUT_L 0x46
#define MPU6050_GYRO_ZOUT_H 0x47
#define MPU6050_GYRO_ZOUT_L 0x48
#define MPU6050_WHO_AM_I 0x75
typedef enum
{
    FALL_IDLE = 0, // 功能说明
    FALL_CANDIDATE, // 功能说明
    FALL_CONFIRMED // 功能说明
} fall_state_t;

static fall_state_t fall_state = FALL_IDLE;

/* 功能说明 */
/* 功能说明 */
  /* 功能说明 */
    /* 功能说明 */
    #define LOW_G_TH          0.6f // 功能说明
    #define LOW_G_CNT_TH      3       // 300 ms
    #define IMPACT_TH         2.0f // 功能说明
    #define STILL_GYRO_TH     8.0f    // dps
    #define STILL_CNT_TH      10      // 1 s



//#define MPU6050_ADDR 0x68
//#define MPU6050_I2C_ADDR_WRITE  0xD2 // 0x69<<1
//#define MPU6050_I2C_ADDR_READ   0xD3

#define I2C_SLAVEADDR 0xD0
typedef struct {
    int16_t buffer[FILTER_SIZE];
    uint8_t index;
} Filter_t;

void MPU6050_FallDetect_100ms(void);

uint8_t MPU6050_PopFallEvent(void);
void MPU6050_WriteReg(uint8_t reg, uint8_t data);
float MPU6050_GetAccMagnitude(int16_t ax, int16_t ay, int16_t az);
int16_t MovingAverageFilter(Filter_t* filter, int16_t newValue);
void MPU6050_Init(void);
uint8_t MPU6050_GetID(void);
void MPU6050_GetData(int16_t *AccX, int16_t *AccY, int16_t *AccZ,
                     int16_t *GyroX, int16_t *GyroY, int16_t *GyroZ);
uint8_t MPU6050_ReadReg(uint8_t reg);
int MPU6050_ReadBytes(uint8_t startReg, uint8_t* buf, uint8_t len);




void Fall_Alarm_1s_Task(void);




static float GetGyroMagnitude_dps(int16_t gx, int16_t gy, int16_t gz);

static float GetAccMagnitude_g(int16_t ax, int16_t ay, int16_t az);

#endif
#endif

