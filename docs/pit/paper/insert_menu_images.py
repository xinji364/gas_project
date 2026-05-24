from __future__ import annotations

import csv
import shutil
from datetime import datetime
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt


PAPER_DIR = Path(__file__).resolve().parent
DOCS_DIR = PAPER_DIR.parents[1]

ORDINARY_IMAGES = [
    ("P05_普通菜单_报警信息.png", "图 5-1 普通菜单“报警信息”选中界面"),
    ("P05_普通菜单_报警设置.png", "图 5-2 普通菜单“报警设置”选中界面"),
    ("P05_普通菜单_零点设置.png", "图 5-3 普通菜单“零点设置”选中界面"),
    ("P05_普通菜单_仪表标定.png", "图 5-4 普通菜单“仪表标定”选中界面"),
    ("P05_普通菜单_自检.png", "图 5-5 普通菜单“自检”选中界面"),
    ("P05_普通菜单_信息显示.png", "图 5-6 普通菜单“信息显示”选中界面"),
    ("P05_普通菜单_时间显示.png", "图 5-7 普通菜单“时间显示”选中界面"),
    ("P05_普通菜单_密码管理.png", "图 5-8 普通菜单“密码管理”选中界面"),
    ("P05_普通菜单_恢复出厂.png", "图 5-9 普通菜单“恢复出厂”选中界面"),
    ("P05_普通菜单_其他设置.png", "图 5-10 普通菜单“其他设置”选中界面"),
    ("P05_普通菜单_语音报警.png", "图 5-11 普通菜单“语音报警”选中界面"),
    ("P05_普通菜单_退出.png", "图 5-12 普通菜单“退出”选中界面"),
]

ADVANCED_IMAGES = [
    ("P06_高级菜单_语言设置.png", "图 5-13 高级菜单“语言设置”选中界面"),
    ("P06_高级菜单_通道设置.png", "图 5-14 高级菜单“通道设置”选中界面"),
    ("P06_高级菜单_工作模式.png", "图 5-15 高级菜单“工作模式”选中界面"),
]


def find_target_docx() -> Path:
    candidates = [
        p for p in DOCS_DIR.glob("*.docx")
        if not p.name.startswith("~$")
        and "before" not in p.name.lower()
        and "备份" not in p.name
        and "图片缩小排版" not in p.name
        and "backup_before_insert_menu_images" not in p.name
    ]
    if not candidates:
        raise FileNotFoundError(f"没有找到 Word 文件：{DOCS_DIR}")

    preferred = [p for p in candidates if "已替换图片" in p.name]
    if preferred:
        return max(preferred, key=lambda p: p.stat().st_mtime)
    return max(candidates, key=lambda p: p.stat().st_mtime)


def insert_after(anchor, *elements) -> None:
    ref = anchor._p
    for element in elements:
        ref.addnext(element)
        ref = element


def remove_table_borders(table) -> None:
    tbl_pr = table._tbl.tblPr
    borders = tbl_pr.first_child_found_in("w:tblBorders")
    if borders is None:
        borders = OxmlElement("w:tblBorders")
        tbl_pr.append(borders)
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        tag = "w:" + edge
        element = borders.find(qn(tag))
        if element is None:
            element = OxmlElement(tag)
            borders.append(element)
        element.set(qn("w:val"), "nil")


def set_cell_width(cell, width_cm: float) -> None:
    tc_pr = cell._tc.get_or_add_tcPr()
    tc_w = tc_pr.first_child_found_in("w:tcW")
    if tc_w is None:
        tc_w = OxmlElement("w:tcW")
        tc_pr.append(tc_w)
    tc_w.set(qn("w:w"), str(int(width_cm * 567)))
    tc_w.set(qn("w:type"), "dxa")


def add_center_paragraph(doc: Document, text: str):
    p = doc.add_paragraph(text)
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    for run in p.runs:
        run.font.name = "宋体"
        run._element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
        run.font.size = Pt(10.5)
    return p


