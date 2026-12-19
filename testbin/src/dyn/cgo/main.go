package main

/*
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>

static int cmp(const void *a, const void *b) {
	int x = *(const int *)a, y = *(const int *)b;
	return (x > y) - (x < y);
}

static long sortsum(int n) {
	int *v = malloc(n * sizeof(int));
	unsigned s = 1;
	for (int i = 0; i < n; i++) { s = s * 1103515245 + 12345; v[i] = s >> 8; }
	qsort(v, n, sizeof(int), cmp);
	long sum = 0;
	for (int i = 0; i < n; i += n / 16) sum += v[i] % 1000;
	free(v);
	return sum;
}

static int clen(const char *s) { return strlen(s); }

static void *worker(void *arg) {
	long *p = arg;
	char buf[64];
	for (int i = 0; i < 1000; i++) { snprintf(buf, sizeof buf, "%d-%s", i, "x"); *p += strlen(buf); }
	return NULL;
}

static long threads(void) {
	pthread_t t[4];
	long r[4] = {0};
	for (int i = 0; i < 4; i++) pthread_create(&t[i], NULL, worker, &r[i]);
	for (int i = 0; i < 4; i++) pthread_join(t[i], NULL);
	return r[0] + r[1] + r[2] + r[3];
}

extern int goAdd(int, int);
static int callGo(int n) {
	int s = 0;
	for (int i = 0; i < n; i++) s = goAdd(s, i) & 0xffff;
	return s;
}
*/
import "C"

import (
	"crypto/sha256"
	"fmt"
	"net"
	"os"
	"os/user"
	"sort"
	"time"
	"unsafe"
)

//export goAdd
func goAdd(a, b C.int) C.int { return a + b }

func step(name string, f func() any) {
	t := time.Now()
	r := f()
	fmt.Printf("%-10s %v\n", name, r)
	fmt.Fprintf(os.Stderr, "%s: %v\n", name, time.Since(t).Round(time.Microsecond))
}

func main() {
	t0 := time.Now()
	step("gocompute", func() any {
		b := make([]byte, 1<<20)
		var h [32]byte
		for i := 0; i < 40; i++ {
			b[i] = byte(i)
			h = sha256.Sum256(b)
		}
		m := map[int]int{}
		for i := 0; i < 300000; i++ {
			m[i%5000] += i
		}
		return fmt.Sprintf("%x %d", h[:4], len(m))
	})
	step("cgocalls", func() any {
		cs := C.CString("hello, world")
		defer C.free(unsafe.Pointer(cs))
		n := 0
		for i := 0; i < 100000; i++ {
			n += int(C.clen(cs))
		}
		return n
	})
	step("qsort", func() any { return int64(C.sortsum(200000)) })
	step("pthreads", func() any { return int64(C.threads()) })
	step("callbacks", func() any { return int(C.callGo(20000)) })
	step("user", func() any { u, err := user.Current(); return fmt.Sprint(u.Username, err) })
	step("lookup", func() any {
		var a []string
		var err error
		for i := 0; i < 50; i++ {
			a, err = net.LookupHost("localhost")
		}
		// The order is the C library's and depends on the network: musl
		// puts ::1 first only where it can connect a UDP socket to it.
		sort.Strings(a)
		return fmt.Sprint(a, err)
	})
	fmt.Fprintln(os.Stderr, "total", time.Since(t0).Round(time.Millisecond))
}
