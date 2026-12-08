r"""Generates the Ninja build file of the Makefile, and runs it (the back end of build.cmd).

    python -I tools\gen_ninja.py [NAME=VALUE ...]
        writes $(OUT)\build.ninja for that configuration: build\build.ninja, with FAST=1
        build\fast\build.ninja (OUT=<folder> moves it like every other output)
    python -I tools\gen_ninja.py --build [NAME=VALUE ...] [target ...]
        what build.cmd runs: "clean" deletes $(OUT) like "nmake clean"; the build file is written
        when it is missing or was written with other macros; then
        toolchain\ninja\ninja.exe -f $(OUT)\build.ninja <targets> (default: all)

Run it where toolchain\env.cmd was called (nmake on PATH), from any folder.

The Makefile stays the source of truth: nmake reads it and the script takes nmake's result.
- "nmake /P" prints the database after preprocessing: every inference rule, every target with
  its dependents (expanded when nmake reads the rule) and its commands (the !IF / !IFDEF blocks
  of a rule body already decided, inline files included);
- a generated makefile that includes the Makefile writes every command text into one inline
  file, so nmake expands the macros as it does when it runs a command (with the final values);
  $@ / $(@D) / $(@F) / $(@B) / $(@R) / $* expand to the name of that dump rule and are put back,
  $< $** $? are kept as placeholders.

From the named targets (all, servers, gateway, ...: the targets that name no file) it follows the
dependents and writes one edge per file:
- an explicit rule: its commands joined with "&&" (through cmd /c when needed), "@" dropped, its
  inline file (<<) as the edge's response file; the dependents that are not folders are inputs;
- an object without an explicit rule: the inference rule {src}.cpp/.c{objdir}.obj whose source
  exists (in .SUFFIXES order), one cl per object without /MP, with /showIncludes and
  "deps = msvc": Ninja learns every header an object includes and rebuilds it when one changes;
- the command line belongs to the edge, so a changed flag or define rebuilds what it changes;
- the source path stays relative to the repository root as nmake passes it (cl puts it into
  __FILE__, the assert texts);
- folder targets (the "if not exist $@ mkdir $@" rules) are dropped: Ninja creates the folder
  of every output.
The named targets become phony edges, "all" the default; the build file regenerates itself (with
the same command line macros) when the Makefile or this script changes.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAKEFILE = 'Makefile'
NINJA = os.path.join('toolchain', 'ninja', 'ninja.exe')
MARK = '@@@ '
# The dump rule's target: its parts are what $@ and its modifiers expand to, also inside a macro.
DUMP = (('GNDD9\\GNDB9.GNDE9', '@@T@@'), ('GNDD9\\GNDB9', '@@TR@@'), ('GNDB9.GNDE9', '@@TF@@'),
        ('GNDB9', '@@TB@@'), ('GNDD9', '@@TD@@'))
# Placeholders: the source of an inference rule ($<) and the dependents ($** $?).
SRC, ALL = '@@S@@', '@@A@@'
# "<<" in a text would end the dump's inline file: it goes through nmake as this.
INLINE = '@@LT@@'
SHELL_WORDS = {'echo', 'if', 'exit', 'rem', 'mkdir', 'md', 'rmdir', 'rd', 'copy', 'del', 'erase',
               'type', 'set', 'cd', 'move', 'ren', 'call', 'for'}
TOOLS = {'cl': 'CC', 'link': 'LINK', 'lib': 'LIB', 'rc': 'RC', 'mt': 'MT'}


def fail(msg):
    sys.exit('gen_ninja: ' + msg)


# ------------------------------------------------------------------------------ nmake

def run_nmake(args):
    p = subprocess.run(['nmake', '/nologo'] + args, cwd=ROOT, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT)
    out = p.stdout.decode('latin-1')
    if p.returncode:
        fail('nmake %s failed:\n%s' % (' '.join(args), out))
    return out


def macro_args(macros):
    return ['%s=%s' % kv for kv in macros]


def database(macros, work):
    """The text of "nmake /P" for the Makefile with these macros."""
    mak = os.path.join(work, 'db.mak')
    with open(mak, 'w', encoding='latin-1', newline='\r\n') as f:
        f.write('!INCLUDE "%s"\n\n__gen_ninja_noop:\n' % os.path.join(ROOT, MAKEFILE))
    return run_nmake(['/P', '/N', '/f', mak] + macro_args(macros) + ['__gen_ninja_noop'])


def expand(texts, macros, work):
    """Every text expanded by nmake the way it expands a command (special macros: placeholders)."""
    out = os.path.join(work, 'expanded.txt')
    mak = os.path.join(work, 'dump.mak')
    with open(mak, 'w', encoding='latin-1', newline='\r\n') as f:
        f.write('!INCLUDE "%s"\n\n%s:\n\t@rem <<%s\n' % (os.path.join(ROOT, MAKEFILE),
                                                         DUMP[0][0], out))
        for t in texts:
            t = re.sub(r'\$\(<[DFBR]\)|\$<', SRC, t)
            t = t.replace('$**', ALL).replace('$?', ALL).replace('<<', INLINE)
            f.write(MARK + t + '\n')
        f.write('<<KEEP\n')
    run_nmake(['/f', mak] + macro_args(macros) + [DUMP[0][0]])
    with open(out, encoding='latin-1') as f:
        values = [l.rstrip('\r\n')[len(MARK):] for l in f if l.startswith(MARK)]
    if len(values) != len(texts):
        fail('nmake expanded %d of %d texts' % (len(values), len(texts)))
    res = []
    for v in values:
        v = v.replace(INLINE, '<<')
        for raw, ph in DUMP:
            v = v.replace(raw, ph)
        res.append(v)
    return res


def subst(s, target, sources):
    """The placeholders of an expanded text for one edge."""
    base = os.path.basename(target)
    for ph, val in (('@@TR@@', os.path.splitext(target)[0]), ('@@TF@@', base),
                    ('@@TB@@', os.path.splitext(base)[0]),
                    ('@@TD@@', os.path.dirname(target) or '.'), ('@@T@@', target),
                    (SRC, sources[0] if sources else ''), (ALL, ' '.join(sources))):
        s = s.replace(ph, val)
    return s


# --------------------------------------------------------------- the nmake /P database

def parse_commands(lines, i):
    """The commands of the /P entry line lines[i] ("\\tcommands:\\t..."): [(line, inline)]."""
    cmds = []
    first = lines[i].split('commands:', 1)[1].lstrip('\t')
    pending = [first] if first.strip() else []
    i += 1
    while True:
        while pending:
            cmd = pending.pop(0)
            inline = None
            if '<<' in cmd:
                inline = []
                while i < len(lines) and not lines[i].startswith('<<'):
                    inline.append(lines[i])
                    i += 1
                i += 1  # the closing <<
            cmds.append((cmd.strip(), inline))
        if i < len(lines) and lines[i].startswith('\t\t\t'):
            pending.append(lines[i][3:])
            i += 1
            continue
        return cmds, i


def parse_database(text):
    lines = text.replace('\r\n', '\n').split('\n')
    rules, targets, suffixes = [], {}, []
    section = None
    i = 0
    while i < len(lines):
        line = lines[i]
        if line in ('MACROS:', 'INFERENCE RULES:', 'TARGETS:'):
            section = line
            i += 1
            continue
        if line.startswith('.SUFFIXES:'):
            suffixes = line.split(':', 1)[1].split()
            i += 1
            continue
        if section == 'INFERENCE RULES:':
            m = re.match(r'^\{([^}]*)\}(\.\w+)\{([^}]*)\}\.obj::?\s*$', line)
            if m and i + 1 < len(lines) and 'commands:' in lines[i + 1]:
                cmds, i = parse_commands(lines, i + 1)
                rules.append((m.group(1), m.group(2), m.group(3), cmds))
                continue
        elif section == 'TARGETS:':
            m = re.match(r'^(\S.*?)::?\s*$', line)
            if m and i + 1 < len(lines) and lines[i + 1].startswith('\tflags:'):
                name = m.group(1)
                i += 2
                deps, cmds = [], []
                if i < len(lines) and lines[i].startswith('\tdependents:'):
                    deps += lines[i].split(':', 1)[1].split()
                    i += 1
                    while i < len(lines) and lines[i].startswith('\t\t\t'):
                        deps += lines[i].split()
                        i += 1
                if i < len(lines) and lines[i].startswith('\tcommands:'):
                    cmds, i = parse_commands(lines, i)
                targets[name] = (deps, cmds)
                continue
        i += 1
    return rules, targets, suffixes


# ------------------------------------------------------------------- the build graph

def is_named(name):
    """A target that names no file (all, servers, gateway, clean, ...)."""
    return '\\' not in name and '/' not in name and '.' not in name


def is_folder_rule(cmds):
    return bool(cmds) and all('mkdir' in c.lower() for c, _ in cmds)


def ninja_path(s):
    return s.replace('$', '$$').replace(' ', '$ ').replace(':', '$:')


def ninja_value(s):
    return s.replace('$', '$$')


def compile_command(cmds, target, source):
    """The cl command of an inference rule for one source: no /MP, /showIncludes."""
    if len(cmds) != 1 or cmds[0][0].lstrip('@').split()[0].lower() != 'cl':
        fail('%s: the inference rule is not one cl command' % target)
    cmd, inline = cmds[0]
    words = cmd.lstrip('@').replace('@<<', ' ').split()
    words += [w for l in inline or [] for w in l.split()]
    out = []
    for w in words:
        if re.match(r'^/MP\d*$', w):
            continue
        if w == SRC:
            out += ['/showIncludes', source]
        elif SRC in w:
            fail('%s: $< inside the word %s' % (target, w))
        else:
            out.append(subst(w, target, [source]))
    if source not in out:
        fail('%s: the inference rule has no $<' % target)
    return ' '.join(out)


def rule_command(cmds, target, sources):
    """One command line for the commands of an explicit rule: (command, inline file, desc)."""
    parts, rsp = [], None
    for cmd, inline in cmds:
        cmd = subst(cmd, target, sources).strip()
        while cmd[:1] in ('@', '-', '!'):
            if cmd[0] != '@':
                fail('%s: the command prefix "%s" is not supported: %s' % (target, cmd[0], cmd))
            cmd = cmd[1:].lstrip()
        if inline is not None:
            if rsp is not None:
                fail('%s: more than one inline file' % target)
            rsp = ' '.join(subst(l, target, sources).strip() for l in inline if l.strip())
            cmd = re.sub(r'<<\S*', lambda _: target + '.rsp', cmd, count=1)
        parts.append(cmd)
    shell = len(parts) > 1 or any(p.split()[0].lower() in SHELL_WORDS or
                                  re.search(r'[&|<>^]', p) for p in parts)
    if shell and sum(len(p) + 4 for p in parts) > 8000 and rsp is None:
        # cmd.exe takes 8191 characters: the arguments of the longest command (link, lib) go
        # into the response file, as with an inline file.
        n = max(range(len(parts)), key=lambda k: len(parts[k]))
        tool, _, rsp = parts[n].partition(' ')
        parts[n] = '%s @%s.rsp' % (tool, target)
    desc = next((TOOLS[p.split()[0].lower()] for p in parts if p.split()[0].lower() in TOOLS),
                'RUN')
    command = ' && '.join(parts)
    return ('cmd /c ' + command if shell else command), rsp, desc


def generate(macros, work):
    rules, targets, suffixes = parse_database(database(macros, work))

    # Every text nmake has to expand: OUT and the commands of every rule.
    texts = ['$(OUT)']
    for cmds in [r[3] for r in rules] + [t[1] for t in targets.values()]:
        for c, inline in cmds:
            texts.append(c)
            texts += inline or []
    values = iter(expand(texts, macros, work))
    out_dir = next(values)

    def take(cmds):
        return [(next(values), [next(values) for _ in inline] if inline is not None else None)
                for _, inline in cmds]
    rules = [(src, ext, odir, take(cmds)) for src, ext, odir, cmds in rules]
    targets = {t: (deps, take(cmds)) for t, (deps, cmds) in targets.items()}
    tkey = {t.lower(): t for t in targets}

    # Inference rules by object folder, in the order nmake tries them (.SUFFIXES order).
    order = {s.lower(): n for n, s in enumerate(suffixes)}
    by_dir = {}
    for src, ext, odir, cmds in sorted(rules, key=lambda r: order.get(r[1].lower(), 99)):
        by_dir.setdefault(odir.lower().rstrip('\\'), []).append((src, ext, cmds))

    warnings = []
    edges = {}      # output (lower case) -> (kind, output, inputs, commands)
    phony = {}      # named target -> dependents
    folders = set()

    def resolve(name, parent):
        low = name.lower()
        if low in edges or low in folders or name in phony:
            return
        t = tkey.get(low)
        deps, cmds = targets[t] if t is not None else ([], [])
        if t is not None and is_named(t):
            if cmds:
                if t.lower() != 'clean':    # build.cmd does "clean"
                    warnings.append('"%s" has commands; not in build.ninja' % t)
                return
            phony[t] = deps
            for d in deps:
                resolve(d, t)
            return
        if is_folder_rule(cmds):
            folders.add(low)
            return
        edges[low] = None   # in progress
        for d in deps:
            resolve(d, name)
        live = [d for d in deps if d.lower() not in folders]
        if cmds:
            edges[low] = ('cmd', name, live, cmds)
        elif low.endswith('.obj'):
            odir, base = os.path.split(name)
            stem = os.path.splitext(base)[0]
            hits = [(src, ext, rc) for src, ext, rc in by_dir.get(odir.lower(), [])
                    if os.path.isfile(os.path.join(ROOT, src, stem + ext))]
            if not hits:
                fail('no inference rule or source for %s (needed by %s)' % (name, parent))
            if len(hits) > 1:
                warnings.append('%s: a source in %s; nmake takes %s' % (
                    name, ', '.join(h[0] for h in hits), hits[0][0]))
            src, ext, rc = hits[0]
            edges[low] = ('cc', name, [os.path.join(src, stem + ext)] + live, rc)
        else:
            if t is None and not os.path.exists(os.path.join(ROOT, name)):
                warnings.append('%s (needed by %s) does not exist and has no rule'
                                % (name, parent))
            edges[low] = ('src', name, [], [])

    for t in sorted(targets):
        if is_named(t) and not t.startswith('__gen_ninja'):
            resolve(t, t)

    def canon(d):
        e = edges.get(d.lower())
        return e[1] if e else d

    manifest = os.path.join(out_dir, 'build.ninja')
    nj = ['# Written by tools\\gen_ninja.py from the Makefile. Do not edit.',
          '# key: ' + json.dumps(config_key(macros), sort_keys=True),
          'ninja_required_version = 1.10',
          'msvc_deps_prefix = Note: including file:',
          'builddir = %s' % ninja_path(out_dir),
          '',
          'rule cc', '  command = $cmd', '  deps = msvc', '  description = CC $in',
          'rule run', '  command = $cmd', '  description = $desc $out',
          'rule run_rsp', '  command = $cmd', '  rspfile = $out.rsp', '  rspfile_content = $rsp',
          '  description = $desc $out',
          'rule regen',
          '  command = python -I tools\\gen_ninja.py %s'
          % ninja_value(subprocess.list2cmdline(macro_args(macros))),
          '  generator = 1', '  description = REGEN $out',
          '',
          'build %s: regen %s tools\\gen_ninja.py' % (ninja_path(manifest), MAKEFILE),
          '']
    n_cc = n_cmd = 0
    for low, (kind, name, ins, cmds) in sorted(edges.items()):
        if kind == 'src':
            continue
        ins = [canon(d) for d in ins]
        head = 'build %s: %%s %s' % (ninja_path(name), ' '.join(ninja_path(d) for d in ins))
        if kind == 'cc':
            nj += [head % 'cc', '  cmd = ' + ninja_value(compile_command(cmds, name, ins[0]))]
            n_cc += 1
            continue
        command, rsp, desc = rule_command(cmds, name, ins)
        nj += [head % ('run' if rsp is None else 'run_rsp'), '  cmd = ' + ninja_value(command),
               '  desc = ' + desc]
        if rsp is not None:
            nj.append('  rsp = ' + ninja_value(rsp))
        n_cmd += 1
    nj.append('')
    for t, deps in sorted(phony.items()):
        live = [canon(d) for d in deps if d.lower() not in folders]
        nj.append('build %s: phony %s' % (ninja_path(t), ' '.join(ninja_path(d) for d in live)))
    if 'all' in phony:
        nj.append('default all')

    os.makedirs(os.path.join(ROOT, out_dir), exist_ok=True)
    tmp = os.path.join(ROOT, manifest + '.tmp')
    with open(tmp, 'w', encoding='latin-1', newline='\n') as f:
        f.write('\n'.join(nj) + '\n')
    os.replace(tmp, os.path.join(ROOT, manifest))
    for w in warnings:
        print('gen_ninja: warning: ' + w)
    print('gen_ninja: wrote %s (%d compile edges, %d other edges, %d named targets)'
          % (manifest, n_cc, n_cmd, len(phony)))


# ------------------------------------------------------------------------ front end

def referenced_names():
    with open(os.path.join(ROOT, MAKEFILE), encoding='latin-1') as f:
        text = f.read()
    names = set(re.findall(r'\$\((\w+)', text))
    names |= set(re.findall(r'!\s*IFN?DEF\s+(\w+)', text, re.I))
    names |= set(re.findall(r'DEFINED\s*\(\s*(\w+)', text, re.I))
    return {n.upper() for n in names}


def config_key(macros):
    """What the build file depends on besides the files: the command line macros and the
    environment variables the Makefile uses as macros (DXSDK_LIB of toolchain\\local.cmd, ...)."""
    env = {n: os.environ[n] for n in sorted(referenced_names()) if n in os.environ}
    return json.loads(json.dumps({'macros': [list(m) for m in macros], 'env': env}))


def stored_key(path):
    try:
        with open(path, encoding='latin-1') as f:
            for line in f:
                if line.startswith('# key: '):
                    return json.loads(line[7:])
                if not line.startswith('#'):
                    break
    except OSError:
        pass
    return None


def split_args(args):
    macros, targets = [], []
    for a in args:
        m = re.match(r'^(\w+)=(.*)$', a, re.S)
        if m:
            macros.append((m.group(1), m.group(2)))
        else:
            targets.append(a)
    return macros, targets


def build(args):
    macros, targets = split_args(args)
    macros = [m for m in macros if m[0].upper() != 'NMAKE']
    work = tempfile.mkdtemp(prefix='gen_ninja_')
    try:
        out_dir = expand(['$(OUT)'], macros, work)[0].strip()
        if not out_dir:
            fail('the Makefile defines no OUT')
        if 'clean' in [t.lower() for t in targets]:
            # "nmake clean": the configuration's output folder goes, build.ninja with it.
            path = os.path.join(ROOT, out_dir)
            if os.path.isdir(path):
                print('build.cmd: deleting %s' % out_dir)
                shutil.rmtree(path)
            targets = [t for t in targets if t.lower() != 'clean']
            if not targets:
                return 0
        if not os.path.isfile(os.path.join(ROOT, NINJA)):
            print('build.cmd: Ninja is missing (toolchain\\ninja\\ninja.exe). Run\n'
                  '    powershell -ExecutionPolicy Bypass -File tools\\setup.ps1\n'
                  'or only\n'
                  '    powershell -ExecutionPolicy Bypass -File toolchain\\fetch_ninja.ps1\n'
                  '(build.cmd NMAKE=1 ... builds with nmake instead).')
            return 1
        manifest = os.path.join(out_dir, 'build.ninja')
        if stored_key(os.path.join(ROOT, manifest)) != config_key(macros):
            generate(macros, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return subprocess.call([os.path.join(ROOT, NINJA), '-f', manifest] + (targets or ['all']),
                           cwd=ROOT)


def main():
    args = sys.argv[1:]
    if args[:1] == ['--build']:
        sys.exit(build(args[1:]))
    macros, targets = split_args(args)
    if targets:
        fail('unexpected arguments %s (NAME=VALUE macros only; --build to build)' % targets)
    work = tempfile.mkdtemp(prefix='gen_ninja_')
    try:
        generate(macros, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
