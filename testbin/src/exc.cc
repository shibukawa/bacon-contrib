// C++ exceptions through several frames, a destructor on the way, and
// std:: containers.
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

static int destroyed;
struct Guard {
	~Guard() { destroyed++; }
};

[[gnu::noinline]] static int deep(int n) {
	Guard g;
	if (n == 0) throw std::runtime_error("bottom");
	return deep(n - 1) + 1;
}

int main() {
	int caught = 0;
	for (int i = 0; i < 1000; i++) {
		try {
			deep(i % 20);
		} catch (const std::exception &e) {
			if (std::string(e.what()) == "bottom") caught++;
		}
	}
	std::map<std::string, int> m;
	std::vector<int> v;
	for (int i = 0; i < 100000; i++) {
		m["k" + std::to_string(i % 1000)] += i;
		v.push_back(i * 7 % 1013);
	}
	long s = 0;
	for (auto &kv : m) s += kv.second;
	for (int x : v) s += x;
	try {
		v.at(v.size());
	} catch (const std::out_of_range &) {
		caught++;
	}
	std::printf("caught %d destroyed %d sum %ld\n", caught, destroyed, s);
}
