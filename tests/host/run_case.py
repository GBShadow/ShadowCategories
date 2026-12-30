#!/usr/bin/env python3
import argparse
import os
import shlex
import subprocess
import sys
from pathlib import Path

CASES = {
    "runner": ["tests/host/test_runner.c"],
    "path": ["tests/host/test_path.c", "path_rules.c"],
    "catalog": ["tests/host/test_catalog.c", "catalog_rules.c"],
    "filter": ["tests/host/test_filter.c", "filter_rules.c"],
    "language": ["tests/host/test_language.c", "language_rules.c", "path_rules.c"],
    "language-assets": ["tests/host/test_language_assets.c", "language_rules.c", "path_rules.c"],
    "profile": ["tests/host/test_profile.c", "profile_rules.c"],
}


def compile_and_run(cc: str, cflags: list[str], out_dir: Path, name: str, sources: list[str], run_args: list[str] | None = None) -> int:
    out_dir.mkdir(parents=True, exist_ok=True)
    exe = out_dir / (f"test_{name}.exe" if os.name == "nt" else f"test_{name}")
    cmd = [cc, *cflags, "-I.", "-Itests/host", *sources, "-o", str(exe)]
    res = subprocess.run(cmd)
    if res.returncode != 0:
        return res.returncode
    run_cmd = [str(exe), *(run_args or [])]
    return subprocess.run(run_cmd).returncode


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--cflags", default="-O2 -Wall -Wextra -Wshadow -Wpointer-arith -Wwrite-strings -std=c99")
    parser.add_argument("--out", default="tests/host/build")
    parser.add_argument("--case", dest="case_name", default="all")
    args = parser.parse_args()

    cflags = shlex.split(args.cflags)
    out_dir = Path(args.out)

    if args.case_name == "all":
        selected = [k for k, srcs in CASES.items() if all(Path(s).exists() for s in srcs)]
    else:
        if args.case_name not in CASES:
            print(f"error: unknown host test case '{args.case_name}'", file=sys.stderr)
            return 2
        selected = [args.case_name]

    if not selected:
        print("error: no runnable host test cases found", file=sys.stderr)
        return 2

    for name in selected:
        srcs = CASES[name]
        missing = [s for s in srcs if not Path(s).exists()]
        if missing:
            print(f"error: case '{name}' missing files: {', '.join(missing)}", file=sys.stderr)
            return 2
        rc = compile_and_run(args.cc, cflags, out_dir, name, srcs)
        if rc != 0:
            return rc
        if name == "runner":
            neg_rc = compile_and_run(args.cc, cflags, out_dir, name, srcs, ["--fail-control"])
            if neg_rc == 0:
                print("FAIL: runner negative control unexpectedly exited 0", file=sys.stderr)
                return 1
            print("runner-neg-check: confirmed non-zero exit status")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
