"""Runs every program of tests.in.json on this machine (Linux arm64), and
writes what it printed and its exit code as what bacon has to give.

    python3 expect.py PACKAGE

PACKAGE is the directory of the package, with bin/ and data/. Each program
runs twice in a container of its own, with the package at /t and nothing
else but an empty /tmp (or the tree that "rootfs" names, for programs that
need a loader and libraries), as bacon's tests run it. Both runs have to
print the same. Writes PACKAGE/expected/<name>.out and PACKAGE/tests.json.
"""

import io
import json
import os
import struct
import subprocess
import sys
import tarfile
import time

here = os.path.dirname(os.path.abspath(__file__))
pkg = os.path.abspath(sys.argv[1])
images = {}


def image(rootfs):
    """Returns a Docker image with only the files of rootfs (a directory of
    the package, or None for none) and an empty /tmp."""
    if rootfs in images:
        return images[rootfs]
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w") as tar:
        if rootfs:
            tar.add(os.path.join(pkg, rootfs), arcname=".")
        tmp = tarfile.TarInfo("tmp")
        tmp.type, tmp.mode = tarfile.DIRTYPE, 0o1777
        tar.addfile(tmp)
    tag = "testbin-root:%d" % len(images)
    subprocess.run(["docker", "import", "-", tag], input=buf.getvalue(), check=True, stdout=subprocess.DEVNULL)
    images[rootfs] = tag
    return tag


def elf_type(path):
    """static, static-pie or dynamic."""
    with open(path, "rb") as f:
        b = f.read(64)
        if b[:4] != b"\x7fELF" or b[4] != 2 or b[5] != 1:
            sys.exit("%s is not a 64-bit little-endian ELF file" % path)
        e_type, = struct.unpack_from("<H", b, 16)
        phoff, = struct.unpack_from("<Q", b, 32)
        phentsize, phnum = struct.unpack_from("<HH", b, 54)
        interp = False
        for i in range(phnum):
            f.seek(phoff + i * phentsize)
            p_type, = struct.unpack("<I", f.read(4))
            interp |= p_type == 3  # PT_INTERP
    if interp:
        return "dynamic"
    return {2: "static", 3: "static-pie"}[e_type]


def run(t):
    cmd = ["docker", "run", "--rm", "--network", "none", "-v", pkg + ":/t:ro"]
    stdin = subprocess.DEVNULL
    if t["stdin"]:
        cmd.append("-i")
        stdin = open(os.path.join(pkg, t["stdin"]), "rb")
    # Docker writes /etc/hosts of its own, unless one is mounted there.
    if t["rootfs"] and os.path.exists(os.path.join(pkg, t["rootfs"], "etc/hosts")):
        cmd += ["-v", os.path.join(pkg, t["rootfs"], "etc/hosts") + ":/etc/hosts:ro"]
    cmd += [image(t["rootfs"]), "/t/" + t["file"]] + t["args"]
    start = time.monotonic()
    p = subprocess.run(cmd, stdin=stdin, capture_output=True)
    took = time.monotonic() - start
    if stdin is not subprocess.DEVNULL:
        stdin.close()
    return p, took


tests = []
os.makedirs(os.path.join(pkg, "expected"), exist_ok=True)
for t in json.load(open(os.path.join(here, "tests.in.json"))):
    t = {"name": t["name"], "file": t["file"], "args": t["args"], "stdin": t.get("stdin"), "rootfs": t.get("rootfs")}
    t["type"] = elf_type(os.path.join(pkg, t["file"]))
    a, took = run(t)
    b, _ = run(t)
    if a.returncode in (125, 126, 127):  # Docker's, or exec failed
        sys.exit("%s did not run: exit %d\n%s" % (t["name"], a.returncode, a.stderr.decode(errors="replace")))
    if a.stdout != b.stdout or a.returncode != b.returncode:
        sys.exit("%s printed something else the second time:\n%r\n%r" % (t["name"], a.stdout[:2000], b.stdout[:2000]))
    out = "expected/%s.out" % t["name"]
    with open(os.path.join(pkg, out), "wb") as f:
        f.write(a.stdout)
    t["stdout"] = out
    t["exit"] = a.returncode
    t["seconds"] = round(took, 2)
    tests.append(t)
    err = a.stderr.decode(errors="replace").strip().splitlines()
    print("  %-20s exit %d %6.2fs  %s" % (t["name"], a.returncode, took, (a.stdout.decode(errors="replace").splitlines() or [""])[0][:60]))
    for line in err[-3:]:
        print("  %-20s   stderr: %s" % ("", line[:100]))

with open(os.path.join(pkg, "tests.json"), "w") as f:
    json.dump(tests, f, indent=1)
    f.write("\n")
