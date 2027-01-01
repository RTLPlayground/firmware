#!/usr/bin/env python3
"""Build the web console TAB help from the CLI help text.

  cli_help.py [<file.c>...] < app.js > app.js.out
  cli_help.py --dump [<file.c>...]

Without files it reads SRC of the repository.

The commands are the X("name", ...) entries of VERBS, their help lines
the strings printed by cmd_parse_help() and cmd_help(). The words for
completion come from the help lines, by position and by the word before
("" after a value).
The JSON replaces the "@CLI_HELP@" and "@CLI_WORDS@" string literals in the JS.
"""
import json
import re
import sys
from pathlib import Path

SRC = ('cli/cmd_parser.c', 'cli/cmd_parse_1.c')
STR = r'"(?:[^"\\\n]|\\.)*"'


def strip_comments(src):
    out = []
    for m in re.finditer(r'//[^\n]*|/\*.*?\*/|' + STR + r"|'(?:[^'\\]|\\.)*'|.", src, re.S):
        t = m.group(0)
        out.append(' ' if t.startswith(('//', '/*')) else t)
    return ''.join(out)


def block(src, i):
    """Text of the {...} block starting at the first '{' from index i."""
    i = src.index('{', i)
    depth = 0
    for m in re.finditer(STR + r"|'(?:[^'\\]|\\.)*'|[{}]", src[i:]):
        if m.group(0) == '{':
            depth += 1
        elif m.group(0) == '}':
            depth -= 1
            if depth == 0:
                return src[i:i + m.end()]
    return src[i:]


def unescape(s):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), s)


def split(s, sep):
    """s split at sep outside <...>, [...] and (...)."""
    res, cur, depth = [], '', 0
    for c in s:
        if c == sep and not depth:
            res.append(cur)
            cur = ''
            continue
        depth += (c in '<[(') - (c in '>])')
        cur += c
    return res + [cur]


def choices(tok):
    """The plain words a help word stands for: itself or the first words of [a|b c]."""
    if tok.startswith('[') and tok.endswith(']'):
        return [w for w in (split(a, ' ')[0] for a in split(tok[1:-1], '|')) if re.fullmatch(r'\w[\w-]*', w)]
    return [tok] if re.fullmatch(r'\w[\w-]*', tok) else []


def main():
    dump = '--dump' in sys.argv
    files = [a for a in sys.argv[1:] if a != '--dump']
    files = files or [str(Path(__file__).resolve().parent.parent / f) for f in SRC]
    src = '\n'.join(strip_comments(open(f).read()) for f in files)

    m = re.search(r'#define\s+VERBS\(X\)((?:[^\n]*\\\n)*[^\n]*)', src)
    verbs = re.findall(r'X\(\s*"([^"]+)"', m.group(1)) if m else []
    body = ''.join(block(src, m.end()) for m in re.finditer(r'\bvoid\s+(?:cmd_parse_help|cmd_help)\s*\(', src))
    text = '\n'.join(''.join(unescape(s[1:-1]) for s in re.findall(STR, a)) for a in
                      re.findall(r'\b\w+\s*\(((?:\s*' + STR + r')+)\s*\)', body))
    if not verbs or not text:
        sys.exit('cli_help.py: no VERBS or cmd_parse_help() in ' + ' '.join(files))

    lines = {v: [] for v in verbs}
    for line in text.split('\n'):
        t = line.split()
        if t and t[0] in lines and line.strip() not in lines[t[0]]:
            lines[t[0]].append(line.strip())

    help, words = {}, {}
    for v in verbs:
        help[v] = '\n'.join(lines[v]) or v
        pos = {}
        for line in lines[v]:
            t = [w for w in split(line, ' ') if w and not w.startswith('(')]
            for i in range(1, len(t)):
                for k in (choices(t[i - 1]) if i > 1 else []) or ['']:
                    pos.setdefault(i, {}).setdefault(k, set()).update(choices(t[i]))
        pos = {i: {k: w for k, w in g.items() if w} for i, g in pos.items()}
        pos = {i: g for i, g in pos.items() if g}
        if pos:
            words[v] = [{k: sorted(w) for k, w in sorted(pos.get(i, {}).items())}
                        for i in range(1, max(pos) + 1)]

    help = dict(sorted(help.items()))
    if dump:
        for k, v in help.items():
            print(v)
            for i, w in enumerate(words.get(k, ()), 1):
                print('    %d: %s' % (i, ' | '.join((g + ': ' if g else '') + ' '.join(v) for g, v in w.items())))
        return
    js = sys.stdin.read()
    for p, v in (('"@CLI_HELP@"', help), ('"@CLI_WORDS@"', words)):
        if js.count(p) != 1:
            sys.exit('cli_help.py: expected one ' + p + ' in the JS')
        js = js.replace(p, json.dumps(v, separators=(',', ':')))
    sys.stdout.write(js)


if __name__ == '__main__':
    main()
