#!/usr/bin/env python3
"""ninja2mk: turn a CMake-generated build.ninja into a mkfile, so that
Plan 9's mk can run the build natively (there is no ninja or cmake on
9front).

	ninja2mk.py [-r prefix=replacement] [-x rule-regexp] [-X command-regexp]
		build.ninja targets... >mkfile

Only what CMake's Ninja generator writes is understood: rules,
build statements, variables (file, rule and build scope), include
and subninja, phony.  Each build statement becomes one mk rule for
its first output; other outputs depend on it.  Commands are turned
from sh into rc: "cd dir && cmd" stays (rc has &&), ":" no-ops go,
cmake -E becomes the Plan 9 command.  Only the statements that the
targets need are written, in dependency order.

Paths: -r replaces a prefix in every path and command (the Linux
source and build directories with the ones they have on Plan 9).

-x leaves out the build statements whose rule matches the regular
expression (CUSTOM_COMMAND: tablegen and header copies); their outputs
must then be in the build directory already, copied from the cross
build.  -X does the same for commands that match.

Copies of headers, if not left out, come before all else, as mk is told
of no dependency on them.
"""
import os
import re
import shlex
import sys


class Scope:
    def __init__(self, parent=None):
        self.vars = {}
        self.parent = parent

    def get(self, name):
        s = self
        while s is not None:
            if name in s.vars:
                return s.vars[name]
            s = s.parent
        return ""


