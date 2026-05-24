from __future__ import annotations

import csv
from datetime import datetime
from pathlib import Path

from docx import Document
from docx.enum.table import WD_CELL_VERTICAL_ALIGNMENT, WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt


PAPER_DIR = Path(__file__).resolve().parent
DOCS_DIR = PAPER_DIR.parents[1]


GROUPS = [
    {
        "anchor": "（1）报警信息——报警记录查看",
        "remove_figs": ["图 9:"],
        "items": [
            ("P05_普通菜单_报警信息.png", "图 5-1 普通菜单“报警信息”选中界面"),
            ("P10_报警信息_记录框左移版.png", "图 5-2 报警记录页面"),
        ],
    },
    {
        "anchor": "（2）报警设置——报警阈值编辑",
        "remove_figs": ["图 10:"],
        "items": [
            ("P05_普通菜单_报警设置.png", "图 5-3 普通菜单“报警设置”选中界面"),
            ("P11_报警设置_氧气低报高报.png", "图 5-4 报警设置页面"),
        ],
    },
    {
        "anchor": "（3）零点设置——传感器零点校准",
        "remove_figs": ["图 11:"],
        "items": [
            ("P05_普通菜单_零点设置.png", "图 5-5 普通菜单“零点设置”选中界面"),
            ("P08_零点设置_氧气零点.png", "图 5-6 零点校准页面"),
        ],
    },
    {
        "anchor": "（4）仪表标定——标准气体标定",
        "remove_figs": ["图 12:"],
        "items": [
            ("P05_普通菜单_仪表标定.png", "图 5-7 普通菜单“仪表标定”选中界面"),
            ("P09_仪表标定_氧气标气.png", "图 5-8 仪表标定页面"),
        ],
    },
    {
        "anchor": "（5）自检——系统自我检测",
        "remove_figs": ["图 13:"],
        "items": [
            ("P05_普通菜单_自检.png", "图 5-9 普通菜单“自检”选中界面"),
            ("P14_自检_声光振动LORA.png", "图 5-10 自检页面"),
        ],
    },
    {
        "anchor": "（6）信息显示——参数总览",
        "remove_figs": ["图 14:"],
        "items": [
            ("P05_普通菜单_信息显示.png", "图 5-11 普通菜单“信息显示”选中界面"),
            ("P11_报警设置_通道列表.png", "图 5-12 信息显示页面"),
        ],
    },
    {
        "anchor": "（7）时间设置——时间校准",
        "remove_figs": ["图 15:"],
        "items": [
            ("P05_普通菜单_时间显示.png", "图 5-13 普通菜单“时间显示”选中界面"),
            ("P15_时间显示_时间设置.png", "图 5-14 时间设置页面"),
        ],
    },
    {
        "anchor": "（8）密码管理——修改密码",
        "remove_figs": ["图 16:"],
        "items": [
            ("P05_普通菜单_密码管理.png", "图 5-15 普通菜单“密码管理”选中界面"),
            ("P13_密码管理_密码修改.png", "图 5-16 密码修改页面"),
        ],
    },
    {
        "anchor": "（9）其他设置——子菜单",
        "remove_figs": ["图 17:", "图 18:", "图 19:"],
        "items": [
            ("P05_普通菜单_其他设置.png", "图 5-17 普通菜单“其他设置”选中界面"),
            ("P18_其他设置_背光和跌倒报警.png", "图 5-18 其他设置页面"),
            ("P18_背光设置_常亮15s30s.png", "图 5-19 背光设置页面"),
            ("P21_跌倒报警_已开启.png", "图 5-20 跌倒报警设置页面"),
        ],
    },
    {
        "anchor": "（10）语音报警——语音提示开关",
        "remove_figs": ["图 20:"],
        "items": [
            ("P05_普通菜单_语音报警.png", "图 5-21 普通菜单“语音报警”选中界面"),
            ("P20_语音报警_已开启.png", "图 5-22 语音报警设置页面"),
        ],
    },
    {
        "anchor": "（11）退出——返回主检测页面",
        "remove_figs": [],
        "items": [
            ("P05_普通菜单_退出.png", "图 5-23 普通菜单“退出”选中界面"),
        ],
    },
    {
        "anchor": "（2）语言设置——中英文界面切换",
        "remove_figs": ["图 23:"],
        "items": [
            ("P06_高级菜单_语言设置.png", "图 5-24 高级菜单“语言设置”选中界面"),
            ("P19_语言设置_中文英文.png", "图 5-25 语言设置页面"),
        ],
    },
    {
        "anchor": "（4）通道设置——配置各通道参数",
        "remove_figs": ["图 24:"],
        "items": [
            ("P06_高级菜单_通道设置.png", "图 5-26 高级菜单“通道设置”选中界面"),
            ("P16_通道设置_气体名称单位小数点.png", "图 5-27 通道设置页面"),
        ],
    },
    {
        "anchor": "（5）工作模式——核心参数设置",
        "remove_figs": ["图 25:"],
        "items": [
            ("P06_高级菜单_工作模式.png", "图 5-28 高级菜单“工作模式”选中界面"),
            ("P16_通道设置_工作模式氧气.png", "图 5-29 工作模式页面"),
        ],
    },
    {
        "anchor": "5.6.4 恢复出厂设置",
        "remove_figs": ["图 26:"],
        "items": [
            ("P05_普通菜单_恢复出厂.png", "图 5-30 普通菜单“恢复出厂”选中界面"),
            ("P17_恢复出厂_是否恢复.png", "图 5-31 恢复出厂确认页面"),
        ],
    },
]


