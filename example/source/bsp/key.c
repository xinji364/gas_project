#include "key.h"
#include "gpio.h"
#include "sdk_data.h"

#define SAMPLE_COUNT        5
#define DEBOUNCE_THRESHOLD  4

typedef struct
{
    uint8_t history[SAMPLE_COUNT];
    uint8_t index;
    uint8_t stable;
} key_filter_t;

static key_filter_t k1 = {0};
static key_filter_t k2 = {0};
static key_filter_t k3 = {0};

void bsp_key_config(void)
{
    stc_gpio_cfg_t cfg;
    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    cfg.enDir = GpioDirIn;
    cfg.enDrv = GpioDrvH;
    cfg.enPu  = GpioPuDisable;
    cfg.enPd  = GpioPdEnable;
    cfg.enOD  = GpioOdDisable;
    cfg.enCtrlMode = GpioAHB;

    Gpio_Init(GpioPortB, GpioPin1, &cfg);
    Gpio_Init(GpioPortB, GpioPin2, &cfg);
    Gpio_Init(GpioPortB, GpioPin11, &cfg);
}

static uint8_t debounce(key_filter_t *f, uint8_t raw)
{
    f->history[f->index] = raw;
    f->index = (f->index + 1) % SAMPLE_COUNT;

    uint8_t high = 0;
    for (uint8_t i = 0; i < SAMPLE_COUNT; i++)
        if (f->history[i]) high++;

    if (high >= DEBOUNCE_THRESHOLD)
        f->stable = 1;
    else if (high <= SAMPLE_COUNT - DEBOUNCE_THRESHOLD)
        f->stable = 0;

    return f->stable;
}

uint8_t bsp_key1_get(void)
{
    return debounce(&k1, Gpio_GetInputIO(GpioPortB, GpioPin11));
}

uint8_t bsp_key2_get(void)
{
    return debounce(&k2, Gpio_GetInputIO(GpioPortB, GpioPin2));
}

uint8_t bsp_key3_get(void)
{
    return debounce(&k3, Gpio_GetInputIO(GpioPortB, GpioPin1));
}