def add_intro_paragraph(doc: Document, text: str):
    p = doc.add_paragraph(text)
    p.paragraph_format.first_line_indent = Cm(0.74)
    for run in p.runs:
        run.font.name = "宋体"
        run._element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
        run.font.size = Pt(10.5)
    return p


def add_image_grid(doc: Document, items, width_cm: float = 5.0, columns: int = 3):
    rows = (len(items) + columns - 1) // columns
    table = doc.add_table(rows=rows * 2, cols=columns)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = True
    remove_table_borders(table)

    report_rows = []
    for idx, (filename, caption) in enumerate(items):
        img_row = (idx // columns) * 2
        cap_row = img_row + 1
        col = idx % columns
        image_path = PAPER_DIR / filename
        img_cell = table.cell(img_row, col)
        cap_cell = table.cell(cap_row, col)
        img_cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
        cap_cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
        set_cell_width(img_cell, 5.4)
        set_cell_width(cap_cell, 5.4)

        p_img = img_cell.paragraphs[0]
        p_img.alignment = WD_ALIGN_PARAGRAPH.CENTER
        if image_path.exists():
            p_img.add_run().add_picture(str(image_path), width=Cm(width_cm))
            result = "已插入"
        else:
            p_img.add_run("[缺少图片]")
            result = "缺少图片"

        p_cap = cap_cell.paragraphs[0]
        p_cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
        run = p_cap.add_run(caption)
        run.font.name = "宋体"
        run._element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
        run.font.size = Pt(9)

        report_rows.append({
            "图片文件": filename,
            "图注": caption,
            "排版方式": f"{columns}列",
            "图片宽度": f"{width_cm:.1f} cm",
            "结果": result,
        })

    return table, report_rows


def find_anchor(doc: Document, needle: str):
    for i, p in enumerate(doc.paragraphs):
        if needle in p.text:
            return i, p
    raise ValueError(f"找不到插入位置：{needle}")


def main() -> None:
    docx = find_target_docx()
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    backup = docx.with_name(f"{docx.stem}_backup_before_insert_menu_images_{timestamp}{docx.suffix}")
    output = docx.with_name(f"{docx.stem}_已插入菜单选中图{docx.suffix}")
    report = PAPER_DIR / "insert_menu_images_report.csv"

    shutil.copy2(docx, backup)
    doc = Document(str(docx))

    _, ordinary_anchor = find_anchor(doc, "（1）报警信息——报警记录查看")
    intro1 = add_intro_paragraph(
        doc,
        "普通菜单用于进入报警信息、报警设置、零点设置、仪表标定、自检、信息显示、时间显示、密码管理、恢复出厂、其他设置、语音报警和退出等功能。进入普通菜单后，按上一页或下一页键切换选中项，按确认键进入当前选中功能。"
    )
    grid1, rows1 = add_image_grid(doc, ORDINARY_IMAGES, width_cm=5.0, columns=3)
    insert_after(ordinary_anchor, intro1._p, grid1._tbl)

    _, advanced_anchor = find_anchor(doc, "以下仅说明与普通菜单不同的功能")
    intro2 = add_intro_paragraph(
        doc,
        "高级菜单在普通菜单基础上增加语言设置、通道设置和工作模式等维护项目。进入高级菜单后，按上一页或下一页键切换选中项，按确认键进入相应设置页面。"
    )
    grid2, rows2 = add_image_grid(doc, ADVANCED_IMAGES, width_cm=5.0, columns=3)
    insert_after(advanced_anchor, intro2._p, grid2._tbl)

    doc.save(str(output))

    with report.open("w", encoding="utf-8-sig", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["图片文件", "图注", "排版方式", "图片宽度", "结果"])
        writer.writeheader()
        writer.writerows(rows1 + rows2)

    print(f"WORD={output}")
    print(f"BACKUP={backup}")
    print(f"REPORT={report}")
    print(f"INSERTED={sum(1 for r in rows1 + rows2 if r['结果'] == '已插入')}")
    print("LAYOUT=3列")


if __name__ == "__main__":
    main()
