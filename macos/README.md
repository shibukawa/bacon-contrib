# bacon's C for macOS

What bacon needs on macOS that is not Go, built here so that bacon builds
with Go alone (`CGO_ENABLED=0`, also from other systems). The installers of
bacon take this package; bacon finds the files beside its `bin/`.

| File | What |
|---|---|
| `bin/bacon-stub` | The process that guest code runs in where Hypervisor.framework cannot create VMs (a Mac that is itself a VM, such as a GitHub runner). Linked for macOS 12, so that the kernel keeps x18 for its threads; signed with `stub.entitlements` |
| `lib/libbacon-audio.dylib` | The parts of the Core Audio backend (`--device /dev/snd`) that run on Core Audio's threads, where Go must not run: a ring buffer per stream, the process tap and the permissions for the microphone and system audio. bacon loads it at run time and checks `bacon_audio_abi()` |

Both are bacon's own code, under bacon's license (Apache 2.0). For Apple
silicon and macOS 13 or later.

## Files

- `bacon-stub.c`, `stub.entitlements`: the stub
- `audio/`: the library; `coreaudio.h` is its interface
- `build.sh`: builds both into `dist/`, signed ad hoc, and checks them

## Releasing

Push a tag `macos-<number>`, for example `macos-1`. The workflow builds,
attests and publishes it. A released tag is never reused: raise the number.
A change to the interface of the library raises `BACON_AUDIO_ABI` as well.
