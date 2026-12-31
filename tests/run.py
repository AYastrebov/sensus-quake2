#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Runs the built program in the kit's simulator, and qml/ in the PC's Qt 6 with a stand-in for the program.

  run.py package-folder/ output-folder/ [part...]

The game itself does not run here: it needs an OpenGL ES 3 context of its own and game data, and neither is in this repository. Tested is when it may
play, what the page says, and what every app must pass. kit/sim/ihu_app.py has the helpers."""
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]
KIT = Path(os.environ.get('KIT') or HERE / 'kit')
sys.path.insert(0, str(KIT / 'sim'))
import ihu_app  # noqa: E402
import ihu_logs  # noqa: E402
import ihu_loop  # noqa: E402
import ihu_trouble  # noqa: E402
for m in ihu_app, ihu_logs, ihu_loop, ihu_trouble: m.SIM = HERE / 'tests/es3-sim.py'

app = ihu_app.App(sys.argv[1], sys.argv[2], sys.argv[3:])
FULL = '--state 0.3,3 --state 1,4 '
ASKS, SILENT, DRIVES, WAITS, NO_DATA, PLAYS = ('asks the car whether it is parked', 'the car says nothing: is it parked?', 'stops: the car drives', '[gate] waits', 'no game data yet', '[gate] plays')
runs = {
    # it asks nothing and plays nothing before the page is full
    'tile': ('--state 0.3,3 --exit-after 3', ['is a tile'], ['listens for driving', ASKS, PLAYS]),
    'stands': (FULL + '--exit-after 4', ['listens for driving: 1', ASKS, NO_DATA], [SILENT, PLAYS]),
    'drives': (FULL + '--car drives --signal 3,act,1 --signal 3.5,act,3 --exit-after 5', [DRIVES], [NO_DATA, PLAYS, 'somebody says']),
    # it sets off, and stands again: nothing goes on before somebody says so
    'sets-off': (FULL + '--car sets-off --signal 6.5,act,3 --exit-after 8', [NO_DATA, DRIVES, WAITS, ASKS, NO_DATA], [PLAYS]),
    # a car that says nothing: a person is asked, each time
    'silent': (FULL + '--car silent --signal 3.5,act,1 --exit-after 5', [SILENT, 'somebody says that it is parked', NO_DATA], [PLAYS]),
    'silent-no': (FULL + '--car silent --signal 3.5,act,2 --signal 4,act,1 --exit-after 5', [SILENT, WAITS], [NO_DATA, 'somebody says']),
    'silent-again': (FULL + '--car silent --signal 3.5,act,1 --state 4.5,3 --state 5.5,4 --exit-after 8', [SILENT, 'somebody says', NO_DATA, 'is a tile', ASKS, SILENT], [PLAYS]),
    # not a unit of the 3.2's kind: the car is not asked, a person is
    'ihu-30': (FULL + '--unit 3.0 --signal 3.5,act,1 --exit-after 5', ['[unit] IHU 3.0', 'it is not asked whether it drives', SILENT, NO_DATA], ['listens for driving']),
}


def stick():
    """the data is found on a stick; then only the context of its own is missing here, which the page says"""
    def put(root): (root / 'UH1/baseq2').mkdir(parents=True); (root / 'UH1/baseq2/pak0.pak').write_bytes(b'PACK')
    log, bad, _ = app.unit('stick', FULL + '--exit-after 5', before=put)
    return bad + [f'no {t!r} in the log' for t in ('the game data is on a stick', PLAYS, 'ended: No OpenGL ES 3 context.') if t not in log]


def patches():
    """what is said to be changed in the engine is changed"""
    bad = []
    for p in sorted((HERE / 'patches').glob('*.patch')):
        r = subprocess.run(['git', 'apply', '-R', '--check', '--directory=third_party/yquake2', str(p)], capture_output=True, text=True, cwd=HERE)
        if r.returncode: bad.append(f'{p.name}: {r.stderr.strip()}')
    return bad


def package():
    """no game data goes into the package"""
    return [f'{p.name} is in the package' for p in app.pkg.rglob('*') if p.suffix.lower() in ('.pak', '.pk3', '.bsp', '.dm2') or p.is_file() and p.read_bytes()[:4] == b'PACK']


def page():
    p = app.page()
    if p.bad: return p.result()
    p.hear('act', 'keys', 'stick')
    im = p.shot('tile')
    p.outside(im, (4, 600), (300, 315), (300, 900))
    p.place(10, 56, 748, 856, 1)
    shown = lambda n: p.find(n).property('visible')
    why = lambda: p.find('why').property('text')
    for gate, text, buttons in (1, 'Asking the car...', ()), (2, 'Is the car parked?', ('notParked', 'parked')), (3, 'You can play when the car is parked', ()), (4, 'The game waits', ('goOn',)), (5, 'Put in the USB stick with the game', ()):
        p.set('gate', gate)
        p.expect(f'gate {gate}', (why(), [b for b in ('notParked', 'parked', 'goOn', 'again') if shown(b)]), (text, list(buttons)))
        p.shot(f'gate{gate}')
    p.set('gate', 2); p.tap('notParked'); p.tap('parked'); p.wait(); p.set('gate', 4); p.wait(); p.tap('goOn')
    p.set('message', 'The USB stick with the game is gone')
    p.expect('ended', (why(), shown('again'), shown('goOn')), ('The USB stick with the game is gone', True, False))
    p.shot('ended'); p.wait(); p.tap('again')
    p.expect('told', p.told, [('act', 2), ('act', 1), ('act', 3), ('act', 4)])
    p.set('message', ''); p.set('gate', 0); p.set('running', 1); p.set('pictureHeight', 561)
    p.expect('nothing over the game', shown('why'), False)
    p.shot('controls')
    return p.result()


jobs = {n: lambda a=a: app.scene(n_of(a), *a) for n, a in runs.items()}
def n_of(a): return next(n for n, x in runs.items() if x is a)
results = app.together({**jobs, 'stick': stick, 'patches': patches, 'package': package, 'words': app.words})
results.update(app.usual())
if not app.only or 'page' in app.only: results['page'] = page()     # last and here: Qt wants the first thread
app.report(results)
