"""Pixel widths of field messages in FireRed's fonts, and re-wrapping of lines
that fit Emerald's message box but not FireRed's narrower one."""
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
MAX_WIDTH = 200
PLACEHOLDERS = {'PLAYER': 'WWWWWWW', 'RIVAL': 'WWWWWWW', 'KUN': '', 'STR_VAR_1': 'MMMMMMMMMM',
                'STR_VAR_2': 'MMMMMMMMMM', 'STR_VAR_3': 'MMMMMMMMMM'}


def _load():
    charmap = {}
    for line in open(os.path.join(ROOT, 'charmap.txt'), encoding='utf-8'):
        m = re.match(r"'(\\?.)'\s*=\s*([0-9A-F]{2})\s*(?:@.*)?$", line.strip())
        if m:
            charmap.setdefault(m.group(1)[-1], int(m.group(2), 16))
    src = open(os.path.join(ROOT, 'src/text.c'), encoding='utf-8').read()
    tables = []
    for name in ('Male', 'Female'):
        body = re.search(r'sFont%sLatinGlyphWidths\[\]\s*=\s*\{(.*?)\};' % name, src, re.S).group(1)
        tables.append([int(n) for n in re.findall(r'\d+', re.sub(r'//.*', '', body))])
    return charmap, tables


CHARMAP, TABLES = _load()


def width(line):
    for name, value in PLACEHOLDERS.items():
        line = line.replace('{%s}' % name, value)
    line = re.sub(r'\{[^}]*\}', '', line)
    total = [0, 0]
    for c in line:
        for i, t in enumerate(TABLES):
            total[i] += t[CHARMAP[c]] if c in CHARMAP else 6
    return max(total)


def rewrap(text):
    """text: a whole message with \\n \\l \\p control codes and no trailing $."""
    out = []
    for para in text.split('\\p'):
        lines = re.split(r'\\n|\\l', para)
        if any(width(l) > MAX_WIDTH for l in lines):
            words = ' '.join(l.strip() for l in lines).split(' ')
            lines, cur = [], ''
            for w in words:
                if cur and width(cur + ' ' + w) > MAX_WIDTH:
                    lines.append(cur)
                    cur = w
                else:
                    cur = (cur + ' ' + w) if cur else w
            lines.append(cur)
        out.append(lines)
    return out


def to_strings(paras, indent='\t'):
    rows = []
    for p, lines in enumerate(paras):
        for i, line in enumerate(lines):
            last = i == len(lines) - 1
            if last:
                end = '$' if p == len(paras) - 1 else '\\p'
            else:
                end = '\\n' if i == 0 else '\\l'
            rows.append('%s.string "%s%s"' % (indent, line, end))
    return '\n'.join(rows)


if __name__ == '__main__':
    import glob
    ws = []
    for f in glob.glob(os.path.join(ROOT, 'data/maps/*/text.inc')):
        for s in re.findall(r'\.string "(.*?)"', open(f, encoding='utf-8').read()):
            for l in re.split(r'\\[nlp]|\$', s):
                if '{' not in l:
                    ws.append((width(l), l, os.path.basename(os.path.dirname(f))))
    ws.sort(reverse=True)
    print(len(ws), ws[:12])
