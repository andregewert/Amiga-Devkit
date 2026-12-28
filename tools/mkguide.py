#!/usr/bin/env python3
# mkguide.py - makes AmigaGuide files from Markdown texts (amiga-devkit)
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
#   mkguide.py <guide> <version> <text.md> [<text.md>]
#
# The texts are Markdown (UTF-8), so they can be read on GitHub, too. One text makes
# a guide in one language. Two texts, the English one first, make one guide with a
# page to choose the language; each page has a button to the same page in the other
# language. For that both texts must have the same structure: the same headings,
# lists, tables and examples in the same order. That is checked, and so are all links.
#
# What is understood:
#   # title          the first page: text up to the next heading, then the contents
#   ## heading       a page with a menu of its sections
#   ### heading      a page
#   paragraphs, "- " lists, tables, ``` examples, **bold**, `code`, [label](#heading)
# A link to another guide in the same drawer (*.guide) opens its first page. Other
# links show their address, except to files (*.md): only the label remains.
#
# The pages are named after the English headings, as on GitHub, with the language
# before them if there are two: en_start-menu, de_start-menu. The output is
# ISO-8859-1. Lines are at most WIDTH characters wide, which fits into a window of
# 640 pixels with an 8 pixel font.

import os, re, sys

WIDTH = 74
LANGUAGES = {'en': ('English', 'Contents', 'Sections'), 'de': ('Deutsch', 'Inhalt', 'Abschnitte')}


class Page:
    def __init__(self, level, title):
        self.level, self.title, self.blocks, self.sections = level, title, [], []
        self.slug = slug(title)


def slug(title):
    """ the anchor GitHub makes of a heading """
    return re.sub(r'[^\w\- ]', '', title.lower()).replace(' ', '-')


def fail(text):
    sys.exit('mkguide: ' + text)


def cells(line):
    return [c.strip().replace('\\|', '|') for c in re.split(r'(?<!\\)\|', line.strip().strip('|'))]


def read(path):
    """ the pages of a text; a block is (kind, content) """
    pages, lines, i = [], open(path, encoding='utf-8').read().split('\n'), 0
    while i < len(lines):
        line = lines[i]
        i += 1
        heading = re.match(r'(#{1,3}) (.*)', line)
        if heading:
            pages.append(Page(len(heading[1]), heading[2]))
        elif line.startswith('```'):
            code = []
            while i < len(lines) and not lines[i].startswith('```'):
                code.append(lines[i])
                i += 1
            if i == len(lines):
                fail('%s: an example has no end' % path)
            i += 1
            wide = [c for c in code if len(c) > WIDTH - 2]
            if wide:
                fail('%s: example is too wide: %s' % (path, wide[0]))
            pages[-1].blocks.append(('code', code))
        elif line.startswith('|'):
            rows = [cells(line)]
            while i < len(lines) and lines[i].startswith('|'):
                rows.append(cells(lines[i]))
                i += 1
            if len(set(map(len, rows))) != 1:
                fail('%s: table with different rows: %s' % (path, rows[0]))
            pages[-1].blocks.append(('table', [rows[0]] + rows[2:]))
        elif line.startswith('- '):
            items = [line[2:]]
            while i < len(lines) and re.match(r'- |  +\S', lines[i]):
                if lines[i][0] == '-':
                    items.append(lines[i][2:])
                else:
                    items[-1] += ' ' + lines[i].strip()
                i += 1
            pages[-1].blocks.append(('list', items))
        elif line.strip() and not line.startswith('<!--'):
            text = line.strip()
            while i < len(lines) and lines[i].strip() and not re.match(r'#{1,3} |```|\||- ', lines[i]):
                text += ' ' + lines[i].strip()
                i += 1
            pages[-1].blocks.append(('text', text))
    if [p.level for p in pages].count(1) != 1 or pages[0].level != 1:
        fail('%s: exactly one title is needed, in the first line' % path)
    if len({p.slug for p in pages}) != len(pages):
        fail('%s: a heading occurs twice' % path)
    for p in pages[1:]:
        if p.level == 2:
            chapter = p
            pages[0].sections.append(p)
        else:
            chapter.sections.append(p)
    return pages


