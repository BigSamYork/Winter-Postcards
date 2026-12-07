# Metal shader build

From the repository root on the macOS builder:

```sh
brew install glslang spirv-cross
python3 macos/shaders/build.py --out out/macos-shaders
```

The script compiles the original HLSL sources without a Windows SDK or restored
artwork. It checks each SPIR-V interface and constant-buffer layout against the
player ABI, then checks the actual MSL attributes, varyings, and resource
indices. The output contains 14 `<id>.metal` files and the compiler evidence
(`reflection/<id>.spv` and `reflection/<id>.json`). For identical generated
source, use the same tool versions; `--glslang` and `--spirv-cross` accept
explicit executable paths. The verified combination is glslang 16.7.0 (with its
HLSL front end and optimizer enabled) and SPIRV-Cross `vulkan-sdk-1.4.363.0`.

Each source exports **one `main0`**. Do not link the 14 entry points together.
To build separate libraries with Apple's Metal toolchain:

```sh
set -e
for src in out/macos-shaders/*.metal; do
    stem=${src%.metal}
    xcrun -sdk macosx metal -std=macos-metal2.4 -mmacosx-version-min=13.0 \
        -fno-fast-math -c "$src" -o "$stem.air"
    xcrun -sdk macosx metallib "$stem.air" -o "$stem.metallib"
done
```

## Renderer ABI

Mesh attributes 0–4 are float3 position, float3 normal, float2 UV, float4
weights and **non-normalized** uchar4 bone indices, at byte offsets 0, 12, 24,
32, 48 (stride 52). Bind this stream at a separate buffer index, e.g. 30.
Quad VS 104 uses only `vertex_id`; draw three vertices starting at zero.
Mesh user locations 0–3 are world position, normal, UV and local position;
quad UV is at location 0. No texture-coordinate inversion, negative viewport
height, or clip-space depth conversion: the original quad places UV (0,0) at
the top-left and the original camera produces depth in [0,1].

These are **stage-local** register indices, not consecutive Metal argument
numbers. All fragments use sampler 0. No vertex stage needs textures or samplers.

| ID | Stage | Buffers | Textures |
|---:|:------|:--------|:---------|
| 102 | vertex | 0 | – |
| 103 | fragment | 0 | 0,1,9 |
| 104 | vertex | – | – |
| 105 | fragment | 0 | 0,1,2,3,4 |
| 106 | fragment | – | 0 |
| 112 | vertex | 0 | – |
| 113, 151 | fragment | 0 | 0,1,2 |
| 115 | fragment | 0,2 | 0,1,3,4 |
| 122 | vertex | 0,1 | – |
| 123 | fragment | 0,1 | 0,1,2,11,14 |
| 125 | fragment | 1,2,3,4 | 0,1,2,3,4,7,8,10,12,13,15 |
| 126 | fragment | 1 | 0,1,2,3,4,10 |
| 127 | fragment | 1 | 0,1 |

Buffer 0 (`Params`) is 992 bytes. `joint`, `place`, `pass`, `viewport`,
`contacts`, `face`, `eye` start at 0, 816, 832, 848, 864, 960, 976.
Buffer 1 (`Studio`) is seven consecutive float4s, 112 bytes total.
For buffers 2 and 3, lens/count, tile masks and stamps start at 0, 16, 1040;
total 3088 bytes each. For buffer 4, those offsets are 0, 16, 2064;
total 6160 bytes. The masks are uint4, stride 16. Provide a real `MTLBuffer`
for buffer 4 (too large for `setFragmentBytes`). Bind valid zero-count buffers
when a snow pass is inactive. Textures 7/8 are unsigned integer 2D-array/2D,
respectively, not normalized color textures.
