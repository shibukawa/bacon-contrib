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
| `1001-windows-screen-buffers.patch` | this repository, Apache-2.0: Android guests' window buffers (emulated dma-bufs) in Vulkan memory the caller allocated and exports as Win32 handles, `virgl_renderer_resource_import_win32()`; with it the guest's Venus has swapchains. Also two-plane YUV (NV12) images with the host's own linear layout, for Android's video frames |
| `1002-windows-adreno-shared-memory.patch` | this repository, Apache-2.0: imports of that memory that do not stop the whole GPU with the Adreno X2-45's driver. An import waits for the work of the other devices that have the memory, and an import is freed only once no other import of the memory is in use |

The DLL needs Windows 10 or later and `vulkan-1.dll`, which GPU drivers
install. Load it at run time; loading fails on a machine without Vulkan.

## macOS

`lib/libvirglrenderer.1.dylib` and `libexec/virgl_render_server`, also with only
Venus, for Apple silicon and macOS 13 or later. The patches of `patches/macos`
(this repository, Apache-2.0) are for Android guests, whose buffers MoltenVK
cannot share as Linux's dma-bufs:

| Patch | What |
|---|---|
| `0001-emulate-dma-buf.patch` | dma-buf import, DRM format modifiers (linear) and the foreign queue family, emulated with host memory: what Venus needs for Android's window buffers |
| `0002-one-queue-family.patch` | one queue family for the guest, not MoltenVK's four alike: ANGLE makes its device at once only with one |
| `0003-padded-rows.patch` | images whose rows are longer than MoltenVK's (gralloc pads them to 64 pixels), through a Metal texture over the buffer's memory |
| `0004-two-plane-yuv.patch` | two-plane YUV images (NV12, Android's video frames) from gralloc, through one Metal texture per plane over the buffer's memory |
| `0005-vertex-input-types.patch` | vertex formats of the numeric type the vertex shader reads (Metal fails pipelines whose attribute formats do not match, as ANGLE gives them to disabled attributes) |

The render server runs Vulkan on MoltenVK, which is included as `lib/libvulkan.dylib`, the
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
