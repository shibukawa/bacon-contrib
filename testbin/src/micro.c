// Micro benchmarks for the translation: memory below 4 GB, jump tables,
// calls and returns. The times go to standard error; standard output is the
// same on every run.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static uint32_t arr[1 << 20];
static uint32_t next[1 << 16];

__attribute__((noinline)) static uint64_t f(uint64_t x) { return x * 3 + (x >> 7); }

__attribute__((noinline)) static uint64_t vm(const uint8_t *code, long n) {
	uint64_t acc = 0;
	for (long i = 0; i < n; i++) {
		switch (code[i & 255]) {
		case 0: acc += 1; break;
		case 1: acc ^= acc << 3; break;
		case 2: acc -= 7; break;
		case 3: acc = acc * 5; break;
		case 4: acc >>= 1; break;
		case 5: acc += i; break;
		case 6: acc |= 9; break;
		case 7: acc &= ~(uint64_t)0xF0; break;
		}
	}
	return acc;
}

int main(void) {
	double t;
	uint64_t s = 0;
	// Streaming over .bss.
	t = now();
	for (int r = 0; r < 100; r++)
		for (int i = 0; i < 1 << 20; i++) arr[i] += i ^ r;
	for (int i = 0; i < 1 << 20; i++) s += arr[i];
	fprintf(stderr, "stream  %.3f\n", now() - t);
	// Pointer chasing in .bss.
	for (int i = 0; i < 1 << 16; i++) next[i] = (i * 40503u + 1) & 0xFFFF;
	t = now();
	uint32_t p = 0;
	for (long i = 0; i < 30000000; i++) p = next[p];
	s += p;
	fprintf(stderr, "chase   %.3f\n", now() - t);
	// Pointer chasing in the heap (brk).
	uint32_t *h = malloc(sizeof(uint32_t) << 16);
	for (int i = 0; i < 1 << 16; i++) h[i] = next[i];
	t = now();
	p = 0;
	for (long i = 0; i < 30000000; i++) p = h[p];
	s += p;
	fprintf(stderr, "hchase  %.3f\n", now() - t);
	// Jump table.
	uint8_t code[256];
	for (int i = 0; i < 256; i++) code[i] = (i * 7 + i / 3) & 7;
	t = now();
	s += vm(code, 50000000);
	fprintf(stderr, "switch  %.3f\n", now() - t);
	// Calls and returns.
	t = now();
	uint64_t x = 1;
	for (long i = 0; i < 50000000; i++) x = f(x);
	s += x;
	fprintf(stderr, "call    %.3f\n", now() - t);
	printf("sum %llu\n", (unsigned long long)s);
}
