# HC32L196KCTA 气体检测仪 — 嵌入式固件工程

## 硬件平台
- **MCU**: HDSC HC32L196KCTA (ARM Cortex-M0+), 低功耗
- **串口屏**: TJC 串口屏 (USART1, 波特率 115200)
- **LoRa 模块**: USART2 (AT 指令), MD0 引脚 PB10
- **外设**: SPI Flash W25QXX (参数/报警存储), DS1302 (RTC), MPU6050 (姿态/跌倒), WT588F (语音)
- **传感器**: 5 路气体传感器 (ADC 通道 0~4), O2 为通道1(特殊处理), ETO 通道需预热
- **按键**: 3 个 (K1 左, K2 中, K3 右)
- **输出**: 蜂鸣器、震动马达、红黄双色 LED (PWM)

## 目录结构
```
example/source/
├── app/       应用入口: main.c (主循环), sdk_data (类型/气体名表), ui_string (双语)
├── bsp/       板级驱动: adc_gase, LORA, flash_manager, self_test, key, buzzer, speak, led_pwm, DS1302, MPU6050, w25qxx, spi_flash
├── gui/app/   页面逻辑: gui_page0~30.c + gui_pages.c (调度中心), 每个 page 有对应的 pagex_config 函数
├── gui/lib/   TJC 串口屏控件库: tjc_gui_txt/int/float/bar/pic/dual_state_button/interface
├── mid/       中间层: alarm_manager (报警管理), interface (上位机协议), mid_key (按键分发)
└── misc/      工具: misc_common (字符串转换), misc_types (u8/u16/u32 等类型别名)
```

## 主循环流程 (main.c `while(1)`)
1. **g_flag_10ms**: 关机状态管理 (V_CTR 断电流程); SYS_STATE_ON 时调用 `Adc_ScanSlice_Once()` x4
2. **g_flag_100ms** (每 100ms 一次):
   - `gui_page4_tick_100ms()` — page4 刷新 tick
   - `LoraAdcGuard_Tick100ms()` / `GasSensor_EtoWarmup_PrimeTick100ms()` / `ChargeUnplugWarnGuard_Tick100ms()`
   - LoRa 接收报警弹窗快速路径 (`Lora_PopRxAlarmPopup`)
   - 按系统状态分支:
     - **POWER_OFF**: 关蜂鸣器/马达/LED
     - **SCREEN_OFF**: 关声光; 仍然解析 LoRa 帧 + 更新浓度 + 检测故障/报警，有异常则唤醒
     - **ON**: 正常运转 — `Buzzer_Task`, `MPU6050_FallDetect_100ms`, `LedPWM_Update`, LoRa 帧解析, `AlarmManager_Tick100ms()`, `Lora_Task_100ms()`, 每 500ms 更新浓度并 `GasSensor_SyncToSystemData()`
3. **g_flag_1s**: 传感器寿命检查, `AlarmManager_Tick1s()`, `GasSensor_TwaStel_Update_1s()`, 电量检测, 按键扫描等

## 系统状态机
- `SYS_STATE_ON` → 正常显示
- `SYS_STATE_SCREEN_OFF` → 串口屏 sleep (TJC sleep=1), MCU 继续采样+报警
- `SYS_STATE_POWER_OFF` → 关机, V_CTR 断电

## 关键文件与函数

### ADC 气体传感器 (`bsp/adc_gase.c/.h`)
- `Adc_ScanSlice_Once()` — 单次 slice 扫描 (分时采集, 6 个 ADC 通道)
- `GasSensor_UpdateConc(ch)` — 电压→浓度换算 (`conc = (vgas - vzero) / sensitivity`)
- `GasSensor_SyncToSystemData()` — 将 g_sensors[] 同步到 g_struParam
- `GasSensor_CheckVoltFault(ch, vgas)` — 传感器故障检测: 电压 < 250mV 连续 3 次判定故障
- `GasSensor_GetVoltFaultMask()` / `GasSensor_IsVoltFault()` — 获取故障掩码
- `EtoWarmup_Update(ch, v_sensor)` — ETO 预热状态机: 电压 > 3.0V 进入预热, < 0.75V 退出
- `EtoWarmup_IsActive(ch)` — 判断某通道是否处于 ETO 预热中 (预热中屏蔽故障判定)
- `EtoWarmup_GetActiveMask()` — 获取所有 ETO 预热通道掩码
- `GasSensor_EtoWarmup_PrimeStartup()` — 开机时 ETO 通道预判一次
- `GasSensor_EtoWarmup_PrimeTick100ms()` — ETO 预热 100ms tick
- `GasSensor_ZeroCalibration(ch)` / `GasSensor_SpanCalibration(ch, std_ppm)` — 零点/跨度标定
- `GasSensor_TwaStel_Update_1s()` — TWA (8h) / STEL (15min) 累计
- **O2 通道特殊**: `GasSensor_IsOxygenChannel(ch)` 返回 ch==0 为氧气通道; 正常显示 20.9%, deadband ±0.45%
- **故障判断调用链**: Adc_ScanSlice_Once → GasSensor_CheckVoltFault → g_fault_rt[ch].volt_fault 置位 → g_sensor_fault_mask

