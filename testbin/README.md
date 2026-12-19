# Test programs for bacon

Linux programs in C, C++, Rust and Go, and Lua, SQLite and BusyBox, for bacon's
tests, with what each of them prints when it runs on Linux. bacon runs them
and compares: on macOS without Hypervisor.framework, where bacon translates
programs at low addresses ahead of time, this is how the tests know
that the translation does what the processor does. Building them needs
compilers for Linux, which neither bacon's repository nor its CI should
need.

The package is for Linux arm64:

```
bin/          the programs
data/         what they read: scripts, SQL
rootfs/       loaders, libraries and /etc for the programs linked dynamically
expected/     what each test printed on Linux (standard output)
tests.json    the tests
licenses/
buildinfo.txt the versions of the C libraries and compilers
```

| Program | What it tries |
|---|---|
| `hello` | `printf` and `argv` |
| `bench` | globals below 4 GB, `malloc` (brk and mmap), function pointers, `qsort`, `setjmp`/`longjmp` out of a signal handler, threads, atomics, TLS |
| `exc` | C++ exceptions through frames with destructors, `std::map`, `std::vector` |
| `alt` | signal handlers on an alternate stack in `.bss`, `SIGSEGV` caught and left with `siglongjmp` |
| `micro` | loops over `.bss` and the heap, a jump table, calls and returns |
| `lua` | Lua 5.4 running `data/bench.lua`: recursion, strings, tables, `table.sort`, `pcall` |
| `sqlite3` | the SQLite shell running `data/sql.sql` on a database in `/tmp` |
| `busybox` | `sh` running `data/stress.sh`: a loop, `gzip`, `bzip2`, `sort`, `awk`, `sed` in pipes; and an exit code |
| `rust` | Rust's standard library: threads, channels, `catch_unwind`, `HashMap`, `Box<dyn Fn>` |
| `dyn` | C linked dynamically: `qsort` and `bsearch` calling back, threads, `snprintf`, signal handlers, `SIGSEGV` left with `longjmp`, `atexit` |
| `dyncpp` | C++ with libstdc++ and libgcc_s shared: exceptions thrown in the library and through its frames (`std::call_once`), `std::function`, glibc's `backtrace()` |
| `cgo` | Go with cgo: many calls into C, `qsort` with a C comparator, pthreads, C calling Go, `os/user` and `net.LookupHost` through libc |
| `cgosqlite` | Go with github.com/mattn/go-sqlite3 (SQLite in C): inserts and a query in memory |

Each is built with musl (`-musl`), static and not PIE: an `ET_EXEC` file
without an interpreter, at the usual address 0x400000. `hello`, `bench` and
`exc` are also built with glibc (`-glibc`), the same way, and `bench`,
`micro`, `lua` and `sqlite3` also as static PIE (`-pie`), to compare
with the programs that bacon runs as they are. `dyn`, `dyncpp`, `cgo` and
`cgosqlite` are linked dynamically and not PIE (`ET_EXEC` with an
interpreter), with musl in Go's image for Alpine (`-alpine`) and with glibc
in Go's image for Debian (`-debian`). The build checks each file's kind with
`readelf`.

Their loaders and libraries are copied from the image that built them, at
the same paths, following `NEEDED`: `rootfs/alpine` and `rootfs/debian` for
C and Go, `rootfs/alpine-cxx` and `rootfs/debian-cxx` with libstdc++ and
libgcc_s for C++. Each also has `/etc/passwd` (root), `/etc/hosts`
(localhost) and, for glibc, `/etc/nsswitch.conf`.

## tests.json

```json
[
 {
  "name": "sqlite3-musl",
  "file": "bin/sqlite3-musl",
  "args": ["/tmp/t.db"],
  "stdin": "data/sql.sql",
  "rootfs": null,
  "type": "static",
  "stdout": "expected/sqlite3-musl.out",
  "exit": 0,
  "seconds": 0.61
 }
]
```

A test runs `/t/<file>` with `args` (`argv[0]` is `/t/<file>`) in a
container whose files are the package at `/t` and an empty `/tmp`, nothing
else, and as root. `stdin` is a file of the package that is the program's
standard input, or `null` for none. The test passes if the program prints
`stdout` (a file of the package) to its standard output and exits with
`exit`. What it prints to standard error is not compared: there are times.
`type` is `static`, `static-pie` or `dynamic`. `seconds` is how long it took
on GitHub's runner, with the start of the container.

`rootfs` is `null` for static programs. For programs that need a loader and
libraries, it names a directory of the package, such as `rootfs/alpine`,
whose files are the container's other files, beside `/t` and `/tmp`; its
`/etc/hosts` is the container's. Paths are relative to the package and use
`/`; no file of the package is a link.

`build.sh` records `stdout` and `exit` by running each test twice in Docker
on Linux arm64 (the two runs have to print the same), as described above.
The tests are in `tests.in.json`.

## Building

`build.sh` builds on Linux arm64 with Docker, in containers of the images in
`source.json`, pinned by digest: Alpine for musl, Debian for glibc, Rust's
image for Alpine for Rust, Go's images for Alpine and Debian for the
programs linked dynamically. Lua, SQLite and BusyBox are downloaded from the
URLs in `source.json` and checked against their SHA-256; Go modules are
checked against `go.sum`. The packages that
the images install are those of the day: `buildinfo.txt` says which.

```
testbin/build.sh [PACKAGE_VERSION]
```

It writes `dist/testbin-<version>-linux-arm64.tar.gz`, and
`dist/testbin-<version>-sources.tar.gz` with the source of BusyBox (GPL) and
its configuration, the sources of the GNU C Library (LGPL) and of Debian's
GCC (GPL with the runtime exception; libstdc++, libgcc_s), and of GCC as
Alpine builds it (its aports directory and what `abuild fetch` gets), for
what the programs and the rootfs trees have of them, and this directory.

## Releasing

Push a tag `testbin-<number>`, for example `testbin-1`. The workflow builds,
attests both archives and the programs in them, and publishes the release.
The number is raised for any change: of a program, of a test, of an image
or a source. bacon pins one release by the SHA-256 of its archive
(`internal/testbin` in bacon). A released tag is never reused.
