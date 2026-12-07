"""Optional screenshot conversion. Not imported or used by the actual OpenGL program."""
from pathlib import Path
from PIL import Image

root=Path(__file__).resolve().parents[1]
for source in (root/'screenshots').glob('*.tga'):
    destination=source.with_suffix('.png')
    with Image.open(source) as image:
        image.save(destination)
    print(destination.name)
