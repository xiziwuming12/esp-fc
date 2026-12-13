"""Wrap the xtensa/riscv compilers with ccache when it is installed.

A TU in this tree spends most of its time parsing esp-idf/arduino headers, so a
ccache hit cuts a 6 s compile to well under one second. Set ESPFC_NO_CCACHE=1 to
turn it off for a run. Adding the wrapper changes the compiler command line, i.e.
the scons signature, so the first build after enabling it is still a full one.
"""

import os
import shutil

from SCons.Script import DefaultEnvironment

env = DefaultEnvironment()

ccache = shutil.which("ccache")
if not ccache:
    print("ccache not found, building without it")
elif os.environ.get("ESPFC_NO_CCACHE"):
    print("ESPFC_NO_CCACHE set, building without ccache")
else:
    for var in ("CC", "CXX"):
        tool = env.get(var) if isinstance(env.get(var), str) else None
        if not tool or ccache in tool:
            continue
        env.Replace(**{var: ccache + " " + tool})
    print("ccache enabled for CC/CXX")
