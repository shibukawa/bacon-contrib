# virglrenderer for Windows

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

- `source.json`: the upstream commit
- `patches/`: applied in order of name
- `requirements.txt`: Python build tools, pinned by hash
- `build.ps1`: builds for the architecture it runs on, into `dist/`

## Releasing

Push a tag `virglrenderer-<upstream version>-<build number>`, for example
`virglrenderer-1.3.0-1`. The workflow builds x64 and arm64, attests the files
and publishes the release. A released tag is never reused: raise the build
number instead.