def evaluate(text, lookup):
    """Expand $var, ${var}, $$, $ , $: and $\n in a ninja string."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c != "$":
            out.append(c)
            i += 1
            continue
        i += 1
        if i >= n:
            break
        c = text[i]
        if c in "$ :":
            out.append(c)
            i += 1
        elif c == "\n":
            i += 1
            while i < n and text[i] == " ":
                i += 1
        elif c == "{":
            j = text.index("}", i)
            out.append(lookup(text[i + 1:j]))
            i = j + 1
        else:
            m = re.match(r"[a-zA-Z0-9_-]+", text[i:])
            out.append(lookup(m.group(0)))
            i += len(m.group(0))
    return "".join(out)


def split_paths(text):
    """Split an unevaluated path list on unescaped spaces."""
    paths = []
    cur = []
    i = 0
    while i < len(text):
        c = text[i]
        if c == "$" and i + 1 < len(text):
            cur.append(text[i:i + 2])
            i += 2
            continue
        if c == " ":
            if cur:
                paths.append("".join(cur))
                cur = []
        else:
            cur.append(c)
        i += 1
    if cur:
        paths.append("".join(cur))
    return paths


class Build:
    def __init__(self, outputs, rule, inputs, implicit, order, scope):
        self.outputs = outputs
        self.rule = rule
        self.inputs = inputs
        self.implicit = implicit
        self.order = order
        self.scope = scope


class Ninja:
    def __init__(self):
        self.rules = {}
        self.builds = []
        self.byout = {}
        self.defaults = []

    def parse(self, path, scope, basedir):
        with open(path) as f:
            text = f.read()
        # join $-continued lines
        lines = []
        cur = ""
        for line in text.split("\n"):
            if cur:
                line = line.lstrip(" ")
            if line.endswith("$") and not line.endswith("$$"):
                cur += line[:-1]
                continue
            lines.append(cur + line)
            cur = ""
        i = 0
        while i < len(lines):
            line = lines[i]
            i += 1
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            if line.startswith("rule "):
                name = line[5:].strip()
                rule = {}
                while i < len(lines) and lines[i].startswith(" "):
                    k, _, v = lines[i].strip().partition("=")
                    rule[k.strip()] = v.lstrip(" ")
                    i += 1
                self.rules[name] = rule
            elif line.startswith("build "):
                head = line[6:]
                # outputs: rule inputs | implicit || order
                m = re.match(r"((?:[^:$]|\$.)*):\s*(\S+)\s*(.*)$", head)
                outs, rule, rest = m.group(1), m.group(2), m.group(3)
                order = ""
                if " || " in " " + rest + " ":
                    rest, _, order = rest.partition("||")
                implicit = ""
                if "|" in rest:
                    rest, _, implicit = rest.partition("|")
                outs, _, implicit_outs = outs.partition("|")
                bscope = Scope(scope)
                while i < len(lines) and lines[i].startswith(" "):
                    k, _, v = lines[i].strip().partition("=")
                    bscope.vars[k.strip()] = evaluate(v.lstrip(" "), scope.get)
                    i += 1
                ev = lambda p: evaluate(p, bscope.get)
                b = Build([ev(p) for p in split_paths(outs) + split_paths(implicit_outs)],
                          rule,
                          [ev(p) for p in split_paths(rest)],
                          [ev(p) for p in split_paths(implicit)],
                          [ev(p) for p in split_paths(order)],
                          bscope)
                self.builds.append(b)
                for o in b.outputs:
                    self.byout[o] = b
            elif line.startswith("default "):
                self.defaults += [evaluate(p, scope.get) for p in split_paths(line[8:])]
            elif line.startswith("include ") or line.startswith("subninja "):
                kw, _, p = line.partition(" ")
                p = evaluate(p.strip(), scope.get)
                self.parse(os.path.join(basedir, p), scope if kw == "include" else Scope(scope), basedir)
            elif line.startswith("pool "):
                while i < len(lines) and lines[i].startswith(" "):
                    i += 1
            else:
                k, _, v = line.partition("=")
                scope.vars[k.strip()] = evaluate(v.lstrip(" "), scope.get)

    def command(self, b):
        rule = self.rules[b.rule]

        def lookup(name):
            if name == "in":
                return " ".join(b.inputs)
            if name == "out":
                return " ".join(b.outputs[:1] if False else b.outputs)
            if name in b.scope.vars:
                return b.scope.vars[name]
            if name in rule:
                return evaluate(rule[name], lookup)
            return b.scope.get(name)

        return evaluate(rule.get("command", ""), lookup)


def needed(ninja, targets):
    """The build statements the targets need, dependencies first."""
    done = set()
    order = []
    stack = [(t, False) for t in reversed(targets)]
    while stack:
        t, expanded = stack.pop()
        b = ninja.byout.get(t)
        if b is None or id(b) in done and not expanded:
            continue
        if expanded:
            if id(b) not in done:
                done.add(id(b))
                order.append(b)
            continue
        stack.append((t, True))
        for d in reversed(b.inputs + b.implicit + b.order):
            if d in ninja.byout and id(ninja.byout[d]) not in done:
                stack.append((d, False))
    return order


CMAKE_E = {
    "rm": "rm",
    "remove": "rm",
    "make_directory": "mkdir -p",
    "touch": "touch",
    "touch_nocreate": "touch -c",
    "copy": "cp",
    "copy_if_different": "cp",
    "create_symlink": None,
    "cmake_symlink_executable": "cp",
    "echo": "echo",
}


def to_rc(cmd, cmake):
    """Turn one sh command line from CMake into rc."""
    parts = re.split(r"\s*&&\s*", cmd.strip())
    out = []
    # cmake -E's arguments are made relative to the build directory, where
    # mk runs, and need no cd
    cwd = None
    words = [shlex.split(p) for p in parts]
    if len(words) > 1 and words[0][:1] == ["cd"] and all(
            os.path.basename(w[0]) == "cmake" and w[1] == "-E"
            for w in words[1:] if w):
        cwd = words[0][1]
        parts = parts[1:]
    for p in parts:
        if p in (":", ""):
            continue
        words = shlex.split(p)
        if words and os.path.basename(words[0]) == "cmake" and len(words) > 2 and words[1] == "-E":
            sub = words[2]
            args = words[3:]
            if cwd:
                args = [a if a.startswith("-") else os.path.join(cwd, a)
                        for a in args]
            if sub not in CMAKE_E:
                raise SystemExit("ninja2mk: no rc for cmake -E %s in: %s" % (sub, p))
            if sub in ("rm", "remove"):
                args = [a for a in args if a not in ("-f", "-r", "-rf")]
                out.append("rm -f " + " ".join(rcquote(a) for a in args))
                continue
            if sub == "create_symlink":
                # clang++, ld64.lld and such: other names of a program
                # just linked.  Plan 9 has no symlinks, each copy would
                # be 100 MB, and nothing here uses or installs them.
                if out and out[-1].startswith("cd "):
                    out.pop()
                continue
            if sub == "cmake_symlink_executable":
                # the versioned executable and its plain name: a copy
                src, dst = args
                out.append("cp %s %s" % (rcquote(src), rcquote(dst)))
                continue
            out.append(CMAKE_E[sub] + " " + " ".join(rcquote(a) for a in args))
            continue
        if words and words[0] == "cd":
            out.append("cd " + rcquote(words[1]))
            continue
        out.append(" ".join(rcquote(w) for w in words))
    return " && ".join(out) if out else "echo -n"


def rcquote(w):
    if w == "" or re.search(r"[^A-Za-z0-9_./+,:%@-]", w):
        return "'" + w.replace("'", "''") + "'"
    return w


def main():
    args = sys.argv[1:]
    repl = []
    skip = []
    skipcmd = []
    while args and args[0] in ("-r", "-x", "-X"):
        if args[0] == "-r":
            a, _, b = args[1].partition("=")
            repl.append((a, b))
        elif args[0] == "-x":
            skip.append(re.compile(args[1]))
        else:
            skipcmd.append(re.compile(args[1]))
        args = args[2:]
    path, targets = args[0], args[1:]
    n = Ninja()
    n.parse(path, Scope(), os.path.dirname(os.path.abspath(path)))
    if not targets:
        targets = n.defaults

    def fix(s):
        for a, b in repl:
            s = s.replace(a, b)
        return s

    print("MKSHELL=rc")
    print("# made by plan9/tools/ninja2mk.py from build.ninja; do not edit")
    print()
    copies = []
    for b in needed(n, targets):
        if b.rule == "CUSTOM_COMMAND" and not any(r.search(b.rule) for r in skip):
            c = n.command(b)
            if re.search(r"cmake\S* -E copy", c) and not any(r.search(c) for r in skipcmd):
                copies += [fix(o) for o in b.outputs[:1]]
    print("TARGETS=" + " ".join(fix(t) for t in targets))
    print()
    print("all:V:")
    print("\tmk dirs")
    if copies:
        print("\tmk copies")
    print("\tmk $TARGETS")
    print()
    if copies:
        print("copies:V: " + " \\\n\t".join(copies))
        print()
    def isphony(d):
        b = n.byout.get(d)
        return b is not None and b.rule == "phony"

    def files(b):
        """What a phony statement stands for."""
        out = []
        for d in b.inputs + b.implicit:
            if isphony(d):
                out += files(n.byout[d])
            elif d in n.byout:
                out.append(d)
        return list(dict.fromkeys(out))

    dirs = set()
    for b in needed(n, targets):
        out0 = fix(b.outputs[0])
        # Order-only dependencies (||) only say that generated headers
        # must exist first, and phony targets group them: they are
        # files here already (-x) or made by their own rules, so mk
        # sees neither; a file depending on a virtual target would be
        # remade on every run.
        deps = [fix(d) for d in b.inputs + b.implicit
                if d not in (".", "") and not isphony(d)]
        if b.rule == "phony":
            if b.outputs[0] in targets:
                deps = [fix(d) for d in files(b)]
                print("%s:V: %s" % (out0, " ".join(deps)))
                print()
            continue
        if "RERUN_CMAKE" in b.rule or "VERIFY_GLOBS" in b.rule:
            continue
        if any(r.search(b.rule) for r in skip):
            continue
        cmd = n.command(b)
        if any(r.search(cmd) for r in skipcmd):
            continue
        cmd = fix(to_rc(cmd, "cmake"))
        # the output's directory: ninja makes it, mk does not
        d = os.path.dirname(out0)
        if d:
            dirs.add(d)
        print("%s: %s" % (out0, " ".join(deps)))
        print("\t" + cmd)
        for o in b.outputs[1:]:
            if fix(o) != out0:
                print("%s: %s" % (fix(o), out0))
        print()

    # all at once: two mkdir -p at the same time fail
    print("dirs:V:")
    for d in sorted(dirs):
        print("\tmkdir -p " + rcquote(d))


if __name__ == "__main__":
    main()
