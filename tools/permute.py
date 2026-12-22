#!/usr/bin/env python3
"""
Search for a wording of a C function that compiles to the bytes of the ROM, with decomp-permuter.

  permute.py <version> <file.c> <function> [seconds] [processes]

The permuter is a separate program (https://github.com/simonlindholm/decomp-permuter, MIT licence)
and not part of this repository: put it into build/decomp-permuter or name its folder in PERMUTER.
It needs the Python packages toml and Levenshtein; PERMUTER_PYTHON can name another Python.

Good for functions of which only registers or the order of a few instructions differ. The results
are in build/permute/<version>/<function>/output-*/source.c. They are a hint, not code to paste:
write what they show as sensible C, and check it with cbuild.py.
"""
import sys, os, re, subprocess, shlex
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cbuild   # noqa: E402

TOP = cbuild.TOP


def target(version, function):
    """The function's assembly from generated/, on its own"""
    d = os.path.join(TOP, 'generated', version, 'asm')
    for f in sorted(os.listdir(d)):
        s = open(os.path.join(d, f)).read()
        m = re.search(r'(?m)^%s:' % re.escape(function), s)
        if m:
            # (up to the next function; the entries of jump tables are global too)
            end = re.search(r'(?m)^\t\.global (\S+)\n(?:\t\.(?:thumb_func|arm|thumb)\n)*\t\.type \1, %function', s[m.end():])
            return s[m.start():m.end() + end.start() if end else len(s)]
    sys.exit('%s is not in generated/%s: run make first' % (function, version))


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    version, path, function = sys.argv[1:4]
    seconds = sys.argv[4] if len(sys.argv) > 4 else '100'
    jobs = sys.argv[5] if len(sys.argv) > 5 else '2'
    tool = os.environ.get('PERMUTER', os.path.join(TOP, 'build', 'decomp-permuter'))
    if not os.path.exists(os.path.join(tool, 'permuter.py')):
        sys.exit('decomp-permuter is not in %s (see the top of this file)' % tool)
    arm = cbuild.is_arm(path)
    out = os.path.join(TOP, 'build', 'permute', version, function)
    os.makedirs(out, exist_ok=True)
    name = lambda f: os.path.join(out, f)   # noqa: E731
    subprocess.run([cbuild.PREFIX + 'gcc', '-E', '-P', '-undef', '-nostdinc', '-I', os.path.join(TOP, 'include'),
                    '-DVERSION_' + version.upper(), path, '-o', name('base.c')], check=True)
    # (the permuter stops at one declaration of several pointers to const: one line for each)
    with open(name('base.c')) as f:
        source = re.sub(r'(?m)^( +)(const (?:struct \w+|\w+)) (\*[^;()=]+,[^;()=]+);$',
                        lambda m: '\n'.join('%s%s %s;' % (m[1], m[2], x.strip()) for x in m[3].split(',')), f.read())
    with open(name('base.c'), 'w') as f:
        f.write(source)
    with open(name('target.s'), 'w') as f:
        f.write('\t.include "asm/macros.inc"\n\t.syntax unified\n\t.text\n\t.align 2\n\t.global %s\n%s\t.type %s, %%function\n%s'
                % (function, '\t.arm\n' if arm else '\t.thumb\n\t.thumb_func\n', function, target(version, function)))
    assembler = [cbuild.AS, '-mcpu=arm7tdmi', '-mthumb-interwork']
    subprocess.run(assembler + ['-o', name('target.o'), name('target.s')], check=True, cwd=TOP)
    cc1, flags = cbuild.GCC34_ARM if arm else cbuild.CC[version]
    with open(name('compile.sh'), 'w') as f:      # compile.sh <file.c> -o <file.o>
        f.write('set -e\n%s %s "$1" -o "$3.s" 2>/dev/null\n' % (shlex.quote(os.path.join(TOP, 'build', 'gcc', cc1)), flags)
                + "sed -i 's/^\\(\\t\\.align\\t[0-9]*\\)$/\\1, 0/' \"$3.s\"\n"
                + '%s -o "$3" "$3.s"\nrm "$3.s"\n' % ' '.join(assembler))
    with open(name('objdump.sh'), 'w') as f:      # (the permuter does not know the mark on ARM's bx)
        f.write('%sobjdump -drz "$@" | grep -v R_ARM_V4BX\n' % cbuild.PREFIX)
    with open(name('settings.toml'), 'w') as f:
        f.write('func_name = "%s"\ncompiler_type = "gcc"\nobjdump_command = "sh %s"\n' % (function, name('objdump.sh'))
                # what nobody would have written
                + '\n[weight_overrides]\nperm_add_mask = 0\nperm_xor_zero = 0\nperm_mult_zero = 0\nperm_dummy_comma_expr = 0\n'
                'perm_empty_stmt = 0\nperm_add_self_assignment = 0\nperm_duplicate_assignment = 0\nperm_pad_var_decl = 0\n'
                'perm_float_literal = 0\n')
    # (only -j, never -J: that would hand the work to other computers)
    subprocess.run(['timeout', '-k', '10', '-s', 'INT', seconds, os.environ.get('PERMUTER_PYTHON', sys.executable),
                    os.path.join(tool, 'permuter.py'), out, '-j', jobs, '--best-only', '--stop-on-zero'])


if __name__ == '__main__':
    main()
