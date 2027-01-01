#!/usr/bin/env python3
"""
make_tiny.py - Genera tiny_<driver>.c y tiny_<driver>.mak para el build "tiny"
de MAME Wii (SDLMAME 0.134u4).

Uso:
    python3 make_tiny.py neogeo
    python3 make_tiny.py deco32 lockload --root /ruta/al/src
    python3 make_tiny.py neogeo --dry-run      (solo muestra el resultado)

--root es la carpeta que contiene "src/" y "makefile" (por defecto, la carpeta
actual o la ruta de la variable de entorno MAME_ROOT).

Lo que hace, por cada driver:
  1. Localiza el archivo fuente del driver (src/mame/drivers/<driver>.c). Si no
     existe con ese nombre, busca el archivo que declara el driver con GAME().
  2. Sigue recursivamente los #include de la TU (driver + .c/.h de mame/ que
     incluye), para saber qué objetos de machine/video/audio/drivers hacen falta.
  3. Recorre todas las MDRV_CPU_ADD / MDRV_SOUND_ADD de esa TU para obtener
     los cores de CPU y de sonido (CPUS += ... / SOUNDS += ...).
  4. Extrae todos los juegos (GAME/GAMEX/GAMEL...) de la TU, incluidos clones,
     y escribe el DRIVER(...) list en tiny_<driver>.c.
"""

import argparse
import os
import re
import sys

# Mapeo de tipos concretos de CPU a la "familia" usada en cpu.mak
# (p.ej. MDRV_CPU_ADD(..., M68000) necesita CPUS += M680X0).
CPU_ALIAS = {
    "M68000": "M680X0",
    "M68010": "M680X0",
    "M68020": "M680X0",
    "M68EC020": "M680X0",
    "I8031": "MCS51",
    "I8032": "MCS51",
    "I8051": "MCS51",
    "I8751": "MCS51",
    "I8052": "MCS51",
    "I8752": "MCS51",
    "I80C31": "MCS51",
    "I80C32": "MCS51",
    "I80C51": "MCS51",
    "I80C52": "MCS51",
    "I87C51": "MCS51",
    "I87C52": "MCS51",
    "AT89C4051": "MCS51",
    "DS5002FP": "MCS51",
}

# Macros del core de MAME que indican tipos de CPU y de sonido.
RE_CPU_ADD = re.compile(r'\bMDRV_CPU_(?:ADD|REPLACE)\s*\(\s*(?:"[^"]*"\s*,\s*)?([A-Za-z0-9_]+)')
RE_SOUND_ADD = re.compile(r'\bMDRV_SOUND_(?:ADD|REPLACE)\s*\(\s*(?:"[^"]*"\s*,\s*)?([A-Za-z0-9_]+)')
RE_GAME = re.compile(r'^\s*GAME[A-Z]*\s*\(\s*\w+\s*,\s*(\w+)\s*,', re.MULTILINE)
RE_INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)
RE_DEFINED = re.compile(r'defined\s+in\s+((?:\w+/)?\w+\.c)')
RE_FILTER = re.compile(r'filter\s+([A-Z0-9_]+)\s*,\s*\$\((CPUS|SOUNDS)\)')


def relposix(path, start):
    """relpath siempre con '/', para que en Windows no haya objetos repetidos."""
    return os.path.relpath(path, start).replace("\\", "/")


def declared_names(header):
    """Nombres que declara un header (funciones, variables, macros...)."""
    code = re.sub(r'/\*.*?\*/|//[^\n]*', ' ', header, flags=re.DOTALL)
    names = set(re.findall(r'^\s*#\s*define\s+(\w+)', code, re.MULTILINE))
    code = re.sub(r'^\s*#[^\n]*', ' ', code, flags=re.MULTILINE)
    names.update(re.findall(r'\b([A-Za-z_]\w*)\s*(?=[()\[\];,=}])', code))
    # las macros declaradoras (WRITE8_HANDLER, VIDEO_START...) no cuentan: solo
    # lo que va entre sus parentesis
    names -= set(re.findall(r'\b([A-Z][A-Z0-9_]*)\s*\(', code))
    return names - {"void", "int", "char", "UINT8", "UINT16", "UINT32", "UINT64",
                    "INT8", "INT16", "INT32", "INT64", "const", "running_machine",
                    "device_config", "bitmap_t", "rectangle"}


