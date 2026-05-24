from pathlib import Path
from docx import Document
files=[p for p in Path('docs').glob('*已替换图片.docx')]
p=max(files, key=lambda x:x.stat().st_mtime)
doc=Document(str(p))
out=Path('docs/pit/_manual_text.txt')
with out.open('w', encoding='utf-8') as f:
    f.write('SOURCE: '+str(p)+'\n\n')
    for para in doc.paragraphs:
        t=para.text.strip()
        if t:
            f.write(t+'\n')
print(out)
print(p)
