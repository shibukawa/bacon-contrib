# bacon-contrib

Third-party libraries and programs that bacon uses, built here so that neither
bacon's repository nor its users need the tools to build them.

| Directory | What | Platforms |
|---|---|---|
| [virglrenderer](virglrenderer/) | Vulkan for Linux containers on the host's GPU | Windows x64, arm64; macOS arm64 |
| [docker](docker/) | The `docker` command with compose and buildx, set up for `bacon serve` and called `bacon-docker` | Windows x64, arm64; macOS arm64; Linux x64, arm64 |
| [macos](macos/) | bacon's own C for macOS: `bacon-stub`, which runs guest code without Hypervisor.framework, and the Core Audio library | macOS arm64 |
| [camera-android](camera-android/) | AOSP's external camera provider for Android 14 and 17, for the V4L2 cameras of bacon's Android images | Android arm64, x86_64 |
| [mesa-android](mesa-android/) | Mesa's Venus Vulkan driver for bacon's Android images, which draws on the host's GPU through virglrenderer | Android arm64 |
| [swiftshader-android](swiftshader-android/) | SwiftShader's Vulkan driver for bacon's Android images, which draws on the CPU when the host has no GPU | Android arm64, x86_64 |
| [testbin](testbin/) | Test programs for bacon's tests in C, C++, Rust and Go, and Lua, SQLite and BusyBox, with what they print on Linux | Linux arm64 |

## Downloading and verifying

Files are on the [releases page](https://github.com/shibukawa/bacon-contrib/releases).
They are built by GitHub Actions from the sources and patches in this
repository, and each has a signed build provenance attestation:

```
gh release download virglrenderer-1.3.0-1 -R shibukawa/bacon-contrib
gh attestation verify virglrenderer-1.3.0-1-windows-x64.zip -R shibukawa/bacon-contrib
```

The DLL or the programs inside an archive are attested too, so they can also
be verified after they were repackaged. `SHA256SUMS` lists the hashes of the
archives, for pinning them.

## License

The build scripts and patches are under the Apache License 2.0. Each library
and program keeps its own license, which is included in its package.
