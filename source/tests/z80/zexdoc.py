#!/usr/bin/env python3
"""Run ZEXDOC on the PC's C128 : its 67 tests one by one, several at a time.

    zexdoc.py [-j how many at once] [-t seconds for a test] [number ...]

It needs disks/z80/zexdoc.com, which isn't in the repository, and build/c128. One with no result in the time is
listed as not finished.
"""
import argparse, concurrent.futures, os, subprocess, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "../../..")
TABLE = 0x3A                                                    # Where the list of tests is in the file

def run(n):
    """ Run a test : (what it printed, how long it took) """
    data = open(ROOT + "/disks/z80/zexdoc.com", "rb").read()
    with tempfile.TemporaryDirectory() as d:
        with open(d + "/zex.com", "wb") as f:
            f.write(data[:TABLE] + data[TABLE + n * 2:TABLE + n * 2 + 2] + b"\0\0" + data[TABLE + 4:])
        port = 6700 + n
        start = time.time()
        p = subprocess.Popen([ROOT + "/build/c128", "-headless", "-storage", d, "-control", str(port), "-z80", d + "/zex.com",
                              "-speed", "0", "-z80speed", "2"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            while time.time() - start < args.t:
                time.sleep(2)
                out = subprocess.run(["python3", ROOT + "/source/scripts/control.py", "--port", "tcp:localhost:%d" % port, "screen"],
                                     capture_output=True, text=True).stdout.lower()
                if "tests complete" in out:
                    return " / ".join(l.strip() for l in out.split("\n")[1:] if l.strip() and "tests complete" not in l), time.time() - start
            return "not finished", args.t
        finally:
            p.kill(); p.wait()

ap = argparse.ArgumentParser()
ap.add_argument("-j", type=int, default=max(1, os.cpu_count() // 2))
ap.add_argument("-t", type=int, default=600)
ap.add_argument("tests", nargs="*", type=int)
args = ap.parse_args()
tests = args.tests or range(67)
good = 0
with concurrent.futures.ThreadPoolExecutor(args.j) as pool:
    for n, (text, took) in zip(tests, pool.map(run, tests)):
        ok = text.endswith("ok") and "error" not in text
        good += ok
        print("%2d %4ds %s" % (n, took, text), flush=True)
print("%d of %d right" % (good, len(tests)))