def header_is_used(text, header):
    """False solo si el archivo incluye el header pero no usa nada de él."""
    names = declared_names(header)
    body = re.sub(r'/\*.*?\*/|//[^\n]*|^\s*#\s*include[^\n]*', ' ', text,
                  flags=re.DOTALL | re.MULTILINE)
    return not names or not names.isdisjoint(re.findall(r'\w+', body))


def load_known_cores(root):
    """Lee cpu.mak y sound.mak para saber qué nombres de core son válidos."""
    cpus, sounds = set(), set()
    for rel, target in (("src/emu/cpu/cpu.mak", cpus),
                        ("src/emu/sound/sound.mak", sounds)):
        path = os.path.join(root, rel)
        if not os.path.exists(path):
            print("AVISO: no se encontró %s" % rel, file=sys.stderr)
            continue
        with open(path, encoding="latin-1") as f:
            for name, kind in RE_FILTER.findall(f.read()):
                (cpus if kind == "CPUS" else sounds).add(name)
    return cpus, sounds


def derive_aliases(root, mak_rel, header_glob_dir, obj_var, var_name, prefix, macro):
    """
    Deduce {chip: core} a partir del propio emulador: cada cabecera define
    sus chips (#define CPU_X / SOUND_X ...) y el .mak dice qué core compila
    el .o que acompaña a esa cabecera. P. ej. MB8884 -> MCS48,
    N2A03 -> M6502, M58817 -> TMS5110.
    """
    mak = os.path.join(root, mak_rel)
    if not os.path.exists(mak):
        return {}
    by_obj, by_dir = {}, {}          # "dir/archivo" -> core, "dir" -> core
    block = re.compile(r'^ifneq \(\$\(filter ([A-Z0-9_]+),\$\(%s\)\),\)(.*?)^endif'
                       % var_name, re.MULTILINE | re.DOTALL)
    with open(mak, encoding="latin-1") as f:
        text = f.read().replace("\r\n", "\n")
    for core, body in block.findall(text):
        for obj in re.findall(r'\$\(%s\)/([\w/]+)\.o' % obj_var, body):
            by_obj.setdefault(obj, core)
            if "/" in obj:
                by_dir.setdefault(obj.split("/")[0], core)

    aliases = {}
    define = re.compile(r'^\s*#\s*define\s+%s_([A-Z0-9_]+)\s+%s' % (prefix, macro), re.MULTILINE)
    base = os.path.join(root, header_glob_dir)
    for folder, _, files in os.walk(base):
        for fn in sorted(files):
            if not fn.endswith(".h"):
                continue
            rel = os.path.relpath(os.path.join(folder, fn), base).replace(os.sep, "/")[:-2]
            core = by_obj.get(rel) or by_dir.get(rel.split("/")[0] if "/" in rel else "")
            if core is None:
                continue
            with open(os.path.join(folder, fn), encoding="latin-1") as f:
                for chip in define.findall(f.read()):
                    aliases[chip] = core
    return aliases


CPU_DERIVED, SOUND_DERIVED = {}, {}
BUILTIN_SOUNDS = set()   # dispositivos de sonido de src/emu que no van en SOUNDS


def load_derived_aliases(root):
    # p. ej. SOUND_LASERDISC (emu/machine/laserdsc.h): siempre se compila
    for folder in ("src/emu", "src/emu/machine"):
        path = os.path.join(root, folder)
        for fn in os.listdir(path):
            if fn.endswith(".h"):
                with open(os.path.join(path, fn), encoding="latin-1") as f:
                    BUILTIN_SOUNDS.update(re.findall(
                        r'^\s*#\s*define\s+SOUND_(\w+)\s+DEVICE_GET_INFO_NAME',
                        f.read(), re.MULTILINE))
    CPU_DERIVED.update(derive_aliases(root, "src/emu/cpu/cpu.mak", "src/emu/cpu",
                                      "CPUOBJ", "CPUS", "CPU", "CPU_GET_INFO_NAME"))
    SOUND_DERIVED.update(derive_aliases(root, "src/emu/sound/sound.mak", "src/emu/sound",
                                        "SOUNDOBJ", "SOUNDS", "SOUND", "DEVICE_GET_INFO_NAME"))