### LoRa 通信 (`bsp/LORA.c/.h`)
- `Lora_AT_AutoConfig()` — 开机自动配置 LoRa 模块 (AT 指令序列)
- `Lora_Task_100ms()` — LoRa 发送状态机 (AT 配置→发送→等待RF完成→恢复)
- `LoRa_Send_Alarm(id, alarm, cnt)` — 发送报警帧
- `Uart2_FrameReceiveByte(ch)` — UART2 逐字节帧接收 (状态机解析)
- `Frame_Parse(buf, len)` — 解析上位机/报警帧
- `Parse_Alarm_Frame(msg)` — 从环缓冲解析一条报警帧
- `Lora_PopRxAlarmPopup(msg)` — 取出待弹出的 LoRa 接收报警
- `Lora_IsHealthFault()` — LoRa 健康状态检测 (连续无应答判定故障)
- `LoraAdcGuard_Start/Tick100ms/IsActive/RecentlyActive` — LoRa 发送期间 ADC 采集保护

### 报警管理器 (`mid/alarm_manager.c/.h`)
- `AlarmManager_Tick100ms()` — 核心报警 tick: 比较各通道浓度 vs 阈值, 控制声光输出, LoRa 报警发送
- `AlarmManager_Tick1s()` — 1 秒节拍: 低电量语音, LoRa 超时处理
- `AlarmManager_GetWarnState()` — 返回当前报警等级 (0=无, >=1=有报警)
- `AlarmManager_SetMuteLatched(on)` — 静音控制
- `AlarmManager_OnLoRaRx(msg)` — 处理收到的 LoRa 报警帧
- `AlarmManager_SetBootReady(ready)` — 启动就绪标志
- 报警类型: LOW/HIGH/TWA/STEL/FALL/OTHER/OR/SENSOR_FAULT

### Page4 主页面 (`gui/app/gui_page4.c`)
- `gui_page4_config()` — 页面初始化/配置 (pagex_config 函数指针)
- `gui_page4_tick_100ms()` — 100ms 刷新: 浓度值、报警状态图标、SOS 长按检测
- SOS 长按: 30 个 tick (3 秒) 判定, 触发 `AlarmManager_SetSos(1)`
- 按键跳转: K1→菜单(page5), K2→SOS, K3→传感器信息

### Page28 弹窗 (`gui/app/gui_page28.c`)
- `gui_page28_config()` — 弹窗页面初始化
- 支持的弹窗类型 (`page28_request_t`):
  - 传感器故障 (SENSOR_FAULT)
  - 传感器寿命到期 (SENSOR_LIFE_EXPIRED)
  - LoRa 故障 (LORA_FAULT)
  - LoRa 收到报警 (LORA_RX_ALARM)
  - 充电提示 (CHARGING)
- 每次开机周期传感器故障弹窗只弹一次 (`g_sensor_fault_popup_shown_this_boot`)

### 页面调度 (`gui/app/gui_pages.c/.h`)
- `pageConfig[]` — 页面函数指针数组 (31 个页面)
- `gui_set_page(n)` — 切换页面
- `gui_request_page28_*()` — 请求弹出 page28 (传感器故障/寿命/LoRa故障/LoRa报警/充电)
- `gui_try_show_page28_pending()` — 尝试弹出待处理的 page28 请求
- `Gui_Key_Arbitrate(k1,k2,k3)` — 三按键仲裁

