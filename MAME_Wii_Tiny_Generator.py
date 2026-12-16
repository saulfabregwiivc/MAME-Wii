#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate driver-specific tiny_<driver>.c and tiny_<driver>.mak for MAME Wii.

Designed for the source layout/build rules in MAME-Wii-sfg-MOD-src.zip.
It reads src/mame/mame.mak rather than guessing archive membership.
"""

from __future__ import annotations
import argparse
import re
import sys
from pathlib import Path


def strip_comments(text: str) -> str:
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    return text


def split_args(text: str) -> list[str]:
    args, start, depth, quote, escaped = [], 0, 0, None, False
    for i, ch in enumerate(text):
        if quote:
            if escaped:
                escaped = False
            elif ch == '\\':
                escaped = True
            elif ch == quote:
                quote = None
        elif ch in ('"', "'"):
            quote = ch
        elif ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
        elif ch == ',' and depth == 0:
            args.append(text[start:i].strip())
            start = i + 1
    args.append(text[start:].strip())
    return args


def macro_calls(text: str, names=('GAME', 'GAMEL', 'GAMEC', 'GAMELC')):
    clean = strip_comments(text)
    pat = re.compile(r'\b(' + '|'.join(names) + r')\s*\(')
    pos = 0
    while True:
        m = pat.search(clean, pos)
        if not m:
            break
        i, depth, quote, escaped = m.end(), 1, None, False
        start = i
        while i < len(clean) and depth:
            ch = clean[i]
            if quote:
                if escaped: escaped = False
                elif ch == '\\': escaped = True
                elif ch == quote: quote = None
            elif ch in ('"', "'"): quote = ch
            elif ch == '(': depth += 1
            elif ch == ')': depth -= 1
            i += 1
        if depth == 0:
            yield m.group(1), split_args(clean[start:i-1])
        pos = i


def logical_lines(path: Path):
    if not path.exists():
        return []
    lines, buf = [], ''
    for raw in path.read_text(errors='replace').splitlines():
        line = raw.rstrip()
        if not buf:
            buf = line
        else:
            buf += ' ' + line.lstrip()
        if buf.endswith('\\'):
            buf = buf[:-1]
        else:
            lines.append(buf)
            buf = ''
    if buf:
        lines.append(buf)
    return lines


def parse_archive(mak: str, archive: str):
    lines = mak.splitlines()
    target = re.compile(r'^\s*\$\(MAMEOBJ\)/' + re.escape(archive) + r'\s*:\s*\\?\s*$')
    for i, line in enumerate(lines):
        if target.match(line):
            block = line.split(':', 1)[1]
            j = i + 1
            while j < len(lines) and (lines[j].startswith('\t') or lines[j].strip().endswith('\\')):
                block += ' ' + lines[j].strip().rstrip('\\')
                j += 1
            objs = re.findall(r'\$\((DRIVERS|VIDEO|MACHINE|AUDIO|LAYOUT)\)/([A-Za-z0-9_]+\.o)', block)
            return objs
    return None


def source_for_object(mak: str, kind: str, obj: str, root: Path):
    target = f'$(%s)/%s:' % (kind, obj)
    for line in mak.splitlines():
        if line.lstrip().startswith(target):
            rhs = line.split(':', 1)[1]
            m = re.search(r'\$\(MAMESRC\)/([^\s\\]+)', rhs)
            if m:
                p = root / 'src/mame' / m.group(1)
                if p.exists(): return p
    # Standard source naming fallback
    folder = {'DRIVERS':'drivers','VIDEO':'video','MACHINE':'machine','AUDIO':'audio','LAYOUT':'layout'}[kind]
    p = root / 'src/mame' / folder / (obj[:-2] + '.c')
    return p if p.exists() else None


def find_games(root: Path, mak: str, archive: str, driver: str):
    members = parse_archive(mak, archive)
    if members is None:
        raise RuntimeError(f'No se encontró la regla $(MAMEOBJ)/{archive} en src/mame/mame.mak')
    driver_src = None
    for kind, obj in members:
        if kind == 'DRIVERS':
            p = source_for_object(mak, kind, obj, root)
            if p:
                # Find a source containing game declarations and a hardware machine config.
                if any(True for _ in macro_calls(p.read_text(errors='replace'))):
                    driver_src = p
                    break
    # A common legacy arrangement declares GAME() in a secondary *drvr.c file.
    if driver_src is None:
        for line in logical_lines(mak):
            if line.lstrip().startswith('$(DRIVERS)/') and '$(MAMESRC)/drivers/' in line:
                rel = re.search(r'\$\(MAMESRC\)/([^\s\\]+)', line)
                if rel:
                    p = root / 'src/mame' / rel.group(1)
                    if p.exists() and any(True for _ in macro_calls(p.read_text(errors='replace'))):
                        driver_src = p
                        break
    if driver_src is None:
        raise RuntimeError('No pude localizar el archivo fuente que contiene las declaraciones GAME() del driver.')

    all_games, exact = [], []
    for macro, a in macro_calls(driver_src.read_text(errors='replace')):
        # Legacy GAME/GAMEL signatures: year, shortname, parent, machine, input, init, ...
        if len(a) < 6:
            continue
        short = re.sub(r'\s+', '', a[1])
        machine = re.sub(r'\s+', '', a[3])
        if not re.fullmatch(r'[A-Za-z0-9_]+', short):
            continue
        if machine == driver:
            all_games.append(short)
        if short == driver:
            exact.append(short)
    return members, driver_src, sorted(set(all_games)), sorted(set(exact))


def detect_cores(root: Path, members, driver_src: Path):
    texts = []
    for kind, obj in members:
        p = source_for_object((root/'src/mame/mame.mak').read_text(errors='replace'), kind, obj, root)
        if p and p.suffix.lower() == '.c':
            texts.append(p.read_text(errors='replace'))
    texts.append(driver_src.read_text(errors='replace'))
    # The machine configuration is commonly in drivers/<driver>.c, separate from *drvr.c.
    machine_file = root / 'src/mame/drivers' / (driver_src.stem.replace('drvr', '') + '.c')
    # Also include the archive's conventional hardware source where present.
    # The selected driver name is recovered from the archive's neogeo.o-style object.
    for kind, obj in members:
        if kind == 'DRIVERS':
            candidate = root / 'src/mame/drivers' / (obj[:-2] + '.c')
            if candidate.exists(): texts.append(candidate.read_text(errors='replace'))
    joined = '\n'.join(texts)
    cpus = sorted(set(re.findall(r'\bMDRV_CPU_ADD(?:_TAG)?\s*\([^,]+,\s*([A-Za-z0-9_]+)', strip_comments(joined))))
    sounds = sorted(set(re.findall(r'\bMDRV_SOUND_ADD(?:_TAG)?\s*\([^,]+,\s*([A-Za-z0-9_]+)', strip_comments(joined))))
    return cpus, sounds


def make_tiny_c(driver: str, games: list[str], exact: list[str]):
    lines = [
        '/***************************************************************************',
        f'    tiny_{driver}.c - generated driver list for MAME Wii',
        '    Generated by MAME_Wii_Tiny_Generator.py',
        '***************************************************************************/',
        '',
        '#include "driver.h"',
        '',
        '#ifndef DRIVER_RECURSIVE',
        '#define DRIVER_RECURSIVE',
        '#define DRIVER(NAME) GAME_EXTERN(NAME);',
        f'#include "tiny_{driver}.c"',
        '#undef DRIVER',
        '#define DRIVER(NAME) &GAME_NAME(NAME),',
        'const game_driver * const drivers[] =',
        '{',
        f'#include "tiny_{driver}.c"',
        '\t0',
        '};',
        '#else',
        '',
        '/* LIST A: all games whose GAME machine-config field matches this hardware driver. */',
    ]
    lines += [f'DRIVER( {g} )' for g in games]
    lines += ['', '/* LIST B: exact short-name match (informational; not used to select the build). */']
    lines += [f'/* DRIVER( {g} ) */' for g in exact]
    lines += ['', '#endif /* DRIVER_RECURSIVE */', '']
    return '\n'.join(lines)


def make_tiny_mak(driver: str, members, cpus, sounds, layout_rules):
    dirs = {'AUDIO':'$(MAMEOBJ)/audio','DRIVERS':'$(MAMEOBJ)/drivers','LAYOUT':'$(MAMEOBJ)/layout','MACHINE':'$(MAMEOBJ)/machine','VIDEO':'$(MAMEOBJ)/video'}
    out = [
        '# Generated driver-specific tiny makefile for MAME Wii',
        f'# Driver: {driver}',
        'MAMESRC = $(SRC)/mame',
        'MAMEOBJ = $(OBJ)/mame',
        'AUDIO = $(MAMEOBJ)/audio',
        'DRIVERS = $(MAMEOBJ)/drivers',
        'LAYOUT = $(MAMEOBJ)/layout',
        'MACHINE = $(MAMEOBJ)/machine',
        'VIDEO = $(MAMEOBJ)/video',
        '',
        'OBJDIRS += $(AUDIO) $(DRIVERS) $(LAYOUT) $(MACHINE) $(VIDEO)',
        '',
        '# CPU cores detected from MDRV_CPU_ADD declarations in required source files.',
    ]
    out += [f'CPUS += {x}' for x in cpus] or ['# No CPU core macros detected automatically. Review manually.']
    out += ['', '# Sound cores detected from MDRV_SOUND_ADD declarations.']
    out += [f'SOUNDS += {x}' for x in sounds] or ['# No sound core macros detected automatically. Review manually.']
    slash = chr(92)
    out += ['', '# Object files from the matching archive rule in src/mame/mame.mak.', 'DRVLIBS = ' + slash, '\t$(MAMEOBJ)/tiny_' + driver + '.o ' + slash]
    for kind, obj in members:
        out.append(f'\t$({kind})/{obj} ' + slash)
    out += ['', '# Layout dependencies associated with included driver objects.']
    out += layout_rules or ['# No explicit layout prerequisites found in mame.mak.']
    out += ['']
    return '\n'.join(out)


def main():
    ap = argparse.ArgumentParser(description='Generador Tiny para MAME Wii')
    ap.add_argument('driver', nargs='?', help='Nombre del driver (ej. neogeo)')
    ap.add_argument('-s', '--source', help='Raíz del código fuente MAME (contiene src/mame/mame.mak)')
    ap.add_argument('-o', '--output', help='Directorio de salida (por defecto src/mame)')
    args = ap.parse_args()
    root = Path(args.source).resolve() if args.source else Path.cwd().resolve()
    if not (root/'src/mame/mame.mak').is_file():
        print('ERROR: no encuentro src/mame/mame.mak. Usa --source RUTA_MAME.', file=sys.stderr)
        return 2
    driver = (args.driver or input('Introduce el nombre del driver: ')).strip().lower()
    if not re.fullmatch(r'[a-z0-9_]+', driver):
        print('ERROR: nombre de driver no válido.', file=sys.stderr); return 2
    mak = (root/'src/mame/mame.mak').read_text(errors='replace')
    try:
        members, game_src, games, exact = find_games(root, mak, driver + '.a', driver)
        cpus, sounds = detect_cores(root, members, game_src)
        layout_rules = []
        for kind, obj in members:
            if kind != 'DRIVERS':
                continue
            prefix = f'$({kind})/{obj}:'
            for logical in logical_lines(root/'src/mame/mame.mak'):
                if logical.lstrip().startswith(prefix):
                    deps = re.findall(r'\$\(LAYOUT\)/([A-Za-z0-9_]+\.lh)', logical)
                    if deps:
                        layout_rules.append(f'$({kind})/{obj}: ' + ' '.join(f'$(LAYOUT)/{d}' for d in deps))
    except Exception as e:
        print(f'ERROR: {e}', file=sys.stderr); return 1
    outdir = Path(args.output).resolve() if args.output else root/'src/mame'
    outdir.mkdir(parents=True, exist_ok=True)
    cpath, mpath = outdir/f'tiny_{driver}.c', outdir/f'tiny_{driver}.mak'
    cpath.write_text(make_tiny_c(driver, games, exact), encoding='utf-8')
    mpath.write_text(make_tiny_mak(driver, members, cpus, sounds, layout_rules), encoding='utf-8')
    print(f'Driver: {driver}')
    print(f'Archivo de declaraciones GAME(): {game_src.relative_to(root)}')
    print(f'Lista A (machine-config == {driver}): {len(games)} juegos')
    print(f'Lista B (nombre corto == {driver}): {len(exact)} juego(s)')
    print(f'Objetos del archivo {driver}.a: {len(members)}')
    print('CPU detectadas:', ', '.join(cpus) or '(ninguna)')
    print('Audio detectado:', ', '.join(sounds) or '(ninguno)')
    print('Generados:')
    print(' ', cpath)
    print(' ', mpath)
    print('\nAVISO: revisa dependencias transitivas y reglas específicas de layout antes de compilar.')
    return 0

if __name__ == '__main__':
    raise SystemExit(main())