class Driver:
    """Resultado del análisis de una TU de MAME para un driver."""

    def __init__(self, name):
        self.name = name
        self.main_src = None         # ruta absoluta al .c del driver
        self.sources = []            # objetos mame/ (relativos a src/mame), sin el driver
        self.layouts = []            # .lh que necesita el driver
        self.cpus = []               # cores de CPU
        self.sounds = []             # cores de sonido
        self.games = []              # nombres de todos los juegos (en orden)
        self.warnings = []
        self.skipped = []            # headers incluidos pero no usados
        self.other_games = []        # objetos de otros juegos agrupados en mame.mak
        self.notes = []              # informativo, no requiere hacer nada
        self.from_makmak = []        # objetos añadidos desde mame.mak
        self.from_defined = []       # objetos añadidos por comentarios 'defined in'
        self.from_extra = []         # objetos añadidos con --extra


# Cores que el propio emulador necesita en TODOS los builds tiny (no dependen
# del driver). MCS48: libemu compila el laserdisc (ldpr8210.c, ldvp931.c), que
# usa CPUs i8049/i8748; ldv1000.c usa un Z80.
BASE_CPUS = ["MCS48", "Z80"]

# Un sonido que necesita otro core para que su código se compile.
# YM2610 -> YM2610B: 2610intf.c llama a ym2610b_update_one, que solo existe
# si HAS_YM2610B está activo, y eso ocurre solo cuando YM2610B está en SOUNDS.
SOUND_IMPLIES = {"YM2610": ["YM2610B"]}

RE_GROUP = re.compile(r'^\$\(MAMEOBJ\)/(\w+)\.a\s*:')
VAR_TO_DIR = {"$(DRIVERS)": "drivers", "$(MACHINE)": "machine",
              "$(VIDEO)": "video", "$(AUDIO)": "audio", "$(MAMEOBJ)/": ""}


def load_mame_mak_groups(root):
    """
    Lee src/mame/mame.mak y devuelve {nombre_grupo: [archivos .c relativos a src/mame]}.
    Cada grupo $(MAMEOBJ)/<x>.a lista objetos que el build original necesita
    junto con el driver, aunque el driver no los incluya por #include
    (p.ej. neoboot/neocrypt/neoprot para neogeo).
    """
    path = os.path.join(root, "src", "mame", "mame.mak")
    groups = {}
    if not os.path.exists(path):
        return groups
    current = None
    with open(path, encoding="latin-1") as f:
        for raw in f:
            line = raw.rstrip("\r\n")
            m = RE_GROUP.match(line)
            if m:
                current = m.group(1)
                groups.setdefault(current, [])
                line = line[m.end():]
            elif current is None:
                continue
            for tok in line.replace("\\", " ").split():
                if tok.endswith(":") or tok == ":":
                    continue
                if ".o" not in tok:
                    continue
                for var, sub in VAR_TO_DIR.items():
                    if tok.startswith(var):
                        rel = sub + tok[len(var):]
                        break
                else:
                    continue
                rel = rel.lstrip("/")[:-2] + ".c"  # .o -> .c
                if rel not in groups[current]:
                    groups[current].append(rel)
            if not line.rstrip().endswith("\\") and not raw.rstrip("\r\n").endswith("\\"):
                current = None if not m else current
    return groups


def mame_dir(root):
    return os.path.join(root, "src", "mame")


def find_driver_source(root, name):
    drv_dir = os.path.join(mame_dir(root), "drivers")
    cand = os.path.join(drv_dir, name + ".c")
    if os.path.exists(cand):
        return cand
    # Buscar el archivo que declara el driver con GAME(...)
    pat = re.compile(r'^\s*GAME[A-Z]*\s*\(\s*\w+\s*,\s*%s\s*,' % re.escape(name), re.MULTILINE)
    for fn in sorted(os.listdir(drv_dir)):
        if not fn.endswith(".c"):
            continue
        path = os.path.join(drv_dir, fn)
        with open(path, encoding="latin-1") as f:
            if pat.search(f.read()):
                return path
    return None


