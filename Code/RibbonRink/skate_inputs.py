"""Extract the production masks and rigid runner hulls used by the native skating study."""
from pathlib import Path
import io
import struct
import numpy as np
from PIL import Image
from scipy.spatial import ConvexHull

root = Path(__file__).resolve().parent
out = root / "Build" / "Skate145"
out.mkdir(parents=True, exist_ok=True)
vertex = np.dtype([("p", "<f4", 3), ("rest", "V20"), ("weights", "<f4", 4), ("bones", "u1", 4)])

def word(f):
    return struct.unpack("<I", f.read(4))[0]

def channel(image, name, ch):
    assert image.size == (1280, 600)
    (out / name).write_bytes(image.getchannel(ch).tobytes())

with (out / "runners.bin").open("wb") as target:
    for adult, pack in [(True, root / "Build" / "rink-festive.pak"),
                        (False, root.parent / "WinterJourney" / "Cast" / "Build" / "cast.pak")]:
        with pack.open("rb") as f:
            assert f.read(8) == (b"RINK2026" if adult else b"WINTER01")
            for i in range(word(f)):
                data = f.read(word(f))
                if adult and i == 3:
                    channel(Image.open(io.BytesIO(data)), "rink.mask", "B")
            count = 3 if adult else word(f)
            for i in range(count):
                bind = f.read(228)
                keep = adult or i in (19, 20)
                points = [[], []]
                for _ in range(word(f)):
                    nv, ni, _, _, kind = struct.unpack("<5I", f.read(20))
                    if keep and kind == (6 if adult else 5):
                        vs = np.frombuffer(f.read(52 * nv), vertex)
                        assert (vs["weights"][:, 0] == 1).all()
                        for k in range(2):
                            points[k].extend(vs["p"][vs["bones"][:, 0] == 5 + 6*k])
                    else:
                        f.seek(52 * nv, 1)
                    f.seek(4 * ni, 1)
                if keep:
                    target.write(bind)
                    for vs in points:
                        pts = np.unique(vs, axis=0)
                        hull = pts[ConvexHull(pts).vertices].astype("<f4")
                        target.write(struct.pack("<I", len(hull)) + hull.tobytes())

with (root.parent / "WinterJourney" / "Build" / "plates.pak").open("rb") as f:
    assert f.read(8) == b"PLATES02"
    found = False
    for _ in range(word(f)):
        plate = word(f)
        for layer in range(3):
            size = word(f)
            if plate == 30 and layer == 1:
                channel(Image.open(io.BytesIO(f.read(size))), "pond.mask", "B")
                found = True
            else:
                f.seek(size, 1)
    assert found, "Shipping pack lacks Lantern Pond"
channel(Image.open(root.parent / "WinterJourney" / "Superior" / "Art" / "frozen-shore.png"), "shore.mask", "A")
