#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
MAME Wii Tiny Generator v2
Analiza el archivo de hardware <driver>.a declarado en src/mame/mame.mak,
extrae juegos de los archivos fuente DRIVERS asociados y genera:
  tiny_<driver>.c
  tiny_<driver>.mak

Compatible con la estructura legacy de MAME incluida en MAME-Wii-sfg-MOD-src.
No ejecuta la compilación ni puede inferir todas las dependencias dinámicas
de C/C++; por ello informa explícitamente los elementos no resueltos.
"""
from __future__ import annotations

import argparse
import re
import sys
from collections import defaultdict
from pathlib import Path

KINDS = ("DRIVERS", "VIDEO", "MACHINE", "AUDIO", "LAYOUT")
FOLDERS = {
    "DRIVERS": "drivers", "VIDEO": "video", "MACHINE": "machine",
    "AUDIO": "audio", "LAYOUT": "layout"
}

# Nombres de CPU usados por MDRV_CPU_ADD -> familia CPUS de cpu.mak.
CPU_CORE_MAP = {
    "M68000": "M680X0", "M68008": "M680X0", "M68010": "M680X0",
    "M68020": "M680X0", "M68030": "M680X0", "M68040": "M680X0",
    "M68EC020": "M680X0", "M68EC030": "M680X0", "M68EC040": "M680X0",
    "M6800": "M6800", "M6802": "M6800", "M6808": "M6800",
    "M6809": "M6809", "HD6309": "HD6309", "Z80": "Z80",
    "Z180": "Z180", "M6502": "M6502", "M65C02": "M6502",
    "M6510": "M6502", "M8502": "M6502", "I8085": "I8085",
    "I8080": "I8085", "MCS48": "MCS48", "I8048": "MCS48",
    "MCS51": "MCS51", "I8051": "MCS51", "T11": "T11",
    "S2650": "S2650", "TMS9900": "TMS9900", "TMS34010": "TMS340X0",
    "TMS34020": "TMS340X0", "ADSP2100": "ADSP21XX",
    "ADSP2101": "ADSP21XX", "ADSP2105": "ADSP21XX",
    "ARM": "ARM", "ARM7": "ARM7", "SH2": "SH2", "SH4": "SH4",
    "MIPS3": "MIPS", "V30": "NEC", "V20": "NEC", "I86": "I86",
    "I386": "I386", "H6280": "H6280", "G65816": "G65816",
    "SPC700": "SPC700", "POWERPC": "POWERPC", "R3000": "MIPS",
}
GAME_MACROS = ("GAME", "GAMEL", "GAMEC", "GAMELC", "CONS", "COMP")


def strip_comments(text: str) -> str:
    # Preserve strings while removing C comments.
    return re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)


def logical_lines(text: str) -> list[str]:
    result, buf = [], ""
    for raw in text.splitlines():
        line = raw.rstrip()
        if not buf:
            buf = line
        else:
            buf += " " + line.lstrip()
        if buf.endswith("\\"):
            buf = buf[:-1]
        else:
            if buf.strip():
                result.append(buf)
            buf = ""
    if buf.strip():
        result.append(buf)
    return result


def split_args(text: str) -> list[str]:
    out, start, depth, quote, esc = [], 0, 0, None, False
    for i, ch in enumerate(text):
        if quote:
            if esc:
                esc = False
            elif ch == "\\":
                esc = True
            elif ch == quote:
                quote = None
        elif ch in ('"', "'"):
            quote = ch
        elif ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "," and depth == 0:
            out.append(text[start:i].strip())
            start = i + 1
    out.append(text[start:].strip())
    return out


def macro_calls(text: str, names=GAME_MACROS):
    clean = strip_comments(text)
    pat = re.compile(r"\b(" + "|".join(map(re.escape, names)) + r")\s*\(")
    pos = 0
    while (m := pat.search(clean, pos)):
        i, depth, quote, esc = m.end(), 1, None, False
        start = i
        while i < len(clean) and depth:
            ch = clean[i]
            if quote:
                if esc: esc = False
                elif ch == "\\": esc = True
                elif ch == quote: quote = None
            elif ch in ('"', "'"): quote = ch
            elif ch == "(": depth += 1
            elif ch == ")": depth -= 1
            i += 1
        if depth == 0:
            yield m.group(1), split_args(clean[start:i-1])
        pos = i


def parse_rules(text: str):
    """Devuelve target -> lista de prerequisites de las reglas Make."""
    rules = defaultdict(list)
    for line in logical_lines(text):
        if ":" not in line or line.lstrip().startswith("#"):
            continue
        left, right = line.split(":", 1)
        left = left.strip()
        if not left or "$(" not in left:
            continue
        rules[left].extend(re.findall(r"\$\((MAMESRC|LAYOUT|DRIVERS|VIDEO|MACHINE|AUDIO)\)/([A-Za-z0-9_./+-]+)", right))
    return rules


def parse_archive(mak_text: str, archive: str):
    target = f"$(MAMEOBJ)/{archive}.a"
    for line in logical_lines(mak_text):
        if line.lstrip().startswith(target + ":"):
            rhs = line.split(":", 1)[1]
            return [(k, obj) for k, obj in re.findall(
                r"\$\((DRIVERS|VIDEO|MACHINE|AUDIO|LAYOUT)\)/([A-Za-z0-9_]+\.o)", rhs)]
    raise RuntimeError(f"No existe la regla {target}: en src/mame/mame.mak")


def object_source(root: Path, kind: str, obj: str, rules):
    target = f"$({kind})/{obj}"
    for k, rel in rules.get(target, []):
        if k == "MAMESRC":
            p = root / "src/mame" / rel
            if p.is_file():
                return p
    default = root / "src/mame" / FOLDERS[kind] / (obj[:-2] + ".c")
    return default if default.is_file() else None


def source_prerequisites(root: Path, kind: str, obj: str, rules):
    target = f"$({kind})/{obj}"
    found = []
    for k, rel in rules.get(target, []):
        p = (root / "src/mame" / rel) if k == "MAMESRC" else (root / "src/mame" / FOLDERS[k] / rel)
        if p.exists():
            found.append((k, rel, p))
    return found


def find_games(root, driver, members, rules):
    driver_sources = []
    for kind, obj in members:
        if kind != "DRIVERS":
            continue
        src = object_source(root, kind, obj, rules)
        if src and src not in driver_sources:
            driver_sources.append(src)
    if not driver_sources:
        raise RuntimeError("El archivo .a no contiene un objeto DRIVERS con fuente C localizable.")
    list_a, list_b, details = [], [], []
    for src in driver_sources:
        text = src.read_text(encoding="latin-1", errors="replace")
        for macro, args in macro_calls(text):
            # GAME signatures: year, shortname, parent, machine, input, init, ...
            # CONS/COMP signatures are not arcade GAME entries and are ignored here.
            if macro not in ("GAME", "GAMEL", "GAMEC", "GAMELC") or len(args) < 6:
                continue
            short = re.sub(r"\s+", "", args[1])
            if not re.fullmatch(r"[A-Za-z0-9_]+", short):
                continue
            machine = re.sub(r"\s+", "", args[3])
            # Archive membership is authoritative. If machine is a literal identifier,
            # retain games in the source(s) belonging to the selected hardware archive.
            list_a.append(short)
            if short == driver:
                list_b.append(short)
            details.append((short, machine, src))
    # Keep declaration order (not alphabetic) and remove duplicates.
    def unique(seq):
        return list(dict.fromkeys(seq))
    return driver_sources, unique(list_a), unique(list_b), details


def collect_source_texts(root, members, rules, driver_sources):
    paths = []
    for kind, obj in members:
        p = object_source(root, kind, obj, rules)
        if p and p not in paths:
            paths.append(p)
        for _, _, dep in source_prerequisites(root, kind, obj, rules):
            if dep.suffix.lower() in (".c", ".cpp") and dep not in paths:
                paths.append(dep)
    for p in driver_sources:
        if p not in paths:
            paths.append(p)
    # En esta rama legacy, el archivo que contiene GAME() (p. ej. neodrvr.c)
    # puede ser distinto del archivo de hardware/configuración (p. ej. neogeo.c).
    # El segundo suele compartir el nombre del objeto DRIVERS del archive.
    for kind, obj in members:
        if kind == "DRIVERS":
            hardware_source = root / "src/mame/drivers" / (obj[:-2] + ".c")
            if hardware_source.is_file() and hardware_source not in paths:
                paths.append(hardware_source)
    return paths


def detect_cores(paths, cpu_available, sound_available):
    cpu_devices, unknown_cpu, sound_devices, unknown_sound = set(), set(), set(), set()
    for p in paths:
        txt = strip_comments(p.read_text(encoding="latin-1", errors="replace"))
        for m in re.finditer(r"\bMDRV_CPU_ADD(?:_TAG)?\s*\(\s*[^,]+,\s*([A-Za-z0-9_]+)", txt):
            cpu_devices.add(m.group(1))
        for m in re.finditer(r"\bMDRV_SOUND_ADD(?:_TAG)?\s*\(\s*[^,]+,\s*([A-Za-z0-9_]+)", txt):
            sound_devices.add(m.group(1))
    cpu_cores = set()
    for dev in cpu_devices:
        core = CPU_CORE_MAP.get(dev)
        if core and (not cpu_available or core in cpu_available):
            cpu_cores.add(core)
        else:
            unknown_cpu.add(dev)
    sounds = {s for s in sound_devices if not sound_available or s in sound_available}
    unknown_sound = sound_devices - sounds
    return sorted(cpu_devices), sorted(cpu_cores), sorted(sound_devices), sorted(sounds), sorted(unknown_cpu), sorted(unknown_sound)


def parse_declared_cores(text, variable):
    return set(re.findall(r"^\s*" + variable + r"\s*\+=\s*([A-Za-z0-9_]+)", text, re.M))


def make_tiny_c(driver, games_a, games_b):
    lines = [
        "/***************************************************************************",
        f"    tiny_{driver}.c - lista Tiny generada para MAME Wii",
        "    Generado por MAME_Wii_Tiny_Generator.py v2",
        "***************************************************************************/",
        "",
        '#include "driver.h"',
        "",
        "#ifndef DRIVER_RECURSIVE",
        "#define DRIVER_RECURSIVE",
        "#define DRIVER(NAME) GAME_EXTERN(NAME);",
        f'#include "tiny_{driver}.c"',
        "#undef DRIVER",
        "#define DRIVER(NAME) &GAME_NAME(NAME),",
        "const game_driver * const drivers[] =",
        "{",
        f'#include "tiny_{driver}.c"',
        "\t0",
        "};",
        "#else /* DRIVER_RECURSIVE */",
        "",
        "/* LISTA A: todos los GAME() declarados en los objetos DRIVERS",
        "   que forman parte del archivo de hardware seleccionado. */",
    ]
    lines += [f"DRIVER( {g} )" for g in games_a]
    lines += ["", "/* LISTA B: coincidencia exacta del nombre corto; solo informativa. */"]
    lines += [f"/* DRIVER( {g} ) */" for g in games_b]
    lines += ["", "#endif /* DRIVER_RECURSIVE */", ""]
    return "\n".join(lines)


def make_tiny_mak(driver, members, cpus, sounds, paths, rules, root, cpu_devices, sound_devices,
                  unknown_cpu, unknown_sound):
    lines = [
        "# Tiny make fragment generado automáticamente - MAME Wii",
        f"# Hardware archive: {driver}.a",
        "# Revisar las notas de validación al final antes de compilar.",
        "",
        "MAMESRC = $(SRC)/mame",
        "MAMEOBJ = $(OBJ)/mame",
        "AUDIO = $(MAMEOBJ)/audio",
        "DRIVERS = $(MAMEOBJ)/drivers",
        "LAYOUT = $(MAMEOBJ)/layout",
        "MACHINE = $(MAMEOBJ)/machine",
        "VIDEO = $(MAMEOBJ)/video",
        "",
        "OBJDIRS += $(AUDIO) $(DRIVERS) $(LAYOUT) $(MACHINE) $(VIDEO)",
        "",
        "# CPU cores (familias CPUS de src/emu/cpu/cpu.mak)",
    ]
    lines += [f"CPUS += {c}" for c in cpus] or ["# No se detectaron cores CPU automáticamente."]
    lines += ["", "# Sound cores usados por MDRV_SOUND_ADD"]
    lines += [f"SOUNDS += {s}" for s in sounds] or ["# No se detectaron cores de sonido."]
    lines += ["", "# Objetos MAME que componen el archivo de hardware seleccionado."]
    lines += ["DRVLIBS = \\", "\t$(MAMEOBJ)/tiny_" + driver + ".o \\"]
    for i, (kind, obj) in enumerate(members):
        tail = " \\" if i < len(members) - 1 else ""
        lines.append(f"\t$({kind})/{obj}{tail}")
    # Re-emit source/layout prerequisites attached to the selected objects.
    lines += ["", "# Prerrequisitos específicos tomados de las reglas originales de mame.mak."]
    emitted = set()
    for kind, obj in members:
        target = f"$({kind})/{obj}"
        deps = rules.get(target, [])
        if deps:
            rhs = []
            for dep_kind, rel in deps:
                if dep_kind == "MAMESRC":
                    rhs.append("$(MAMESRC)/" + rel)
                elif dep_kind == "LAYOUT":
                    rhs.append("$(LAYOUT)/" + rel)
                else:
                    rhs.append(f"$({dep_kind})/" + rel)
            rule = target + ": " + " ".join(rhs)
            if rule not in emitted:
                lines.append(rule)
                emitted.add(rule)
    lines += [
        "",
        "# Diagnóstico de cores: los dispositivos no mapeados NO se añaden a CPUS/SOUNDS.",
        "# CPU devices detectados: " + (", ".join(cpu_devices) or "(ninguno)"),
        "# Sound devices detectados: " + (", ".join(sound_devices) or "(ninguno)"),
    ]
    if unknown_cpu:
        lines.append("# REVISAR CPU sin mapeo: " + ", ".join(unknown_cpu))
    if unknown_sound:
        lines.append("# REVISAR SOUND sin core declarado: " + ", ".join(unknown_sound))
    lines += [
        "",
        "# IMPORTANTE:",
        "# - Este archivo es un fragmento Tiny por driver, no reemplaza automáticamente tiny.mak.",
        "# - Para usarlo como SUBTARGET=tiny, integrar su contenido en src/mame/tiny.mak",
        "#   (o incluirlo desde tiny.mak) conservando las reglas comunes del proyecto.",
        "# - Los objetos de emu/machine y otros subsistemas externos pueden estar en LIBEMU;",
        "#   este generador limita DRVLIBS a los objetos listados por el archive MAME.",
        "# - No se ejecutó una compilación .dol; validar con el toolchain Wii.",
        ""
    ]
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser(description="Generador Tiny MAME Wii v2")
    ap.add_argument("driver", nargs="?", help="Nombre del archive/driver (ej. neogeo)")
    ap.add_argument("-s", "--source", required=True,
                    help="Raíz MAME: carpeta que contiene src/mame/mame.mak")
    ap.add_argument("-o", "--output", help="Carpeta de salida (por defecto: raíz del código fuente)")
    ap.add_argument("--print-games", action="store_true", help="Imprime listas A y B completas")
    args = ap.parse_args()

    root = Path(args.source).expanduser().resolve()
    mak_path = root / "src/mame/mame.mak"
    cpu_mak_path = root / "src/emu/cpu/cpu.mak"
    if not mak_path.is_file():
        print(f"ERROR: no existe {mak_path}", file=sys.stderr)
        return 2
    driver = (args.driver or input("Introduce el nombre del driver: ")).strip().lower()
    if not re.fullmatch(r"[a-z0-9_]+", driver):
        print("ERROR: nombre inválido; usa letras, números y guion bajo.", file=sys.stderr)
        return 2

    mak_text = mak_path.read_text(encoding="latin-1", errors="replace")
    rules = parse_rules(mak_text)
    try:
        members = parse_archive(mak_text, driver)
        driver_sources, games_a, games_b, game_details = find_games(root, driver, members, rules)
    except Exception as exc:
        print("ERROR:", exc, file=sys.stderr)
        return 1

    paths = collect_source_texts(root, members, rules, driver_sources)
    cpu_available = parse_declared_cores(cpu_mak_path.read_text(encoding="latin-1", errors="replace"), "CPUS") if cpu_mak_path.exists() else set()
    sound_available = parse_declared_cores(mak_text, "SOUNDS")
    cpu_devices, cpus, sound_devices, sounds, unknown_cpu, unknown_sound = detect_cores(
        paths, cpu_available, sound_available
    )

    outdir = Path(args.output).expanduser().resolve() if args.output else root / "src/mame"
    outdir.mkdir(parents=True, exist_ok=True)
    cpath = outdir / f"tiny_{driver}.c"
    mpath = outdir / f"tiny_{driver}.mak"
    cpath.write_text(make_tiny_c(driver, games_a, games_b), encoding="utf-8")
    mpath.write_text(make_tiny_mak(driver, members, cpus, sounds, paths, rules, root,
                                   cpu_devices, sound_devices, unknown_cpu, unknown_sound),
                     encoding="utf-8")

    print(f"\nMAME Wii Tiny Generator v2 — {driver}")
    print(f"Archive analizado: {driver}.a")
    print("Fuentes de juegos:")
    for p in driver_sources:
        print("  -", p.relative_to(root))
    print(f"Lista A (juegos en fuente(s) DRIVERS del archive): {len(games_a)}")
    print(f"Lista B (shortname == {driver}): {len(games_b)}")
    print(f"Objetos MAME del archive: {len(members)}")
    for kind in KINDS:
        names = [obj for k, obj in members if k == kind]
        if names:
            print(f"  {kind}: {', '.join(names)}")
    print("CPU devices:", ", ".join(cpu_devices) or "(ninguno)")
    print("CPU cores:", ", ".join(cpus) or "(ninguno)")
    print("Sound devices:", ", ".join(sound_devices) or "(ninguno)")
    print("Sound cores:", ", ".join(sounds) or "(ninguno)")
    if unknown_cpu:
        print("REVISAR CPU sin mapeo:", ", ".join(unknown_cpu))
    if unknown_sound:
        print("REVISAR sound sin core:", ", ".join(unknown_sound))
    print("\nGenerados:")
    print(" ", cpath)
    print(" ", mpath)
    if args.print_games:
        print("\nLISTA A:")
        print("\n".join(games_a))
        print("\nLISTA B:")
        print("\n".join(games_b))
    print("\nVALIDACIÓN: generación y análisis estático completados; no se ha compilado un .dol.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
