#!/usr/bin/env python3
"""make_elite_exe.py <original Elite.exe> <out Elite.exe> - the Elite.exe of the elitefix_wmic add-on (elitefix-nowmic-3).

Elite's starter (Elite.exe, 64-bit, "Universal launcher for Dawn of War II mods", the same file in Elite 3.0.1 / 3.1 / 3.2,
md5 ba5b6bdd...) runs two Windows tools through boost::process, and neither call catches anything:
  A. first thing in main (0x14001dc0e): `tasklist /FI "IMAGENAME eq Elite.exe"` (0x14000d000, "Another instance of the launcher
     is already running"). boost's search_path needs PATHEXT with .EXE and C:\\Windows\\System32 in PATH: when it does not find
     tasklist (then pgrep) it starts an empty program name, CreateProcess fails, process_error is thrown, abort() = c0000409 at
     Elite.exe+0x78da5 after 0.1 s - before the game starts at all (HellRaIzeR, 28.11.2026; reproduced under Wine without PATHEXT).
  B. once the game's window is there (main, 0x14002095d on):
     1. starts a detached thread 0x140008f40 = the game watch: every second it looks for DOW2.exe, and exit(1)s the starter as
        soon as the game is gone (its OpenProcess(0x200) + GetPriorityClass never succeeds, so it never stops on its own);
     2. checks the game's command line with `wmic process where processid=N get CommandLine` (0x140007ff0, boost::process);
     3. sleeps 30 s, then joins its splash thread (Elite.bmp in a STATIC window: its message loop never gets WM_QUIT).
     So the starter only ever ends through 1. Windows 11 24H2/25H2 has no wmic: 2 throws, abort() = the same c0000409 at
     Elite.exe+0x78da5, the game keeps running (elitefix-nowmic-1 fixed that).

elitefix-nowmic-1 jumped from 0x14002095d straight to B3 - past B1 as well: no game watch, the starter waited for its splash
thread forever and stayed in the task manager after every game (BeArD, fb 242, 04.11.2026). elitefix-nowmic-2 jumps only past
B2: at 0x140020976, right after the watch thread is started and detached, `jmp 0x140020c31` (the 30 s sleep).
elitefix-nowmic-3 also skips A: the call at 0x14001dc0e becomes `xor eax,eax` (= "no other instance"); the launcher already
keeps a second game from starting. Everything else is the original file; DOW2.exe itself is started with CreateProcessW.
"""
import hashlib, sys

ORIG_MD5 = "ba5b6bdd72b373fd874cd4c917f938f2"
OUT_MD5 = "e1cb42074fb1392402e1a66f4b0a360c"
TEXT = 0x140001000 - 0x400                 # .text: VA 0x140001000 = file 0x400
PATCHES = [
    # A: call 0x14000d000 (the tasklist check) -> xor eax,eax; nop dword [rax]
    (0x14001DC0E, b"\xe8" + ((0x14000D000 - (0x14001DC0E + 5)) & 0xFFFFFFFF).to_bytes(4, "little"), bytes.fromhex("31c00f1f00")),
    # B2: mov edx,ebx; lea rcx,[rbp+0x250] (the wmic check's arguments) -> jmp 0x140020c31
    (0x140020976, bytes.fromhex("8bd3488d8d5002"), b"\xe9" + (0x140020C31 - (0x140020976 + 5)).to_bytes(4, "little")),
]


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__.split("\n")[0])
    b = bytearray(open(sys.argv[1], "rb").read())
    if hashlib.md5(b).hexdigest() != ORIG_MD5:
        sys.exit(f"{sys.argv[1]}: not Elite's original Elite.exe (md5 {hashlib.md5(b).hexdigest()}, want {ORIG_MD5})")
    for va, old, new in PATCHES:
        off = va - TEXT
        if b[off:off + len(old)] != old:
            sys.exit(f"unexpected bytes at 0x{off:x}: {b[off:off + len(old)].hex()}")
        b[off:off + len(new)] = new
    if hashlib.md5(b).hexdigest() != OUT_MD5:
        sys.exit(f"result md5 {hashlib.md5(b).hexdigest()} != {OUT_MD5}")
    open(sys.argv[2], "wb").write(b)
    print(f"{sys.argv[2]}: md5 {OUT_MD5} (elitefix-nowmic-3)")


if __name__ == "__main__":
    main()
