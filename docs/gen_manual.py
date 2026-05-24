# -*- coding: utf-8 -*-
from docx import Document
from docx.shared import Pt, Cm, Emu
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

doc = Document()

# ===== 页面设置（匹配模板）=====
for section in doc.sections:
    section.top_margin = Emu(845820)
    section.bottom_margin = Emu(647700)
    section.left_margin = Emu(845820)
    section.right_margin = Emu(845820)
    section.page_width = Emu(7560310)
    section.page_height = Emu(10692130)

def make_run(para, text, size_hp=28, bold=True, color=None, east_asia="黑体"):
    run = para.add_run(text)
    run.font.size = Pt(size_hp / 2)
    run.font.bold = bold
    run.font.name = "Times New Roman"
    r = run._element
    rPr = r.find(qn("w:rPr"))
    if rPr is None:
        rPr = OxmlElement("w:rPr")
        r.insert(0, rPr)
    rFonts = rPr.find(qn("w:rFonts"))
    if rFonts is None:
        rFonts = OxmlElement("w:rFonts")
        rPr.insert(0, rFonts)
    rFonts.set(qn("w:eastAsia"), east_asia)
    rFonts.set(qn("w:ascii"), "Times New Roman")
    rFonts.set(qn("w:hAnsi"), "Times New Roman")
    if color:
        c = OxmlElement("w:color")
        c.set(qn("w:val"), color)
        rPr.append(c)
    return run

def set_pPr(para, align=None, before=0, after=0, line=360, firstLine=None):
    pPr = para._element.find(qn("w:pPr"))
    if pPr is None:
        pPr = OxmlElement("w:pPr")
        para._element.insert(0, pPr)
    if align:
        jc = pPr.find(qn("w:jc"))
        if jc is None:
            jc = OxmlElement("w:jc")
            pPr.append(jc)
        jc.set(qn("w:val"), align)
    spacing = pPr.find(qn("w:spacing"))
    if spacing is None:
        spacing = OxmlElement("w:spacing")
        pPr.append(spacing)
    spacing.set(qn("w:before"), str(before))
    spacing.set(qn("w:after"), str(after))
    spacing.set(qn("w:line"), str(line))
    spacing.set(qn("w:lineRule"), "exact")
    if firstLine is not None:
        ind = pPr.find(qn("w:ind"))
        if ind is None:
            ind = OxmlElement("w:ind")
            pPr.append(ind)
        ind.set(qn("w:firstLine"), str(firstLine))

def add_para(text, align=None, size_hp=28, bold=False, before=0, after=0, line=360, firstLine=None, east_asia="黑体"):
    p = doc.add_paragraph()
    set_pPr(p, align, before, after, line, firstLine)
    make_run(p, text, size_hp, bold, east_asia=east_asia)
    return p

def format_table(table):
    """Post-process table to match template format"""
    tbl = table._tbl
    tblPr = tbl.find(qn("w:tblPr"))
    if tblPr is None:
        tblPr = OxmlElement("w:tblPr")
        tbl.insert(0, tblPr)
    # Table width: 50% of page
    tblW = tblPr.find(qn("w:tblW"))
    if tblW is None:
        tblW = OxmlElement("w:tblW")
        tblPr.append(tblW)
    tblW.set(qn("w:type"), "pct")
    tblW.set(qn("w:w"), "5000")
    # Table centered
    jc = tblPr.find(qn("w:jc"))
    if jc is None:
        jc = OxmlElement("w:jc")
        tblPr.append(jc)
    jc.set(qn("w:val"), "center")
    # Autofit layout
    layout = tblPr.find(qn("w:tblLayout"))
    if layout is None:
        layout = OxmlElement("w:tblLayout")
        tblPr.append(layout)
    layout.set(qn("w:type"), "autofit")
    # Mark first row as header, add cell spacing
    for r_idx, tr in enumerate(tbl.findall(qn("w:tr"))):
        if r_idx == 0:
            trPr = tr.find(qn("w:trPr"))
            if trPr is None:
                trPr = OxmlElement("w:trPr")
                tr.insert(0, trPr)
            header_el = trPr.find(qn("w:tblHeader"))
            if header_el is None:
                header_el = OxmlElement("w:tblHeader")
                trPr.append(header_el)
            header_el.set(qn("w:val"), "true")
        # Add line=320 spacing and vAlign=center to cell paragraphs
        for tc in tr.findall(qn("w:tc")):
            if r_idx > 0:
                tcPr = tc.find(qn("w:tcPr"))
                if tcPr is None:
                    tcPr = OxmlElement("w:tcPr")
                    tc.insert(0, tcPr)
                vAlign = tcPr.find(qn("w:vAlign"))
                if vAlign is None:
                    vAlign = OxmlElement("w:vAlign")
                    tcPr.append(vAlign)
                vAlign.set(qn("w:val"), "center")
            for p in tc.findall(qn("w:p")):
                pPr = p.find(qn("w:pPr"))
                if pPr is None:
                    pPr = OxmlElement("w:pPr")
                    p.insert(0, pPr)
                spacing = pPr.find(qn("w:spacing"))
                if spacing is None:
                    spacing = OxmlElement("w:spacing")
                    pPr.append(spacing)
                spacing.set(qn("w:lineRule"), "exact")
                spacing.set(qn("w:line"), "320")

def set_col_widths(table, widths_dxa):
    """Set column widths for table. widths_dxa = list of int values in dxa (twips)."""
    tbl = table._tbl
    for tr in tbl.findall(qn("w:tr")):
        for idx, tc in enumerate(tr.findall(qn("w:tc"))):
            if idx >= len(widths_dxa):
                break
            tcPr = tc.find(qn("w:tcPr"))
            if tcPr is None:
                tcPr = OxmlElement("w:tcPr")
                tc.insert(0, tcPr)
            tcW = tcPr.find(qn("w:tcW"))
            if tcW is None:
                tcW = OxmlElement("w:tcW")
                tcPr.append(tcW)
            tcW.set(qn("w:type"), "dxa")
            tcW.set(qn("w:w"), str(widths_dxa[idx]))

