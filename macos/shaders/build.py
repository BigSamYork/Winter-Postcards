#!/usr/bin/env python3
"""Translate the 1.4.3 player shaders; see README.md for the Metal interface."""

import argparse
import json
import re
import shutil
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
RINK = ROOT / "Code/RibbonRink/rink.hlsl"
FOREST = ROOT / "Code/GlacierElves/workshop.hlsl"
JOURNEY = ROOT / "Code/WinterJourney/journey.hlsl"

# player.rc ID: (source, build.cmd entry point, preprocessor definitions...)
JOBS = {
    102: (RINK, "actorVS", "RINK_FESTIVE"),
    103: (RINK, "actorPS", "RINK_FESTIVE", "RINK_NOVELTY"),
    104: (RINK, "quadVS"),
    105: (RINK, "icePS"),
    106: (RINK, "copyPS"),
    112: (FOREST, "forestVS"),
    113: (FOREST, "forestPS", "WINTER_COMBINED"),
    115: (FOREST, "forestComposite", "WINTER_COMBINED"),
    122: (JOURNEY, "journeyVS"),
    123: (JOURNEY, "journeyPS"),
    125: (JOURNEY, "stageComposite"),
    126: (JOURNEY, "atmospherePS"),
    127: (JOURNEY, "dissolvePS"),
    151: (FOREST, "forestPS"),
}

# CPU ABI, in units of 16 bytes (negative counts denote uint4 tile masks).
# Params, Studio, YetiBatch, KidBatch, sled_hill::Batch, respectively.
LAYOUTS = {
    "Scene": (0, (("joint", 51), ("place", 1), ("drawInfo", 1), ("viewport", 1),
                  ("contacts", 6), ("facial", 1), ("eyeMark", 1))),
    "Stage": (1, (("lens", 1), ("keyLight", 1), ("weather", 1), ("site", 1),
                  ("radiance", 1), ("hearth", 1), ("printInfo", 1))),
    "YetiSnow": (2, (("yetiLens", 1), ("yetiBins", -64), ("yetiSoles", 128))),
    "SnowballBoots": (3, (("kidLens", 1), ("kidCells", -64), ("kidSoles", 128))),
    "SledHillSnow": (4, (("hillLens", 1), ("hillCells", -128), ("hillMarks", 256))),
}
TEXTURES = {"tex": 0, "detail": 1, "mirrorMap": 2, "shadowMap": 3, "figuresMap": 4,
            "snowCutterMap": 7, "snowSledMap": 8, "noveltyKnit": 9, "hearthPhoto": 10,
            "terrainMask": 11, "canyonRiverField": 12, "townSign": 13, "streetDepth": 14,
            "shoreSheet": 15}
VERTEX = {"p": (0, "vec3"), "n": (1, "vec3"), "uv": (2, "vec2"),
          "weight": (3, "vec4"), "bone": (4, "uvec4")}
HIT = {"world": (0, "vec3"), "n": (1, "vec3"), "uv": (2, "vec2"), "local": (3, "vec3")}
QUAD = {"uv": (0, "vec2")}
MESH_IDS = {102, 103, 112, 113, 122, 123, 151}


def check(actual, expected, what):
    if actual != expected:
        raise ValueError(f"{what}: expected {expected!r}, got {actual!r}")


def check_interface(resources, contract, allow_unused=False):
    fields = {r["name"].split(".")[-1]: (r["location"], r["type"]) for r in resources}
    if allow_unused:
        contract = {k: v for k, v in contract.items() if k in fields}
    check(fields, contract, "stage interface")


def check_layout(resource, reflection):
    name = resource["name"]
    _, layout = LAYOUTS[name]
    fields = reflection["types"][resource["type"]]["members"]
    check(len(fields), len(layout), f"{name} field count")
    offset = 0
    for member, (key, count) in zip(fields, layout):
        length = abs(count)
        actual = (member["name"], member["type"], member["offset"],
                  member.get("array", []), member.get("array_stride"))
        expected = (key, "vec4" if count > 0 else "uvec4", offset,
                    [length] if length > 1 else [], 16 if length > 1 else None)
        check(actual, expected, f"{name}.{key}")
        offset += length * 16
    check(resource["block_size"], offset, f"{name} byte size")


