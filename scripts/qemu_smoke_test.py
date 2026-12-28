#!/usr/bin/env python3
"""Boots the real ESP32-C3 firmware in Espressif's QEMU and talks to its serial console.

    pio run -e pet_qemu
    python scripts/qemu_smoke_test.py path/to/qemu-system-riscv32

QEMU has no display or accelerometer, so this checks that the firmware boots, copes with both
being absent, runs its main loop and obeys the console. It says nothing about real hardware.
"""
import os
import pathlib
import queue
import subprocess
import sys
import threading
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
BUILD = ROOT / ".pio/build/pet_qemu"


def flash_image():
    """Lays out the bootloader, partition table, boot selector and app like esptool would."""
    core = pathlib.Path(os.environ.get("PLATFORMIO_CORE_DIR", pathlib.Path.home() / ".platformio"))
    boot_app0 = core / "packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
    image = bytearray(b"\xff" * (4 * 1024 * 1024))
    parts = [(0x0, BUILD / "bootloader.bin"), (0x8000, BUILD / "partitions.bin"),
             (0xE000, boot_app0), (0x10000, BUILD / "firmware.bin")]
    for offset, path in parts:
        data = path.read_bytes()
        image[offset:offset + len(data)] = data
    out = BUILD / "qemu_flash.bin"
    out.write_bytes(image)
    return out


def main():
    qemu = sys.argv[1] if len(sys.argv) > 1 else "qemu-system-riscv32"
    cmd = [qemu, "-machine", "esp32c3", "-nographic", "-no-reboot", "-monitor", "none", "-serial", "stdio",
           "-drive", f"file={flash_image()},if=mtd,format=raw"]
    p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    chunks, log = queue.Queue(), []
    threading.Thread(target=lambda: [chunks.put(b) for b in iter(lambda: p.stdout.read(1), b"")], daemon=True).start()

    def expect(text, seconds=40):
        """Waits for text to appear after everything that was matched before."""
        seen, end = "", time.time() + seconds
        while time.time() < end:
            try:
                c = chunks.get(timeout=0.5).decode("utf-8", "replace")
            except queue.Empty:
                continue
            seen += c
            log.append(c)
            if text in seen:
                print(f"[ ok ] {text}")
                return
        print("".join(log))
        p.kill()
        sys.exit(f"[FAIL] never saw: {text}")

    def send(line):
        p.stdin.write((line + "\n").encode())
        p.stdin.flush()

    try:
        expect("no display at 0x3C")
        expect("no LIS3DH at 0x18 or 0x19")
        send("status")
        expect("personality sunny, mood idle")
        expect("sensor missing")
        expect("wake test: light sleep not passed")
        send("waketest")
        expect("wake test: needs a working LIS3DH")
        send("event shake")
        expect("shake -> dizzy")
        send("be grumpy")
        send("event tap")  # lower priority than the shake, so nothing happens yet
        time.sleep(5)
        send("event tap")
        expect("tap -> angry")
        send("face happy")
        time.sleep(0.5)
        send("status")
        expect("personality grumpy, mood reacting, face happy")
        send("sleep")
        expect("mood: asleep")
        expect("power: dimmed")
        send("event tap")
        expect("tap -> sleepy")  # grumpy wakes up slowly
        text = "".join(log)
        for bad in ("[E]", "Guru Meditation", "abort()", "rst:0xc", "Stack smashing"):
            if bad in text:
                sys.exit(f"[FAIL] firmware reported: {bad}")
        print("\nQEMU smoke test passed")
    finally:
        p.kill()
        (BUILD / "qemu.log").write_text("".join(log))


if __name__ == "__main__":
    main()
