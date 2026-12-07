"""Restore only runtime artwork from the verified Winter Postcards Windows release."""
import argparse
import hashlib
import mmap
from pathlib import Path

from pe_resources import raw_resources

EXE_SHA256 = "f4bb278c164ebdbeefc54be23cdf2c4976060f38a47f2c7437ceba0ae45fe40b"
ROOT = Path(__file__).resolve().parents[1] / "Code"
ASSETS = {
    101: ("RibbonRink", "Build", "rink-festive.pak"),
    111: ("GlacierElves", "Build", "workshop.pak"),
    131: ("WinterJourney", "Wildlife", "Build", "wildlife.pak"),
    132: ("WinterJourney", "Village", "Build", "village.pak"),
    133: ("WinterJourney", "Cast", "Build", "cast.pak"),
    140: ("WinterJourney", "Build", "plates.pak"),
    147: ("WinterJourney", "Tracks", "Build", "snowtracks.pak"),
    148: ("WinterJourney", "Cast", "Build", "reindeer-knit.png"),
    149: ("WinterJourney", "Wildlife", "Build", "photo-trees.pak"),
    150: ("WinterJourney", "Build", "hearth.png"),
    152: ("WinterJourney", "Build", "town-sign.png"),
    153: ("WinterJourney", "River", "river_field.png"),
    154: ("WinterJourney", "Street", "street-depth.png"),
    155: ("WinterJourney", "Superior", "Art", "frozen-shore.png"),
}


def restore(exe, runtime=None):
    with exe.open("rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
        if hashlib.sha256(data).hexdigest() != EXE_SHA256:
            raise ValueError("Not the official 1.4.3 Windows executable (SHA-256 mismatch).")
        resources = raw_resources(data)
        if not ASSETS.keys() <= resources.keys():
            raise ValueError("Official executable is missing required artwork")
        for number, parts in ASSETS.items():
            path = ROOT.joinpath(*parts) if runtime is None else runtime / f"{number}.bin"
            offset, length = resources[number]
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("wb") as target:
                target.write(memoryview(data)[offset:offset+length])
            print(f"{number}: {path.name} ({length:,} bytes)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--runtime", type=Path, help="write the Mac player's numeric resource files here")
    args = parser.parse_args()
    restore(args.exe, args.runtime)
