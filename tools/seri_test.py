import argparse
import math
import sys
import threading
import time

import serial


def checksum_ekle(govde):
    cs = 0
    for c in govde:
        cs ^= ord(c)
    return f"${govde}*{cs:02X}\n"


def dinle(port, durdur):
    tampon = b""
    while not durdur.is_set():
        veri = port.read(64)
        if not veri:
            continue
        tampon += veri
        while b"\n" in tampon:
            satir, tampon = tampon.split(b"\n", 1)
            metin = satir.decode(errors="replace").strip()
            if metin:
                print(f"< {metin}")


def demo(port, sure, genlik, frekans):
    baslangic = time.time()
    print(f"Demo: {sure} s boyunca 30 Hz ile sanal hedef hatasi gonderiliyor")
    while time.time() - baslangic < sure:
        t = time.time() - baslangic
        ex = int(genlik * math.sin(2 * math.pi * frekans * t))
        ey = int(genlik * 0.5 * math.cos(2 * math.pi * frekans * t))
        port.write(checksum_ekle(f"HEDEF,{ex},{ey}").encode())
        time.sleep(1 / 30)
    port.write(b"$KAYIP\n")
    print("Demo bitti, $KAYIP gonderildi. Sistem 3 s sonra eve donecek.")


def main():
    ayrac = argparse.ArgumentParser(description="Aeruby STM32 seri port test araci")
    ayrac.add_argument("port", help="Seri port, ornek: COM5 veya /dev/ttyUSB0")
    ayrac.add_argument("--baud", type=int, default=115200)
    ayrac.add_argument("--demo", type=float, metavar="SANIYE",
                       help="Belirtilen sure boyunca sanal hedef hatasi gonder")
    ayrac.add_argument("--genlik", type=int, default=200, help="Demo hata genligi (piksel)")
    ayrac.add_argument("--frekans", type=float, default=0.2, help="Demo frekansi (Hz)")
    arg = ayrac.parse_args()

    port = serial.serial_for_url(arg.port, baudrate=arg.baud, timeout=0.1)
    durdur = threading.Event()
    dinleyici = threading.Thread(target=dinle, args=(port, durdur), daemon=True)
    dinleyici.start()

    try:
        if arg.demo:
            demo(port, arg.demo, arg.genlik, arg.frekans)
            time.sleep(0.5)
            return

        print("Komut yaz ve Enter'a bas (ornek: $EV, $ODAK,5500, $RESET_OK). Cikis: Ctrl+C")
        for satir in sys.stdin:
            satir = satir.strip()
            if not satir:
                continue
            if not satir.startswith("$"):
                satir = "$" + satir
            port.write((satir + "\n").encode())
    except KeyboardInterrupt:
        pass
    finally:
        port.write(b"$DUR\n")
        durdur.set()
        dinleyici.join(timeout=1)
        port.close()


if __name__ == "__main__":
    main()
