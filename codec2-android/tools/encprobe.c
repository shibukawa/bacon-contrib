// Copyright 2026 bacon's authors. Apache-2.0.
//
// encprobe encodes frames of a moving picture with an encoder of the
// guest's MediaCodec, from byte buffers of YUV 4:2:0 (I420 or NV12, by the
// input format's stride and slice height), and writes what comes out
// (Annex B) to a file:
//
//     encprobe CODEC-NAME MIME WIDTH HEIGHT FRAMES OUT [i420|nv12]
//
// e.g. encprobe c2.bacon.hevc.encoder video/hevc 1280 720 120 /data/local/tmp/out.h265
// Build: $NDK/toolchains/llvm/prebuilt/*/bin/aarch64-linux-android29-clang
//        -O2 -o encprobe encprobe.c -lmediandk
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaFormat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The picture of frame n: bars that move, and a square of each corner's
// colour.
static void paint(uint8_t* y, uint8_t* u, uint8_t* v, int ystride, int cstride, int cstep, int w, int h, int n) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) y[j * ystride + i] = (uint8_t)(16 + ((i + n * 8) / 32 % 8) * 28);
    for (int j = 0; j < h / 2; j++)
        for (int i = 0; i < w / 2; i++) {
            u[j * cstride + i * cstep] = (uint8_t)(64 + (j * 128) / (h / 2));
            v[j * cstride + i * cstep] = (uint8_t)(64 + (i * 128) / (w / 2));
        }
}

int main(int argc, char** argv) {
    if (argc != 7 && argc != 8) {
        fprintf(stderr, "usage: encprobe CODEC-NAME MIME WIDTH HEIGHT FRAMES OUT [i420|nv12]\n");
        return 2;
    }
    const char *name = argv[1], *mime = argv[2];
    int w = atoi(argv[3]), h = atoi(argv[4]), frames = atoi(argv[5]);
    int nv12 = argc == 8 && strcmp(argv[7], "nv12") == 0;
    FILE* out = fopen(argv[6], "wb");
    if (!out) return perror(argv[6]), 1;
    AMediaCodec* c = AMediaCodec_createCodecByName(name);
    if (!c) return fprintf(stderr, "no codec %s\n", name), 1;
    AMediaFormat* f = AMediaFormat_new();
    AMediaFormat_setString(f, AMEDIAFORMAT_KEY_MIME, mime);
    AMediaFormat_setInt32(f, AMEDIAFORMAT_KEY_WIDTH, w);
    AMediaFormat_setInt32(f, AMEDIAFORMAT_KEY_HEIGHT, h);
    AMediaFormat_setInt32(f, AMEDIAFORMAT_KEY_COLOR_FORMAT, nv12 ? 21 : 19);  // YUV420SemiPlanar, YUV420Planar
    AMediaFormat_setInt32(f, AMEDIAFORMAT_KEY_BIT_RATE, 4000000);
    AMediaFormat_setInt32(f, AMEDIAFORMAT_KEY_FRAME_RATE, 30);
    AMediaFormat_setInt32(f, AMEDIAFORMAT_KEY_I_FRAME_INTERVAL, 1);
    media_status_t st = AMediaCodec_configure(c, f, NULL, NULL, AMEDIACODEC_CONFIGURE_FLAG_ENCODE);
    if (st != AMEDIA_OK) return fprintf(stderr, "configure: %d\n", st), 1;
    if ((st = AMediaCodec_start(c)) != AMEDIA_OK) return fprintf(stderr, "start: %d\n", st), 1;
    int sent = 0, got = 0, keys = 0, eos = 0;
    size_t bytes = 0;
    int idle = 0;
    while (!eos) {
        if (++idle == 300) fprintf(stderr, "stalled: %d frames sent, %d out\n", sent, got);
        if (sent <= frames) {
            ssize_t in = AMediaCodec_dequeueInputBuffer(c, 10000);
            if (in >= 0) {
                idle = 0;
                if (sent == frames) {
                    AMediaCodec_queueInputBuffer(c, in, 0, 0, sent * 33333LL, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM);
                } else {
                    size_t room;
                    uint8_t* b = AMediaCodec_getInputBuffer(c, in, &room);
                    AMediaFormat* inf = AMediaCodec_getInputFormat(c);
                    int32_t stride = w, slice = h;
                    AMediaFormat_getInt32(inf, "stride", &stride);
                    AMediaFormat_getInt32(inf, "slice-height", &slice);
                    if (sent == 0) printf("input: stride %d, slice-height %d\n", stride, slice);
                    AMediaFormat_delete(inf);
                    size_t ys = (size_t)stride * slice, need = ys + ys / 2;
                    if (room < need) return fprintf(stderr, "input of %zu bytes, want %zu\n", room, need), 1;
                    if (nv12)
                        paint(b, b + ys, b + ys + 1, stride, stride, 2, w, h, sent);
                    else
                        paint(b, b + ys, b + ys + ys / 4, stride, stride / 2, 1, w, h, sent);
                    AMediaCodec_queueInputBuffer(c, in, 0, need, sent * 33333LL, 0);
                }
                sent++;
            }
        }
        AMediaCodecBufferInfo info;
        ssize_t o = AMediaCodec_dequeueOutputBuffer(c, &info, 10000);
        if (o >= 0) {
            idle = 0;
            size_t sz;
            uint8_t* b = AMediaCodec_getOutputBuffer(c, o, &sz);
            fwrite(b + info.offset, 1, info.size, out);
            bytes += info.size;
            if (!(info.flags & AMEDIACODEC_BUFFER_FLAG_CODEC_CONFIG) && info.size > 0) {
                got++;
                if (info.flags & 1) keys++;  // BUFFER_FLAG_KEY_FRAME
            }
            eos = info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM;
            AMediaCodec_releaseOutputBuffer(c, o, false);
        } else if (o == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
            AMediaFormat* of = AMediaCodec_getOutputFormat(c);
            printf("output format: %s\n", AMediaFormat_toString(of));
            AMediaFormat_delete(of);
        }
    }
    printf("%s: %d frames in, %d out (%d keyframes), %zu bytes\n", name, frames, got, keys, bytes);
    AMediaCodec_stop(c);
    AMediaCodec_delete(c);
    fclose(out);
    return got == frames ? 0 : 1;
}