def compare(a, b):
    """ whether two texts have the same structure """
    for x, y in zip(a, b):
        if x.level != y.level:
            fail('"%s" and "%s" are not on the same level' % (x.title, y.title))
        size = lambda blocks: [(k, 0 if k == 'text' else len(c)) for k, c in blocks if k != 'text']
        if size(x.blocks) != size(y.blocks):
            fail('"%s" and "%s" differ: %s, %s' % (x.title, y.title, size(x.blocks), size(y.blocks)))
    if len(a) != len(b):
        fail('the texts have %d and %d headings' % (len(a), len(b)))


def quote(text):
    return text.replace('\\', '\\\\').replace('@', '\\@')


class Writer:
    """ turns blocks into lines; links maps an anchor to the name of a node """
    def __init__(self, links, path):
        self.links, self.path, self.used = links, path, set()

    def words(self, text, bold=False, plain=False):
        """ text as a list of (visible, guide) without the spaces between them """
        out, at, glue = [], 0, False

        def add(piece, before, after):
            nonlocal glue
            parts = piece.split(' ')
            for n, w in enumerate(parts):
                if n:
                    glue = False
                if w:
                    item = (w, before + quote(w) + after)
                    if glue and out:
                        out[-1] = (out[-1][0] + item[0], out[-1][1] + item[1])
                    else:
                        out.append(item)
                    glue = True
        on, off = ('@{b}', '@{ub}') if bold else ('', '')
        code = ('', '') if plain else ('@{b}', '@{ub}')
        for m in re.finditer(r'\*\*(.+?)\*\*|`([^`]+)`|\[([^\]]+)\]\(([^)]+)\)', text):
            add(text[at:m.start()], on, off)
            if m[1]:
                add(m[1].replace('`', ''), '@{b}', '@{ub}')
            elif m[2]:
                add(m[2], *code)
            elif m[4][0] == '#' or m[4].endswith('.guide'):
                node = m[4] + '/MAIN' if m[4][0] != '#' else self.links.get(m[4][1:])
                if not node:
                    fail('%s: there is no page %s' % (self.path, m[4]))
                # a button is not split; the Amiga draws it a little wider than its label
                label = ('\0' + m[3], '@{"%s" link "%s"}' % (m[3].replace('"', "'"), node))
                if glue and out:
                    out[-1] = (out[-1][0] + label[0], out[-1][1] + label[1])
                else:
                    out.append(label)
                glue = True
            else:
                name = m[3].replace('`', '')
                target = m[4].replace('mailto:', '')
                add(name if m[4].endswith('.md') or name == target else '%s (%s)' % (name, target), on, off)
            at = m.end()
        add(text[at:], on, off)
        return out

    def wrap(self, text, indent=0, first=None, bold=False, width=WIDTH, plain=False):
        """ lines of at most width characters """
        lines, line, used = [], ' ' * indent if first is None else first, indent
        start = used
        for seen, guide in self.words(text, bold, plain):
            if used + len(seen) + (used > start) > width and used > start:
                lines.append(line)
                line, used = ' ' * indent, indent
            if used > start:
                line += ' '
                used += 1
            line += guide
            used += len(seen)
        # one switch for several words
        return [re.sub(r'@\{ub\}( +)@\{b\}', r'\1', l) for l in lines + [line]]

    def table(self, rows):
        head, rows = rows[0], rows[1:]
        width = lambda c: sum(len(w[0]) + 1 for w in self.words(c)) - 1
        widths = [max(width(r[i]) for r in rows + [head]) for i in range(len(head))]
        out = []
        # all beside each other if there is room
        if sum(widths[:-1]) + 2 * len(widths) <= WIDTH - (30 if len(widths) == 2 else widths[-1]):
            if len(widths) == 2 and widths[0] > 26:
                return self.definitions(head, rows)
            for n, row in enumerate([head] + rows):
                first, column = '', 0
                for i, c in enumerate(row[:-1]):
                    got = self.wrap(c, bold=not n or not i, width=999, plain=i > 0)[0]
                    column += widths[i] + 2
                    first += got + ' ' * (widths[i] + 2 - width(c))
                out += self.wrap(row[-1], column, first, bold=not n, plain=True)
                if not n:
                    out.append('')
            return out
        return self.definitions(head, rows)

    def definitions(self, head, rows):
        """ the first column as a line of its own, the others below it """
        out = []
        for row in rows:
            out += self.wrap(row[0], bold=True) + self.wrap(row[1], 4, plain=True)
            for name, c in zip(head[2:], row[2:]):
                out += self.wrap('%s: %s' % (name, c), 4, plain=True)
            out.append('')
        return out[:-1]

    def blocks(self, blocks):
        out = []
        for kind, content in blocks:
            if kind == 'text':
                out += self.wrap(content)
            elif kind == 'list':
                for item in content:
                    out += self.wrap(item, 2, '- ')
            elif kind == 'code':
                out += ['  ' + quote(c) if c else '' for c in content]
            else:
                out += self.table(content)
            out.append('')
        return out


