// Copyright 2026 bacon's authors. Apache-2.0.

#define LOG_TAG "C2BaconHostEncoder"
#include "HostEncoder.h"

#include <errno.h>
#include <fcntl.h>
#include <log/log.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

namespace android {

namespace {

// The driver's uapi (goldfish_address_space.h).
struct AllocateBlock {
    uint64_t size, offset, phys;
};
struct Ping {
    uint64_t offset, size, metadata;
    uint32_t version, waitFd, waitFlags, direction;
};
constexpr unsigned long kAllocateBlock = 0xc018470a;
constexpr unsigned long kDeallocateBlock = 0xc008470b;
constexpr unsigned long kPing = 0xc028470c;
constexpr uint64_t kSubdeviceMedia = 1;

enum Op : uint8_t { kInit = 0, kDestroy = 1, kEncode = 2, kGetPacket = 3, kFlush = 4 };

constexpr size_t kBlockSize = 4096 + HostEncoder::kMaxInput + HostEncoder::kMaxOutput;

}  // namespace

bool HostEncoder::setup() {
    if (mMem) return true;
    mFd = ::open("/dev/goldfish_address_space", O_RDWR | O_CLOEXEC);
    if (mFd < 0) {
        ALOGE("open /dev/goldfish_address_space: %s", strerror(errno));
        return false;
    }
    Ping p{};
    p.metadata = kSubdeviceMedia;  // the first ping names the sub-device
    if (ioctl(mFd, kPing, &p) < 0) {
        ALOGE("no Media sub-device: %s", strerror(errno));
        close();
        return false;
    }
    AllocateBlock b{kBlockSize, 0, 0};
    if (ioctl(mFd, kAllocateBlock, &b) < 0) {
        ALOGE("allocate a block of %zu: %s", kBlockSize, strerror(errno));
        close();
        return false;
    }
    void* m = mmap(nullptr, b.size, PROT_READ | PROT_WRITE, MAP_SHARED, mFd, b.offset);
    if (m == MAP_FAILED) {
        ALOGE("mmap the block: %s", strerror(errno));
        ioctl(mFd, kDeallocateBlock, &b.offset);
        close();
        return false;
    }
    mMem = static_cast<uint8_t*>(m);
    mOffset = b.offset;
    mSize = b.size;
    return true;
}

bool HostEncoder::ping(uint8_t op) {
    Ping p{};
    p.offset = mOffset;
    p.size = mSize;
    p.metadata = uint64_t(mCodec) << 56 | uint64_t(0) << 8 | op;  // slot 0
    if (ioctl(mFd, kPing, &p) < 0) {
        ALOGE("ping %d: %s", op, strerror(errno));
        return false;
    }
    return true;
}

bool HostEncoder::open(const Config& c) {
    if (mHandle) return true;
    if (!setup()) return false;
    uint64_t* in = params();
    memset(in, 0, 256);
    in[0] = 1;  // version
    in[1] = c.width;
    in[2] = c.height;
    in[3] = c.bitrate;
    in[4] = uint64_t(c.frameRate * 1000 + 0.5);
    in[5] = c.keyframeInterval;
    in[6] = c.cbr ? 1 : 0;
    in[7] = c.profile;
    if (!ping(kInit)) return false;
    mHandle = returned()[0];
    if (!mHandle) ALOGE("the host has no encoder for %dx%d", c.width, c.height);
    return mHandle != 0;
}

void HostEncoder::close() {
    if (mHandle && mMem) {
        params()[0] = mHandle;
        ping(kDestroy);
    }
    mHandle = 0;
    if (mMem) {
        munmap(mMem, mSize);
        mMem = nullptr;
        ioctl(mFd, kDeallocateBlock, &mOffset);
    }
    if (mFd >= 0) {
        ::close(mFd);
        mFd = -1;
    }
}

bool HostEncoder::encode(size_t size, Format f, uint64_t timestamp, bool keyframe) {
    if (!mHandle || size > kMaxInput) return false;
    uint64_t* in = params();
    in[0] = mHandle;
    in[1] = kInputAt;
    in[2] = size;
    in[3] = timestamp;
    in[4] = keyframe ? 1 : 0;
    in[5] = f;
    if (!ping(kEncode)) return false;
    return int64_t(returned()[0]) == 0;
}

bool HostEncoder::packet(Packet* p) {
    if (!mHandle) return false;
    uint64_t* in = params();
    in[0] = mHandle;
    in[1] = kOutputAt;
    in[2] = kMaxOutput;
    if (!ping(kGetPacket)) return false;
    const uint64_t* out = returned();
    int64_t n = int64_t(out[0]);
    if (n <= 0) return false;
    p->data = mMem + kOutputAt;
    p->size = size_t(n);
    p->timestamp = out[1];
    p->keyframe = (out[2] & 1) != 0;
    return true;
}

void HostEncoder::flush() {
    if (!mHandle) return;
    params()[0] = mHandle;
    ping(kFlush);
}

}  // namespace android
