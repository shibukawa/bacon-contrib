// mdprobe [-s] FILE [MIME|CODEC]: decodes the video of FILE with the decoder Android
// picks for its type (or MIME), to byte buffers, and tells which decoder
// it was, how many pictures came out, how long it took and a checksum of
// the first picture's luma. With -s it decodes to a Surface (an
// AImageReader's window, as video playback does) and counts the pictures
// that reach it. For bacon's Android images, where the
// emulator's decoders (c2.goldfish.*) decode on the host's hardware.
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaExtractor.h>
#include <media/NdkImageReader.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static double now(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(int argc, char **argv) {
	int surface = argc > 1 && !strcmp(argv[1], "-s");
	if (surface) { argv++; argc--; }
	if (argc < 2) { fprintf(stderr, "usage: mdprobe FILE [MIME|CODEC]\n"); return 2; }
	int fd = open(argv[1], O_RDONLY);
	struct stat st;
	if (fd < 0 || fstat(fd, &st)) { perror(argv[1]); return 1; }
	AMediaExtractor *ex = AMediaExtractor_new();
	if (AMediaExtractor_setDataSourceFd(ex, fd, 0, st.st_size) != AMEDIA_OK) { fprintf(stderr, "extractor failed\n"); return 1; }
	int track = -1; const char *mime = NULL; AMediaFormat *fmt = NULL;
	for (size_t i = 0; i < AMediaExtractor_getTrackCount(ex); i++) {
		AMediaFormat *f = AMediaExtractor_getTrackFormat(ex, i);
		const char *m;
		if (AMediaFormat_getString(f, AMEDIAFORMAT_KEY_MIME, &m) && !strncmp(m, "video/", 6)) { track = i; mime = m; fmt = f; break; }
		AMediaFormat_delete(f);
	}
	if (track < 0) { fprintf(stderr, "no video track\n"); return 1; }
	AMediaExtractor_selectTrack(ex, track);
	// A second argument names the codec (c2.goldfish.h264.decoder) or the type.
	AMediaCodec *c = argc > 2 && !strncmp(argv[2], "c2.", 3) ? AMediaCodec_createCodecByName(argv[2])
		: AMediaCodec_createDecoderByType(argc > 2 ? argv[2] : mime);
	if (!c) { fprintf(stderr, "no decoder for %s\n", mime); return 1; }
	char *name = NULL;
	AMediaCodec_getName(c, &name);
	printf("track %d %s, decoder %s\n", track, mime, name ? name : "?");
	fflush(stdout);
	AImageReader *reader = NULL; ANativeWindow *win = NULL; int shown = 0;
	if (surface) {
		int32_t vw = 0, vh = 0;
		AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_WIDTH, &vw);
		AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_HEIGHT, &vh);
		// What a video's Surface has: the GPU samples the pictures.
		if (AImageReader_newWithUsage(vw, vh, AIMAGE_FORMAT_PRIVATE, AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE, 4, &reader) != AMEDIA_OK ||
		    AImageReader_getWindow(reader, &win) != AMEDIA_OK) { fprintf(stderr, "image reader failed\n"); return 1; }
		printf("decoding to a Surface of %dx%d\n", vw, vh);
		fflush(stdout);
	}
	if (AMediaCodec_configure(c, fmt, win, NULL, 0) != AMEDIA_OK || AMediaCodec_start(c) != AMEDIA_OK) { fprintf(stderr, "configure/start failed\n"); return 1; }
	double t0 = now();
	int in_done = 0, frames = 0; unsigned long sum = 0; int w = 0, h = 0;
	while (1) {
		if (!in_done) {
			ssize_t ib = AMediaCodec_dequeueInputBuffer(c, 10000);
			if (ib >= 0) {
				size_t cap; uint8_t *buf = AMediaCodec_getInputBuffer(c, ib, &cap);
				ssize_t n = AMediaExtractor_readSampleData(ex, buf, cap);
				if (n < 0) { AMediaCodec_queueInputBuffer(c, ib, 0, 0, 0, AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM); in_done = 1; }
				else { AMediaCodec_queueInputBuffer(c, ib, 0, n, AMediaExtractor_getSampleTime(ex), 0); AMediaExtractor_advance(ex); }
			}
		}
		AMediaCodecBufferInfo info;
		ssize_t ob = AMediaCodec_dequeueOutputBuffer(c, &info, 10000);
		if (ob >= 0) {
			if (info.size > 0) {
				if (!frames && !surface) {
					size_t cap; uint8_t *buf = AMediaCodec_getOutputBuffer(c, ob, &cap);
					for (int i = 0; i < info.size && i < 1 << 20; i++) sum += buf[info.offset + i];
					// MDPROBE_DUMP=FILE: the first picture's bytes, as the decoder gave them.
					const char *dump = getenv("MDPROBE_DUMP");
					FILE *f = dump ? fopen(dump, "wb") : NULL;
					if (f) { fwrite(buf + info.offset, 1, info.size, f); fclose(f); }
				}
				frames++;
			}
			AMediaCodec_releaseOutputBuffer(c, ob, surface && info.size > 0);
			if (surface) {
				AImage *img;
				while (AImageReader_acquireLatestImage(reader, &img) == AMEDIA_OK) { shown++; AImage_delete(img); }
			}
			if (info.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) break;
		} else if (ob == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
			AMediaFormat *of = AMediaCodec_getOutputFormat(c);
			AMediaFormat_getInt32(of, AMEDIAFORMAT_KEY_WIDTH, &w);
			AMediaFormat_getInt32(of, AMEDIAFORMAT_KEY_HEIGHT, &h);
			AMediaFormat_delete(of);
		}
		if (now() - t0 > 60) { fprintf(stderr, "timed out\n"); break; }
	}
	double dt = now() - t0;
	printf("%d pictures of %dx%d in %.2f s (%.1f per second), first picture's checksum %lu\n", frames, w, h, dt, frames / dt, sum);
	if (surface)
		printf("%d pictures reached the Surface\n", shown);
	AMediaCodec_stop(c); AMediaCodec_delete(c);
	return frames > 0 ? 0 : 1;
}
