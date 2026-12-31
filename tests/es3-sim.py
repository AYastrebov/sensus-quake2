#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["unicorn>=2.1", "glfw>=2.7"]
# ///
# SPDX-License-Identifier: GPL-3.0-only
"""The kit's tile simulator, with the few calls more that this app looks for at its start. There is no second OpenGL context behind them, so a game cannot
run here: what is tested is all that comes before it. Test infrastructure only, not in the package. A derivative of sensus-kit/sim (GPL-3.0-only)."""
import importlib.util
import os
from pathlib import Path

KIT = Path(os.environ.get('KIT') or Path(__file__).resolve().parents[1] / 'kit').resolve()
spec = importlib.util.spec_from_file_location('shared_tile_sim', KIT / 'sim/ihu-tile-sim.py')
shared = importlib.util.module_from_spec(spec)
spec.loader.exec_module(shared)
# without a finer clock the app takes the unit's milliseconds
MORE = {'coredll.dll': {'QueryPerformanceFrequency', 'QueryPerformanceCounter'},
        'libglesv2.dll': {'glBlitFramebuffer'}, 'libegl.dll': {'eglGetCurrentDisplay', 'eglGetCurrentContext', 'eglGetCurrentSurface', 'eglQueryContext'}}


class Sim(shared.TileSim):
    def find(self, dll, name): return self.none if name in MORE.get(dll, ()) else super().find(dll, name)
    def none(self, *_): return 0


shared.TileSim = Sim
if __name__ == '__main__': shared.main()
