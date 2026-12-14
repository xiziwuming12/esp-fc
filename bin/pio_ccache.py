"""
把 riscv32 工具链挂到 ccache 上（只对需要它的 env 生效）。

原理：espressif32 平台的 builder 里 CC/CXX 就是 "riscv32-esp-elf-gcc/g++"
这种不带路径的名字，靠 PATH 找到真正的二进制。所以做法是：
  1) 造一个伪装目录，里面是同名的符号链接，全部指向 /usr/bin/ccache；
  2) 在 **post** 阶段把这个目录插到 PATH 最前面，抢在 builder 自己
     PrependENVPath(toolchain/bin) 之前被找到。
ccache 认出自己被伪装成 gcc/g++ 后，会到 PATH 里（跳过自己所在目录）
找真正的编译器执行，命中缓存时直接吐 .o。

pre 阶段做这件事会被 builder 之后的 PATH 操作覆盖掉，之前失败就是这个原因。
"""

import os

from SCons.Script import DefaultEnvironment

env = DefaultEnvironment()

SHIM_DIR = "/home/user/.ccache-shim"
CACHE_DIR = "/home/user/.ccache"

if os.path.isdir(SHIM_DIR) and os.path.isdir(CACHE_DIR):
    env.PrependENVPath("PATH", SHIM_DIR)
    os.environ["CCACHE_DIR"] = CACHE_DIR
    # 项目路径里的绝对路径会让不同目录的同一份源码算成不同 hash，
    # base_dir 让 hash 相对化，容器重启换工作目录也还能命中
    os.environ["CCACHE_BASEDIR"] = env.subst("$PROJECT_DIR")
    # gcc 的 -g 里带绝对路径、且我们不做调试符号比较，放宽这两项
    os.environ["CCACHE_SLOPPINESS"] = "time_macros,include_file_mtime,include_file_ctime"
    # 光改 PATH 不够：builder 会把工具链 bin 目录 prepend 到前面，抢走同名
    # 的 riscv32-esp-elf-g++。所以直接把 CC/CXX 指向伪装目录里的绝对路径。
    for key, name in (
        ("CC", "riscv32-esp-elf-gcc"),
        ("CXX", "riscv32-esp-elf-g++"),
    ):
        cur = env.subst("$" + key)
        if cur and "ccache-shim" not in cur:
            env.Replace(**{key: os.path.join(SHIM_DIR, name)})
    print("[CCACHE] CC=%s CXX=%s" % (env.subst("$CC"), env.subst("$CXX")))