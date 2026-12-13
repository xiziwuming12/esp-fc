"""Wrap the xtensa/riscv compilers with ccache when it is installed.

Most of a TU here is esp-idf/arduino header parsing, so a cache hit removes the
~6 s per object cost. Set ESPFC_NO_CCACHE=1 to disable. Enabling the wrapper
changes the compiler command line, i.e. the scons signature, so the first build
after it is a full one.
"""

import os
import shutil

from SCons.Script import DefaultEnvironment

env = DefaultEnvironment()

ccache = shutil.which("ccache")
if not ccache:
    print("pio_ccache: ccache not found, building without it")
elif os.environ.get("ESPFC_NO_CCACHE"):
    print("pio_ccache: ESPFC_NO_CCACHE set, building without it")
else:
    for var in ("CC", "CXX"):
        tool = env.get(var) or env.subst("$" + var) or env.subst("${" + var + "}")
        if callable(tool) or not tool:
            print(f"pio_ccache: ${var} not resolved yet ({tool!r}), skipped")
            continue
        if ccache in str(tool):
            continue
        env.Replace(**{var: ccache + " " + str(tool)})
        print(f"pio_ccache: {var} -> {ccache} {tool}")
