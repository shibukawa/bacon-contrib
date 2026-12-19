# virglrenderer for Windows and macOS

## Windows

`virglrenderer.dll` with only the Venus renderer: it runs the Vulkan command
streams of Mesa's Venus driver (Linux guests) on the Vulkan driver of the
Windows host. OpenGL (vrend) is left out.

Upstream does not serve Venus on Windows. The patches make it run inside the
calling process, without a render server:

| Patch | From |
|---|---|
| `0001-heap-limit.patch` | [virtx](https://github.com/brekkylab/virtx), Apache-2.0 |
| `0004-windows.patch` | [virtx](https://github.com/brekkylab/virtx), Apache-2.0 |
| `1000-blob-gone-callback.patch` | this repository, Apache-2.0: tells the caller before GPU memory that a guest has mapped is freed |

The DLL needs Windows 10 or later and `vulkan-1.dll`, which GPU drivers
install. Load it at run time; loading fails on a machine without Vulkan.

## macOS

`lib/libvirglrenderer.1.dylib` and `libexec/virgl_render_server`, also with only
Venus and without patches, for Apple silicon and macOS 13 or later. The render
server runs Vulkan on MoltenVK, which is included as `lib/libvulkan.dylib`, the
name by which the server looks for Vulkan: nothing else has to be installed.

It is a commit after 1.3.0, since Venus on macOS needs what came after it. Set
`RENDER_SERVER_EXEC_PATH` to the render server and `DYLD_FALLBACK_LIBRARY_PATH`
to `lib`; `check-macos.c` shows how to load it.

## Files

- `source.json`: the upstream commits, and the release of MoltenVK
- `patches/`: applied in order of name
- `requirements.txt`, `requirements-macos.txt`: Python build tools, pinned by hash
- `build.ps1`: builds for Windows, for the architecture it runs on, into `dist/`
- `build-macos.sh`: builds for macOS into `dist/`

## Releasing

Push a tag `virglrenderer-<upstream version>-<build number>`, for example
`virglrenderer-1.3.0-1`. The workflow builds all of them, attests the files
and publishes the release. A released tag is never reused: raise the build
number instead.
