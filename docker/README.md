# docker command for bacon

The `docker` command with the `compose` and `buildx` plugins, built from the
sources of Docker's CLI so that it works with `bacon serve` (`tct serve`)
without settings. bacon has the Docker Engine API but no `docker` command of
its own.

```
bacon-docker(.exe)
cli-plugins/docker-compose(.exe)
cli-plugins/docker-buildx(.exe)
licenses/
```

The command is called `bacon-docker`, so that it can be on `PATH` beside
Docker's own `docker`. Who wants it as `docker` makes a link with that name in
the same directory, and removes the link to have Docker's own command back:

```
ln -s bacon-docker docker                                              # Linux, macOS
New-Item -ItemType HardLink -Path docker.exe -Target bacon-docker.exe  # Windows
```

bacon makes and removes this link from its settings. Unpack the package
anywhere and put the directory on `PATH`. The plugins are found beside the
command; a link in another directory works if it is a symbolic link.

## What differs from Docker's own build

| Patch | What it does |
|---|---|
| `cli/0001-default-host.patch` | The default host is `tcp://127.0.0.1:2375`, where `bacon serve` listens, and plugins are told so. `DOCKER_HOST`, `-H` and contexts work as usual and win |
| `cli/0002-plugins-beside-the-command.patch` | Plugins are also looked for in `cli-plugins` beside the command, after those of the user in `~/.docker/cli-plugins` |
| `cli/0003-no-swarm.patch` | Leaves out the commands for what bacon does not have: `swarm`, `service`, `stack`, `node`, `secret`, `config`, `plugin`, `checkpoint` |
| `cli/0004-help.patch` | `docker --help` says that this build is for bacon and not by Docker |
| `cli/0005-say-what-to-start.patch` | If nothing answers at the default host, the command says that it is the build for bacon and that `tct serve` has to run. If Docker's own engine seems to run, it also says how to use that one: by removing the link named `docker` or installing Docker's command again, or with `-H` |
| `cli/0006-send-no-telemetry.patch` | Nothing about the use of the command is sent. Docker's build sends it to the address that Docker Desktop names, with gRPC, which this build does not contain |
| `buildx/0001-only-the-drivers-that-work.patch` | Only the drivers `docker` and `remote`. `kubernetes` is left out, and so are `docker-container`, which needs a container with rights that bacon does not give, and `cloud`, a service of Docker |
| `buildx/0002-aws-credentials-from-the-environment.patch` | For a cache in S3, the credentials are only taken from `AWS_ACCESS_KEY_ID`, `AWS_SECRET_ACCESS_KEY` and `AWS_SESSION_TOKEN`, or from the `--cache-to` options, not from profiles, SSO or roles |
| `buildx/0003-no-policy-engine.patch` | No engine for build policies (rules in Rego about which images and other sources a build may use, evaluated by the Open Policy Agent). The `policy` commands are gone, and a build with a policy, from `--policy` or from a file beside the Dockerfile, fails and says why instead of skipping it; `--policy disabled=true` builds without. Attestations (`--provenance`, `--sbom`, `--attest`), signature checks and `replay` stay |

`bacon-docker --version` says `29.10.2+bacon.1` for the first build of 29.10.2.
compose is built from unchanged sources.

Logging in to registries (`login`, `logout`, credential helpers) is all there:
pulling from and pushing to private repositories needs it.

What is left out makes the package smaller (Linux x64, without the patches
and with them):

| Program | Docker's sources | This build |
|---|---|---|
| `bacon-docker` | 20.6 MB | 18.0 MB |
| `docker-buildx` | 65.2 MB | 39.7 MB |
| `docker-compose` | 29.0 MB | 29.0 MB |

The programs are built without cgo, for all platforms on one machine. On
macOS, `docker compose watch` therefore looks for changed files by reading
the directories again and again, where Docker's build is told by the system.
The Windows programs have no icon and no version resource.

- `source.json`: the upstream commits, and the Go version that upstream builds with
- `patches/cli/`, `patches/buildx/`: applied in order of name
- `build.ps1`: builds all platforms into `dist/` (PowerShell 7, Go, git, tar)

## Updating

Put the new versions and commits into `source.json` (the commit that a
release tag of upstream points to) and build. A patch that does not apply any
more stops the build; the checks at its end start the command and look for
each change.

## Releasing

Push a tag `docker-<version of the CLI>-<build number>`, for example
`docker-29.10.2-1`. The workflow builds all platforms, attests the archives
and the programs in them, and publishes the release. A released tag is never
reused: raise the build number instead, also when only compose or buildx
changed.