### Flash 参数管理 (`bsp/flash_manager.c/.h`)
- **Flash 布局** (W25QXX, 扇区 4KB):
  - `0x000000` 气体名称区 / `0x001000` 零点设置 / `0x002000` 品牌名称 / `0x003000` 标定差值
  - `0x004000` 显示精度 / `0x005000` 开关机时间 / `0x006000` 传感器寿命 (每通道独立)
  - `0x007000` 系统设置 (背光/语言/密码/跌倒报警/语音报警)
  - `0x008000` 出厂设置区 (6 通道, 每通道 4KB)
  - `0x010000` 报警记录区 (meta + 循环数据, 最多 20000 条)
  - `0x110000` 当前传感器配置 (6 通道, 每通道 4KB)
  - `0x116000` 可选设置 (LoRa/TWA 使能)
- `CurrentSensor_Init()` → 加载所有当前传感器配置
- `SystemSetting_Load/Save()` → 系统设置读写
- `Alarm_Push()` → 写入报警记录 (环形覆盖)
- `GasSensor_RestoreFactory(ch)` → 恢复出厂设置
- `Param_Migrate_All()` → 固件升级参数迁移

### 上位机协议 (`mid/interface.c/.h`)
- `if_rtc_read/get` → RTC 时间读取
- `if_get_check_state()` → 设备自检状态
- `if_get_warn_state()` / `if_has_channel_warn()` → 报警状态查询
- `if_get_power_state()` → 电源状态查询

### 开机自检 (`bsp/self_test.c/.h`)
- 状态机: IDLE→SPEAKER→VIBRATION→BUZZER→ALARM_LED→LORA→COMPLETE
- `SelfTest_Init()` → 触发自检
- `SelfTest_Tick100ms()` → 自检状态推进

### 开机流程 (`main.c:main()`)
1. 时钟配置 → SysTick → UART2 初始化
2. 判断复位原因 (POR/WDT/RSTB)
3. WDT 初始化 → SPI Flash → ADC → 充电 GPIO
4. 加载系统设置 → 初始化传感器 → TWA/STEL
5. LED/蜂鸣器/语音/LoRa 初始化
6. 串口屏 UART1 初始化 → LoRa AT 自动配置
7. DS1302 → MPU6050 → 报警信息初始化
8. 启动 WDT → 自检初始化
9. 装载默认参数 → 从 Flash 恢复各通道配置
10. 显示品牌页 → 延迟 → 启动自检 → 进入主页面 (page4)

## 关键全局变量
- `g_sensors[6]` (flash_manager.c) — 6 路传感器运行时配置
- `g_sys` (flash_manager.c) — 系统设置
- `g_struParam` — 当前系统参数 (含 5 通道显示值)
- `g_struSys` — 系统运行状态 (含日历、dim 等)
- `g_ucPageNum` — 当前页面编号
- `g_sensor_fault_mask` — 传感器故障位掩码 (bit0~4)
- `g_sensor_expired_mask` — 传感器寿命到期掩码
- `g_tick_10ms` / `g_flag_10ms` / `g_flag_100ms` / `g_flag_1s` — 系统时基
- `g_sysState` — 系统状态 (ON / SCREEN_OFF / POWER_OFF)
- `g_battery_level_need_reset` — 电量需重新检测标志

## 代码风格
- 变量命名: `g_` 全局, `s_` 静态局部, `g_struXxx` 结构体
- 类型别名: `u8/u16/u32/s8/s16/s32` (misc_types.h)
- 注释大量使用「功能说明」占位 (原始注释被清除)
- 调试宏: `#define XXX_DEBUG 0/1` 控制串口日志输出
- 打印统一用 `PrintfToUart(M0P_UART2, ...)`
- WDT 喂狗: `Wdt_Feed()` 在长流程中穿插调用

## 约束
1. **不要修改**: Flash 分区布局、串口协议帧格式、现有数据结构 (`GasSensor_t`, `SystemSetting_t`, `AlarmMsg_t` 等)
2. **修改范围**: 最小改动, 不改无关文件
3. **page4/page28/AlarmManager/ADC/LoRA/WDT/Flash 相关**: 必须先分析调用链
4. **传感器故障/ETO预热/报警弹窗**: 必须说明是否影响非 ETO 通道
5. **无法编译验证时必须声明**, 列出需要人工检查的点
