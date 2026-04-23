from __future__ import annotations

import argparse
from pathlib import Path


KERNEL_LOAD_SECTORS = 128
KERNEL_MAX_BYTES = KERNEL_LOAD_SECTORS * 512


def le16(number: int) -> bytes:
    return bytes((number & 0xFF, (number >> 8) & 0xFF))


def le32(number: int) -> bytes:
    return bytes((number & 0xFF, (number >> 8) & 0xFF, (number >> 16) & 0xFF, (number >> 24) & 0xFF))


def create_bootable_image(boot_path: Path, kernel_path: Path, axos_path: Path) -> bool:
    image_size = 1474560

    if not boot_path.exists():
        print(f"Ошибка: файл не найден: {boot_path}")
        return False

    if not kernel_path.exists():
        print(f"Ошибка: файл не найден: {kernel_path}")
        return False

    axos_path.parent.mkdir(parents=True, exist_ok=True)
    axos_path.write_bytes(b"\x00" * image_size)

    boot_data = boot_path.read_bytes()
    kernel_data = kernel_path.read_bytes()

    if len(kernel_data) > KERNEL_MAX_BYTES:
        print(f"Ошибка: размер ядра {len(kernel_data)} превышает лимит загрузчика {KERNEL_MAX_BYTES} байт")
        return False

    with axos_path.open("r+b") as image:
        image.seek(0)
        image.write(boot_data)
        image.seek(512)
        image.write(kernel_data)

    print(f"Загрузочный образ создан: {axos_path}")
    return True


def create_fat12_image(fs_path: Path, calc_path: Path) -> bool:
    sectors = 2880
    bps = 512
    spc = 1
    reserved = 1
    fats = 2
    root_entries = 16
    spf = 9
    total = sectors
    size = sectors * bps

    fs_path.parent.mkdir(parents=True, exist_ok=True)
    fs_path.write_bytes(b"\x00" * size)

    boot_sector = bytearray(bps)
    boot_sector[0:3] = b"\xEB\x3C\x90"
    boot_sector[3:11] = b"AXOS    "
    boot_sector[11:13] = le16(bps)
    boot_sector[13] = spc
    boot_sector[14:16] = le16(reserved)
    boot_sector[16] = fats
    boot_sector[17:19] = le16(root_entries)
    boot_sector[19:21] = le16(total)
    boot_sector[21] = 0xF0
    boot_sector[22:24] = le16(spf)
    boot_sector[24:26] = le16(18)
    boot_sector[26:28] = le16(2)
    boot_sector[28:32] = le32(0)
    boot_sector[32:36] = le32(0)
    boot_sector[510] = 0x55
    boot_sector[511] = 0xAA

    data = calc_path.read_bytes() if calc_path.exists() else b"NO CALC.ELF\r\n"

    with fs_path.open("r+b") as fs_image:
        fs_image.seek(0)
        fs_image.write(boot_sector)

        fat = bytearray(spf * bps)
        fat[0] = 0xF0
        fat[1] = 0xFF
        fat[2] = 0xFF
        fat[3] = 0xFF
        fat[4] = 0x0F

        fs_image.seek(bps * reserved)
        fs_image.write(fat)
        fs_image.seek(bps * (reserved + spf))
        fs_image.write(fat)

        root_start = reserved + fats * spf
        root = bytearray(bps)
        root[0:11] = b"CALC    ELF"
        root[11] = 0x20
        root[26:28] = le16(2)
        root[28:32] = le32(len(data))
        fs_image.seek(bps * root_start)
        fs_image.write(root)

        data_start = root_start + ((root_entries * 32 + (bps - 1)) // bps)
        cluster2_lba = data_start
        fs_image.seek(bps * cluster2_lba)
        fs_image.write(data)

    print(f"FAT-образ создан: {fs_path}")
    return True


def main() -> int:
    parser = argparse.ArgumentParser(description="Собрать образы дисков AxOS.")
    parser.add_argument("--boot", default="boot.bin")
    parser.add_argument("--kernel", default="kernel.bin")
    parser.add_argument("--axos", default="axos.img")
    parser.add_argument("--fs", default="fs.img")
    parser.add_argument("--calc", default="calc.elf")
    args = parser.parse_args()

    boot_path = Path(args.boot)
    kernel_path = Path(args.kernel)
    axos_path = Path(args.axos)
    fs_path = Path(args.fs)
    calc_path = Path(args.calc)

    ok = create_bootable_image(boot_path, kernel_path, axos_path)
    if not ok:
        return 1

    if not create_fat12_image(fs_path, calc_path):
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
