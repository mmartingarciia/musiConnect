"""Simulación del preamp con un modelo simplificado del LM358.

El modelo incluye ganancia-ancho de banda, slew rate y límites de salida.
No incluye ruido, distorsión de cruce ni tolerancias.
"""
import math

R_IN, C_IN, R_BIAS = 1e3, 22e-9, 1e6
R_TOP, R_BOT = 18e3, 10e3
R_G, C_G = 10e3, 10e-6
R_S, R_L, C_OUT = 1e3, 4.7e3, 4.7e-9
GBW, SLEW = 0.7e6, 0.3e6
DT = 2e-7


def simular(vpp, freq, r_pot, vcc=5.0, caida=1.5, ciclos=6):
    """Devuelve (tensión mínima, máxima, amplitud de la fundamental en Vpp) en el pin."""
    vbias = vcc * R_BOT / (R_TOP + R_BOT)
    vmax = vcc - caida
    k = 2 * math.pi * GBW
    a = b = vbias
    v_cin, v_cg = -vbias, vbias
    v_out = vbias * R_L / (R_S + R_L)
    n_ciclo = round(1 / freq / DT)
    total, medir = n_ciclo * ciclos, n_ciclo * (ciclos - 1)
    lo, hi, s, c = 1e9, -1e9, 0.0, 0.0
    w = 2 * math.pi / n_ciclo
    for n in range(total):
        vin = vpp / 2 * math.sin(w * n)
        i_in = (vin - v_cin - vbias) / (R_IN + R_BIAS)
        v_cin += i_in / C_IN * DT
        v_mas = min(max(vbias + i_in * R_BIAS, -0.6), vcc + 0.6)
        a += min(max(k * (v_mas - a), -SLEW), SLEW) * DT
        a = min(max(a, 0.0), vmax)
        i_g = (b - v_cg) / (r_pot + R_G)
        v_menos = v_cg + i_g * R_G
        v_cg += i_g / C_G * DT
        b += min(max(k * (a - v_menos), -SLEW), SLEW) * DT
        b = min(max(b, 0.0), vmax)
        v_out += ((b - v_out) / R_S - v_out / R_L) / C_OUT * DT
        if n >= medir:
            lo, hi = min(lo, v_out), max(hi, v_out)
            s += v_out * math.sin(w * n)
            c += v_out * math.cos(w * n)
    return lo, hi, 4 * math.hypot(s, c) / n_ciclo


def fila(nombre, *args, **kw):
    lo, hi, fund = simular(*args, **kw)
    print(f"{nombre:46s} min {lo:5.2f} V  max {hi:5.2f} V  salida {fund:5.2f} Vpp")


if __name__ == "__main__":
    print("Señal de 1 kHz")
    fila("Silencio, x11", 0, 1000, 100e3)
    fila("Guitarra suave 0,2 Vpp, x11", 0.2, 1000, 100e3)
    fila("Guitarra fuerte 1 Vpp, x1", 1.0, 1000, 0.0)
    fila("Guitarra fuerte 1 Vpp, x11 (satura)", 1.0, 1000, 100e3)
    fila("Linea 3 Vpp, x1", 3.0, 1000, 0.0)
    print("Peor caso: 5,25 V y salida del LM358 hasta 1 V del positivo")
    fila("4 Vpp, x11", 4.0, 1000, 100e3, vcc=5.25, caida=1.0)
    print("Respuesta en frecuencia respecto de 1 kHz (0,1 Vpp)")
    for pot, nombre in ((0.0, "x1"), (100e3, "x11")):
        ref = simular(0.1, 1000, pot)[2]
        puntos = [(f, 20 * math.log10(simular(0.1, f, pot)[2] / ref)) for f in (40, 80, 5000, 10000, 20000)]
        print(f"  {nombre:4s}" + "  ".join(f"{f} Hz {db:+.1f} dB" for f, db in puntos))
