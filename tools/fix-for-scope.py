#!/usr/bin/env python3
"""
Fix Watcom's old for-scope rule in build/ra-src, driven by compiler errors.

Watcom C++ 10.6 (like C++ before 1998) kept a variable declared in a for statement alive after the loop:
    for (int i = 0; i < n; i++) ...;   use(i);
GCC 16 rejects that ("'i' was not declared in this scope"), or - worse - finds a different `i`, e.g. the C
library's index() for a loop variable called `index`. This tool hoists the declaration in front of the loop,
which is exactly the scope Watcom gave it:
    int i; for (i = 0; i < n; i++) ...;   use(i);

    tools/fix-for-scope.py FILE.log...     compiler output (one or more ninja/gcc logs)

For each error "'NAME' was not declared" or "overloaded function with no contextual type information" (the
name is read at the error column) at FILE:LINE, it looks backwards from LINE for the closest
`for ( TYPE NAME =` and rewrites it. Prints what it changed; save the result with tools/ra-patch.sh.
"""
import re
import sys

ERR = re.compile(r"^(/[^:]+):(\d+):(\d+): error: (?:'(\w+)' was not declared in this scope|cannot resolve overloaded function '(\w+)'|"
                 r"overloaded function with no contextual type information|invalid operands of types "
                 r"'[^']*' and '<unresolved overloaded function type>'|invalid operands of types "
                 r"'<unresolved overloaded function type>')")


def name_at(line, col):
    m = re.match(r"\w+", line[col - 1:])
    return m.group(0) if m else None


def main(logs):
    todo = {}
    for log in logs:
        for raw in open(log, errors="replace"):
            m = ERR.match(raw.strip())
            if not m:
                continue
            path, ln, col, name = m.group(1), int(m.group(2)), int(m.group(3)), m.group(4) or m.group(5)
            todo.setdefault(path, []).append((ln, col, name))
    changed = 0
    for path, errs in todo.items():
        lines = open(path, encoding="latin-1").read().split("\n")
        done = set()
        for ln, col, name in sorted(errs):
            names = [name] if name else []
            if not names:
                # no name in the message (the column counts tabs as 8): try every identifier on the line
                names = [n for n in dict.fromkeys(re.findall(r"[A-Za-z_]\w*", lines[ln - 1]))
                         if n not in ("for", "if", "while", "return", "int", "sizeof")]
            for name in names:
                if hoist(lines, ln, name, done, path):
                    changed += 1
                    break
            else:
                print(f"{path}:{ln}: no for-declaration of {names} found", file=sys.stderr)
        with open(path, "w", encoding="latin-1") as f:
            f.write("\n".join(lines))
    print(f"{changed} declarations hoisted")


def hoist(lines, ln, name, done, path):
    pat = re.compile(r"\bfor\s*\(\s*((?:unsigned\s+|signed\s+|const\s+)?[A-Za-z_][\w:]*\s*\**\s*)\b" +
                     re.escape(name) + r"\s*=")
    for i in range(ln - 1, max(-1, ln - 400), -1):
        if re.match(r"^[A-Za-z_][\w\s:*&<>,]*\(.*\)\s*(const)?\s*$", lines[i]) and not lines[i].startswith(("\t", " ")):
            return False  # reached the start of the function
        m = pat.search(lines[i])
        if m:
            if (i, name) in done:
                return True
            typ = m.group(1).strip()
            lines[i] = lines[i][:m.start()] + f"{typ} {name}; for ({name} =" + lines[i][m.end():]
            done.add((i, name))
            print(f"{path}:{i + 1}: hoisted '{typ} {name}' (used after the loop at line {ln})")
            return True
    return False

if __name__ == "__main__":
    main(sys.argv[1:])
