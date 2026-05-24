# 源码与说明书一致性检查报告

- 检查时间：2026/5/15 16:41:12
- 代码目录：`F:\桌面\gastext\55v5\3.19\example`
- 说明书Word：`F:\桌面\gastext\55v5\3.19\docs\ZXB-C便携复合检测仪说明书_用户版_v8_已替换图片.docx`
- 说明：本次仅生成报告，未修改源码，未修改Word。`docs/pit`目录下未找到待检Word时，使用`docs`目录下最新生成的说明书Word进行检查。

## 总评

| 类型 | 数量 |
|---|---:|
| 完全一致项 | 26 |
| 一般不一致数量 | 6 |
| 严重不一致数量 | 2 |
| 建议补充数量 | 6 |

## 重点结论

1. 开机主流程、预热60s、密码默认值、普通/高级菜单项目、报警设置TWA/STEL显示、标定180s、自检项目等与源码基本一致。
2. 说明书中“主检测页逐行CH1~CH5显示”的描述与当前page4实现和插图不完全一致，建议改为“按通道位置分区显示”。
3. 通道5传感器故障在上层故障弹窗/黄灯路径中被源码明确过滤，若产品设计如此，说明书必须说明；若不是设计，应回到源码修复。
4. 弹窗优先级在说明书中写得过于固定，与息屏唤醒状态机实际顺序不一致，建议弱化为“按当前状态优先显示”。
5. LoRa健康检测宏值与源码注释不一致：实际20s、连续2次失败；说明书/调试文件应避免写死，源码注释后续建议清理。

## 明细

### 一、开机流程

| 检查项 | 是否一致 | 等级 | 源码依据 | 建议 |
|---|---|---|---|---|
| 开机流程-正常上电 | 是 | 【一致】 | example/source/app/main.c:871；example/source/gui/app/gui_page0.c:37；example/source/gui/app/gui_page1.c:117,144,203；example/source/gui/app/gui_page2.c:194-201；example/source/gui/app/gui_page3.c:48-65 | 无需修改。可补充说明：预热页可按键跳过。 |
| 开机流程-WDT复位 | 否 | 【一般】 | example/source/app/main.c:867-878：boot_page = is_wdt_reset ? 4 : 0 | 说明书可增加：异常复位恢复时，设备可能直接返回主检测页。 |
| 预热页时长与跳过 | 是 | 【一致】 | example/source/gui/app/gui_page3.c:40-50,65 | 无需修改。 |

### 二、主检测页面

| 检查项 | 是否一致 | 等级 | 源码依据 | 建议 |
|---|---|---|---|---|
| 主检测页面布局 | 部分一致 | 【一般】 | example/source/gui/app/gui_page4.c:145-160,306-338,594-604；docs/pit/paper/P04_主检测页_气体浓度.png | 建议把原文改为：屏幕中间为主体区域，按通道位置分区显示各气体名称、浓度值和单位，最多显示5个通道。 |
| 主检测页有声/静音显示 | 是 | 【一致】 | example/source/gui/app/gui_page4.c:51-56；example/source/gui/app/gui_page4.c:542附近主页面按键分支 | 无需修改。 |
| 主检测页ETO预热显示 | 是 | 【一致】 | example/source/gui/app/gui_page4.c:61,145-160,340-350,610 | 无需修改。 |
| 主检测页红色报警背景 | 是 | 【一致】 | example/source/gui/app/gui_page4.c:306-338；example/source/mid/alarm_manager.c中AlarmManager_IsGasChannelRed/gas_red_ch相关逻辑 | 无需修改。 |

### 三、菜单、密码与设置

