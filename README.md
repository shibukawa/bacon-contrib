# bacon-contrib

Third-party libraries that bacon loads at run time, built here so that neither
bacon's repository nor its users need a C toolchain.

| Directory | What | Platforms |
|---|---|---|
| [virglrenderer](virglrenderer/) | Vulkan for Linux containers on the host's GPU | Windows x64, arm64 |

## Downloading and verifying

Files are on the [releases page](https://github.com/shibukawa/bacon-contrib/releases).
They are built by GitHub Actions from the sources and patches in this
repository, and each has a signed build provenance attestation:

```
gh release download virglrenderer-1.3.0-1 -R shibukawa/bacon-contrib
gh attestation verify virglrenderer-1.3.0-1-windows-x64.zip -R shibukawa/bacon-contrib
```

The DLL inside a zip is attested too, so it can also be verified after it was
repackaged. `SHA256SUMS` lists the hashes of the zips, for pinning them.

## License

The build scripts are under the Apache License 2.0. Each library keeps its own
license, which is included in its package.
