// Copyright 2026 bacon's authors. Apache-2.0.
//
// HostEncoder is an encoder on bacon's host, reached as HostDecoder is
// (the Media sub-device of /dev/goldfish_address_space), with bacon's own
// encoder types (H.264 5, HEVC 6) and operations
// (internal/kernel/goldfish_media_enc.go of bacon): frames go in tightly
// packed, NV12 or RGBA/BGRA; Annex B access units come out in decode order,
// the parameter sets before each keyframe.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace android {

class HostEncoder {
  public:
    static constexpr uint8_t kH264 = 5, kHEVC = 6;
    enum Format : uint64_t { kNV12 = 0, kRGBA = 1, kBGRA = 2 };
    // A frame of RGBA of 3840x2160 at most, and its packet.
    static constexpr size_t kMaxInput = 3840 * 2160 * 4;
    static constexpr size_t kMaxOutput = 16 << 20;

    struct Config {
        int width, height;
        uint32_t bitrate;        // bits per second
        double frameRate;
        uint32_t keyframeInterval;  // frames; 0 the host's
        bool cbr;
        int profile;             // 0 the host's, 1 baseline, 2 main, 3 high
    };

    explicit HostEncoder(uint8_t codec) : mCodec(codec) {}
    ~HostEncoder() { close(); }

    bool open(const Config& c);
    void close();
    bool isOpen() const { return mHandle != 0; }

    // input is where a frame of size bytes goes before encode.
    uint8_t* input() { return mMem ? mMem + kInputAt : nullptr; }
    bool encode(size_t size, Format f, uint64_t timestamp, bool keyframe);

    struct Packet {
        const uint8_t* data;  // in the shared block, until the next operation
        size_t size;
        uint64_t timestamp;
        bool keyframe;
    };
    bool packet(Packet* p);
    void flush();

  private:
    static constexpr uint64_t kInputAt = 4096;
    static constexpr uint64_t kOutputAt = kInputAt + kMaxInput;

    bool setup();
    bool ping(uint8_t op);
    uint64_t* params() { return reinterpret_cast<uint64_t*>(mMem); }
    const uint64_t* returned() const { return reinterpret_cast<const uint64_t*>(mMem + 256); }

    uint8_t mCodec;
    int mFd = -1;
    uint8_t* mMem = nullptr;
    uint64_t mOffset = 0;
    size_t mSize = 0;
    uint64_t mHandle = 0;
};

}  // namespace android