| 检查项 | 是否一致 | 等级 | 源码依据 | 建议 |
|---|---|---|---|---|
| 普通菜单项目 | 是 | 【一致】 | example/source/gui/app/gui_page5.c:4-59 | 无需修改。 |
| 高级菜单项目 | 是 | 【一致】 | example/source/gui/app/gui_page6.c:4-59 | 无需修改。 |
| 菜单显示形式 | 部分一致 | 【建议】 | example/source/gui/app/gui_page5.c:78-170；example/source/gui/app/gui_page6.c:78-176；说明书图8/图21插图 | 建议菜单说明统一写为“选择相应菜单项/图标”，避免固定写成列表。 |
| 默认密码 | 是 | 【一致】 | example/source/bsp/flash_manager.c:883-910；example/source/gui/app/gui_page27.c:177-187,216,231,246 | 无需修改。 |
| 时间页面名称 | 部分一致 | 【一般】 | example/source/gui/app/gui_page5.c:34；说明书图15标题“时间设置页面” | 建议统一称“时间显示/设置”或全篇统一为“时间设置”。 |
| 密码管理 | 是 | 【一致】 | example/source/gui/app/gui_page25.c:8-39,197-208 | 无需修改。 |
| 其他设置-背光和跌倒报警 | 是 | 【一致】 | example/source/gui/app/gui_page20.c:3-19,88-105；example/source/gui/app/gui_page21.c:3-19,49-60 | 无需修改。 |
| 语音报警设置 | 是 | 【一致】 | example/source/gui/app/gui_page22.c:3-19,49-60 | 无需修改。 |
| 语言设置 | 是 | 【一致】 | example/source/gui/app/gui_page29.c:3-19,56-95 | 无需修改。 |
| 通道设置-气体库和单位 | 是 | 【一致】 | example/source/app/sdk_data.c:6,101；example/source/gui/app/gui_page16.c:112-142,449 | 无需修改。 |
| 工作模式设置 | 是 | 【一致】 | example/source/gui/app/gui_page27.c:216,246；example/source/mid/alarm_manager.c:477,563,633 | 无需修改。 |
| 恢复出厂范围 | 部分一致 | 【一般】 | example/source/gui/app/gui_page23.c:57-71；example/source/bsp/flash_manager.c:656-672,1031-1142,1259 | 建议说明书改为：恢复出厂将恢复通道出厂参数并重置默认密码；校准/系统设置是否恢复以当前固件和出厂配置为准。 |

### 四、报警记录、报警设置、零点与标定

| 检查项 | 是否一致 | 等级 | 源码依据 | 建议 |
|---|---|---|---|---|
| 报警信息页面字段 | 是 | 【一致】 | example/source/gui/app/gui_page7.c:7,73,76-185,202-254；example/source/gui/app/gui_page8.c:6,42,75-184,201-238；example/source/gui/app/gui_page10.c:5,56 | 无需修改。 |
| 报警设置-TWA/STEL显示 | 是 | 【一致】 | example/source/gui/app/gui_page11.c:208-213,348-368,455-476,761-824,894-895 | 无需修改。 |
| 零点设置 | 是 | 【一致】 | example/source/gui/app/gui_page30.c:19,24；example/source/gui/app/gui_page12.c:255-256 | 无需修改。 |
| 仪表标定倒计时 | 是 | 【一致】 | example/source/gui/app/gui_page16.c:8,41-52,384-394,587-633,706-735 | 无需修改。 |
| 自检项目 | 是 | 【一致】 | example/source/gui/app/gui_page1.c:33-59,245-252 | 无需修改。 |
| 信息显示页停留时间 | 是 | 【一致】 | example/source/gui/app/gui_page2.c:194-201 | 无需修改。 |

### 五、报警、故障与弹窗

