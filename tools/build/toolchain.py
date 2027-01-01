# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the compilers of the QNX SDP 6.5.0 on Windows: programs with qcc, the page's library with g++
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
QCC = ["-V4.4.2,gcc_ntox86_cpp", "-lang-c++", "-O1", "-Wall", "-D_QNX_SOURCE", "-Wc,-std=gnu++0x"]
# iDrive's own programs load the library, so it has no exceptions and may leave no symbol open
GPP = ["-O2", "-Wall", "-Wextra", "-Werror", "-fPIC", "-fvisibility=hidden", "-fno-exceptions", "-fno-rtti",
       "-shared", "-nostdlib", "-Wl,-s,-z,defs"]
IDRIVE = "libAppFramework.A.so", "libCoreFramework.A.so"
SYSTEM = "libcpp-ne.so.4", "libc.so.3"
LICENSES = Path("C:/Program Files (x86)/QNX Software Systems"), Path("C:/Program Files/QNX Software Systems")


class Toolchain:
    # QNX_SDP and QNX_CONFIGURATION say where the SDP and its license are, when not in the usual places
    def __init__(self, temp):
        self.sdp = Path(os.environ.get("QNX_SDP", "C:/QNX650"))
        host = self.sdp / "host/win32/x86"
        self.bin = host / "usr/bin"
        if not (self.bin / "qcc.exe").exists():
            raise SystemExit(f"no QNX SDP 6.5.0 in {self.sdp}: set QNX_SDP to its folder")
        license_ = next((folder for folder in LICENSES if (folder / "license").is_dir()), LICENSES[0])
        self.env = {"QNX_CONFIGURATION": license_.as_posix(), **os.environ, "QNX_HOST": host.as_posix(),
                    "QNX_TARGET": (self.sdp / "target/qnx6").as_posix(), "TMP": str(temp), "TEMP": str(temp),
                    "PATH": f"{self.bin}{os.pathsep}{os.environ['PATH']}"}
        self.temp = temp

    def run(self, name, *arguments):
        command = [str(self.bin / f"{name}.exe"), *(a.as_posix() if isinstance(a, Path) else a for a in arguments)]
        done = subprocess.run(command, cwd=self.temp, env=self.env, check=True, stdout=subprocess.PIPE, text=True)
        return done.stdout

    def program(self, target, sources):
        self.run("qcc", *QCC, "-I" + ROOT.as_posix(), *sources, "-o", target, "-lm")

    # with every warning as an error, and nothing kept
    def check(self, source, *defines):
        self.run("qcc", *QCC, "-Wc,-Wextra", "-Wc,-Werror", *defines, "-I" + ROOT.as_posix(), "-c", source, "-o",
                 Path(self.temp) / f"{source.stem}.o")

    # returns the libraries that the page's library needs
    def library(self, target, sources, idrive, *defines):
        needed = [idrive / name for name in IDRIVE] + [self.sdp / "target/qnx6/x86/lib" / name for name in SYSTEM]
        self.run("ntox86-g++", *GPP, *defines, f"-Wl,-soname,{target.name}", "-I", ROOT, *sources, *needed, "-o",
                 target)
        # with -nostdlib nothing would run what fills in a variable at the start
        if ".ctors" in self.run("ntox86-objdump", "-h", target):
            raise SystemExit(f"{target.name} has variables that only code at the start fills in")
        return needed

    def names(self, library, kind):
        lines = self.run("ntox86-nm", "-D", kind, library).splitlines()
        return {line.split()[-1] for line in lines if line.strip()}

    # a line for each symbol the library asks for and who has it: the installer looks for them on the car
    def symbols(self, library, needed):
        offered = [(path.name, self.names(path, "--defined-only")) for path in needed]
        lines = []
        for symbol in sorted(self.names(library, "--undefined-only")):
            owners = [name for name, names in offered if symbol in names]
            if not owners:
                raise SystemExit(f"nothing on the head unit has {symbol}")
            lines.append(f"{owners[0]} {symbol}\n")
        return "".join(lines)
