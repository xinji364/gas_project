from pathlib import Path
from docx import Document
p=Path('docs')/'ZXB-C便携复合检测仪说明书_用户版_v8.docx'
doc=Document(str(p))
for idx, para in enumerate(doc.paragraphs):
    t=para.text.strip()
    if t.startswith('图 1:'):
        for j in range(max(0, idx-12), idx+2):
            print(j, repr(doc.paragraphs[j].text))
        break
