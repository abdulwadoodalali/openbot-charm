from pathlib import Path
from struct import iter_unpack
from PIL import Image

for name in ('home', 'crew', 'ask', 'voice'):
    frame = Path(f'shots/{name}.raw').read_bytes()
    assert len(frame) == 240 * 240 * 2
    image = Image.new('RGB', (240, 240))
    image.putdata([(p >> 11 << 3, (p >> 5 & 63) << 2, (p & 31) << 3)
                   for p, in iter_unpack('>H', frame)])
    image.save(f'docs/screens/{name}.png')