def table_cell(cell, text, size_hp=28, bold=False, align="center"):
    cell.text = ""
    p = cell.paragraphs[0]
    # Add empty <w:r/> as template does
    empty_run = OxmlElement("w:r")
    p._element.append(empty_run)
    p.alignment = {"left": WD_ALIGN_PARAGRAPH.LEFT, "center": WD_ALIGN_PARAGRAPH.CENTER, "right": WD_ALIGN_PARAGRAPH.RIGHT}[align]
    make_run(p, text, size_hp, bold)

# ===== 通用样式函数 =====

def centered(text, size_hp=32, bold=True, before=0, after=0, line=360, east_asia="黑体"):
    return add_para(text, "center", size_hp, bold, before, after, line, east_asia=east_asia)

def body(text, size_hp=28, bold=False, before=0, after=0, line=520, indent=True):
    return add_para(text, firstLine=(420 if indent else None), size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def small_body(text, size_hp=28, bold=False, before=0, after=0, line=520, indent=False):
    return add_para(text, firstLine=(420 if indent else None), size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def list_item(text, size_hp=28, bold=False, before=0, after=0, line=520, indent=False):
    return add_para(text, firstLine=(420 if indent else None), size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def sub_list_item(text, size_hp=28, bold=False, before=0, after=0, line=520, indent=False):
    return add_para(text, firstLine=(420 if indent else None), size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def section_title(text, size_hp=32, bold=True, before=80, after=160, line=520):
    return add_para(text, size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def minor_title(text, size_hp=32, bold=True, before=80, after=160, line=520):
    return add_para(text, size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def sub_title(text, size_hp=28, bold=False, before=0, after=0, line=520, indent=False):
    return add_para(text, firstLine=(420 if indent else None), size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def page_break():
    """Add a page break paragraph."""
    p = doc.add_paragraph()
    r = OxmlElement("w:r")
    br = OxmlElement("w:br")
    br.set(qn("w:type"), "page")
    r.append(br)
    p._element.append(r)

# ===== 线框图引擎 =====
_wf_counter = [0]

def reset_wf_counter(n=0):
    _wf_counter[0] = n

def make_wireframe(lines, caption=None):
    """Render ASCII box wireframe as DOCX paragraph.
    lines: list of strings, each line renders as separate run with line break.
    caption: if not None, appended as "图 N: caption" below the wireframe.
    """
    p = doc.add_paragraph()
    set_pPr(p, align="center", line=520)
    for i, line in enumerate(lines):
        r = make_run(p, line, size_hp=28, bold=False, east_asia="黑体")
        if i < len(lines) - 1:
            br = OxmlElement("w:br")
            r._element.append(br)
    if caption is not None:
        _wf_counter[0] += 1
        cap_text = f"图 {_wf_counter[0]}: {caption}"
        p2 = doc.add_paragraph()
        set_pPr(p2, align="center", line=380, firstLine=420)
        make_run(p2, cap_text, size_hp=28, bold=False, east_asia="黑体")

# ===== 线框图数据 =====
PAGE4_WF = [
    "┌──────────────────────┐",
    "│ 09:30      ████  75%  │",
    "├──────────────────────┤",
    "│ CH1 CO:  35    PPM   │",
    "│ CH2 O2:  20.9  %VOL  │",
    "│ CH3 H2S: 3     PPM   │",
    "│ CH4 CH4: 12    %LEL  │",
    "│ CH5 NH3: 8     PPM   │",
    "├──────────────────────┤",
    "│ SOS    菜单    有声   │",
    "└──────────────────────┘",
]

PAGE0_WF = [
    "┌──────────────────────┐",
    "│                      │",
    "│      诺尔科技        │",
    "│     NuoEr Tech       │",
    "│                      │",
    "│    ZXB-C Series      │",
    "│    V1.02             │",
    "│                      │",
    "│     09:30            │",
    "│                      │",
    "└──────────────────────┘",
]

PAGE1_WF = [
    "┌──────────────────────┐",
    "│  自检                │",
    "├──────────────────────┤",
    "│  喇叭       ✓        │",
    "│  震动       ✓        │",
    "│  蜂鸣器     ✓        │",
    "│  报警灯     ✓        │",
    "│  LORA       ✓        │",
    "├──────────────────────┤",
    "│ [确认]        [退出]  │",
    "└──────────────────────┘",
]

PAGE2_WF = [
    "┌──────────────────────┐",
    "│  信息显示            │",
    "├──────────────────────┤",
    "│  CH1 CO    50   1000 │",
    "│  CH2 O2    18   25   │",
    "│  CH3 H2S   5    100  │",
    "│  CH4 CH4   10   100  │",
    "│  CH5 NH3   25   200  │",
    "├──────────────────────┤",
    "│ [退出]               │",
    "└──────────────────────┘",
]

PAGE3_WF = [
    "┌──────────────────────┐",
    "│  预热倒计时          │",
    "├──────────────────────┤",
    "│                      │",
    "│     预热中...        │",
    "│     45 秒            │",
    "│                      │",
    "│   传感器稳定中       │",
    "├──────────────────────┤",
    "│ [跳过预热]           │",
    "└──────────────────────┘",
]

SHUTDOWN_WF = [
    "┌──────────────────────┐",
    "│                      │",
    "│                      │",
    "│    设备关机中...     │",
    "│                      │",
    "│                      │",
    "└──────────────────────┘",
]

PAGE27_WF = [
    "┌──────────────────────┐",
    "│  输入密码            │",
    "├──────────────────────┤",
    "│                      │",
    "│  [1] [_] [_] [_]     │",
    "│                      │",
    "│                      │",
    "├──────────────────────┤",
    "│ [增加] [选择] [减少]  │",
    "└──────────────────────┘",
]

PAGE5_WF = [
    "┌──────────────────────┐",
    "│  >报警信息           │",
    "│   报警设置           │",
    "│   零点设置           │",
    "│   仪表标定           │",
    "│   自检               │",
    "│   信息显示           │",
    "├──────────────────────┤",
    "│ ▲         OK       ▼ │",
    "└──────────────────────┘",
]

PAGE7_WF = [
    "┌──────────────────────┐",
    "│  报警记录  3/20      │",
    "├──────────────────────┤",
    "│  2026-05-14          │",
    "│  14:30:25            │",
    "│  CO:  85   PPM       │",
    "│  高报                │",
    "├──────────────────────┤",
    "│  ▲        OK       ▼ │",
    "└──────────────────────┘",
]

PAGE9_WF = [
    "┌──────────────────────┐",
    "│                      │",
    "│   是否清除报警？     │",
    "│                      │",
    "│  [全部]   [单条]     │",
    "│  [取消]              │",
    "│                      │",
    "└──────────────────────┘",
]

PAGE11_WF = [
    "┌──────────────────────┐",
    "│  报警设置  CH1       │",
    "├──────────────────────┤",
    "│  低报    50    PPM   │",
    "│  高报    300   PPM   │",
    "│  TWA     --          │",
    "│  STEL    --          │",
    "│  量程    1000  PPM   │",
    "├──────────────────────┤",
    "│ [保存]        [退出] │",
    "└──────────────────────┘",
]

PAGE12_WF = [
    "┌──────────────────────┐",
    "│  零点设置  CH1       │",
    "├──────────────────────┤",
    "│  零点电压：12 mV     │",
    "│                      │",
    "│  >确认清零           │",
    "├──────────────────────┤",
    "│ [执行] [取消] [退出] │",
    "└──────────────────────┘",
]

PAGE16_WF = [
    "┌──────────────────────┐",
    "│  仪表标定  CH1       │",
    "├──────────────────────┤",
    "│  标气：  50   PPM    │",
    "│  电压：  125  mV     │",
    "│  倒计时：175 秒      │",
    "├──────────────────────┤",
    "│ [执行] [确认] [退出] │",
    "└──────────────────────┘",
]

PAGE19_WF = [
    "┌──────────────────────┐",
    "│  其他设置            │",
    "├──────────────────────┤",
    "│  >背光设置           │",
    "│   跌倒报警设置       │",
    "├──────────────────────┤",
    "│  ▲       OK       ▼ │",
    "└──────────────────────┘",
]

PAGE20_WF = [
    "┌──────────────────────┐",
    "│  背光设置            │",
    "├──────────────────────┤",
    "│                      │",
    "│  >常亮               │",
    "│   15s                │",
    "│   30S 息屏           │",
    "│                      │",
    "├──────────────────────┤",
    "│  ▲       OK       ▼ │",
    "└──────────────────────┘",
]

PAGE21_WF = [
    "┌──────────────────────┐",
    "│  跌倒报警设置        │",
    "├──────────────────────┤",
    "│                      │",
    "│  状态：已开启        │",
    "│                      │",
    "├──────────────────────┤",
    "│ [关闭]     [确认]    │",
    "└──────────────────────┘",
]

PAGE22_WF = [
    "┌──────────────────────┐",
    "│  语音报警设置        │",
    "├──────────────────────┤",
    "│                      │",
    "│  状态：已开启        │",
    "│                      │",
    "├──────────────────────┤",
    "│ [关闭]     [确认]    │",
    "└──────────────────────┘",
]

PAGE24_WF = [
    "┌──────────────────────┐",
    "│  时间设置            │",
    "├──────────────────────┤",
    "│  年：2026            │",
    "│  月：05              │",
    "│  日：14              │",
    "│  时：09              │",
    "│  分：30              │",
    "│  秒：25              │",
    "├──────────────────────┤",
    "│  ▲       OK       ▼ │",
    "└──────────────────────┘",
]

PAGE25_WF = [
    "┌──────────────────────┐",
    "│  密码修改            │",
    "├──────────────────────┤",
    "│  输入新密码          │",
    "│  [█] [_] [_] [_]     │",
    "│                      │",
    "│  确认新密码          │",
    "│  [_] [_] [_] [_]     │",
    "├──────────────────────┤",
    "│ [增加] [选择] [减少]  │",
    "└──────────────────────┘",
]

PAGE6_WF = [
    "┌──────────────────────┐",
    "│  >报警信息(高级)     │",
    "│   报警设置           │",
    "│   零点设置           │",
    "│   仪表标定           │",
    "│   语言设置           │",
    "│   通道设置           │",
    "│   工作模式           │",
    "├──────────────────────┤",
    "│  ▲       OK       ▼ │",
    "└──────────────────────┘",
]

PAGE17_WF = [
    "┌──────────────────────┐",
    "│  通道设置  CH1       │",
    "├──────────────────────┤",
    "│  气体：CO            │",
    "│  单位：PPM           │",
    "│  小数位：0           │",
    "│                      │",
    "│  >保存退出           │",
    "├──────────────────────┤",
    "│  ▲       OK       ▼ │",
    "└──────────────────────┘",
]

PAGE18_WF = [
    "┌──────────────────────┐",
    "│  工作模式  CH1       │",
    "├──────────────────────┤",
    "│  模式：上升型        │",
    "│  报警：ON            │",
    "│  通道：ON            │",
    "├──────────────────────┤",
    "│  ▲       OK       ▼ │",
    "└──────────────────────┘",
]

PAGE29_WF = [
    "┌──────────────────────┐",
    "│  语言设置            │",
    "├──────────────────────┤",
    "│                      │",
    "│  >中文               │",
    "│   英文               │",
    "│                      │",
    "├──────────────────────┤",
    "│  ▲       OK       ▼ │",
    "└──────────────────────┘",
]

PAGE23_WF = [
    "┌──────────────────────┐",
    "│                      │",
    "│  是否恢复出厂？      │",
    "│                      │",
    "│  [是]      [否]      │",
    "│                      │",
    "└──────────────────────┘",
]

PAGE28_FAULT_WF = [
    "┌──────────────────────┐",
    "│  传感器故障          │",
    "├──────────────────────┤",
    "│  CH1  CO             │",
    "│  CH2  O2             │",
    "│                      │",
    "├──────────────────────┤",
    "│     [确认]           │",
    "└──────────────────────┘",
]

PAGE28_CHARGE_WF = [
    "┌──────────────────────┐",
    "│  充电中              │",
    "├──────────────────────┤",
    "│                      │",
    "│     ████  75%        │",
    "│                      │",
    "└──────────────────────┘",
]

PAGE28_FALL_WF = [
    "┌──────────────────────┐",
    "│  报警                │",
    "├──────────────────────┤",
    "│                      │",
    "│     跌倒报警         │",
    "│                      │",
    "├──────────────────────┤",
    "│     [确认]           │",
    "└──────────────────────┘",
]

def warning_title(text="⚠ 警告：", size_hp=28, bold=True, before=0, after=0, line=320):
    return add_para(text, size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

def warning_body(text, size_hp=28, bold=True, before=0, after=0, line=360, indent=True):
    return add_para(text, firstLine=(420 if indent else None), size_hp=size_hp, bold=bold, before=before, after=after, line=line, east_asia="黑体")

# ============================================================
# COVER
# ============================================================
centered("便携式复合气体检测报警仪", size_hp=32, before=880, line=520)
centered("使用说明书", size_hp=32, before=160, line=520)
centered("ZXB-C 系列", size_hp=28, before=120, line=480)
centered("哈尔滨诺尔科技有限公司", size_hp=28, before=2840, line=480)
centered("版本：V1.02", size_hp=28, bold=False, before=500, line=360)

page_break()

body('感谢您使用我公司的 ZXB-C 系列产品。当您准备使用本产品的便携式气体检测报警仪时，请按照所提供的有关操作步骤进行，您就能够充分使用本仪器提供的服务。同时希望您认真阅读并妥善保存本机安全注意事项。')

minor_title("版权声明")
body("我公司秉承科技进步原则，不断致力于产品改进，提高产品性能。产品功能、规格及说明书内容如有变更，恕不另行通知。")
body("如果用户不依照本手册说明擅自安装或修理更换器件，由此产生的责任由用户负责。")

minor_title("用户服务指引")
body("1  在使用本产品前，请根据产品出厂清单仔细核对附件、产品合格证是否齐全。")
body("2  本产品自售出之日起十二个月内，凡用户遵守保管、运输及使用要求，而产品质量低于技术指标的，凭产品合格证享受免费维修。")
body("3  因私自拆机、改装或未按说明书要求造成的故障，不属于正常保修范围。")
body("4  如需咨询、维修、检测或购买配件，请与经销商或制造商联系。")
add_para("警告：严禁在作业现场对检测报警仪充电，严禁在作业现场拆卸电池。", size_hp=28, bold=True, east_asia="黑体")

page_break()

centered("目    录", size_hp=32, before=960, after=280, line=520)
for t, pg in [("一、使用须知",1),("二、概述",2),("三、主要功能及特点",3),("四、主要技术参数",4),("五、使用操作说明",5),("六、使用及防爆注意事项",13),("七、储存",14),("八、配件及其它",14),("九、常见故障及解决方法",15)]:
    p = add_para(f"{t}\t{pg}", size_hp=28, bold=True, line=520, east_asia="黑体")
    pPr = p._element.find(qn("w:pPr"))
    tabs = OxmlElement("w:tabs")
    tab = OxmlElement("w:tab")
    tab.set(qn("w:val"), "right")
    tab.set(qn("w:leader"), "dot")
    tab.set(qn("w:pos"), "8800")
    tabs.append(tab)
    pPr.append(tabs)

page_break()

# ============================================================
section_title("一、使用须知")
for n in ["在使用检测报警仪之前，请您熟悉以下注意事项。","不可使用已受到损坏的气体检测仪；在使用检测仪之前，请检查外壳是否有裂痕或缺少零件。","自行拆卸元器件可能会影响检测仪内部的安全性。","不可将气体检测报警仪暴露于电击或严重的连续机械冲击环境中。","避免向检测仪传感器施加高浓度的有毒或腐蚀性气体。","禁止将电池或检测仪投入火中，并避免高温、高热环境。","禁止私自拆卸、调整或维修便携式气体检测报警仪。","请勿将废弃便携式气体检测报警仪的锂电池和传感器随意丢弃。","请每年定期进行标定，检定周期不得超过一年。"]:
    body(f"➢  {n}", indent=False)

page_break()
# ============================================================
section_title("二、概述")
body("该产品是一款工业用途高性能的便携式复合气体检测报警仪，适用于现场有毒有害、可燃气体和氧气等气体的检测。设备配备声、光、振动等报警提示，可按实际配置进行多气体检测。")
sub_title("2.1 本产品设计、制造、检验遵守以下国家标准")
for s in ['GB3836.1-2021 《爆炸性环境 第1部分：设备 通用要求》','GB3836.4-2021 《爆炸性环境 第4部分：由本质安全型"i"保护的设备》','GB15322.3-2019 《可燃气体探测器 第3部分：工业及商业用途便携式可燃气体探测器》','GB12358-2006 《作业场所环境气体检测报警仪通用技术要求》','JJG693-2011 《可燃气体检测报警器》','JJG695-2003 《硫化氢气体检测仪》','JJG915-2008 《一氧化碳检测报警器》']:
    small_body(s, indent=False)
sub_title("2.2 检测原理的定义")
body("报警基本型是用于接近场所中气体浓度的报警装置，通常由检测、显示、报警单元以及电源组成。")
small_body("单体部分：Ex ia IIC T4（本安型设备）", indent=False)
for s in ["Ex——防爆标志；","ia等级——在正常工作和故障状态下，不会引燃爆炸性气体混合物；","IIC防爆级别——可用于规定环境中的危险场所；","T4——温度等级：设备最高表面温度不超过135℃。"]:
    small_body(s, indent=False)

page_break()
# ============================================================
section_title("三、主要功能及特点")
for f in ["1、多通道浓度显示","2、中文菜单操作","3、实时显示气体名称、浓度、单位、状态","4、低报高报具备TWA、STEL 功能","5、低报高报具备模式","6、传感器故障检测，并有中文显示","7、ETO 预热状态显示，预热期间不作为故障或报警处理","8、声光振动报警","9、LoRa 无线报警功能","10、SOS 一键紧急呼救和解除呼救","11、低电量显示、欠压关机","12、报警信息存储","13、支持参数设置、恢复出厂、自检、调零校准和标定"]:
    list_item(f, indent=False)

page_break()
# ============================================================
section_title("四、主要技术参数")
for l, v in [("产品名称","便携式复合气体检测报警仪"),("产品型号","ZXB-C / ZXB-CP"),("采样方式","扩散式 / 泵吸式（视实际配置）"),("响应时间","可燃气体≤20s，有毒气体≤45s（视传感器类型）"),("示值误差","≤±5%FS"),("工作环境","温度-10℃～55℃，相对湿度≤93%（无结露）"),("贮存环境","温度-20℃～55℃，相对湿度≤93%（无结露）"),("预热时间","开机后60s"),("报警方式","LCD页面显示"),("续航时间","视实际配置"),("供电方式","锂离子可充电电池"),("重量","约500g"),("防爆标志","Ex ia IIC T4"),("外形尺寸","150×78×33(mm)"),("防护等级","IP67")]:
    body(f"{l}：{v}", indent=False)

page_break()
# ============================================================
section_title("五、使用操作说明")
sub_title("5.1 整体结构图")
body("（本机整体结构请参见实物）")

sub_title("5.2 主检测页面说明")
body("页面名称：主检测页面（正常检测界面）。开机流程完成后自动进入，同时也是设备正常运行时默认显示页面。")
body('屏幕布局：屏幕顶部为状态栏——左侧显示当前时间（HH:MM格式），右侧显示电池电量图标（4格百分比）。屏幕中间为主体区域，按通道1至通道5顺序从上到下逐行显示各气体传感器的实时读数——每行左侧显示通道编号（CH1~CH5），然后是气体名称和浓度数值、单位。最多同时显示5个通道。通道的物理位置对应设备上从左到右的传感器接口顺序（CH1为最左侧传感器）。屏幕底部为功能状态条——左端显示"SOS"文字（长按向上键3秒触发SOS后的状态指示），中间显示"菜单"文字（提示按确认键进入菜单），右端显示"有声"或"静音"（当前报警声音状态，按向下键切换）。', indent=False)
body('操作说明：在正常检测状态下，按确认键进入密码验证页面，验证通过后进入操作菜单。按向上键弹窗显示本机ID编号。长按向上键3秒触发SOS紧急呼救，再次长按3秒取消。按向下键切换有声/静音模式。当设备检测到异常（传感器故障、充电等）时会自动弹出告警提示页。')

make_wireframe(PAGE4_WF, "主检测页面")

sub_title("5.3 按键功能说明")
t = doc.add_table(rows=5, cols=2)
t.style = "Table Grid"
format_table(t)
table_cell(t.rows[0].cells[0], "按键", size_hp=28, bold=True)
table_cell(t.rows[0].cells[1], "功能", size_hp=28, bold=True)
for i, (k, v) in enumerate([("电源键","关机状态长按3秒以上开机；开机状态长按3秒以上关机。菜单中返回。"),("向上键","菜单中上移光标；调整参数时增加数值。"),("向下键","菜单中下移光标；调整参数时减少数值。"),("确认键","进入菜单、确认保存、进入下一界面。")]):
    table_cell(t.rows[i+1].cells[0], k, size_hp=28)
    table_cell(t.rows[i+1].cells[1], v, size_hp=28, align="left")

body("说明：在主检测页面下，向上键短按显示本机ID编号弹窗、长按3秒触发SOS紧急呼救；向下键切换有声/静音报警模式；确认键进入密码验证页面。")

sub_title("5.4 开机说明")
body("在关机状态下，按电源键3秒以上，检测仪开机。系统自动执行以下流程：品牌页面（显示公司名称和软件版本V1.02）→ 自检界面（逐项测试喇叭、震动、蜂鸣器、报警灯、LoRa）→ 信息显示（各通道参数总览）→ 预热界面（60秒倒计时，传感器稳定）→ 进入正常检测主页面。预热期间可按任意键跳过。")
make_wireframe(PAGE0_WF, "品牌页面")
make_wireframe(PAGE1_WF, "自检页面")
make_wireframe(PAGE2_WF, "信息显示页面")
make_wireframe(PAGE3_WF, "预热页面")

sub_title("5.5 关机说明")
body('在开机状态按电源键，屏幕显示"设备关机中..."提示，系统自动进入关机状态。')
make_wireframe(SHUTDOWN_WF, "关机页面")

# ============================================================
# 5.6 MENU - DETAILED
# ============================================================
sub_title("5.6 菜单操作说明")
body("本机配备两套操作菜单：普通菜单和高级菜单。在正常检测界面按确认键，进入密码输入界面，输入对应密码后进入相应级别的菜单。普通菜单提供日常操作所需功能，高级菜单额外提供通道配置等专业功能。")
warning_title()
warning_body("在开机状态下充电是无法保证检测报警仪检测数据准确性的。请尽量不要在开机状态下对探测器进行充电，以免影响充电速度和电池寿命。请不要在检测现场对探测器进行充电，以免因拔插充电器产生的火花引起火灾或者爆炸。")

# 5.6.1
sub_title("5.6.1 进入菜单操作界面")
body("页面名称：密码验证页")
body('屏幕显示内容：页面标题"输入密码"；4个数字输入位，每位显示0~9（当前可编辑位高亮闪烁）；三个操作按钮"增加"、"选择"、"减少"；右上角显示当前时间。')
body("操作步骤：")
body("1. 在主检测页面按确认键，跳转到密码验证页面。", indent=False)
body('2. 屏幕显示"输入密码"和4个数字位"0000"。', indent=False)
body("3. 第1位数字闪烁：按向上键数字加1，按向下键数字减1，调整到所需值。", indent=False)
body("4. 按确认键确认当前位，移到第2位。", indent=False)
body("5. 重复上述操作，依次输入4位数字。", indent=False)
body("6. 第4位确认后系统自动验证：验证通过跳转到对应菜单；验证失败错误计数+1，连续3次错误自动返回主检测页面。", indent=False)

body("密码对照表：", indent=False)
pt = doc.add_table(rows=5, cols=3)
pt.style = "Table Grid"
format_table(pt)
for i, (a, b, c) in enumerate([("密码类型","默认密码","进入页面"),("普通菜单密码","1000","普通菜单"),("高级菜单密码","1100","高级菜单"),("恢复出厂密码","1111","恢复出厂确认"),("工作模式密码","1211","工作模式设置")]):
    table_cell(pt.rows[i].cells[0], a, size_hp=28, bold=(i==0))
    table_cell(pt.rows[i].cells[1], b, size_hp=28, bold=(i==0))
    table_cell(pt.rows[i].cells[2], c, size_hp=28, bold=(i==0))

make_wireframe(PAGE27_WF, "密码验证页面")
make_wireframe(PAGE5_WF, "普通菜单页面")

# 5.6.2 NORMAL MENU
sub_title("5.6.2 普通菜单")
body("页面名称：普通菜单")
body("进入方式：在密码验证页面输入普通菜单密码（默认1000），按确认键确认。")
body('屏幕显示内容：菜单列表，当前选中项以高亮（红色）显示；底部三个操作按钮"上一页"、"确认"、"下一页"；右上角显示当前时间；电量图标和报警状态指示。')
body("操作方式：按向上键上移光标，按向下键下移光标，按确认键进入当前选中项。")

nt = doc.add_table(rows=13, cols=2)
nt.style = "Table Grid"
format_table(nt)
for i, (item, desc) in enumerate([
    ("菜单","功能说明"),("报警信息","查看近期报警的时间及报警状态"),("报警设置","调整各通道低报、高报、TWA、STEL、量程"),("零点设置","传感器零点电压校准"),("仪表标定","标准气体浓度标定"),("自检","系统声光振功能自检"),("信息显示","通道参数总览"),("时间设置","RTC日期时间校准"),("密码管理","修改菜单密码"),("恢复出厂","恢复出厂设置"),("其他设置","背光设置、跌倒报警设置"),("语音报警","语音报警开关"),("退出","返回主检测页面")]):
    table_cell(nt.rows[i].cells[0], item, size_hp=28, bold=(i==0))
    table_cell(nt.rows[i].cells[1], desc, size_hp=28, bold=(i==0), align="left")

sub_title("（1）报警信息——报警记录查看")
body("页面名称：报警记录", indent=False)
body('屏幕显示内容："记录总数"：报警记录总条数；"当前计数"：当前查看的记录序号。报警详情区域固定显示格式为：第一行日期时间"YYYY-MM-DD HH:MM:SS"，第二行"通道名称 报警类型"，第三行浓度值与单位（仅非传感器故障类型）。报警类型包括：低报、高报、TWA、STEL、OR（超量程）、传感器故障。按钮"上一页"、"确认"、"下一页"。', indent=False)
body('示例（非传感器故障）："2026-05-14 09:30:25\\r\\nCH1 CO 低报\\r\\n35 PPM"；示例（传感器故障）："2026-05-14 09:30:25\\r\\nCH1 CO 传感器故障"。', indent=False)
body('操作步骤：进入后显示最近一条报警记录；按向上键上一条，按向下键下一条；无记录时显示"---"；按确认键退出返回菜单。')
make_wireframe(PAGE7_WF, "报警记录页面")

sub_title("（2）报警设置——报警阈值编辑")
body("页面名称：报警设置", indent=False)
body('屏幕显示内容：当前通道名称（如"通道1 CH1"）；5个编辑项——"低报"、"高报"、"TWA"、"STEL"、"量程"，每项显示数值和单位（TWA/STEL未启用时显示"--"）；"保存/退出"；三个操作按钮文字随模式变化。', indent=False)
body('操作步骤：进入后处于通道选择模式，按向上键/向下键切换通道，按确认键进入编辑。在编辑模式下，按向上键增大、向下键减小数值，长按切换步进（0.01→0.1→1→10→100循环），按确认键切换到下一编辑项。在"保存/退出"上按向上键保存、向下键放弃退出。')
make_wireframe(PAGE11_WF, "报警设置页面")

sub_title("（3）零点设置——传感器零点校准")
body("页面名称：零点设置", indent=False)
body('屏幕显示内容：当前通道名称；"零点"标签；传感器当前零点电压值（mV整数显示）；第6个选项"全部清零"；"保存/退出"；三个操作按钮。', indent=False)
body('操作步骤：通道选择模式—按向上键/向下键切换通道，最后一个为"全部清零"（选中后按确认键跳转到全部调零页）。选择具体通道后焦点移到确认行，按向上键执行零点校准（将当前传感器电压值设为新的零点），按向下键退出，按确认键取消操作。')
body('说明：零点校准是在洁净空气环境下将传感器当前输出电压设为"零点"，后续浓度计算以此为基础。')
make_wireframe(PAGE12_WF, "零点校准页面")

sub_title("（4）仪表标定——标准气体标定")
body("页面名称：仪表标定", indent=False)
body('屏幕显示内容：当前通道名称；"标气"：标准气体浓度编辑值；"通气电压"：传感器实时电压值（mV，每秒刷新）；"标定倒计时"：180秒递减倒计时；三个操作按钮文字随模式变化。', indent=False)
body("操作步骤：")
body("1. 通道选择：按向上键/向下键切换通道，按确认键确认进入标气值编辑。", indent=False)
body("2. 标气值编辑：按向上键增大、向下键减小，长按切换步进，按确认键确认开始倒计时。", indent=False)
body("3. 通入标准气体，观察通气电压值稳定后，按向上键执行跨度标定。", indent=False)
body('4. 保存成功后显示"已保存"，按向下键退出返回菜单。', indent=False)
body("注意：非专业人员勿动。标定前请先完成零点校准。标准气体浓度值必须准确。")
make_wireframe(PAGE16_WF, "仪表标定页面")

sub_title("（5）自检——系统自我检测")
body("页面名称：自检", indent=False)
body('屏幕显示内容：标题"自检"；5个检测项目——"喇叭"（扬声器）、"震动"（震动马达）、"蜂鸣器"（蜂鸣器）、"报警灯"（LED指示灯）、"LORA"（LoRa无线模块，未启用时显示"-"）。每个项目右侧有状态图标，通过显示"✓"，未测显示待定状态。底部按钮"确认"、"退出"。', indent=False)
body("操作步骤：进入后自动按顺序逐个测试。测试时对应硬件依次启动：喇叭发声→震动马达振动→蜂鸣器蜂鸣→LED指示灯闪烁→LoRa模块通信检测。每项测试通过后状态图标即时更新。全部5项测试完成后，按确认键退出返回菜单（来自开机流程时跳转到信息显示页面），按退出键跳过剩余测试返回。无需等待全部完成即可按任意键退出。")
make_wireframe(PAGE1_WF, "自检页面")

sub_title("（6）信息显示——参数总览")
body("页面名称：信息显示", indent=False)
body('屏幕显示内容：顶部显示当前时间、电量图标和报警状态。主体区域以列表形式逐通道显示参数——每行包含：通道编号和气体名称、低报阈值、高报阈值、TWA阈值、STEL阈值、量程上限。共5行数据（对应5个传感器通道）。未启用通道对应的阈值显示"--"。当TWA或STEL功能未开启时对应的数值显示"--"。底部按钮"退出"。', indent=False)
body("操作步骤：进入后自动显示各通道参数。按确认键退出返回菜单。在开机流程中此页面停留约5秒后自动跳转到预热页面。")
make_wireframe(PAGE2_WF, "信息显示页面")

sub_title("（7）时间设置——RTC时间校准")
body("页面名称：时间设置", indent=False)
body('屏幕显示内容：标题"时间设置"；6个时间字段——"年"(2000~2099)、"月"(1~12)、"日"(1~31自动闰年)、"时"(0~23)、"分"(0~59)、"秒"(0~59)；右上角当前时间预览；三个操作按钮。', indent=False)
body('操作步骤：进入后"年"字段高亮可编辑。按向上键减小、向下键增大数值。按确认键确认当前字段并切换到下一字段。在"秒"字段按确认键后所有时间值保存到设备RTC。日期自动闰年判断。')
make_wireframe(PAGE24_WF, "时间设置页面")

sub_title("（8）密码管理——修改密码")
body("页面名称：密码修改", indent=False)
body('屏幕显示内容：标题"密码修改"；"输入新密码"4个数字位；"确认新密码"4个数字位；"增加"、"选择"、"减少"按钮；密码错误提示区域。', indent=False)
body('操作步骤：进入后先验证当前密码，通过后进入修改界面。依次输入4位新密码（向上键+1、向下键-1、确认键确认），再重复输入4位确认密码。两次一致则保存成功，不一致显示"密码不一致"提示后退回。普通菜单中修改的是普通菜单密码。')
make_wireframe(PAGE25_WF, "密码修改页面")

sub_title("（9）其他设置——子菜单")
body("页面名称：其他设置，包含背光设置和跌倒报警设置两个子功能。", indent=False)
body("背光设置：", indent=False)
body('屏幕显示："背光时间"标签；3个选项——"常亮"（背光常亮）、"15秒"（15秒后熄灭）、"30秒"（30秒后熄灭并屏保）。按向上键/向下键切换选项，按确认键确认保存。', indent=False)
body("跌倒报警设置：", indent=False)
body('屏幕显示：当前状态——开启时"跌倒报警已开启"，关闭时"跌倒报警已关闭"。按向上键开启跌倒报警（通过内置MPU6050加速度传感器检测人员跌倒状态），按向下键关闭，按确认键退出。', indent=False)
make_wireframe(PAGE19_WF, "其他设置页面")
make_wireframe(PAGE20_WF, "背光设置页面")
make_wireframe(PAGE21_WF, "跌倒报警设置页面")

sub_title("（10）语音报警——语音提示开关")
body("页面名称：语音报警设置", indent=False)
body('屏幕显示：当前状态——开启时"语音报警已开启"，关闭时"语音报警已关闭"。按向上键开启语音报警，按向下键关闭，按确认键退出。开启后气体超限报警时设备会播放语音提示。', indent=False)
make_wireframe(PAGE22_WF, "语音报警设置页面")

sub_title("（11）退出——返回主检测页面")
body('在普通菜单中选中"退出"后按确认键，直接返回主检测界面，继续实时显示各通道气体浓度。', indent=False)

# 5.6.3 ADVANCED MENU
sub_title("5.6.3 高级菜单")
body("页面名称：高级菜单")
body("进入方式：在密码验证页面输入高级菜单密码（默认1100），按确认键确认。")
body("高级菜单在普通菜单基础上增加了通道配置相关功能，适用于专业维护人员操作。")

ad = doc.add_table(rows=13, cols=2)
ad.style = "Table Grid"
format_table(ad)
for i, (item, desc) in enumerate([
    ("菜单","功能说明"),("报警信息（高级）","查看报警记录，可清空"),("报警设置","同普通菜单"),("零点设置","同普通菜单"),("仪表标定","同普通菜单"),("自检","同普通菜单"),("信息显示","同普通菜单"),("语言设置","中英文切换"),("密码管理（高级）","修改高级菜单密码"),("恢复出厂","同普通菜单"),("通道设置","气体名称/单位/小数点"),("工作模式","工作模式/报警/通道开关"),("退出","同普通菜单")]):
    table_cell(ad.rows[i].cells[0], item, size_hp=28, bold=(i==0))
    table_cell(ad.rows[i].cells[1], desc, size_hp=28, bold=(i==0), align="left")

make_wireframe(PAGE6_WF, "高级菜单页面")

body("以下仅说明与普通菜单不同的功能：", indent=False)
sub_title("（1）报警信息（高级）——比普通版增加清除功能")
body('按向上键进入清除确认页，提示"是否清除报警信息？"。按向上键全部清除、按向下键清除当前一条、按确认键退出。清除时显示进度条动画，完成后返回。', indent=False)
make_wireframe(PAGE9_WF, "清除报警确认页面")
sub_title("（2）语言设置——中英文界面切换")
body('页面名称：语言设置。屏幕标题"设置语言"，选项"中文"和"英文"及"退出"。按向上键/向下键切换，按确认键确认后立即生效，所有页面文字同步刷新。', indent=False)
make_wireframe(PAGE29_WF, "语言设置页面")
sub_title("（3）密码管理（高级）——修改高级菜单密码")
body("操作方式同普通菜单。", indent=False)
sub_title("（4）通道设置——配置各通道参数")
body('页面名称：通道设置。4个编辑项：气体名称（内置92种气体如CO/O2/CH4/H2S等，按向上键/向下键切换）、单位（%LEL/PPM/%VOL/μmol/mol/mg/m3）、小数点位数（0~2位）、保存退出。按确认键在编辑项间循环切换。通常用于更换传感器后参数匹配。', indent=False)
make_wireframe(PAGE17_WF, "通道设置页面")
sub_title("（5）工作模式——核心参数设置")
body('页面名称：工作模式。进入需验证工作模式密码（默认1211）。4个编辑项：通道切换、工作模式（上升型—浓度越高电压越高；下降型—浓度越高电压越低；氧气型—氧气专用）、报警模式（开/关）、通道开关（开/关）。按确认键切换编辑项。警告：涉及核心检测参数，非专业人员请勿操作。', indent=False)
make_wireframe(PAGE18_WF, "工作模式页面")

# 5.6.4 Factory Reset
sub_title("5.6.4 恢复出厂设置")
body("页面名称：恢复出厂确认")
body('进入方式：在普通或高级菜单中选中"恢复出厂"，按确认键，输入恢复出厂密码（默认1111）验证通过后进入。')
body('屏幕显示内容：提示"是否恢复出厂？"；选项"是"、"否"。')
body("操作步骤：按向上键确认恢复出厂（所有5个通道参数恢复出厂设置、密码重置为默认、系统设置恢复默认）。按向下键取消。")
warning_body("⚠ 警告：恢复出厂后所有用户设置将被清除，包括通道配置、报警阈值、校准数据等，请谨慎操作！")
make_wireframe(PAGE23_WF, "恢复出厂确认页面")

sub_title("5.6.5 报警弹窗说明")
body("本机在工作过程中，当检测到异常状态时会弹出告警提示页，覆盖当前显示页面。根据告警类型不同，弹窗显示不同的提示内容和标题。弹窗界面按下任意键关闭并返回之前的页面。")
body('传感器故障弹窗：当某通道传感器电压异常（低于250mV连续3次判定故障）时触发。弹窗标题显示”传感器故障”，列表显示所有故障通道名称。传感器预热期间不触发故障判定。', indent=False)
make_wireframe(PAGE28_FAULT_WF, "传感器故障弹窗")
body('充电弹窗：当检测到充电器插入时触发。弹窗标题显示”充电中”（未充满）或”已充满”（充满），显示当前电量百分比。充电弹窗不响应按键操作，拔除充电线后自动关闭。', indent=False)
make_wireframe(PAGE28_CHARGE_WF, "充电弹窗")
body('跌倒报警弹窗：当MPU6050加速度传感器检测到人员跌倒状态时触发。弹窗标题显示”报警”，内容显示”跌倒报警”，按下任意键确认并关闭。', indent=False)
make_wireframe(PAGE28_FALL_WF, "跌倒报警弹窗")
body("当设备同时有多个告警条件满足时，按优先级顺序依次弹窗：充电提示 > 传感器故障 > LoRa故障 > LoRa收到报警 > 传感器寿命到期。", indent=False)

page_break()
# ============================================================
section_title("六、使用及防爆注意事项")
warning_title()
warning_body("在开机状态下充电是无法保证检测报警仪检测数据准确性的。请尽量不要在开机状态下对探测器进行充电，以免影响充电速度和电池寿命。请不要在检测现场对探测器进行充电，以免因拔插充电器产生的火花引起火灾或者爆炸。")
sub_title("6.1 使用注意事项")
for n in ["6.1.1 防止本机从高处跌落或者受到剧烈震动。","6.1.2 在高浓度气体存在时，或许无法正常使用本机。","6.1.3 请严格按照说明书操作和使用，否则可能导致检测结果不准或者损坏本机。","6.1.4 本产品不得在含有腐蚀性气体或极端温湿度、电磁场以及强烈日光环境下使用和储藏。","6.1.5 如果长期使用，本机表面有污物时，请用干净软布蘸水轻轻擦拭。","6.1.6 为保证检测精度，本机应定期进行标定，检定周期不得超过一年。","6.1.7 请将废弃便携式气体检测报警仪的锂电池和传感器送到指定地点或者返回本公司回收。","6.1.8 标定以及检测时，不要随意改变气体流量。","6.1.9 请按照规定周期进行校准。","6.1.10 仪器长期不用时应定期充电。"]:
    sub_list_item(n, indent=False)
sub_title("6.2 回收注意事项")
body("请将废弃便携式气体检测报警仪的锂电池和传感器送到指定地点或返回制造商处理，不要随意丢弃。")

page_break()
# ============================================================
section_title("七、储存")
body("便携式气体检测报警仪应储存在环境温度为-20℃～55℃、相对湿度不大于93%的通风室内，且空气中不含有对仪器或传感器有害的腐蚀性气体或溶剂。")

page_break()
# ============================================================
section_title("八、配件及其它")
sub_title("8.1 附件")
body("随主机通常配置充电器、标定罩、使用说明书、合格证等附件，具体以装箱清单为准。")
sub_title("8.2 其它")
body("便携式气体检测报警仪出厂前经过严格检验合格并按发货合同装箱。如在运输途中发生损坏、缺件等问题，请及时联系。")

page_break()
# ============================================================
section_title("九、常见故障及解决方法")
t4 = doc.add_table(rows=6, cols=3)
t4.style = "Table Grid"
format_table(t4)
for i, h in enumerate(["故障现象", "可能故障原因", "处理方式"]):
    table_cell(t4.rows[0].cells[i], h, size_hp=28, bold=True)
for i, (f, c, s) in enumerate([
    ("无法开机","电压过低死机电路故障","请及时充电请联系制造商维修请联系制造商维修"),
    ("对检测气体无反应","电路故障","请联系制造商维修"),
    ("显示不准确","传感器超期长期未标定","请联系制造商更换传感器请及时校准"),
    ("时间显示错误","电池电量完全耗尽强电磁干扰","及时充电并重新设置时间重新设置时间"),
    ("零点校准功能不可用","传感器漂移过多","及时校准或更换传感器"),
]):
    table_cell(t4.rows[i+1].cells[0], f, size_hp=28)
    table_cell(t4.rows[i+1].cells[1], c, size_hp=28, align="left")
    table_cell(t4.rows[i+1].cells[2], s, size_hp=28, align="left")

add_para("哈尔滨诺尔科技有限公司", size_hp=28, bold=False, before=7800, line=360, east_asia="黑体")
for addr in ["地址：哈尔滨市高新区迎宾集中区太湖北街5号","电话：（0451）82367165","传真：（0451）82367165","邮编：150078","网址：www.hrnrkj.com"]:
    add_para(addr, size_hp=28, bold=False, before=0, after=0, line=340, east_asia="黑体")

out = "F:/桌面/gastext/55v5/3.19/docs/ZXB-C便携复合检测仪说明书_用户版_v8.docx"
doc.save(out)
print(f"Done: {out}")
