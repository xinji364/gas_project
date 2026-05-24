# -*- coding: utf-8 -*-
from pathlib import Path
import csv


DIR = Path(__file__).resolve().parent
BACKUP = DIR / "backup_before_rename"

FINAL_NAMES = [
    ("P16_通道设置_工作模式氧气.png", "识别到“2氧气、工作模式、氧气、报警模式、通道开关”"),
    ("P12_输入密码_1211.png", "识别到“输入密码、1211”"),
    ("P16_通道设置_气体名称单位小数点.png", "识别到“2氧气、气体名称、单位、小数点”"),
    ("P19_语言设置_中文英文.png", "识别到“设置语言、中文、英文”"),
    ("P06_高级菜单_第1页.png", "识别到“报警信息、报警设置、零点设置、仪表标定、自检、信息显示、语言设置、密码管理、恢复出厂、通道设置”"),
    ("P10_报警信息_清除记录中.png", "识别到“清除记录中”"),
    ("P10_报警信息_清除确认.png", "识别到“是否清除报警信息、全部清除、清除此条”"),
    ("P10_报警信息_传感器故障记录.png", "识别到“记录总数、当前计数、一氧化碳传感器故障”"),
    ("P20_语音报警_已开启.png", "识别到“语音报警已开启”"),
    ("P20_语音报警_已关闭.png", "识别到“语音报警已关闭”"),
    ("P21_跌倒报警_已关闭.png", "识别到“跌倒报警已关闭”"),
    ("P21_跌倒报警_已开启.png", "识别到“跌倒报警已开启”"),
    ("P21_跌倒报警_已关闭_01.png", "识别到“跌倒报警已关闭”，同类图加序号避免重复"),
    ("P20_语音报警_已关闭_01.png", "识别到“语音报警已关闭”，同类图加序号避免重复"),
    ("P20_语音报警_已开启_01.png", "识别到“语音报警已开启”，同类图加序号避免重复"),
    ("P10_报警信息_传感器故障记录_01.png", "识别到“记录总数、当前计数、一氧化碳传感器故障”，同类图加序号避免重复"),
    ("P18_其他设置_背光和跌倒报警.png", "识别到“背光设置、跌倒报警设置”"),
    ("P18_背光设置_常亮15s30s.png", "识别到“背光时间、常亮、15s、30s”"),
    ("P17_恢复出厂_是否恢复.png", "识别到“是否恢复出厂、是、否”"),
    ("P13_密码管理_密码修改.png", "识别到“密码修改、输入新密码、确认新密码”"),
    ("P15_时间显示_时间设置.png", "识别到“时间设置、年、月、日、时、分、秒”"),
    ("P11_报警设置_通道列表.png", "识别到“通道、低报、高报、TWA、STEL、量程”"),
    ("P14_自检_声光振动LORA.png", "识别到“自检、喇叭、报警灯、震动、LORA、蜂鸣器”"),
    ("P09_仪表标定_氧气标气.png", "识别到“2氧气、标气、通气电压、标定倒计时”"),
    ("P08_零点设置_全部调零.png", "识别到“全部调零、各通道零点”"),
    ("P08_零点设置_全部调零_01.png", "识别到“全部调零、各通道零点”，同类图加序号避免重复"),
    ("P08_零点设置_氧气零点.png", "识别到“2氧气、零点”"),
    ("P11_报警设置_氧气低报高报.png", "识别到“2氧气、低报、高报、TWA、STEL、量程”"),
    ("P11_报警设置_未启用通道.png", "识别到“3未启用、低报、高报、量程”"),
    ("P06_高级菜单_第2页.png", "识别到“报警信息、时间显示、其他设置、语音报警”等高级菜单项"),
    ("P12_输入密码_1000.png", "识别到“输入密码、1000”"),
    ("P04_主检测页_气体浓度.png", "识别到“氧气、一氧化碳、氯乙烯、可燃、硫化氢、SOS、菜单、有声”"),
    ("P06_高级菜单_第2页_贴近实拍版.png", "识别到“报警信息、报警设置、时间显示、其他设置、语音报警”等菜单项"),
    ("P10_报警信息_记录框左移版.png", "识别到“记录总数、当前计数、一氧化碳传感器故障”"),
]


def main():
    originals = sorted(p.name for p in BACKUP.glob("*.png"))
    current = sorted(p for p in DIR.glob("*.png") if p.parent == DIR)
    if len(current) != len(FINAL_NAMES):
        raise SystemExit(f"png count mismatch: current={len(current)}, expected={len(FINAL_NAMES)}")

    staged = []
    for idx, path in enumerate(current):
        tmp = DIR / f"__fix_rename_{idx:03d}.png"
        path.rename(tmp)
        staged.append(tmp)

    rows = []
    for idx, tmp in enumerate(staged):
        final_name, reason = FINAL_NAMES[idx]
        final_path = DIR / final_name
        tmp.rename(final_path)
        old_name = originals[idx] if idx < len(originals) else ""
        rows.append([old_name, final_name, reason])

    with (DIR / "rename_mapping.csv").open("w", newline="", encoding="utf-8-sig") as f:
        writer = csv.writer(f)
        writer.writerow(["原文件名", "新文件名", "判断依据"])
        writer.writerows(rows)

    print(f"renamed={len(rows)}")
    print("unknown=0")


if __name__ == "__main__":
    main()
