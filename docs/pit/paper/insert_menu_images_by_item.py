from __future__ import annotations

import csv
from datetime import datetime
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.shared import Cm, Pt


PAPER_DIR = Path(__file__).resolve().parent
DOCS_DIR = PAPER_DIR.parents[1]


INSERT_ITEMS = [
    ("（1）报警信息——报警记录查看", "P05_普通菜单_报警信息.png", "图 5-1 普通菜单“报警信息”选中界面"),
    ("（2）报警设置——报警阈值编辑", "P05_普通菜单_报警设置.png", "图 5-2 普通菜单“报警设置”选中界面"),
    ("（3）零点设置——传感器零点校准", "P05_普通菜单_零点设置.png", "图 5-3 普通菜单“零点设置”选中界面"),
    ("（4）仪表标定——标准气体标定", "P05_普通菜单_仪表标定.png", "图 5-4 普通菜单“仪表标定”选中界面"),
    ("（5）自检——系统自我检测", "P05_普通菜单_自检.png", "图 5-5 普通菜单“自检”选中界面"),
    ("（6）信息显示——参数总览", "P05_普通菜单_信息显示.png", "图 5-6 普通菜单“信息显示”选中界面"),
    ("（7）时间设置——时间校准", "P05_普通菜单_时间显示.png", "图 5-7 普通菜单“时间显示”选中界面"),
    ("（8）密码管理——修改密码", "P05_普通菜单_密码管理.png", "图 5-8 普通菜单“密码管理”选中界面"),
    ("5.6.4 恢复出厂设置", "P05_普通菜单_恢复出厂.png", "图 5-9 普通菜单“恢复出厂”选中界面"),
    ("（9）其他设置——子菜单", "P05_普通菜单_其他设置.png", "图 5-10 普通菜单“其他设置”选中界面"),
    ("（10）语音报警——语音提示开关", "P05_普通菜单_语音报警.png", "图 5-11 普通菜单“语音报警”选中界面"),
    ("（11）退出——返回主检测页面", "P05_普通菜单_退出.png", "图 5-12 普通菜单“退出”选中界面"),
    ("（2）语言设置——中英文界面切换", "P06_高级菜单_语言设置.png", "图 5-13 高级菜单“语言设置”选中界面"),
    ("（4）通道设置——配置各通道参数", "P06_高级菜单_通道设置.png", "图 5-14 高级菜单“通道设置”选中界面"),
    ("（5）工作模式——核心参数设置", "P06_高级菜单_工作模式.png", "图 5-15 高级菜单“工作模式”选中界面"),
]


def find_base_docx() -> Path:
    backups = sorted(DOCS_DIR.glob("*backup_before_insert_menu_images_*.docx"), key=lambda p: p.stat().st_mtime, reverse=True)
    if backups:
        return backups[0]
    preferred = sorted(DOCS_DIR.glob("*已替换图片.docx"), key=lambda p: p.stat().st_mtime, reverse=True)
    if preferred:
        return preferred[0]
    candidates = [
        p for p in DOCS_DIR.glob("*.docx")
        if not p.name.startswith("~$")
        and "before" not in p.name.lower()
        and "备份" not in p.name
        and "已插入菜单选中图" not in p.name
        and "菜单图逐项插入" not in p.name
    ]
    if not candidates:
        raise FileNotFoundError(f"没有找到 Word 文件：{DOCS_DIR}")
    return max(candidates, key=lambda p: p.stat().st_mtime)


def insert_after(anchor, *elements) -> None:
    ref = anchor._p
    for element in elements:
        ref.addnext(element)
        ref = element


def style_run(run, size=10.5) -> None:
    run.font.name = "宋体"
    run._element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
    run.font.size = Pt(size)


def make_text_paragraph(doc: Document, text: str):
    p = doc.add_paragraph()
    p.paragraph_format.first_line_indent = Cm(0.74)
    run = p.add_run(text)
    style_run(run, 10.5)
    return p


def make_picture_paragraph(doc: Document, image_path: Path, width_cm: float):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    if image_path.exists():
        p.add_run().add_picture(str(image_path), width=Cm(width_cm))
    else:
        run = p.add_run("[缺少图片]")
        style_run(run, 10.5)
    return p


def make_caption_paragraph(doc: Document, caption: str):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run(caption)
    style_run(run, 9)
    return p


def find_anchor(doc: Document, anchor_text: str):
    for p in doc.paragraphs:
        if anchor_text in p.text:
            return p
    return None


def main() -> None:
    base = find_base_docx()
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    output = DOCS_DIR / f"{base.stem}_菜单图逐项插入_{timestamp}.docx"
    report = PAPER_DIR / "insert_menu_images_by_item_report.csv"

    doc = Document(str(base))
    report_rows = []

    for anchor_text, filename, caption in INSERT_ITEMS:
        anchor = find_anchor(doc, anchor_text)
        image_path = PAPER_DIR / filename
        if anchor is None:
            report_rows.append({
                "对应小项": anchor_text,
                "图片文件": filename,
                "图注": caption,
                "插入位置": "未找到",
                "结果": "未插入",
            })
            continue

        explain = make_text_paragraph(doc, f"在菜单中选中该项后，按确认键可进入对应功能页面。")
        pic = make_picture_paragraph(doc, image_path, 7.0)
        cap = make_caption_paragraph(doc, caption)
        insert_after(anchor, explain._p, pic._p, cap._p)
        report_rows.append({
            "对应小项": anchor_text,
            "图片文件": filename,
            "图注": caption,
            "插入位置": "对应小项标题后",
            "结果": "已插入" if image_path.exists() else "图片缺失",
        })

    doc.save(str(output))
    with report.open("w", encoding="utf-8-sig", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["对应小项", "图片文件", "图注", "插入位置", "结果"])
        writer.writeheader()
        writer.writerows(report_rows)

    print(f"BASE={base}")
    print(f"WORD={output}")
    print(f"REPORT={report}")
    print(f"INSERTED={sum(1 for r in report_rows if r['结果'] == '已插入')}")
    print(f"MISSING={sum(1 for r in report_rows if r['结果'] != '已插入')}")


if __name__ == "__main__":
    main()
