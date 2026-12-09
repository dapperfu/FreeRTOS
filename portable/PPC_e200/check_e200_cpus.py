#!/usr/bin/env python3
"""Group Clang's e200 CPUs by the FreeRTOS context they select.

The context is the preprocessor tuple in portframe.h: VLE or Book E, SPE or
not, soft float or not. Two CPUs that preprocess to the same tuple are one
port. A CPU whose tuple is not one of those six names is an error.

e200z4204n3 and e200z210n3 preprocess with the other VLE integer CPUs, but
this Clang build rejects every mnemonic until reference/MPC5748G.md records
it. Those rows are marked blocked. They are not a second port.
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
TABLE = ROOT / "e200_cpu_tuples.txt"
PORTASM = ROOT / "portasm.S"
PORT_C = ROOT / "port.c"
CHIP = ROOT / "chips" / "MPC5744P"
DEMO_INC = ROOT.parents[1] / "FreeRTOS" / "Demo" / "MPC5744P_GCC" / "include"
KERNEL_INC = ROOT.parents[1] / "FreeRTOS" / "Source" / "include"
EWL_INC = ROOT.parents[2] / "DEVKIT-MPC5744P-Examples" / "third_party" / "e200_ewl2" / "EWL_C" / "include"

TUPLES = (
    "vle-soft",
    "vle-hard",
    "vle-spe",
    "booke-soft",
    "booke-hard",
    "booke-spe",
)

FLOATS = ("-msoft-float", "-mhard-float")
VLES = ("-mno-vle", "-mvle")


def run(cmd: list[str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(cmd, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def e200_cpus(clang: str) -> list[str]:
    proc = run([clang, "-mcpu=help"])
    text = proc.stdout + proc.stderr
    names = []
    for line in text.splitlines():
        name = line.strip()
        if name.startswith("e200z"):
            names.append(name)
    if not names:
        sys.exit("clang -mcpu=help listed no e200z CPUs")
    return names


def defines_of(clang: str, cpu: str, vle: str, flt: str) -> set[str] | None:
    proc = run(
        [
            clang,
            "--target=powerpc-unknown-eabi",
            "-mcpu=" + cpu,
            vle,
            flt,
            "-dM",
            "-E",
            "-",
        ]
    )
    if "error:" in proc.stderr:
        return None
    names = set()
    for line in proc.stdout.splitlines():
        if line.startswith("#define "):
            names.add(line.split()[1])
    return names


def tuple_name(names: set[str]) -> str:
    spe = (
        "__SPE__" in names
        or "__PPCE200Z3__" in names
        or "__PPCE200Z6__" in names
        or "__PPCE200Z7__" in names
    )
    vle = "__VLE__" in names
    soft = "_SOFT_FLOAT" in names
    if spe and vle:
        return "vle-spe"
    if spe:
        return "booke-spe"
    if vle and soft:
        return "vle-soft"
    if vle:
        return "vle-hard"
    if soft:
        return "booke-soft"
    return "booke-hard"


def assemble_blocked(clang: str, cpu: str, vle: str, flt: str) -> bool:
    proc = run(
        [
            clang,
            "--target=powerpc-unknown-eabi",
            "-mbig-endian",
            "-mcpu=" + cpu,
            vle,
            flt,
            "-I" + str(ROOT),
            "-I" + str(CHIP),
            "-I" + str(DEMO_INC),
            "-c",
            str(PORTASM),
            "-o",
            "/tmp/freertos-e200-tuple.o",
        ]
    )
    if proc.returncode == 0:
        return False
    if "no instruction is recorded" in proc.stderr:
        return True
    sys.stderr.write(proc.stderr)
    sys.exit("portasm.S failed for " + cpu + " " + vle + " " + flt)


def discover(clang: str) -> list[str]:
    rows = []
    for cpu in e200_cpus(clang):
        for vle in VLES:
            for flt in FLOATS:
                names = defines_of(clang, cpu, vle, flt)
                if names is None:
                    continue
                kind = tuple_name(names)
                if kind not in TUPLES:
                    sys.exit("unknown tuple " + kind + " for " + cpu)
                blocked = assemble_blocked(clang, cpu, vle, flt)
                mark = " blocked" if blocked else ""
                rows.append(cpu + " " + vle + " " + flt + " " + kind + mark)
    return sorted(rows)


def compile_port(clang: str, cpu: str, vle: str, flt: str, extra: list[str]) -> None:
    cmd = [
        clang,
        "--target=powerpc-unknown-eabi",
        "-mbig-endian",
        "-mcpu=" + cpu,
        vle,
        flt,
        "-I" + str(KERNEL_INC),
        "-I" + str(ROOT),
        "-I" + str(CHIP),
        "-I" + str(DEMO_INC),
        "-I" + str(EWL_INC),
        "-I" + str(EWL_INC / "pa"),
        "-nostdinc",
        "-include",
        str(EWL_INC / "lib_c99.prefix"),
        "-D__PPC_EABI__",
        "-c",
        str(PORT_C),
        "-o",
        "/tmp/freertos-e200-port.o",
    ]
    cmd.extend(extra)
    proc = run(cmd)
    if proc.returncode != 0:
        sys.stderr.write(proc.stderr)
        sys.exit("port.c failed for " + cpu + " " + vle + " " + flt + " " + " ".join(extra))


def matrix(clang: str, rows: list[str]) -> None:
    configs = (
        [],
        ["-DconfigUSE_TICKLESS_IDLE=1"],
        ["-DconfigSUPPORT_STATIC_ALLOCATION=1", "-DconfigSUPPORT_DYNAMIC_ALLOCATION=0"],
        [
            "-DconfigUSE_TICKLESS_IDLE=1",
            "-DconfigSUPPORT_STATIC_ALLOCATION=1",
            "-DconfigSUPPORT_DYNAMIC_ALLOCATION=0",
        ],
    )
    chosen: dict[str, tuple[str, str, str]] = {}
    for row in rows:
        if row.endswith(" blocked"):
            continue
        cpu, vle, flt, kind = row.split()[:4]
        current = chosen.get(kind)
        want_soft = kind.endswith("soft")
        better = current is None or (want_soft and flt == "-msoft-float") or (
            not want_soft and flt == "-mhard-float" and (current is None or current[2] != "-mhard-float")
        )
        if better:
            chosen[kind] = (cpu, vle, flt)
    for kind, (cpu, vle, flt) in sorted(chosen.items()):
        for extra in configs:
            compile_port(clang, cpu, vle, flt, extra)
    seen = set(chosen)
    missing = [name for name in TUPLES if name not in seen and name != "booke-hard"]
    # booke-hard has no CPU in this Clang. Every other tuple must compile.
    if missing:
        sys.exit("no assemblable CPU for " + ", ".join(missing))


def main() -> None:
    if len(sys.argv) < 3:
        sys.exit("usage: check_e200_cpus.py --check|--write|--matrix <clang>")
    mode, clang = sys.argv[1], sys.argv[2]
    rows = discover(clang)
    text = "\n".join(rows) + "\n"
    if mode == "--write":
        TABLE.write_text(text)
        print("wrote " + str(TABLE))
        return
    recorded = TABLE.read_text() if TABLE.exists() else ""
    if recorded != text:
        sys.stdout.write("e200 CPU tuple table does not match this Clang\n")
        sys.stdout.write(text)
        sys.exit(1)
    if mode == "--matrix":
        matrix(clang, rows)
    if mode in ("--check", "--matrix"):
        print("ok")
        return
    sys.exit("unknown mode " + mode)


if __name__ == "__main__":
    main()
