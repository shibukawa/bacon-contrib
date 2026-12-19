// dyn.c: a C program linked dynamically and not PIE (gcc -no-pie), for the
// stub's translation of such executables: calls into libc, callbacks from
// it (qsort, bsearch, pthread_create, atexit, signal handlers), the
// program's data and strings handed to libc, setjmp/longjmp across libc.
// stdout is deterministic; timings go to stderr.
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static double now(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static int cmp(const void *a, const void *b) {
	int x = *(const int *)a, y = *(const int *)b;
	return (x > y) - (x < y);
}

static int table[100000];
static const char *names[] = {"alpha", "bravo", "charlie", "delta", "echo", "foxtrot"};

static void *worker(void *arg) {
	long *r = arg;
	char buf[64];
	for (int i = 0; i < 20000; i++) {
		snprintf(buf, sizeof buf, "%s-%d", names[i % 6], i);
		*r += strlen(buf);
	}
	return NULL;
}

static volatile sig_atomic_t got;
static void handler(int sig) { got += sig; }

static jmp_buf jb;
static void segv(int sig) { longjmp(jb, 1); }

static void bye(void) { printf("atexit ran\n"); }

int main(int argc, char **argv) {
	double t0 = now(), t;
	atexit(bye);

	t = now();
	unsigned s = 1;
	for (int i = 0; i < 100000; i++) {
		s = s * 1103515245 + 12345;
		table[i] = s >> 8;
	}
	qsort(table, 100000, sizeof table[0], cmp);
	long sum = 0;
	for (int i = 0; i < 100000; i += 997) sum += table[i] % 1000;
	int key = table[4242];
	int *f = bsearch(&key, table, 100000, sizeof table[0], cmp);
	printf("qsort %ld found %d\n", sum, f != NULL && *f == key);
	fprintf(stderr, "qsort: %.3f s\n", now() - t);

	t = now();
	pthread_t th[4];
	long r[4] = {0};
	for (int i = 0; i < 4; i++) pthread_create(&th[i], NULL, worker, &r[i]);
	for (int i = 0; i < 4; i++) pthread_join(th[i], NULL);
	printf("threads %ld\n", r[0] + r[1] + r[2] + r[3]);
	fprintf(stderr, "threads: %.3f s\n", now() - t);

	t = now();
	signal(SIGUSR1, handler);
	for (int i = 0; i < 1000; i++) raise(SIGUSR1);
	printf("signals %d\n", (int)got);
	signal(SIGSEGV, segv);
	if (setjmp(jb) == 0) {
		*(volatile int *)16 = 1;
		printf("no fault?\n");
	} else {
		printf("segv caught\n");
	}
	fprintf(stderr, "signals: %.3f s\n", now() - t);

	t = now();
	char line[256];
	long n = 0;
	for (int i = 0; i < 200000; i++) {
		int k = snprintf(line, sizeof line, "%s %d %s", names[i % 6], i, names[(i + 1) % 6]);
		n += k + (strstr(line, "echo") != NULL) + (int)strcspn(line, " ");
	}
	printf("strings %ld\n", n);
	fprintf(stderr, "strings: %.3f s\n", now() - t);
	fprintf(stderr, "total: %.3f s\n", now() - t0);
	return 0;
}