def resolve_include(inc, cur_dir, mame):
    """
    Devuelve (ruta_resuelta, tipo) para un #include.
    tipo: 'src' (un .c de mame que hay que compilar como objeto),
          'inc' (.c incluido dentro de la misma TU),
          'hdr' (header que tiene un .c companion),
          'lay' (layout .lh generado desde .lay), o None si no es de mame/.
    Respeta las rutas -I del makefile: src/mame, src/mame/includes, cur_dir.
    """
    base = os.path.basename(inc)
    stem, ext = os.path.splitext(base)

    if ext == ".lh":
        lay = os.path.join(mame, "layout", stem + ".lay")
        return (lay, "lay") if os.path.exists(lay) else (None, None)

    candidates = []
    if "/" in inc:
        candidates.append(os.path.join(mame, inc))
    else:
        candidates.append(os.path.join(cur_dir, inc))
        candidates.append(os.path.join(mame, "includes", inc))

    for cand in candidates:
        if os.path.exists(cand):
            if ext == ".c":
                return cand, "inc" if os.path.dirname(os.path.abspath(cand)) == os.path.abspath(cur_dir) else "src"
            # Header: buscamos su .c companion en la misma carpeta
            stem_c = os.path.splitext(os.path.basename(cand))[0] + ".c"
            # Los companion de headers viven en video/, machine/ o audio/
            # (nunca en drivers/, que es el propio driver).
            for sub in [os.path.dirname(cand)] + [os.path.join(mame, s) for s in
                        ("video", "machine", "audio")]:
                comp = os.path.join(sub, stem_c)
                if os.path.exists(comp):
                    return comp, "hdr"
            return None, None
    return None, None


def find_header_text(inc, cur_dir, mame):
    """Texto del header tal cual (para leer comentarios 'defined in ...')."""
    cands = [os.path.join(mame, inc)] if "/" in inc else \
            [os.path.join(cur_dir, inc), os.path.join(mame, "includes", inc)]
    for c in cands:
        if os.path.exists(c):
            with open(c, encoding="latin-1") as f:
                return f.read()
    return ""


