// Copyright 2026 bacon's authors. Apache-2.0.

#define LOG_TAG "C2BaconHostDecoder"
#include "HostDecoder.h"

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

enum Op : uint8_t { kInit = 0, kDestroy = 1, kDecode = 2, kGetImage = 3, kFlush = 4, kReset = 5 };

constexpr uint64_t kInputAt = 4096;
constexpr uint64_t kOutputAt = kInputAt + HostDecoder::kMaxInput;
constexpr size_t kBlock = kOutputAt + size_t(HostDecoder::kMaxWidth) * HostDecoder::kMaxHeight * 3 / 2;

constexpr uint64_t kVersionCopy = 100;  // pictures copied into the block

}  // namespace

bool HostDecoder::setup() {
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
    AllocateBlock b{kBlock, 0, 0};
    if (ioctl(mFd, kAllocateBlock, &b) < 0) {
        ALOGE("allocate a block of %zu: %s", kBlock, strerror(errno));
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

bool HostDecoder::ping(uint8_t op) {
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

bool HostDecoder::open(int width, int height) {
    if (mHandle) return true;
    if (!setup()) return false;
    uint64_t* in = params();
    memset(in, 0, 256);
    in[0] = kVersionCopy;
    in[1] = width;
    in[2] = height;
    in[3] = width;
    in[4] = height;
    in[5] = 0;  // YUV420P
    if (!ping(kInit)) return false;
    mHandle = returned()[0];
    if (!mHandle) ALOGE("the host has no decoder");
    return mHandle != 0;
}

void HostDecoder::close() {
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

bool HostDecoder::decode(const uint8_t* data, size_t size, uint64_t index) {
    if (!mHandle || size > kMaxInput) return false;
    memcpy(mMem + kInputAt, data, size);
    uint64_t* in = params();
    in[0] = mHandle;
    in[1] = kInputAt;
    in[2] = size;
    in[3] = index;
    if (!ping(kDecode)) return false;
    return int64_t(returned()[1]) == 0;
}

bool HostDecoder::picture(Picture* pic) {
    if (!mHandle) return false;
    uint64_t* in = params();
    in[0] = mHandle;
    in[1] = kOutputAt;
    in[2] = uint64_t(-1);  // no color buffer
    if (!ping(kGetImage)) return false;
    const uint64_t* out = returned();
    int64_t n = int64_t(out[0]);
    if (n <= 0) return false;
    pic->width = int(out[1]);
    pic->height = int(out[2]);
    pic->index = out[3];
    pic->i420 = mMem + kOutputAt;
    return uint64_t(n) == uint64_t(pic->width) * pic->height * 3 / 2;
}

void HostDecoder::flush() {
    if (!mHandle) return;
    params()[0] = mHandle;
    ping(kFlush);
}

void HostDecoder::reset(int width, int height) {
    if (!mHandle) return;
    uint64_t* in = params();
    in[0] = mHandle;
    in[1] = width;
    in[2] = height;
    in[3] = width;
    in[4] = height;
    in[5] = 0;
    ping(kReset);
}

}  // namespace android
