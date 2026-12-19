// Signal handlers on an alternate stack in .bss (below 4 GB), and a
// SIGSEGV caught and returned from with siglongjmp.
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

static char altstack[64 * 1024];
static sigjmp_buf jb;
static volatile int hits;

static void on_usr1(int sig) {
	char buf[256];
	snprintf(buf, sizeof buf, "usr1 on %p", (void *)&buf);
	hits += strlen(buf) > 0;
}

static void on_segv(int sig) {
	hits += 100;
	siglongjmp(jb, 1);
}

int main(void) {
	stack_t ss = {.ss_sp = altstack, .ss_size = sizeof altstack};
	sigaltstack(&ss, NULL);
	struct sigaction sa = {0};
	sa.sa_handler = on_usr1;
	sa.sa_flags = SA_ONSTACK;
	sigaction(SIGUSR1, &sa, NULL);
	sa.sa_handler = on_segv;
	sigaction(SIGSEGV, &sa, NULL);
	for (int i = 0; i < 20; i++) raise(SIGUSR1);
	if (sigsetjmp(jb, 1) == 0) {
		volatile int *p = (int *)16;
		*p = 1;
	}
	if (sigsetjmp(jb, 1) == 0) {
		volatile long *p = (long *)0x1234567;
		printf("%ld\n", *p);
	}
	printf("hits %d\n", hits);
	return 0;
}