def analyze(root, driver, known_cpus, known_sounds, groups, extra=()):
    mame = mame_dir(root)
    d = Driver(driver)
    d.main_src = find_driver_source(root, driver)
    if d.main_src is None:
        raise SystemExit("ERROR: no se encontró el driver '%s' en src/mame/drivers" % driver)

    visited = set()
    to_parse = [d.main_src]
    main_abs = os.path.abspath(d.main_src)
    seen_objs = []

    while to_parse:
        path = to_parse.pop(0)
        ap = os.path.abspath(path)
        if ap in visited:
            continue
        visited.add(ap)

        # Solo nos interesan archivos dentro de src/mame para objetos
        rel = relposix(ap, mame)
        is_mame = not rel.startswith("..")

        with open(path, encoding="latin-1") as f:
            text = f.read()

        # Juegos (solo del driver y sus .c incluidos)
        for g in RE_GAME.findall(text):
            if g not in d.games:
                d.games.append(g)

        # Cores CPU / sonido usados por MDRV_*
        for t in RE_CPU_ADD.findall(text):
            t = CPU_ALIAS.get(t, t)
            if t not in known_cpus:
                t = CPU_DERIVED.get(t, t)
            if t not in known_cpus:
                d.warnings.append("CPU '%s' no reconocida en cpu.mak (revisar %s)" % (t, rel))
            elif t not in d.cpus:
                d.cpus.append(t)
        for t in RE_SOUND_ADD.findall(text):
            if t in BUILTIN_SOUNDS:
                continue
            if t not in known_sounds:
                t = SOUND_DERIVED.get(t, t)
            if t not in known_sounds and re.search(
                    r'^\s*#\s*define\s+SOUND_%s\s+DEVICE_GET_INFO_NAME' % t, text, re.MULTILINE):
                continue    # dispositivo propio del archivo (p. ej. USB en segasnd.c)
            if t not in known_sounds:
                d.warnings.append("Sonido '%s' no reconocido en sound.mak (revisar %s)" % (t, rel))
            elif t not in d.sounds:
                d.sounds.append(t)

        # Seguir includes
        cur_dir = os.path.dirname(ap)
        for inc in RE_INCLUDE.findall(text):
            # Convención de MAME: un header declara funciones de un .c concreto
            # con el comentario "defined in machine/xxx.c". Si ese .c está en
            # src/mame, hay que compilarlo también.
            header = find_header_text(inc, cur_dir, mame)
            # Un archivo secundario a veces incluye headers de otro driver sin
            # usarlos (segasnd.c -> segag80v.h): no arrastrar sus objetos.
            if ap != main_abs and inc.endswith(".h") and header \
                    and not header_is_used(text, header):
                d.skipped.append("%s (en %s)" % (inc, rel))
                continue
            for dep in RE_DEFINED.findall(header):
                dep_path = os.path.join(mame, dep)
                if os.path.exists(dep_path) and dep not in seen_objs:
                    seen_objs.append(dep)
                    to_parse.append(dep_path)
                    d.from_defined.append(dep)
            target, kind = resolve_include(inc, cur_dir, mame)
            if target is None:
                continue
            if kind == "lay":
                lh = "layout/" + os.path.splitext(os.path.basename(inc))[0] + ".lh"
                if lh not in d.layouts:
                    d.layouts.append(lh)
                continue
            tap = os.path.abspath(target)
            if not tap.startswith(os.path.abspath(mame) + os.sep):
                continue  # fuera de src/mame (emu/osd): siempre se compila igual
            if kind == "inc":
                # .c incluido dentro de la misma TU: no tiene objeto propio
                to_parse.append(target)
                continue
            tr = relposix(tap, mame)
            if tap != main_abs and tr not in seen_objs:
                seen_objs.append(tr)
            to_parse.append(target)

    # Objetos que mame.mak agrupa con el driver (grupo <driver>.a)
    stem = os.path.splitext(os.path.basename(d.main_src))[0]
    for rel in groups.get(stem, []):
        if os.path.exists(os.path.join(mame, rel)) and rel not in seen_objs \
                and relposix(main_abs, mame) != rel:
            # mame.mak agrupa por fabricante: si el archivo es de otro juego
            # (tiene su drivers/<x>.c con GAME) no es una dependencia.
            other = os.path.splitext(os.path.basename(rel))[0]
            other_drv = os.path.join(mame, "drivers", other + ".c")
            if other != stem and os.path.exists(other_drv):
                with open(other_drv, encoding="latin-1") as f:
                    if RE_GAME.search(f.read()):
                        d.other_games.append(rel)
                        continue
            seen_objs.append(rel)
            d.from_makmak.append(rel)

    # Objetos indicados a mano con --extra (p.ej. machine/deco156.c)
    for rel in extra:
        rel = rel.replace("\\", "/")
        if not os.path.exists(os.path.join(mame, rel)):
            d.warnings.append("--extra: no existe src/mame/%s" % rel)
        elif rel not in seen_objs:
            seen_objs.append(rel)
            d.from_extra.append(rel)

    # Quitar el .c principal y los incluidos del driver de la lista de objetos
    # (el objeto del driver se añade aparte). Las rutas son relativas a src/mame.
    d.main_rel = relposix(main_abs, mame)
    d.sources = []
    for s_ in seen_objs:
        if s_.endswith(".c") and s_ != d.main_rel and s_ not in d.sources:
            d.sources.append(s_)

    for c in BASE_CPUS:
        if c not in d.cpus:
            d.cpus.append(c)
            d.notes.append("CPU %s añadido como base del emulador (laserdisc de libemu)" % c)
    for snd in list(d.sounds):
        for imp in SOUND_IMPLIES.get(snd, []):
            if imp not in d.sounds:
                d.sounds.append(imp)
                d.warnings.append("sonido %s añadido: lo requiere %s" % (imp, snd))

    if not d.games:
        d.warnings.append("No se encontraron juegos GAME(...) para el driver")
    return d


def obj_of(rel):
    """'drivers/x.c' -> '$(DRIVERS)/x.o' ; 'machine/x.c' -> '$(MACHINE)/x.o' ..."""
    folder, fn = os.path.split(rel)
    name = os.path.splitext(fn)[0]
    var = {"drivers": "$(DRIVERS)", "machine": "$(MACHINE)", "video": "$(VIDEO)",
           "audio": "$(AUDIO)", "layout": "$(LAYOUT)"}.get(folder)
    if var is None:
        return "$(MAMEOBJ)/%s/%s.o" % (folder, name)
    return "%s/%s.o" % (var, name)


