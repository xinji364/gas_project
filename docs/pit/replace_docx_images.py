# -*- coding: utf-8 -*-
from __future__ import annotations

import csv
import shutil
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.shared import Cm


ROOT = Path(__file__).resolve().parent
DOCS_DIR = ROOT.parent
IMG_DIR = ROOT / "paper"

LINE_CHARS = set("┌┐└┘│─├┤┬┴┼")


def find_latest_docx() -> Path:
    files = [
        p for p in DOCS_DIR.rglob("*.docx")
        if not p.name.startswith("~$")
        and "before_replace" not in p.name
        and "已替换图片" not in p.name
    ]
    if not files:
        raise FileNotFoundError("没有找到可处理的 Word 文件")
    files.sort(key=lambda p: p.stat().st_mtime, reverse=True)
    return files[0]


def paragraph_has_line_art(text: str) -> bool:
    stripped = text.strip()
    if not stripped:
        return False
    return any(ch in stripped for ch in LINE_CHARS)


def remove_paragraph(paragraph) -> None:
    element = paragraph._element
    parent = element.getparent()
    if parent is not None:
        parent.remove(element)


def paragraph_index(doc: Document, target) -> int:
    for idx, para in enumerate(doc.paragraphs):
        if para._element is target._element:
            return idx
    return -1


def remove_line_art_before_caption(doc: Document, caption_para) -> int:
    removed = 0
    idx = paragraph_index(doc, caption_para)
    if idx <= 0:
        return removed

    # Skip empty spacer paragraphs immediately above the caption only when a
    # line-art block is found before them.
    scan = idx - 1
    empties = []
    while scan >= 0 and not doc.paragraphs[scan].text.strip():
        empties.append(doc.paragraphs[scan])
        scan -= 1

    if scan < 0 or not paragraph_has_line_art(doc.paragraphs[scan].text):
        return removed

    to_remove = []
    while scan >= 0:
        text = doc.paragraphs[scan].text
        if paragraph_has_line_art(text) or (not text.strip() and to_remove):
            to_remove.append(doc.paragraphs[scan])
            scan -= 1
            continue
        break

    to_remove.extend(empties)
    for para in to_remove:
        remove_paragraph(para)
        removed += 1
    return removed


def find_image(*names: str) -> Path | None:
    for name in names:
        path = IMG_DIR / name
        if path.exists():
            return path
    return None


def find_image_contains(keyword: str) -> Path | None:
    matches = sorted(IMG_DIR.glob(f"*{keyword}*.png"))
    return matches[0] if matches else None


def insert_picture_before(caption_para, img_path: Path) -> None:
    pic_para = caption_para.insert_paragraph_before("")
    pic_para.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = pic_para.add_run()
    run.add_picture(str(img_path), width=Cm(12.5))


