from pathlib import Path
from docx import Document
files = [p for p in Path('docs').rglob('*.docx') if 'before_replace' not in p.name and '已替换图片' not in p.name and not p.name.startswith('~$')]
files.sort(key=lambda p: p.stat().st_mtime, reverse=True)
for i,p in enumerate(files[:5]):
    print(i, repr(str(p)), p.stat().st_mtime)
p = files[0]
print('chosen', repr(str(p)))
doc = Document(str(p))
count=0
for para in doc.paragraphs:
    t=para.text.strip()
    if t.startswith('图'):
        print(t)
        count+=1
print('figures', count)
