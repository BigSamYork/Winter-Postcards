"""Read artwork from a verified Winter Postcards release as a PE data file."""
import argparse
import ctypes
import hashlib
import os
from pathlib import Path
from ctypes import wintypes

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


def restore(exe):
    with exe.open("rb") as stream:
        digest = hashlib.sha256()
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != EXE_SHA256:
        raise ValueError("Not the official 1.4.3 Windows executable (SHA-256 mismatch).")
    dll = ctypes.WinDLL("kernel32", use_last_error=True)
    handle, pointer, size = wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD

    def api(name, returns, *args):
        fn = getattr(dll, name)
        fn.restype, fn.argtypes = returns, args
        return fn

    load = api("LoadLibraryExW", handle, wintypes.LPCWSTR, handle, size)
    find = api("FindResourceW", handle, handle, pointer, pointer)
    length = api("SizeofResource", size, handle, handle)
    resource = api("LoadResource", handle, handle, handle)
    lock = api("LockResource", pointer, handle)
    free = api("FreeLibrary", wintypes.BOOL, handle)
    module = load(str(exe.resolve()), None, 0x22)  # IMAGE_RESOURCE | DATAFILE
    if not module:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        for number, parts in ASSETS.items():
            ref = find(module, number, 10)  # RT_RCDATA
            n = length(module, ref) if ref else 0
            data = lock(resource(module, ref)) if n else None
            if not data:
                raise OSError(f"Missing resource {number} in release")
            path = ROOT.joinpath(*parts)
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(ctypes.string_at(data, n))
            print(f"{number}: {path.relative_to(ROOT)} ({n:,} bytes)")
    finally:
        free(module)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path)
    if os.name != "nt":
        parser.error("Restore the Windows resources on Windows.")
    restore(parser.parse_args().exe)
