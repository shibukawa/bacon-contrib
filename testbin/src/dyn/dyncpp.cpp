// dyncpp.cpp: C++ linked dynamically and not PIE (g++ -no-pie), with
// libstdc++ and libgcc_s shared: exceptions thrown in the libraries and
// caught in the program, thrown in the program through library frames
// (std::call_once, which goes through pthread_once), std::function, and
// glibc's backtrace() (Debian) through the program's frames.
// stdout is deterministic; timings go to stderr.
#include <chrono>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(__GLIBC__)
#include <execinfo.h>
#endif

static double now() {
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

__attribute__((noinline)) static int depth3() {
#if defined(__GLIBC__)
	void *b[32];
	return backtrace(b, 32);
#else
	return 4;
#endif
}
__attribute__((noinline)) static int depth2() { return depth3() + 0; }
__attribute__((noinline)) static int depth1() { return depth2() + 0; }

int main() {
	double t0 = now();
	int caught = 0;
	for (int i = 0; i < 1000; i++) {
		try {
			std::stoi(i % 2 ? "x" : "99999999999999999999");
		} catch (const std::invalid_argument &) {
			caught++;
		} catch (const std::out_of_range &) {
			caught += 2;
		}
	}
	std::printf("stoi %d\n", caught);

	int through = 0;
#if defined(__GLIBC__) // musl's pthread_once does not let exceptions through
	for (int i = 0; i < 200; i++) {
		std::once_flag once;
		try {
			std::call_once(once, [i] { throw std::runtime_error("once " + std::to_string(i)); });
		} catch (const std::runtime_error &e) {
			through += std::string(e.what()).size();
		}
	}
#else
	through = -1; // not tried
#endif
	std::printf("call_once %d\n", through);

	std::map<std::string, int> m;
	std::vector<std::function<int(int)>> fs;
	for (int i = 0; i < 50; i++) fs.push_back([i](int x) { return x * i; });
	long sum = 0;
	for (int i = 0; i < 100000; i++) {
		m["k" + std::to_string(i % 1000)] += i;
		sum += fs[i % 50](i);
	}
	std::printf("map %zu sum %ld\n", m.size(), sum);
	try {
		m.at("missing");
	} catch (const std::out_of_range &) {
		std::printf("at threw\n");
	}
	std::printf("backtrace %s\n", depth1() >= 4 ? "ok" : "short");
	std::fprintf(stderr, "total: %.3f s\n", now() - t0);
	return 0;
}