def gen_c(d):
    lines = []
    lines.append("/******************************************************************************")
    lines.append("")
    lines.append("    tiny_%s.c" % d.name)
    lines.append("")
    lines.append("    mamedriv.c substitute file for tiny MAME build for '%s'." % d.name)
    lines.append("    Generado automaticamente por make_tiny.py.")
    lines.append("")
    lines.append("    Copyright Nicola Salmoria and the MAME Team.")
    lines.append("    Visit http://mamedev.org for licensing and usage restrictions.")
    lines.append("")
    lines.append("    The list of used drivers. Drivers have to be included here to be recognized")
    lines.append("    by the executable.")
    lines.append("")
    lines.append("    To save some typing, we use a hack here. This file is recursively #included")
    lines.append("    twice, with different definitions of the DRIVER() macro. The first one")
    lines.append("    declares external references to the drivers; the second one builds an array")
    lines.append("    storing all the drivers.")
    lines.append("")
    lines.append("******************************************************************************/")
    lines.append("")
    lines.append('#include "driver.h"')
    lines.append("")
    lines.append("#ifndef DRIVER_RECURSIVE")
    lines.append("")
    lines.append("#define DRIVER_RECURSIVE")
    lines.append("")
    lines.append("/* step 1: declare all external references */")
    lines.append("#define DRIVER(NAME) GAME_EXTERN(NAME);")
    lines.append('#include "tiny_%s.c"' % d.name)
    lines.append("")
    lines.append("/* step 2: define the drivers[] array */")
    lines.append("#undef DRIVER")
    lines.append("#define DRIVER(NAME) &GAME_NAME(NAME),")
    lines.append("const game_driver * const drivers[] =")
    lines.append("{")
    lines.append('#include "tiny_%s.c"' % d.name)
    lines.append("\t0\t/* end of array */")
    lines.append("};")
    lines.append("")
    lines.append("#else\t/* DRIVER_RECURSIVE */")
    lines.append("")
    lines.append("\t/* %s: %d juegos (incluidos clones) */" % (d.name, len(d.games)))
    for g in d.games:
        lines.append("\tDRIVER( %s )" % g)
    lines.append("")
    lines.append("#endif\t/* DRIVER_RECURSIVE */")
    return "\n".join(lines) + "\n"


