#pragma once
#import <Metal/Metal.h>
#include <cstdint>
#include <memory>
#include <string>

namespace wpmac {
// Build: compile engine/*.mm as Objective-C++17 with ARC, link Foundation,
// Metal and the system zlib (-lz). Load offline shaders/ID.metallib (main0)
// and runtime/ID.bin from Resources. No Direct3D or third-party runtime.
// Call serially. resources is the bundle's Resources directory, not the bundle URL.
// width/height specify the internal postcard resolution (normally 1920x900 or
// 640x300); the destination can be a different size and is fitted on each draw.
// Construction and rendering throw std::runtime_error with resource/GPU details.
class Show {
public:
    Show(id<MTLDevice> device, NSURL *resources, int width, int height, uint32_t seed);
    ~Show();
    Show(const Show&) = delete;
    Show& operator=(const Show&) = delete;

    // Both calls complete GPU writes before returning. Output must be a single-
    // sample BGRA8Unorm_sRGB 2D render target on the same device. The caller
    // may present it immediately or blit it to a shared readback buffer.
    void frame(double wallSeconds, id<MTLTexture> output);
    void sample(int story, int plate, double clock, uint32_t seed, id<MTLTexture> output);
    id<MTLCommandQueue> queue() const;
    void key(char key);
    std::string status() const;
    bool garage = false;
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
