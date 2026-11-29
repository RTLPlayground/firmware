#!/usr/bin/env python3
"""Build the web console TAB help from the CLI C sources.

  cli_help.py cmd_parser.c *_cli.c < app.js > app.js.out
  cli_help.py --dump cmd_parser.c *_cli.c

Top-level commands come from cmd_compare(0, "X"). The help line of a
command is its usage text from cmd_error("..."), else the
cmd_compare(1, "...") words of its handler, else just the name.
The words for completion are the cmd_compare(N, "...") of the handler,
by position N and by the cmd_compare(N-1, "...") word of the nearest
enclosing if ("" when there is none). The JSON replaces the "@CLI_HELP@" and "@CLI_WORDS@"
string literals in the JS.
"""
import json
import re
import sys

STR = r'"(?:[^"\\\n]|\\.)*"'
CMP = r'cmd_compare\(([0-9]),\s*"([^"]+)"\)'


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


def guarded(text):
    """(N, word, guards) of each cmd_compare(N, "word") in text. The guards
    are the cmd_compare(N-1, ...) words in the condition of the nearest
    enclosing block that has any; a negated !cmd_compare does not count."""
    res, stack, last = [], [], 0
    for m in re.finditer(CMP + '|' + STR + r"|'(?:[^'\\]|\\.)*'|[{};]", text):
        t = m.group(0)
        if m.group(1):
            n, g = int(m.group(1)), ()
            for h in reversed(stack):
                g = tuple(w for i, w in re.findall(r'(?<!!)' + CMP, h) if int(i) == n - 1)
                if g:
                    break
            res.append((n, m.group(2), g))
        elif t in '{};':
            if t == '{':
                stack.append(text[last:m.start()])
            elif t == '}' and stack:
                stack.pop()
            last = m.end()
    return res


def unescape(s):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), s)


def errors(text):
    """Concatenated string literals of every cmd_error(...) call and of
    print_string("Error: ...") / print_string("Usage: ...")."""
    res = []
    call = r'\b(?:cmd_error\s*\(|print_string\s*\((?=\s*"(?:Error|Usage|usage):))'
    for m in re.finditer(call + r'((?:\s*\\?\s*' + STR + r')+)', text):
        res.append(''.join(unescape(s[1:-1]) for s in re.findall(STR, m.group(1))))
    return res


def main():
    dump = '--dump' in sys.argv
    files = [a for a in sys.argv[1:] if a != '--dump']
    src = '\n'.join(strip_comments(open(f).read()) for f in files)

    funcs = {}
    for m in re.finditer(r'^\w[\w \t*]*?\b(\w+)\s*\([^;{)]*\)[^;{()]*\{', src, re.M):
        funcs.setdefault(m.group(1), block(src, m.start()))

    def body(text, depth=2, seen=None):
        seen = seen if seen is not None else set()
        res = [text]
        if depth:
            for f in re.findall(r'\b(\w+)\s*\(', text):
                if f in funcs and f not in seen:
                    seen.add(f)
                    res += body(funcs[f], depth - 1, seen)
        return res

    help, words = {}, {}
    for m in re.finditer(r'((?:cmd_compare\(0,\s*"[^"]+"\)\s*(?:\|\|\s*)?)+)', src):
        names = re.findall(r'cmd_compare\(0,\s*"([^"]+)"\)', m.group(1))
        texts = body(block(src, m.end()))
        text = '\n'.join(texts)
        uses = {}
        for n in names:
            word = r'^(?:\S[^:]*:)?\s*(' + re.escape(n) + r'(?![\w-]).*)'
            use = []
            for e in errors(text):
                for line in e.split('\n'):
                    u = re.search(word, line)
                    if u and u.group(1).strip() not in use:
                        use.append(u.group(1).strip())
            if len(use) > 1:
                use = [u for u in use if u != n]
            uses[n] = use
        for n in names:
            use = uses[n]
            if not use and not any(uses.values()):   # an alias of a documented name: just the name
                subs = list(dict.fromkeys(re.findall(r'cmd_compare\(1,\s*"([^"]+)"\)', text)))
                use = [n + (' [' + '|'.join(subs) + ']' if subs else '')]
            help.setdefault(n, '\n'.join(use) or n)
        pos = {}
        for t in texts:
            for i, w, g in guarded(t):
                if i:
                    for k in g or ('',):
                        pos.setdefault(i, {}).setdefault(k, set()).add(w)
        for n in names:
            if pos and (uses[n] or not any(uses.values())):
                words.setdefault(n, [{k: sorted(v) for k, v in sorted(pos.get(i, {}).items())}
                                     for i in range(1, max(pos) + 1)])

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