def gen_mak(d):
    n = d.name
    out = []
    out.append("###########################################################################")
    out.append("#")
    out.append("#   tiny_%s.mak" % n)
    out.append("#")
    out.append("#   tiny MAME Wii build for '%s' driver makefile" % n)
    out.append("#\tUse 'make SUBTARGET=tiny_%s' to build" % n)
    out.append("#")
    out.append("#   Generado automaticamente por make_tiny.py. Revisar antes de usar.")
    out.append("#")
    out.append("#   Copyright Nicola Salmoria and the MAME Team.")
    out.append("#   Visit  http://mamedev.org for licensing and usage restrictions.")
    out.append("#")
    out.append("###########################################################################")
    out.append("")
    out.append("MAMESRC = $(SRC)/mame")
    out.append("MAMEOBJ = $(OBJ)/mame")
    out.append("")
    out.append("AUDIO = $(MAMEOBJ)/audio")
    out.append("DRIVERS = $(MAMEOBJ)/drivers")
    out.append("LAYOUT = $(MAMEOBJ)/layout")
    out.append("MACHINE = $(MAMEOBJ)/machine")
    out.append("VIDEO = $(MAMEOBJ)/video")
    out.append("")
    out.append("OBJDIRS += \\")
    for v in ("AUDIO", "DRIVERS", "LAYOUT", "MACHINE", "VIDEO"):
        out.append("\t$(%s) \\" % v)
    out.append("")
    out.append("")
    out.append("#-------------------------------------------------")
    out.append("# Specify all the CPU cores necessary for the")
    out.append("# drivers referenced in tiny_%s.c." % n)
    out.append("#-------------------------------------------------")
    out.append("")
    for c in d.cpus:
        out.append("CPUS += %s" % c)
    out.append("")
    out.append("")
    out.append("#-------------------------------------------------")
    out.append("# Specify all the sound cores necessary for the")
    out.append("# drivers referenced in tiny_%s.c." % n)
    out.append("#-------------------------------------------------")
    out.append("")
    for s in d.sounds:
        out.append("SOUNDS += %s" % s)
    out.append("")
    out.append("")
    out.append("#-------------------------------------------------")
    out.append("# This is the list of files that are necessary")
    out.append("# for building all of the drivers referenced")
    out.append("# in tiny_%s.c" % n)
    out.append("#-------------------------------------------------")
    out.append("")
    items = ["$(MAMEOBJ)/tiny_%s.o" % n, obj_of(d.main_rel)] + [obj_of(s) for s in d.sources]
    out.append("DRVLIBS = \\")
    out.append(" \\\n".join("\t" + it for it in items))
    out.append("")
    if d.layouts:
        out.append("")
        out.append("#-------------------------------------------------")
        out.append("# layout dependencies")
        out.append("#-------------------------------------------------")
        out.append("")
        out.append("$(DRIVERS)/%s:\t%s" % (os.path.splitext(os.path.basename(d.main_rel))[0] + ".o",
                                         " \\\n\t\t\t\t\t\t".join("$(LAYOUT)/" + os.path.basename(l) for l in d.layouts)))
        out.append("")
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description="Genera tiny_<driver>.c/.mak para MAME Wii")
    ap.add_argument("drivers", nargs="+", help="nombres de driver, p.ej. neogeo deco32")
    ap.add_argument("--root", default=os.environ.get("MAME_ROOT", "."),
                    help="carpeta que contiene src/ y makefile")
    ap.add_argument("--dry-run", action="store_true", help="no escribe archivos, solo muestra resumen")
    ap.add_argument("--extra", action="append", default=[],
                    help="fuente extra de src/mame a compilar, p.ej. machine/deco156.c (se puede repetir)")
    ap.add_argument("--exclude", action="append", default=[],
                    help="fuente de src/mame detectada de más, p.ej. video/seta.c (se puede repetir)")
    args = ap.parse_args()

    root = os.path.abspath(args.root)
    if not os.path.isdir(os.path.join(root, "src", "mame")):
        sys.exit("ERROR: no encuentro src/mame en %s (usa --root)" % root)

    known_cpus, known_sounds = load_known_cores(root)
    load_derived_aliases(root)
    groups = load_mame_mak_groups(root)
    mame = mame_dir(root)

    for drv in args.drivers:
        d = analyze(root, drv, known_cpus, known_sounds, groups, args.extra)
        excluded = [e.replace("\\", "/") for e in args.exclude]
        d.sources = [s_ for s_ in d.sources if s_ not in excluded]
        c_path = os.path.join(mame, "tiny_%s.c" % d.name)
        m_path = os.path.join(mame, "tiny_%s.mak" % d.name)
        print("=== %s ===" % d.name)
        print("  Fuente driver : src/mame/%s" % d.main_rel)
        print("  Juegos        : %d" % len(d.games))
        print("  CPUs          : %s" % (" ".join(d.cpus) or "(ninguna)"))
        print("  Sonidos       : %s" % (" ".join(d.sounds) or "(ninguno)"))
        print("  Objetos extra : %d (mame.mak: %d, 'defined in': %d, --extra: %d)" % (
            len(d.sources), len(d.from_makmak), len(d.from_defined), len(d.from_extra)))
        for h in d.skipped:
            print("  Omitido       : %s, no usa nada de ese header" % h)
        if d.other_games:
            print("  Omitidos      : %d objetos de otros juegos (grupo de mame.mak): %s"
                  % (len(d.other_games), " ".join(d.other_games)))
        for n in d.notes:
            print("  Nota          : " + n)
        for w in d.warnings:
            print("  AVISO: " + w)

        if args.dry_run:
            continue
        with open(c_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(gen_c(d))
        with open(m_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(gen_mak(d))
        print("  Escritos      : %s" % relposix(c_path, root))
        print("                  %s" % relposix(m_path, root))
        print("  Compilar con  : make SUBTARGET=tiny_%s" % d.name)


if __name__ == "__main__":
    main()
