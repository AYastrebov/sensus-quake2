#!/usr/bin/env python3
"""Which names do two of the three parts (core, ref, game) both define? The renderer's and the game's get a word in front: engine/*_names.h"""
import re, subprocess
from pathlib import Path
def names(part):
    out = set()
    for o in Path('build', part).rglob('*.o'):
        for ln in subprocess.run(['llvm-nm', str(o)], capture_output=True, text=True).stdout.splitlines():
            f = ln.split()
            if len(f) == 3 and f[1] in 'TDBRCGS': out.add(f[2])
    return {re.sub(r'^(ref|game)_(?=.)', '', n) if part != 'core' else n for n in out}
core, ref, game = names('core') | names('../build/own'), names('ref'), names('game')
for part, mine, others in (('ref', ref, core | game), ('game', game, core | ref)):
    both = sorted((mine & others) | {'GetRefAPI' if part == 'ref' else 'GetGameAPI'})
    Path(f'engine/{part}_names.h').write_text(f'/* made by engine/names.py */\n' + ''.join(f'#define {n} {part}_{n}\n' for n in both if re.fullmatch(r'\w+', n)))
    print(part, len(both))