| 检查项 | 是否一致 | 等级 | 源码依据 | 建议 |
|---|---|---|---|---|
| 传感器故障阈值与确认次数 | 部分一致 | 【一般】 | example/source/bsp/adc_gase.h:172-176；example/source/bsp/adc_gase.c:719-735,798-805 | 建议补充：传感器输出电压过低或过高均可能判为传感器故障，具体阈值以固件配置为准。 |
| ETO预热退出阈值 | 是 | 【建议】 | example/source/bsp/adc_gase.c:21-22,972-988 | 如果面向维护人员，可在调试资料中补充：ETO预热退出阈值为约850mV。用户说明书可不写具体阈值。 |
| 通道5传感器故障上层提示 | 否 | 【严重】 | example/source/app/main.c:1109-1133,1631-1651,1752-1754 | 若这是产品设计，说明书必须注明：通道5传感器故障提示策略与其它通道不同；若非设计，应修源码。 |
| LoRa健康检测周期与失败次数 | 部分一致 | 【一般】 | example/source/bsp/LORA.c:69-70,1400-1404,1529 | 说明书/调试大纲不应写死周期；源码注释建议后续改为每20s、连续2次。 |
| LoRa故障黄灯/通道告警镜像 | 是 | 【一致】 | example/source/app/main.c:1739-1789；example/source/gui/app/gui_pages.c:268-269 | 无需修改。 |
| 息屏状态报警/故障唤醒 | 是 | 【一致】 | example/source/app/main.c:997-1255，尤其1062,1066-1072,1102-1136,1218-1255 | 无需修改。 |
| 息屏LoRa接收处理帧数 | 部分一致 | 【建议】 | example/source/app/main.c:1066-1068,1156-1158 | 用户说明书无需展开；调试大纲可补充息屏下LoRa接收测试。 |
| 弹窗优先级 | 否 | 【严重】 | example/source/app/main.c:482-519；example/source/gui/app/gui_pages.c:293-351,377-408 | 建议删除固定优先级表，改为：设备会根据当前状态、息屏/亮屏和弹窗类型进行优先显示；具体以固件实现为准。 |
| 充电弹窗按键响应 | 是 | 【一致】 | example/source/gui/app/gui_page28.c:315-349；example/source/app/main.c:1849-2135 | 无需修改。 |
| 跌倒报警弹窗 | 是 | 【一致】 | example/source/gui/app/gui_page28.c:178,286-287,315-349 | 无需修改。 |
| LoRa远程/SOS报警弹窗描述 | 是 | 【一致】 | example/source/gui/app/gui_pages.c:358-363；example/source/gui/app/gui_page28.c:178；example/source/mid/alarm_manager.c:1250-1254 | 无需修改。 |
| 说明书遗漏-本机ID弹窗 | 部分一致 | 【建议】 | example/source/gui/app/gui_page4.c:522-530；example/source/gui/app/gui_pages.c:280附近PAGE28_REQ_LOCAL_NODE_ID处理 | 建议在弹窗说明中增加“本机ID提示弹窗”。 |
| 说明书遗漏-传感器寿命到期弹窗 | 部分一致 | 【建议】 | example/source/gui/app/gui_page4.c:467；example/source/gui/app/gui_pages.c:283 | 建议在报警/提示章节补充“传感器寿命到期提示”。 |

### 六、其它

| 检查项 | 是否一致 | 等级 | 源码依据 | 建议 |
|---|---|---|---|---|
| 主页面按键功能 | 是 | 【一致】 | example/source/gui/app/gui_page4.c:23,473-477,522-530,542；example/source/app/main.c:2160-2318附近关机长按逻辑 | 无需修改。 |
| 设置页按键名称 | 部分一致 | 【建议】 | example/source/gui/app/gui_page21.c:49-60；example/source/gui/app/gui_page22.c:49-60；example/source/gui/app/gui_page5.c:132-164 | 建议统一为设备实际丝印名称，例如“左键/右键”或“上键/下键”，不要混用。 |

## 可直接替换进说明书的文字建议

### 主检测页面

原文建议替换：
> 屏幕中间为主体区域，按通道1至通道5顺序从上到下逐行显示。

建议改为：
> 屏幕中间为主体区域，按通道位置分区显示各气体名称、浓度值和单位，最多显示5个检测通道。通道未启用、传感器预热或故障时，屏幕会根据当前状态显示相应提示。

### 弹窗优先级

原文如写固定优先级，建议改为：
> 设备会根据当前工作状态、息屏/亮屏状态以及报警或故障类型进行提示。充电、传感器故障、LoRa故障、远程报警、跌倒报警等提示可能根据当前状态依次显示。

### 传感器故障

建议补充：
> 传感器输出电压过低或过高均可能触发传感器故障提示。ETO传感器处于预热状态时，不作为传感器故障处理。具体故障阈值和确认次数以当前固件版本为准。

### LoRa健康检测

建议补充：
> LoRa健康检测周期、失败确认次数和省电模式切换时序与固件版本有关，送检或维护前应核对当前固件配置。

## CSV文件

完整逐项记录见：`F:\桌面\gastext\55v5\3.19\docs\pit\code_manual_consistency_report.csv`
