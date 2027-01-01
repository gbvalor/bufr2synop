#!/usr/bin/env python3
"""Fuzz test of bufrtotac: decodes damaged copies of the BUFR files of the tests.

No damaged file may crash the program, hang it or give a sanitizer report. What it prints is not
checked. Use it with a build with the sanitizers, see README.md. The same arguments always give the
same files, so a failure in the CI can be repeated anywhere.
"""
import argparse
import base64
import concurrent.futures
import os
import pathlib
import random
import re
import subprocess
import sys
import tempfile

REPO = pathlib.Path(__file__).resolve().parents[2]
OPTIONS = ["", "-V", "-j", "-x", "-c", "-J", "-V -H", "-n -V", "-R", "-g", "-s", "-T -V", "-l"]
BATCH = 40  # files in each run of bufrtotac
TIMEOUT = 60  # seconds
REPORT = re.compile(r"runtime error:.*|ERROR: \w+Sanitizer.*|SUMMARY: .*")


def sections(b):
    """Offsets of sections 1, 3 and 4"""
    s1 = 8
    flag = b[s1 + 9] if b[7] == 4 else b[s1 + 7]
    s3 = s1 + int.from_bytes(b[s1:s1 + 3], "big")
    if flag & 0x80:
        s3 += int.from_bytes(b[s3:s3 + 3], "big")
    return s1, s3, s3 + int.from_bytes(b[s3:s3 + 3], "big")


def read_seeds():
    """The good BUFR files, in groups with the same first descriptor, and all the descriptors in section 3.

    Most of the files are SYNOP: with the groups the other reports are tested as much as them.
    """
    groups, descriptors = {}, []
    for directory in ("tests/regression/inputs", "examples"):
        for path in sorted((REPO / directory).glob("*.bufr")):
            b = path.read_bytes()
            i = b.find(b"BUFR")
            if i < 0:
                continue
            b = b[i:i + int.from_bytes(b[i + 4:i + 7], "big")]
            if len(b) < 40 or len(b) > 60000 or b[-4:] != b"7777":
                continue
            _, s3, s4 = sections(b)
            if s4 + 8 > len(b):
                continue
            groups.setdefault(b[s3 + 7:s3 + 9], []).append(b)
            descriptors += [b[i:i + 2] for i in range(s3 + 7, s4 - 1, 2)]
    return list(groups.values()), descriptors


def damage(rnd, seed, descriptors):
    """A copy of a BUFR with some changes"""
    b = bytearray(seed)
    _, s3, s4 = sections(seed)
    for _ in range(rnd.choice([1, 1, 2, 3, 6, 15])):
        end = len(b) - 4
        low, high = rnd.choice([(s4 + 4, end), (s4 + 4, end), (s3, s4), (4, s3)])
        if low >= high:
            continue
        i = rnd.randrange(low, high)
        kind = rnd.randrange(6)
        if kind == 0:
            b[i] ^= 1 << rnd.randrange(8)
        elif kind == 1:
            b[i] = rnd.randrange(256)
        elif kind == 2:
            b[i] = rnd.choice([0, 127, 128, 255])
        elif kind == 3:
            n = min(rnd.randrange(1, 12), high - i)
            b[i:i + n] = bytes([rnd.choice([0, 255])]) * n
        elif kind == 4 and s3 + 9 < s4:  # another descriptor, known or any
            j = s3 + 7 + 2 * rnd.randrange((s4 - s3 - 7) // 2)
            known = rnd.choice(descriptors)
            f2 = bytes([0x80 | rnd.randrange(1, 44), rnd.randrange(256)])
            other = bytes([rnd.randrange(256), rnd.randrange(256)])
            b[j:j + 2] = rnd.choice([known, known, f2, other])
        elif kind == 5 and end - s4 > 12:  # shorter section 4, with the lengths right
            del b[end - rnd.randrange(1, (end - s4) // 2):end]
            b[4:7] = len(b).to_bytes(3, "big")
            b[s4:s4 + 3] = (len(b) - 4 - s4).to_bytes(3, "big")
    return bytes(b)


def decode(binary, files, options, directory):
    """Runs bufrtotac. Returns an empty string if all is right, or what was wrong"""
    command = [str(binary), "-t", str(REPO / "share") + "/"] + options.split()
    if len(files) == 1:
        command += ["-i", str(files[0])]
    else:
        names = directory / "list"
        names.write_text("".join(f"{f}\n" for f in files))
        command += ["-I", str(names)]
    try:
        p = subprocess.run(command, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        return f"still running after {TIMEOUT} s"
    text = p.stderr.decode("latin-1")
    found = REPORT.findall(text)
    if p.returncode != 0 or found:
        place = re.findall(r"#\d+ .* in (\w+) .*?([\w.]+:\d+)", text)[:3]
        return f"exit status {p.returncode}; " + "; ".join(found[:2]) + f" {place}"
    return ""


def run_batch(binary, number, seed, seeds, descriptors):
    """One run with BATCH files. If it fails, each file is run alone to find the wrong ones"""
    rnd = random.Random(f"{seed}-{number}")
    options = OPTIONS[number % len(OPTIONS)]
    failures = []
    with tempfile.TemporaryDirectory(prefix="bufr2synop-fuzz.") as name:
        directory = pathlib.Path(name)
        files = []
        for i in range(BATCH):
            files.append(directory / f"{number}_{i}.bufr")
            files[-1].write_bytes(damage(rnd, rnd.choice(rnd.choice(seeds)), descriptors))
        problem = decode(binary, files, options, directory)
        if problem:
            for f in files:
                alone = decode(binary, [f], options, directory)
                if alone:
                    failures.append((f.name, options, alone, f.read_bytes()))
            if not failures:  # it only fails after the files before it
                failures.append((f"batch_{number}", options, problem, b""))
    return failures


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--bin", type=pathlib.Path, default=REPO / "build/src/apps/bufrtotac")
    parser.add_argument("--files", type=int, default=8000, help="damaged files to decode (default: 8000)")
    parser.add_argument("--seed", type=int, default=1, help="another number gives other files")
    parser.add_argument("--jobs", type=int, default=2, help="processes at a time (default: 2)")
    parser.add_argument("--save", type=pathlib.Path, help="directory where to save the files that fail")
    args = parser.parse_args()

    if not os.access(args.bin, os.X_OK):
        sys.exit(f"fuzz: cannot run {args.bin}, build the project first or use --bin")
    binary = args.bin.resolve()
    seeds, descriptors = read_seeds()
    batches = (args.files + BATCH - 1) // BATCH
    different = {}
    total = 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        runs = [pool.submit(run_batch, binary, n, args.seed, seeds, descriptors) for n in range(batches)]
        for run in runs:
            for failure in run.result():
                total += 1
                different.setdefault(re.sub(r"-?\d[\d.e+]{3,}", "N", failure[2]), failure)

    for name, options, problem, data in different.values():
        print(f"FAIL {name} options '{options}': {problem}")
        if args.save and data:
            args.save.mkdir(parents=True, exist_ok=True)
            (args.save / name).write_bytes(data)
        elif data and len(data) < 6000:
            print("  base64: " + base64.b64encode(data).decode())
    print(f"fuzz: {batches * BATCH} files from {sum(map(len, seeds))} BUFR, {total} failed, {len(different)} different failures")
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
