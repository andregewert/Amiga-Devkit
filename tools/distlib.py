#!/usr/bin/env python3
# distlib.py - helpers for building Aminet archives (amiga-devkit)
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# The mkdist.py of a project collects its files in dist/<NAME>/ with
# copy()/copytree(), gives them icons with package_icons() and packs the
# archive with pack(). Icons come from amigaicons.py; the project registers
# its own motifs there before it calls package_icons().

import os, shutil, subprocess

from amigaicons import STYLES, WBDRAWER, WBPROJECT, write_icon

DEVKIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_STYLE = 'ModernIcons'   # next to the files, unless there are Masonicons
MASON = 'Masonicons'            # icons by Martin "Mason" Merz, finished files
MASON_DIR = os.path.join(os.path.dirname(DEVKIT), 'icons', MASON)   # in the project


def copy(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)


def copytree(src, dst, ignore=()):
    shutil.copytree(src, dst, ignore=shutil.ignore_patterns(*ignore), dirs_exist_ok=True)


def copy_devkit(dst):
    """ the devkit itself, for a project that puts its sources into the
        archive (not required, see docs/Amiga-Regeln.md) """
    copytree(DEVKIT, dst, ignore=('.git', '__pycache__'))


def to_latin1_text(md):
    """ UTF-8 text (README*.md) as ISO-8859-1 bytes for the Amiga """
    table = {'„': '"', '“': '"', '”': '"', '–': '-', '—': '-',
             '…': '...', '→': '->', '≤': '<=', '≥': '>=', '’': "'"}
    return ''.join(table.get(ch, ch) for ch in md).encode('latin-1', 'replace')


def latin1_copy(src, dst):
    with open(src, encoding='utf-8') as f:
        text = to_latin1_text(f.read())
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, 'wb') as f:
        f.write(text)


def package_icons(pkg, name, icons, drawer_icon=None, mason=MASON_DIR):
    """ a complete set of every style in Icons/<Style>/ together with a script
        Icons/Use<Style> that copies that set over, and icons next to the
        files: Modern Icons, which keep the classic picture for a Workbench
        without colour icons.
        If the project has icons by Mason in the directory mason, laid out like
        the generated sets, they are one more set and those next to the files;
        what is missing there stays a Modern Icon. AUTHOR in this set names
        the artist and is only in Icons/Masonicons/. The script gets the icon
        UseMasonicons.info beside that directory, if there is one.
        icons: (path in pkg, role, kind, write_icon keywords).
        drawer_icon: name of the package drawer's icon in Icons/<Style>/,
        needed if a file in pkg is called like the package (Kickdown).  """
    drawer_icon = drawer_icon or name
    target = '' if drawer_icon == name else name + '.info'
    styles = list(STYLES)
    if os.path.isdir(mason):
        styles.append(MASON)
    for style in styles:
        sets = os.path.join(pkg, 'Icons', style)
        omit = drawer_icon + '.info'
        if style == MASON:
            copytree(mason, sets)
            omit += '|AUTHOR|AUTHOR.info'
        else:
            write_icon(os.path.join(sets, drawer_icon), style, 'drawer', WBDRAWER)
            for path, role, kind, kw in icons:
                write_icon(os.path.join(sets, path), style, role, kind, **kw)
        script = os.path.join(pkg, 'Icons', 'Use' + style)
        with open(script, 'w', encoding='latin-1', newline='\n') as f:
            f.write('; gives the files of %s the %s icons\n'
                    '; (double click, IconX runs it in this drawer)\n'
                    'Copy %s/~(%s) / ALL CLONE QUIET\n'
                    'Copy %s/%s.info //%s CLONE QUIET\n'
                    'Echo "%s icons copied. Close and reopen the drawers to see them."\n'
                    % (name, style, style, omit, style, drawer_icon, target, style))
        write_icon(script, DEFAULT_STYLE if style == MASON else style, 'tiles', WBPROJECT,
                   default_tool='C:IconX')
        own = os.path.join(os.path.dirname(mason), 'Use' + MASON + '.info')
        if style == MASON and os.path.exists(own):
            copy(own, script + '.info')
    # the same as these scripts do
    for style in [DEFAULT_STYLE] + styles[len(STYLES):]:
        sets = os.path.join(pkg, 'Icons', style)
        copytree(sets, pkg, ignore=(drawer_icon + '.info', 'AUTHOR', 'AUTHOR.info'))
        if os.path.exists(os.path.join(sets, drawer_icon + '.info')):
            copy(os.path.join(sets, drawer_icon + '.info'), pkg + '.info')


def pack(dist, name):
    """ dist/<name>.lha from dist/<name>/ and its icon, plus dist/<name>.readme
        (the Aminet readme, expected as dist/<name>/<name>.readme)        """
    pkg = os.path.join(dist, name)
    arc = os.path.join(dist, name + '.lha')
    files = [name + '.info']
    for dirpath, dirnames, filenames in os.walk(pkg):
        dirnames.sort()
        for fn in sorted(filenames):
            files.append(os.path.relpath(os.path.join(dirpath, fn), dist))
    # an LhA that can create archives: jlha (Debian: jlha-utils) or lha for UNIX
    tool = shutil.which('jlha') or 'lha'
    subprocess.run([tool, 'ao5q', arc] + files, cwd=dist, check=True)
    shutil.copy2(os.path.join(pkg, name + '.readme'), os.path.join(dist, name + '.readme'))
    print('created', arc, os.path.getsize(arc), 'bytes')
