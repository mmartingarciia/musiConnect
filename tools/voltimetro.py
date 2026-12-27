"""Muestra en vivo el voltaje que mide la placa en modo voltímetro (Ctrl+C para salir).

Necesita el firmware con kVoltmeterEnabled = true y la punta de medición del README.
"""
import array
import os
import select
import subprocess
import sys

RATE = 48000
VREF = 3.3    # alimentación de la placa, que es la referencia del ADC
DIVISOR = 2   # la punta tiene dos resistencias iguales
LIMITE_PIN = 3.6
MUESTRAS = RATE // 5  # cinco lecturas por segundo
TARJETA = "/proc/asound/MusiConnect"  # existe solo mientras la placa está conectada


def a_voltios(muestras):
    promedio = sum(muestras) / len(muestras)
    return (promedio + 32768) / 65536 * VREF * DIVISOR


def buscar_placa():
    salida = subprocess.run(["pactl", "list", "short", "sources"], capture_output=True, text=True, check=True).stdout
    for linea in salida.splitlines():
        nombre = linea.split("\t")[1]
        if nombre.startswith("alsa_input") and "MusiConnect" in nombre:
            return nombre
    sys.exit("No encuentro la placa. Conectá el puerto USB del KL25Z (el que no dice SDA).")


def leer_bloque(entrada):
    """Devuelve un bloque completo, o None si la placa se desconectó."""
    datos = b""
    while len(datos) < MUESTRAS * 2:
        listo, _, _ = select.select([entrada], [], [], 1.0)
        # Sin la placa, el sistema puede pasar a otro micrófono: esos datos no sirven.
        if not listo or not os.path.exists(TARJETA):
            return None
        parte = os.read(entrada.fileno(), MUESTRAS * 2 - len(datos))
        if not parte:
            return None
        datos += parte
    return datos


def main():
    placa = buscar_placa()
    # Con otro volumen la lectura saldría cambiada.
    volumen = subprocess.run(["pactl", "get-source-volume", placa], capture_output=True, text=True).stdout
    if "100%" not in volumen:
        sys.exit("El volumen de entrada de MusiConnect no está en 100%: ponelo en 100% y volvé a probar.")

    grabador = subprocess.Popen(
        ["parecord", f"--device={placa}", "--raw", "--format=s16le", f"--rate={RATE}", "--channels=1",
         "--latency-msec=50"],
        stdout=subprocess.PIPE)
    try:
        while True:
            datos = leer_bloque(grabador.stdout)
            if datos is None:
                print("\r\033[KSe cortó la medición: ¿se desconectó la placa? Volvé a correr el script.")
                break
            voltios = a_voltios(array.array("h", datos))
            aviso = "MÁS DE 3,6 V: no conectar a PTE20" if voltios > LIMITE_PIN else ""
            texto = f"{voltios:5.2f} V".replace(".", ",")
            barra = "█" * round(voltios * 6)
            print(f"\r\033[K{texto}  {barra} {aviso}", end="", flush=True)
    except KeyboardInterrupt:
        print()
    finally:
        grabador.terminate()


if __name__ == "__main__":
    main()