def verify(shader_id, entry, stage, reflection, msl):
    check([(e["name"], e["mode"]) for e in reflection["entryPoints"]],
          [(entry, stage)], "SPIR-V entry")
    check(re.findall(r"^(vertex|fragment|kernel)\s+\w+\s+(\w+)\(", msl, re.M),
          [("vertex" if stage == "vert" else "fragment", "main0")], "Metal entry")
    inputs = reflection.get("inputs", [])
    outputs = reflection.get("outputs", [])
    varying = HIT if shader_id in MESH_IDS else QUAD
    if stage == "vert":
        check_interface(inputs, VERTEX if shader_id in MESH_IDS else {})
        check_interface(outputs, varying)
        check(sorted(map(int, re.findall(r"\[\[attribute\((\d+)\)\]\]", msl))),
              sorted(r["location"] for r in inputs), "Metal vertex attributes")
    else:
        check_interface(inputs, varying, allow_unused=True)
        check([(r["location"], r["type"]) for r in outputs], [(0, "vec4")], "color output")
    check(sorted(map(int, re.findall(r"\[\[user\(locn(\d+)\)\]\]", msl))),
          sorted(r["location"] for r in (outputs if stage == "vert" else inputs)),
          "Metal interstage locations")

    signature_resources = []
    for group, kind, slots in (
        ("ubos", "buffer", {name: v[0] for name, v in LAYOUTS.items()}),
        ("separate_images", "texture", TEXTURES),
        ("separate_samplers", "sampler", {"linearClamp": 0}),
    ):
        for r in reflection.get(group, []):
            name, slot = r["name"], r["binding"]
            check((r["set"], slot), (0, slots[name]), f"{entry} {name} SPIR-V register")
            decl = re.escape(name)
            if group == "ubos":
                check_layout(r, reflection)
                decl = rf"constant\s+{decl}\s*&\s*\w+"
            elif group == "separate_images":
                texture_type = {"snowCutterMap": "utexture2DArray",
                                "snowSledMap": "utexture2D"}.get(name, "texture2D")
                check(r["type"], texture_type, name)
            if not re.search(rf"\b{decl}\s*\[\[{kind}\({slot}\)\]\]", msl):
                raise ValueError(f"{name}: missing Metal {kind}({slot})")
            signature_resources.append((kind, slot))
    actual = [(kind, int(slot)) for kind, slot in
              re.findall(r"\[\[(buffer|texture|sampler)\((\d+)\)\]\]", msl)]
    check(sorted(actual), sorted(signature_resources), "Metal resources")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=ROOT / "out/macos-shaders")
    parser.add_argument("--glslang", default=shutil.which("glslangValidator") or "glslang")
    parser.add_argument("--spirv-cross", default="spirv-cross")
    args = parser.parse_args()
    evidence = args.out / "reflection"
    evidence.mkdir(parents=True, exist_ok=True)
    for shader_id, (src, entry, *defines) in JOBS.items():
        stage = "vert" if entry.endswith("VS") else "frag"
        spv = evidence / f"{shader_id}.spv"
        info = evidence / f"{shader_id}.json"
        print(f"{shader_id}: {entry}", flush=True)
        # No invert-y / clipspace-fixup: D3D and Metal use the same picture
        # orientation and [0,1] depth. Do not apply a second UV conversion.
        subprocess.run([args.glslang, "-D", "-V", "--target-env", "vulkan1.1",
                        "--hlsl-offsets", "--hlsl-iomap", "-S", stage, "-e", entry,
                        *(f"-D{d}=1" for d in defines), "-o", spv, src], check=True)
        subprocess.run([args.spirv_cross, spv, "--reflect", "--output", info], check=True)
        msl = subprocess.check_output(
            [args.spirv_cross, spv, "--msl", "--msl-version", "20400",
             "--msl-decoration-binding", "--rename-entry-point", entry, "main0", stage])
        verify(shader_id, entry, stage, json.loads(info.read_bytes()), msl.decode("utf-8"))
        (args.out / f"{shader_id}.metal").write_bytes(msl.replace(b"\r\n", b"\n"))
    print(f"Verified {len(JOBS)} Metal shaders in {args.out}")


if __name__ == "__main__":
    main()
