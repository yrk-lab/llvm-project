#!/usr/bin/env python3
"""mknative: make what a checkout needs to build on Plan 9, where there is
no cmake, ninja or Python: the files in plan9/native.

	plan9/tools/mknative.py root bindir tmpdir [objtype [part...]]

Run it on Linux after a change to the build files, to a .td file or to what
the configuration looks at, and commit the result.  root and bindir are
those of build-llvm.sh; bindir's llvm-tblgen and clang-tblgen must be this
tree's.  The parts, each a directory with a mkfile, are

	llvm    clang, ld.lld and llvm-ar (build-llvm.sh)
	cxx     libc++ for programs over APE (build-runtimes.sh)
	kencc   libc++ for objects that mix with 6c's (build-kencc-cxx.sh)

cmake configures each in tmpdir, the generators in its build.ninja run there,
and ninja2mk turns the rest of the build into a mkfile.  All paths
become relative to the part's directory, so a checkout can be anywhere.
"""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import ninja2mk

SRC = os.path.realpath(os.path.join(os.path.dirname(__file__), "..", ".."))
UP = "../../../.."  # from plan9/native/$objtype/part to the top
PARTS = {
    "llvm": ("build-llvm.sh", ["bin/clang", "bin/lld", "bin/llvm-ar"]),
    "cxx": ("build-runtimes.sh", ["cxx", "cxxabi"]),
    "kencc": ("build-kencc-cxx.sh", ["cxx", "cxxabi"]),
}
# made by programs that Plan 9 lacks; copies of headers stay in the mkfile
GENERATOR = r"tblgen|cmake\S* .*-P |python"
SOURCE = re.compile(r"(\.(h|inc|def|gen|c|cc|cpp|cxx|hxx|modulemap)|/__config_site"
                    r"|/__assertion_handler)$")


def generated(build, targets):
    """What the targets need that a generator or cmake itself wrote."""
    n = ninja2mk.Ninja()
    n.parse(os.path.join(build, "build.ninja"), ninja2mk.Scope(), build)
    made, inputs, outputs = {}, set(), set()
    for b in ninja2mk.needed(n, targets):
        inputs.update(b.inputs + b.implicit)
        outputs.update(b.outputs)
        if b.rule == "CUSTOM_COMMAND" and re.search(GENERATOR, n.command(b)):
            made.update(dict.fromkeys(b.outputs, b))
    # not through ninja, which would build libraries first that the
    # generators only have to wait for in cmake's opinion
    def run(b):
        for o in b.outputs:
            os.makedirs(os.path.dirname(os.path.join(build, o)), exist_ok=True)
        subprocess.run(n.command(b), shell=True, cwd=build, check=True)
    todo = list({id(b): b for b in made.values()}.values())
    later = [b for b in todo if any(d in made for d in b.inputs + b.implicit)]
    first = [b for b in todo if b not in later]
    with ThreadPoolExecutor(int(os.environ.get("jobs", os.cpu_count()))) as pool:
        list(pool.map(run, first))
    for b in later:
        run(b)

    rel = lambda f: os.path.relpath(os.path.join(build, f), build)
    made = {rel(f) for f in made}
    inputs = {rel(f) for f in inputs}
    outputs = {rel(f) for f in outputs}
    written = set()
    for d, _, names in os.walk(build):
        for f in names:
            f = rel(os.path.join(d, f))
            if f in outputs or not SOURCE.search(f) or re.match(r"CMakeFiles/", f):
                continue
            if f in inputs or not re.search(r"\.(c|cc|cpp|cxx)$", f):
                written.add(f)
    # a precompiled header is made from a file cmake wrote beside its source
    return made, {f for f in written
                  if "CMakeFiles/" not in f or f + ".cxx" in inputs or f in inputs}


def main():
    root, bindir, tmp = (os.path.abspath(a) for a in sys.argv[1:4])
    objtype = sys.argv[4] if len(sys.argv) > 4 else "amd64"
    for part in sys.argv[5:] or PARTS:
        script, targets = PARTS[part]
        build = os.path.join(tmp, part)
        env = dict(os.environ, configure="only", objtype=objtype)
        subprocess.run([os.path.join(SRC, "plan9", script), root, bindir, build,
                        objtype], env=env, check=True)
        made, written = generated(build, targets)

        out = os.path.join(SRC, "plan9/native", objtype, part)
        shutil.rmtree(out, ignore_errors=True)
        os.makedirs(out)
        repl = [(bindir + "/clang++", "$CXX"), (bindir + "/clang", "$CC"),
                (bindir + "/llvm-ranlib", "$AR s"), (bindir + "/llvm-ar", "$AR"),
                (build + "/", ""), (build, "."), (SRC, UP), (root + "/", "/"),
                (root, "/")]
        args = [sys.executable, os.path.join(SRC, "plan9/tools/ninja2mk.py"),
                "-X", GENERATOR]
        for a, b in repl:
            args += ["-r", a + "=" + b]
        mk = subprocess.run(args + [os.path.join(build, "build.ninja")] + targets,
                            stdout=subprocess.PIPE, check=True, text=True).stdout
        mk = mk.replace("MKSHELL=rc\n", """MKSHELL=rc
CC=clang
CXX=clang --driver-mode=g++
AR=llvm-ar
""", 1)
        with open(os.path.join(out, "mkfile"), "w") as f:
            f.write(mk)

        for name in sorted(made | written):
            with open(os.path.join(build, name), encoding="latin-1") as f:
                text = f.read()
            # an #include's path is relative to the file, others to the part
            here = os.path.dirname(name)
            text = re.sub(r'(#\s*include\s*")(%s|%s)/' % (re.escape(build), re.escape(SRC)),
                          lambda m: m[1] + os.path.relpath(
                              "." if m[2] == build else UP, here or ".") + "/", text)
            text = text.replace(build + "/", "").replace(build, ".")
            text = text.replace(SRC, UP).replace(root, "")
            to = os.path.join(out, name)
            os.makedirs(os.path.dirname(to), exist_ok=True)
            with open(to, "w", encoding="latin-1") as f:
                f.write(text)
        left = subprocess.run(["grep", "-rlF", "-e", tmp, "-e", SRC, "-e", root,
                               "-e", bindir, out], stdout=subprocess.PIPE, text=True)
        if left.stdout:
            sys.exit("mknative: paths of this machine left in\n" + left.stdout)
        print("%s/%s: %d generated files, %d written by cmake" %
              (objtype, part, len(made), len(written)))


main()
