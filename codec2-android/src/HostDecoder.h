// Copyright 2026 bacon's authors. Apache-2.0.
//
// HostDecoder is a decoder on bacon's host, reached through the "Media"
// sub-device of /dev/goldfish_address_space, as bacon serves it
// (internal/kernel/goldfish_media.go of bacon): a block of memory shared
// with the host, whose first 256 bytes are the parameters of an operation
// (u64 each) and the next 64 what the host returns; a ping
//
//     codec type << 56 | slot << 8 | operation
//
// hands an operation to the host and returns once it is done. The codec
// types are those of the Android Emulator (VP8 0, VP9 1, H.264 2, HEVC 3)
// and bacon's own (AV1 4). The input goes at 4 KiB, the pictures come back
// after it, YUV 4:2:0 planar (I420), tightly packed.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace android {

class HostDecoder {
  public:
    static constexpr uint8_t kH264 = 2, kHEVC = 3, kAV1 = 4;
    static constexpr size_t kMaxInput = 16 << 20;
    static constexpr int kMaxWidth = 4096, kMaxHeight = 4096;

    explicit HostDecoder(uint8_t codec) : mCodec(codec) {}
    ~HostDecoder() { close(); }

    // open makes the host's decoder (and opens the device, once).
    bool open(int width, int height);
    void close();
    bool isOpen() const { return mHandle != 0; }

    // decode sends one access unit (or the codec config: H.264's and
    // HEVC's parameter sets; an AV1 temporal unit), with the timestamp that
    // its picture comes back with. The host gives pictures out by their
    // timestamps (display order).
    bool decode(const uint8_t* data, size_t size, uint64_t timestamp);

    struct Picture {
        int width, height;
        uint64_t index;  // the timestamp it was sent with
        const uint8_t* i420;  // in the shared block, until the next operation
    };
    // picture gives the next picture that is ready, if there is one.
    bool picture(Picture* pic);

    // flush has the host give out what it holds; reset starts again.
    void flush();
    void reset(int width, int height);

  private:
    bool setup();
    bool ping(uint8_t op);
    uint64_t* params() { return reinterpret_cast<uint64_t*>(mMem); }
    const uint64_t* returned() const { return reinterpret_cast<const uint64_t*>(mMem + 256); }

    uint8_t mCodec;
    int mFd = -1;
    uint8_t* mMem = nullptr;
    uint64_t mOffset = 0;  // of the block, for mmap and the pings
    size_t mSize = 0;
    uint64_t mHandle = 0;
};

}  // namespace android
