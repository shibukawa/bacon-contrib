// A mixed workload for translated C: globals below 4 GB, the heap (brk and
// mmap), the stack, function pointers, qsort, setjmp/longjmp, signals,
// threads, atomics, TLS.
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static uint32_t table[1 << 16];
static __thread uint64_t tls_counter;
static atomic_long shared;
static jmp_buf jb;
static volatile sig_atomic_t got;

static double now(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static int cmp(const void *a, const void *b) {
	uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
	return x < y ? -1 : x > y;
}

static uint64_t fnv(const unsigned char *p, size_t n) {
	uint64_t h = 1469598103934665603ULL;
	for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ULL;
	return h;
}

typedef uint64_t (*op_t)(uint64_t);
static uint64_t op1(uint64_t x) { return x * 3 + 1; }
static uint64_t op2(uint64_t x) { return x >> 1; }
static uint64_t op3(uint64_t x) { return x ^ 0x5555; }
static op_t ops[] = {op1, op2, op3};

static void handler(int sig) {
	got++;
	if (got == 3) longjmp(jb, 7);
}

static void *worker(void *arg) {
	long n = (long)arg;
	for (long i = 0; i < n; i++) {
		atomic_fetch_add(&shared, 1);
		tls_counter++;
	}
	return (void *)(uintptr_t)tls_counter;
}

int main(int argc, char **argv) {
	long scale = argc > 1 ? atol(argv[1]) : 1;
	double t0 = now();
	uint64_t sum = 0;

	// Globals: an LCG into the table, then sort it.
	uint32_t x = 1;
	for (long r = 0; r < scale; r++) {
		for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) {
			x = x * 1103515245 + 12345;
			table[i] = x >> 8;
		}
		qsort(table, sizeof table / sizeof table[0], sizeof table[0], cmp);
		sum += fnv((unsigned char *)table, sizeof table);
	}
	double t1 = now();

	// The heap: many small allocations, linked and freed.
	for (long r = 0; r < scale * 20; r++) {
		struct node { struct node *next; char s[24]; } *head = NULL;
		for (int i = 0; i < 10000; i++) {
			struct node *n = malloc(sizeof *n);
			snprintf(n->s, sizeof n->s, "n%d", i);
			n->next = head;
			head = n;
		}
		while (head) {
			struct node *n = head->next;
			sum += strlen(head->s);
			free(head);
			head = n;
		}
	}
	char *big = malloc(8 << 20); // mmap
	memset(big, 'a', 8 << 20);
	sum += fnv((unsigned char *)big, 8 << 20);
	free(big);
	double t2 = now();

	// Calls through pointers.
	uint64_t v = 7;
	for (long i = 0; i < scale * 3000000; i++) v = ops[i % 3](v);
	sum += v;
	double t3 = now();

	// Signals and longjmp out of a handler.
	signal(SIGUSR1, handler);
	int j = setjmp(jb);
	if (j == 0) {
		for (;;) raise(SIGUSR1);
	}
	sum += j + got;

	// Threads, atomics, TLS.
	pthread_t th[4];
	for (long i = 0; i < 4; i++) pthread_create(&th[i], NULL, worker, (void *)(100000 * scale));
	for (int i = 0; i < 4; i++) {
		void *r;
		pthread_join(th[i], &r);
		sum += (uintptr_t)r;
	}
	sum += atomic_load(&shared);
	double t4 = now();

	printf("sum %llu\n", (unsigned long long)sum);
	fprintf(stderr, "sort %.3f heap %.3f calls %.3f threads %.3f total %.3f\n", t1 - t0, t2 - t1, t3 - t2, t4 - t3, t4 - t0);
	return 0;
}
