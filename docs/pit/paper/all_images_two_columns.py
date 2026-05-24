from __future__ import annotations

from pathlib import Path

from docx import Document
from docx.enum.table import WD_CELL_VERTICAL_ALIGNMENT, WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt


ROOT = Path(__file__).resolve().parents[3]
PAPER = ROOT / "docs" / "pit" / "paper"
TARGET = next((ROOT / "docs").glob("*164029.docx"))


GROUPS = [
    {
        "first_caption": "图 1:",
        "items": [("P04_主检测页_气体浓度.png", "图 1: 主检测页面")],
    },
    {
        "first_caption": "图 2:",
        "items": [
            ("P01_欢迎页_软件版本.png", "图 2: 品牌页面"),
            ("P14_自检_声光振动LORA.png", "图 3: 自检页面"),
            ("P11_报警设置_通道列表.png", "图 4: 信息显示页面"),
            ("P02_预热页_设备预热中57.png", "图 5: 预热页面"),
        ],
    },
    {
        "first_caption": "图 6:",
        "items": [("P03_关机提示_设备关机中.png", "图 6: 关机页面")],
    },
    {
        "first_caption": "图 7:",
        "items": [
            ("P12_输入密码_1000.png", "图 7: 密码验证页面"),
            ("P06_高级菜单_第2页.png", "图 8: 普通菜单页面"),
        ],
    },
    {
        "first_caption": "图 21:",
        "items": [
            ("P06_高级菜单_第1页.png", "图 21: 高级菜单页面"),
            ("P10_报警信息_清除确认.png", "图 22: 清除报警确认页面"),
        ],
    },
    {
        "first_caption": "图 27:",
        "items": [
            ("P28_弹窗_传感器故障.png", "图 27: 传感器故障弹窗"),
            ("P22_充电提示_充电中.png", "图 28: 充电弹窗"),
            ("P28_弹窗_跌倒报警.png", "图 29: 跌倒报警弹窗"),
        ],
    },
]


def remove_paragraph(paragraph) -> None:
    element = paragraph._element
    parent = element.getparent()
    if parent is not None:
        parent.remove(element)


def has_picture(paragraph) -> bool:
    return bool(paragraph._p.xpath(".//w:drawing|.//w:pict"))


def find_caption(doc: Document, prefix: str):
    alt = prefix.replace(":", "：")
    for paragraph in doc.paragraphs:
        text = paragraph.text.strip()
        if text.startswith(prefix) or text.startswith(alt):
            return paragraph
    return None


def previous_text_anchor(doc: Document, caption):
    prev = caption._element.getprevious()
    # Skip the picture paragraph directly above the caption and any blank lines.
    while prev is not None:
        if prev.tag != qn("w:p"):
            prev = prev.getprevious()
            continue
        txt = "".join(prev.xpath(".//w:t/text()")).strip()
        pic = bool(prev.xpath(".//w:drawing|.//w:pict"))
        if pic or txt == "":
            prev = prev.getprevious()
            continue
        for paragraph in doc.paragraphs:
            if paragraph._element is prev:
                return paragraph
        return None
    return None


def set_no_borders(table) -> None:
    tbl_pr = table._tbl.tblPr
    borders = tbl_pr.first_child_found_in("w:tblBorders")
    if borders is None:
        borders = OxmlElement("w:tblBorders")
        tbl_pr.append(borders)
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        item = borders.find(qn("w:" + edge))
        if item is None:
            item = OxmlElement("w:" + edge)
            borders.append(item)
        item.set(qn("w:val"), "nil")


def style_run(run, size: float) -> None:
    run.font.name = "宋体"
    run._element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
    run.font.size = Pt(size)


def make_two_col_table(doc: Document, items):
    cols = 2
    rows = (len(items) + 1) // 2
    table = doc.add_table(rows=rows * 2, cols=cols)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = True
    set_no_borders(table)

    for index, (filename, caption) in enumerate(items):
        row = (index // cols) * 2
        col = index % cols
        img_cell = table.cell(row, col)
        cap_cell = table.cell(row + 1, col)
        img_cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
        cap_cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER

        img_p = img_cell.paragraphs[0]
        img_p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        image_path = PAPER / filename
        if image_path.exists():
            img_p.add_run().add_picture(str(image_path), width=Cm(6.8))
        else:
            run = img_p.add_run("[缺少图片]")
            style_run(run, 10.5)

        cap_p = cap_cell.paragraphs[0]
        cap_p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        run = cap_p.add_run(caption)
        style_run(run, 9)

    return table


def insert_after(anchor, table) -> None:
    anchor._p.addnext(table._tbl)


def remove_original_picture_and_caption(doc: Document, prefix: str) -> bool:
    caption = find_caption(doc, prefix)
    if caption is None:
        return False
    prev = caption._element.getprevious()
    while prev is not None and prev.tag == qn("w:p"):
        # Remove blank paragraph or picture immediately above caption.
        txt = "".join(prev.xpath(".//w:t/text()")).strip()
        pic = bool(prev.xpath(".//w:drawing|.//w:pict"))
        if not pic and txt != "":
            break
        cur = prev
        prev = prev.getprevious()
        parent = cur.getparent()
        if parent is not None:
            parent.remove(cur)
    remove_paragraph(caption)
    return True


def main() -> None:
    doc = Document(str(TARGET))
    changed = []

    for group in GROUPS:
        first = group["first_caption"]
        caption = find_caption(doc, first)
        if caption is None:
            changed.append((first, "未找到"))
            continue
        anchor = previous_text_anchor(doc, caption)
        if anchor is None:
            changed.append((first, "未找到锚点"))
            continue
        table = make_two_col_table(doc, group["items"])
        insert_after(anchor, table)
        removed = 0
        for _filename, caption_text in group["items"]:
            prefix = caption_text.split(":")[0] + ":"
            if remove_original_picture_and_caption(doc, prefix):
                removed += 1
        changed.append((first, f"已改为两列，移除{removed}张原图"))

    doc.save(str(TARGET))
    for row in changed:
        print(row[0], row[1])
    print("WORD=" + str(TARGET))


if __name__ == "__main__":
    main()