def find_clean_base() -> Path:
    backups = sorted(
        [
            p for p in DOCS_DIR.glob("*backup_before_insert_menu_images_*.docx")
            if "菜单图" not in p.name
            and "逐项" not in p.name
            and "紧凑" not in p.name
        ],
        key=lambda p: p.stat().st_mtime,
        reverse=True,
    )
    if backups:
        return backups[0]
    preferred = sorted(DOCS_DIR.glob("*已替换图片.docx"), key=lambda p: p.stat().st_mtime, reverse=True)
    if preferred:
        return preferred[0]
    raise FileNotFoundError("找不到可用的原始说明书 Word")


def has_picture(paragraph) -> bool:
    return bool(paragraph._p.xpath(".//w:drawing|.//w:pict"))


def remove_paragraph(paragraph) -> None:
    element = paragraph._element
    parent = element.getparent()
    if parent is not None:
        parent.remove(element)


def remove_original_figures(doc: Document, prefixes: set[str]) -> list[str]:
    removed = []
    for p in list(doc.paragraphs):
        text = p.text.strip()
        if not any(text.startswith(prefix) for prefix in prefixes):
            continue
        # Remove picture paragraphs immediately above the caption.
        prev_el = p._element.getprevious()
        while prev_el is not None and prev_el.tag == qn("w:p"):
            has_pic = bool(prev_el.xpath(".//w:drawing|.//w:pict"))
            txt = "".join(prev_el.xpath(".//w:t/text()")).strip()
            if not has_pic and txt != "":
                break
            cur = prev_el
            prev_el = prev_el.getprevious()
            parent = cur.getparent()
            if parent is not None:
                parent.remove(cur)
        removed.append(text)
        remove_paragraph(p)
    return removed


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


def add_grid(doc: Document, items, width_cm=5.0, cols=3):
    rows = (len(items) + cols - 1) // cols
    table = doc.add_table(rows=rows * 2, cols=cols)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    table.autofit = True
    set_no_borders(table)
    report = []

    for idx, (filename, caption) in enumerate(items):
        r = (idx // cols) * 2
        c = idx % cols
        img_cell = table.cell(r, c)
        cap_cell = table.cell(r + 1, c)
        img_cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
        cap_cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
        img_p = img_cell.paragraphs[0]
        img_p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        img = PAPER_DIR / filename
        if img.exists():
            img_p.add_run().add_picture(str(img), width=Cm(width_cm))
            result = "已插入"
        else:
            run = img_p.add_run("[缺少图片]")
            style_run(run, 10.5)
            result = "缺少图片"
        cap_p = cap_cell.paragraphs[0]
        cap_p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        run = cap_p.add_run(caption)
        style_run(run, 8.5)
        report.append((filename, caption, result))

    return table, report


def insert_after(anchor, *elements) -> None:
    ref = anchor._p
    for element in elements:
        ref.addnext(element)
        ref = element


def find_anchor(doc: Document, text: str):
    for p in doc.paragraphs:
        if text in p.text:
            return p
    return None


def main() -> None:
    base = find_clean_base()
    doc = Document(str(base))
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    output = DOCS_DIR / f"{base.stem}_菜单图片三列紧凑排版_{timestamp}.docx"
    report_path = PAPER_DIR / "insert_menu_images_compact_report.csv"

    prefixes = {prefix for group in GROUPS for prefix in group["remove_figs"]}
    removed_figs = remove_original_figures(doc, prefixes)

    rows = []
    for group in GROUPS:
        anchor = find_anchor(doc, group["anchor"])
        if anchor is None:
            rows.append({
                "对应小项": group["anchor"],
                "图片文件": "",
                "图注": "",
                "排版方式": "未找到锚点",
                "结果": "未插入",
            })
            continue
        table, result_rows = add_grid(doc, group["items"], width_cm=5.0, cols=3)
        insert_after(anchor, table._tbl)
        for filename, caption, result in result_rows:
            rows.append({
                "对应小项": group["anchor"],
                "图片文件": filename,
                "图注": caption,
                "排版方式": "3列紧凑排版",
                "结果": result,
            })

    doc.save(str(output))

    with report_path.open("w", encoding="utf-8-sig", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["对应小项", "图片文件", "图注", "排版方式", "结果"])
        writer.writeheader()
        writer.writerows(rows)

    print(f"BASE={base}")
    print(f"WORD={output}")
    print(f"REPORT={report_path}")
    print(f"REMOVED_ORIGINAL_FIGURES={len(removed_figs)}")
    print(f"INSERTED={sum(1 for r in rows if r['结果'] == '已插入')}")


if __name__ == "__main__":
    main()