def menu(pages, names):
    return ['  @{"%s" link "%s"}' % (' %s ' % p.title.replace('`', '').replace('"', "'"), names[p.slug]) for p in pages]


def main():
    target, version, paths = sys.argv[1], sys.argv[2], sys.argv[3:]
    texts = [read(p) for p in paths]
    both = len(texts) == 2
    if both:
        compare(*texts)
    title = texts[0][0].title
    out = ['@database "%s"' % os.path.basename(target), '@$VER: %s %s' % (os.path.basename(target), version),
           '@author "André Gewert"', '@(c) "Copyright (c) 2026 André Gewert"', '']
    langs = ['en', 'de'][:len(texts)]
    # names of the pages: the English anchors
    names = []
    for lang, pages in zip(langs, texts):
        ids = [('%s_%s' % (lang, e.slug) if e.level > 1 else lang) if both else (e.slug if e.level > 1 else 'Main')
               for e in texts[0]]
        names.append(dict(zip((p.slug for p in pages), ids)))
    if both:
        out += ['@node "Main" "%s"' % title, '', '@{b}%s@{ub}' % title, '']
        for text in (t[0].blocks[0][1] for t in texts):
            out += Writer({}, '').wrap(text) + ['']
        out += ['', '  @{" English " link "en"}', '', '  @{" Deutsch " link "de"}', '', '@endnode', '']
    for n, pages in enumerate(texts):
        w = Writer(names[n], paths[n])
        chapter = pages[0]
        for i, p in enumerate(pages):
            name = names[n][p.slug]
            out.append('@node "%s" "%s"' % (name, p.title.replace('"', "'").replace('`', '')))
            if p.level == 1:
                toc = 'Main'
            else:
                if p.level == 2:
                    chapter = p
                toc = names[n][(pages[0] if p.level == 2 else chapter).slug]
            if name != 'Main':
                out.append('@toc "%s"' % toc)
            if i:
                out.append('@prev "%s"' % names[n][pages[i - 1].slug])
            if i + 1 < len(pages):
                out.append('@next "%s"' % names[n][pages[i + 1].slug])
            plain = p.title.replace('`', '')
            line = '@{b}%s@{ub}' % quote(plain)
            if both:
                other = names[1 - n][texts[1 - n][i].slug]
                label = ' %s ' % LANGUAGES[langs[1 - n]][0]
                line += ' ' * max(2, WIDTH - len(plain) - len(label)) + '@{"%s" link "%s"}' % (label, other)
            out += ['', line, '']
            out += w.blocks(p.blocks)
            if p.sections:
                lang = LANGUAGES[langs[n]]
                out += ['@{b}%s@{ub}' % lang[1 if p.level == 1 else 2], ''] + menu(p.sections, names[n]) + ['']
            out += ['@endnode', '']
    os.makedirs(os.path.dirname(target) or '.', exist_ok=True)
    text = '\n'.join(out)
    for a, b in (('–', '-'), ('„', '"'), ('“', '"'), ('”', '"'), ('…', '...'), ('→', '->')):
        text = text.replace(a, b)
    try:
        data = text.encode('latin-1')
    except UnicodeEncodeError as e:
        fail('not in ISO-8859-1: "%s"' % text[e.start - 20:e.end + 5])
    with open(target, 'wb') as f:
        f.write(data)


if __name__ == '__main__':
    main()
