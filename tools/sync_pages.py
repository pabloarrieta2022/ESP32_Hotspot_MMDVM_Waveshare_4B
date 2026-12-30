#!/usr/bin/env python3
"""Mirror the self-contained WebFlasher into main/docs, preserving the manuals."""
from pathlib import Path
import shutil
ROOT=Path(__file__).resolve().parents[1]
source=ROOT/'webflasher'
dest=ROOT/'docs'
for f in sorted(source.rglob('*')):
    if f.is_file():
        out=dest/f.relative_to(source)
        if f.relative_to(source).as_posix() == 'index.html':
            out=dest/'instalador-alternativo.html'
        out.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(f,out)
assert (dest/'index.html').is_file()
assert (dest/'.nojekyll').is_file()
print('Static Pages files synchronized to docs.')
