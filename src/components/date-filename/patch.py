"""Build the V1.74 date-filename patch for the original NX500 library."""
import argparse
import hashlib
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from elftools.elf.elffile import ELFFile


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--zig", required=True)
    cli.add_argument("input", type=Path)
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
    data = bytearray(args.input.read_bytes())
    if hashlib.sha256(data).hexdigest() != "112671b699b07e58b4221d8b654ea6f35b48a43059091bab4f69923484c8e357":
        raise ValueError("Unexpected libfilelist-manager.so input")
    with TemporaryDirectory() as directory:
        obj = Path(directory) / "date.o"
        subprocess.run([args.zig, "cc", "-target", "arm-linux-gnueabi", "-mcpu=cortex_a9",
                        "-c", Path(__file__).with_name("date.S"), "-o", obj], check=True)
        with obj.open("rb") as stream:
            elf = ELFFile(stream)
            if elf.get_section_by_name(".rel.text"):
                raise ValueError("Unresolved date patch relocations")
            code = elf.get_section_by_name(".text").data()
    if not 0xce < len(code) <= 0x106:
        raise ValueError("Unexpected date patch size")
    data[0x1230a:0x12332] = code[:0x28]
    data[0x123d8:0x1230a+len(code)] = code[0xce:]
    with args.output.open("xb") as stream:
        stream.write(data)


if __name__ == "__main__":
    main()
