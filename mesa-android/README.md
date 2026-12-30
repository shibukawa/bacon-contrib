# Mesa's Venus driver for Android

`hw/vulkan.virtio.so`: Mesa's Venus Vulkan driver for Android on arm64 and
x86_64 (a tar.gz for each), for
the Android images of bacon (`ro.hardware.vulkan=virtio`). It sends Vulkan
to bacon's render node, where virglrenderer runs it on the host's GPU
(MoltenVK on macOS). ANGLE draws OpenGL ES with it.

It is built against Mesa's stubs of the Android libraries (`android-stub`),
with the NDK of `source.json`, so no Android tree is needed. libdrm is
linked in. Mesa is MIT licensed (`LICENSE-mesa.rst`).

The workflow builds once for each content of this directory: the release is
`mesa-android-<version>-<hash>`, after a hash of the files here, and a push
of a content that has a release builds nothing.
