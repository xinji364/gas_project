from pathlib import Path
from docx import Document
p=max(Path('docs').glob('*已替换图片.docx'), key=lambda x:x.stat().st_mtime)
doc=Document(str(p))
figs=[para.text.strip() for para in doc.paragraphs if para.text.strip().startswith('图 ')]
print('figures', len(figs))
print('inline_shapes', len(doc.inline_shapes))