def build_mapping() -> dict[int, tuple[str, Path | None]]:
    return {
        1: ("图 1: 主检测页面", find_image("P04_主检测页_气体浓度.png")),
        2: ("图 2: 品牌页面", find_image("P01_欢迎页_软件版本.png", "P01_欢迎页_软件版本_第2张.png")),
        3: ("图 3: 自检页面", find_image("P14_自检_声光振动LORA.png")),
        4: ("图 4: 信息显示页面", find_image("P11_报警设置_通道列表.png")),
        5: ("图 5: 预热页面", find_image("P02_预热页_设备预热中57.png")),
        6: ("图 6: 关机页面", find_image("P03_关机提示_设备关机中.png")),
        7: ("图 7: 密码验证页面", find_image("P12_输入密码_1000.png")),
        8: ("图 8: 普通菜单页面", find_image("P06_高级菜单_第2页.png")),
        9: ("图 9: 报警记录页面", find_image("P10_报警信息_记录框左移版.png", "P10_报警信息_传感器故障记录.png")),
        10: ("图 10: 报警设置页面", find_image("P11_报警设置_氧气低报高报.png", "P11_报警设置_通道列表.png")),
        11: ("图 11: 零点校准页面", find_image("P08_零点设置_氧气零点.png")),
        12: ("图 12: 仪表标定页面", find_image("P09_仪表标定_氧气标气.png")),
        13: ("图 13: 自检页面", find_image("P14_自检_声光振动LORA.png")),
        14: ("图 14: 信息显示页面", find_image("P11_报警设置_通道列表.png")),
        15: ("图 15: 时间设置页面", find_image("P15_时间显示_时间设置.png")),
        16: ("图 16: 密码修改页面", find_image("P13_密码管理_密码修改.png")),
        17: ("图 17: 其他设置页面", find_image("P18_其他设置_背光和跌倒报警.png")),
        18: ("图 18: 背光设置页面", find_image("P18_背光设置_常亮15s30s.png")),
        19: ("图 19: 跌倒报警设置页面", find_image("P21_跌倒报警_已开启.png", "P21_跌倒报警_已关闭.png")),
        20: ("图 20: 语音报警设置页面", find_image("P20_语音报警_已开启.png", "P20_语音报警_已关闭.png")),
        21: ("图 21: 高级菜单页面", find_image("P06_高级菜单_第1页.png", "P06_高级菜单_第2页_贴近实拍版.png", "P06_高级菜单_第2页.png")),
        22: ("图 22: 清除报警确认页面", find_image("P10_报警信息_清除确认.png")),
        23: ("图 23: 语言设置页面", find_image("P19_语言设置_中文英文.png")),
        24: ("图 24: 通道设置页面", find_image("P16_通道设置_气体名称单位小数点.png")),
        25: ("图 25: 工作模式页面", find_image("P16_通道设置_工作模式氧气.png")),
        26: ("图 26: 恢复出厂确认页面", find_image("P17_恢复出厂_是否恢复.png")),
        27: ("图 27: 传感器故障弹窗", find_image("P28_弹窗_传感器故障.png")),
        28: ("图 28: 充电弹窗", find_image("P22_充电提示_充电中.png", "P22_充电提示_已充满.png")),
        29: ("图 29: 跌倒报警弹窗", find_image("P28_弹窗_跌倒报警.png")),
    }


def main() -> None:
    docx_path = find_latest_docx()
    backup_path = docx_path.with_name(f"{docx_path.stem}_before_replace_images.docx")
    out_path = docx_path.with_name(f"{docx_path.stem}_已替换图片.docx")
    report_path = ROOT / "replace_image_report.csv"

    shutil.copy2(docx_path, backup_path)

    doc = Document(str(docx_path))
    mapping = build_mapping()
    rows = []
    success = 0
    missing = 0

    captions = {para.text.strip(): para for para in doc.paragraphs if para.text.strip().startswith("图 ")}

    for fig_no in range(1, 30):
        caption, img_path = mapping[fig_no]
        para = captions.get(caption)
        if para is None:
            rows.append([fig_no, caption, "", "失败", "未找到对应图题"])
            continue
        if img_path is None or not img_path.exists():
            missing += 1
            rows.append([fig_no, caption, "", "缺少图片，未替换", "未找到严格对应 PNG，保留原线框图"])
            continue
        removed = remove_line_art_before_caption(doc, para)
        insert_picture_before(para, img_path)
        success += 1
        rows.append([fig_no, caption, img_path.name, "成功", f"已删除图题前线框图段落 {removed} 个并插入图片"])

    doc.save(str(out_path))

    # Reopen for a lightweight sanity check.
    check = Document(str(out_path))
    check_captions = {p.text.strip() for p in check.paragraphs if p.text.strip().startswith("图 ")}
    for fig_no, (caption, _) in mapping.items():
        if caption not in check_captions:
            rows.append([fig_no, caption, "", "检查警告", "替换后未找到图题"])

    with report_path.open("w", newline="", encoding="utf-8-sig") as f:
        writer = csv.writer(f)
        writer.writerow(["图号", "图题", "使用图片文件名", "替换结果", "说明"])
        writer.writerows(rows)

    print(f"source={docx_path}")
    print(f"backup={backup_path}")
    print(f"output={out_path}")
    print(f"success={success}")
    print(f"missing={missing}")
    print(f"report={report_path}")


if __name__ == "__main__":
    main()
