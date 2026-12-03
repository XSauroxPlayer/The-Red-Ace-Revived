"""Builds the game folder from the installed RealArcade release of The Red Ace (version 1.03).

Usage: python tools/build.py [--src "Master of the Skies - The Red Ace 1.03"] [--out game]

Copies the game's files, leaving out what only the RealArcade launcher and uninstaller used (backup.bak, launch.ini,
setup.ini, upsell.bmp, theUninstallFile.txt) and the MP3 sources of the music with their converter (the game plays the
.wav files). The port's own files (ddraw.dll, RedAceRevived.ini) are copied by build.bat / tools/make_dist.ps1.
"""
import argparse
import hashlib
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE_MD5 = '8ddc77b548cd88a76182e95e8fb58019'   # RedAce.exe 1.03, PE time stamp 0x3c56bc74
LEFT_OUT = {'backup.bak', 'launch.ini', 'setup.ini', 'upsell.bmp', 'theuninstallfile.txt', 'sopwitherrorlog.txt'}
LEFT_OUT_MUSIC = {'.l3'}
LEFT_OUT_MUSIC_FILES = {'mpconv2.exe'}


def check_exe(exe):
    data = exe.read_bytes()
    md5 = hashlib.md5(data).hexdigest()
    pe = struct.unpack_from('<I', data, 0x3C)[0]
    stamp = struct.unpack_from('<I', data, pe + 8)[0]
    if md5 != EXE_MD5:
        sys.exit(f'{exe}: not RedAce.exe 1.03 (MD5 {md5}, time stamp 0x{stamp:08x})')


def wanted(rel):
    name = rel.name.lower()
    if len(rel.parts) == 1 and name in LEFT_OUT:
        return False
    if rel.parts[0].lower() == 'music' and (rel.suffix.lower() in LEFT_OUT_MUSIC or name in LEFT_OUT_MUSIC_FILES):
        return False
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--src', type=Path, default=ROOT / 'Master of the Skies - The Red Ace 1.03',
                    help='the installed game folder (RedAce.exe 1.03)')
    ap.add_argument('--out', type=Path, default=ROOT / 'game', help='the game folder to write')
    args = ap.parse_args()

    exe = args.src / 'RedAce.exe'
    if not exe.is_file():
        sys.exit(f'{exe} not found: give the installed game folder with --src')
    check_exe(exe)
    if args.out.exists():
        sys.exit(f'{args.out} exists: remove it first')

    files = size = 0
    for f in sorted(args.src.rglob('*')):
        rel = f.relative_to(args.src)
        if not f.is_file() or not wanted(rel):
            continue
        dst = args.out / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(f, dst)
        files += 1
        size += f.stat().st_size
    print(f'{args.out}: {files} files, {size / 2**20:.0f} MB')


if __name__ == '__main__':
    main()
