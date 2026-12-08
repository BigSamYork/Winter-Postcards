#!/usr/bin/env python3
"""Build separate universal macOS 13+ app and ScreenSaver.framework bundles."""
import argparse
import hashlib
import os
from pathlib import Path
import platform
import plistlib
import re
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
VERSION = "1.4.5"
ARCHES = ("arm64", "x86_64")
SHADERS = (102,103,104,105,106,112,113,115,122,123,125,126,127,151)
FRAMEWORKS = ("AppKit","Metal","MetalKit","QuartzCore","ImageIO","CoreGraphics","Foundation")


def run(*cmd):
    subprocess.run(list(map(str, cmd)), check=True)


def sha(path):
    with path.open("rb") as f:
        digest = hashlib.sha256()
        for data in iter(lambda: f.read(1024*1024), b""):
            digest.update(data)
        return digest.hexdigest()


def bundle(path, executable, resources, saver):
    contents = path / "Contents"
    (contents / "MacOS").mkdir(parents=True)
    shutil.copy2(executable, contents / "MacOS" / executable.name)
    shutil.copytree(resources, contents / "Resources")
    meta = {
        "CFBundleInfoDictionaryVersion":"6.0", "CFBundleDevelopmentRegion":"en",
        "CFBundleName":"Winter Postcards", "CFBundleDisplayName":"Winter Postcards",
        "CFBundleExecutable":executable.name,
        "CFBundleIdentifier":"com.github.BigSamYork.WinterPostcards."+("saver" if saver else "player"),
        "CFBundlePackageType":"BNDL" if saver else "APPL",
        "CFBundleVersion":"14501", "CFBundleShortVersionString":VERSION, "LSMinimumSystemVersion":"13.0",
        "NSHighResolutionCapable":True,
        "NSHumanReadableCopyright":"See distribution-notices.txt in Contents/Resources."
    }
    if saver:
        meta["NSPrincipalClass"] = "WP143Saver"
    else:
        meta["NSPrincipalClass"] = "NSApplication"
        meta["LSApplicationCategoryType"] = "public.app-category.entertainment"
    with (contents / "Info.plist").open("xb") as f:
        plistlib.dump(meta, f)
    run("plutil", "-lint", contents/"Info.plist")
    run("codesign","--force","--sign","-","--timestamp=none",path)
    run("codesign","--verify","--strict","--all-architectures",path)


def build(exe, out):
    if sys.platform != "darwin":
        raise SystemExit("Build on macOS with Xcode and Apple's macOS SDK (or use the native macOS workflow).")
    packages = ("WinterPostcards-macOS-universal-player.zip", "WinterPostcards-macOS-universal-screensaver.zip")
    out.mkdir(parents=True, exist_ok=True)
    if any((out/name).exists() for name in (*packages, "SHA256SUMS", "WPVerify")):
        raise SystemExit("Use a fresh output directory to avoid overwriting a previous build.")
    os.environ["MACOSX_DEPLOYMENT_TARGET"] = "13.0"
    with tempfile.TemporaryDirectory(prefix="stage-",dir=out) as name:
        stage = Path(name)
        resources = stage/"Resources"
        run(sys.executable, ROOT/"tools"/"restore_assets.py", exe, "--runtime", resources/"runtime")
        shutil.copy2(ROOT/"Code"/"WinterJourney"/"distribution-notices.txt", resources)
        source = stage/"msl"
        run(sys.executable, HERE/"shaders"/"build.py", "--out", source)
        libs = resources/"shaders"
        libs.mkdir()
        for entry in SHADERS:
            air = stage/f"{entry}.air"
            run("xcrun","-sdk","macosx","metal","-std=macos-metal2.4","-mmacosx-version-min=13.0","-fno-fast-math",
                "-c", source/f"{entry}.metal","-o",air)
            run("xcrun","-sdk","macosx","metallib",air,"-o",libs/f"{entry}.metallib")

        flags = ["xcrun","--sdk","macosx","clang++","-std=c++17","-fobjc-arc","-O2",
                 "-DWINTER_JOURNEY","-mmacosx-version-min=13.0","-arch","x86_64","-arch","arm64"]
        engine = sorted((HERE/"engine").glob("*.mm"))
        if not engine:
            raise RuntimeError("Missing Mac engine sources")
        inputs = engine+[HERE/p for p in ("Stage.mm","App.mm","Saver.mm","tests/smoke.mm")]
        objects = {}
        for index, src in enumerate(inputs):
            obj = stage/f"{index}.o"
            run(*flags,"-c",src,"-o",obj)
            objects[src]=obj

        binaries = {}
        for executable, sources, saver in [
                ("WinterPostcards",engine+[HERE/"Stage.mm",HERE/"App.mm"],False),
                ("WinterPostcardsSaver",engine+[HERE/"Stage.mm",HERE/"Saver.mm"],True),
                ("WPVerify",engine+[HERE/"tests"/"smoke.mm"],False)]:
            binary=stage/executable
            frameworks = FRAMEWORKS+(("ScreenSaver",) if saver or executable=="WPVerify" else ())
            fw = [arg for framework in frameworks for arg in ("-framework",framework)]
            run(*flags,*(["-bundle"] if saver else []),*(objects[p] for p in sources),*fw,"-lz","-o",binary)
            run("lipo",binary,"-verify_arch",*ARCHES)
            for arch in ARCHES:
                details=subprocess.check_output(["otool","-arch",arch,"-l",binary],text=True)
                if not re.search(r"\bminos\s+13\.0(?:\.0)?\s",details):
                    raise RuntimeError(f"Incorrect minimum OS for {executable} {arch}")
                links=subprocess.check_output(["otool","-arch",arch,"-L",binary],text=True)
                for dep in re.findall(r"^\s+(.+?) \(compatibility version",links,re.M):
                    if not dep.startswith(("/System/Library/","/usr/lib/")):
                        raise RuntimeError(f"Non-system runtime dependency: {dep}")
            binaries[executable]=binary
        app, saver = stage/"Winter Postcards.app", stage/"Winter Postcards.saver"
        bundle(app,binaries["WinterPostcards"],resources,False)
        bundle(saver,binaries["WinterPostcardsSaver"],resources,True)
        run("codesign","--force","--sign","-","--timestamp=none",binaries["WPVerify"])
        shutil.copy2(binaries["WPVerify"],out/"WPVerify")
        for path, dest in zip((app,saver),packages):
            run("ditto","-c","-k","--keepParent",path,out/dest)
        (out/"SHA256SUMS").write_text("".join(f"{sha(out/p)}  {p}\n" for p in packages))
    print(f"Built {VERSION} universal2 archives on {platform.machine()}: {out}")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe",type=Path,help="path to the matching official Windows player (read as data only)")
    parser.add_argument("--out",type=Path,default=HERE/"build")
    args=parser.parse_args()
    build(args.exe.resolve(),args.out.resolve())
