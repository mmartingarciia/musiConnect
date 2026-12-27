# MusiConnect

Interfaz de audio USB para guitarra, bajo o teclado, hecha con una placa **FRDM-KL25Z**. La computadora la reconoce como un micrófono, sin drivers. Probada en Linux.

```
Instrumento → Preamp → KL25Z → USB → Computadora
```

## 1. Instalar

Arch / CachyOS:

```bash
sudo pacman -S --needed git python cmake ninja arm-none-eabi-gcc arm-none-eabi-newlib
```

Debian / Ubuntu:

```bash
sudo apt install git python3 cmake ninja-build gcc-arm-none-eabi libnewlib-arm-none-eabi
```

Después, desde la carpeta del proyecto, bajar las dependencias. Se hace una sola vez y ocupa unos 1,6 GB:

```bash
git submodule update --init
```

```bash
python3 lib/tinyusb/tools/get_deps.py kinetis_kl
```

## 2. Compilar y cargar la placa

```bash
cmake -S . -B build -G Ninja
```

```bash
cmake --build build
```

1. Conectar el USB al puerto **SDA** de la placa. Aparece una unidad `FRDM-KL25Z`.
2. Copiar ahí `build/musiconnect.bin` y esperar a que termine.
3. Pasar el USB al **otro puerto** (KL25Z). La computadora muestra una entrada de audio llamada **MusiConnect**.

El LED verde queda prendido mientras algún programa usa la entrada.

## 3. Armar el preamp

### Componentes

| Nombre | Componente |
|---|---|
| U1 | LM358P |
| J1 | Jack hembra 6,35 mm mono |
| RV1 | Potenciómetro 100 kΩ |
| R1, R6 | 1 kΩ |
| R2 | 1 MΩ |
| R3 | 18 kΩ (o 15 kΩ y 3,3 kΩ en serie) |
| R4, R5 | 10 kΩ |
| R7 | 4,7 kΩ |
| R8 | 10 Ω |
| C1 | 22 nF (223) |
| C2, C3 | 10 µF electrolítico |
| C4 | 4,7 nF (472) |
| C5 | 100 µF electrolítico |
| C6 | 100 nF (104) |
| D1, D2 | 1N4148 |

Además: protoboard, cables cortos y un cable USB de datos.

### Esquemático

![Esquemático del preamp](hardware/preamp/esquematico.svg)

C4 es de 4,7 nF según los cálculos. En el prototipo se usó uno de 10 nF (103) y funciona bien: filtra más y baja un poco los agudos (1 dB a 10 kHz).

Patas del LM358P, visto de arriba y con la muesca hacia arriba:

```
 salida A  1 ┤ ∪ ├ 8  5VF
entrada −A 2 ┤   ├ 7  salida B
entrada +A 3 ┤   ├ 6  entrada −B
      GND  4 ┤   ├ 5  entrada +B
```

### Conexiones

**Conectar todo con el USB desenchufado.** 5VF, VREF y OUT son nombres de puntos del circuito.

| Parte | Componente | Desde | Hasta |
|---|---|---|---|
| Alimentación | Cable | GND de la placa | Línea de GND |
| | R8 | P5V_USB de la placa | 5VF |
| | C5 | 5VF (+) | GND (−) |
| Punto medio | R3 | 5VF | VREF |
| | R4 | VREF | GND |
| | C2 | VREF (+) | GND (−) |
| LM358P | Cable | Pata 8 | 5VF |
| | Cable | Pata 4 | GND |
| | C6 | Pata 8 | Pata 4 |
| Entrada | Cable | Malla del jack | GND |
| | R1 | Punta del jack | C1 |
| | C1 | R1 | Pata 3 |
| | R2 | VREF | Pata 3 |
| | D1 | Pata 3 | 5VF (raya) |
| | D2 | GND | Pata 3 (raya) |
| | Cable | Pata 1 | Pata 2 |
| Ganancia | Cable | Pata 1 | Pata 5 |
| | RV1 | Pata 7 (pata del medio y una punta) | Pata 6 (la otra punta) |
| | R5 | Pata 6 | C3 (+) |
| | C3 | R5 | GND (−) |
| Salida | R6 | Pata 7 | OUT |
| | R7 | OUT | GND |
| | C4 | OUT | GND |

- En los electrolíticos, la franja marca el negativo. En los diodos, la raya es el cátodo.
- C6 va lo más cerca posible de las patas 8 y 4. Los cables cortos reducen el ruido.
- Las líneas de la protoboard pueden venir cortadas a la mitad: unir los tramos de GND.

### Placa impresa (opcional)

De 7 × 4,6 cm, en una sola capa y sin puentes. Reemplaza a la protoboard: es el mismo circuito, con R3 repartida en dos resistencias en serie (R3 de 15 kΩ y R9 de 3,3 kΩ).

- [Dibujo para planchar](hardware/preamp/pcb/preamp_planchar.pdf)
- [Guía de montaje](hardware/preamp/pcb/preamp_montaje.pdf)
- Archivos de KiCad en `hardware/preamp/pcb/`

1. Imprimir el dibujo en **láser, al 100 %** y sin espejar. La línea de control tiene que medir 100 mm.
2. Apoyar el lado impreso contra el cobre limpio y planchar. En el cobre, las letras tienen que leerse al derecho.
3. Retocar con marcador indeleble lo que falte, atacar la placa y limpiar el tóner.
4. Agujerear con 0,8 mm, 1 mm para J1, J2, J3 y R8, y 3 mm en las esquinas.
5. Soldar del lado del cobre, según la guía de montaje: primero resistencias y diodos, después el zócalo y al final los capacitores.
6. Unir J2 al KL25Z: 5V a P5V_USB y GND a GND. **SAL queda suelto hasta medir.**

En esta placa OUT es el agujero SAL. En lugar de la prueba con la pata 5, alcanza con comprobar que OUT mida cerca del 82 % de lo que mide la pata 7: eso confirma que R6 y R7 están bien.

### Medir antes de conectar a la placa

**PTE20 soporta como máximo 3,6 V.** Con OUT todavía suelto, enchufar el USB y medir respecto de GND, sin nada en el jack:

| Punto | Esperado |
|---|---|
| 5VF | 4,5 a 5,2 V |
| VREF | 1,6 a 1,9 V |
| Patas 1 y 7 | Casi igual a VREF |
| OUT | 1,3 a 1,6 V |
| OUT, con la pata 5 unida a 5VF en lugar de a la pata 1 | Menos de 3,6 V |

Si 5VF da mucho menos de 4,5 V o algo calienta, desenchufar y revisar los diodos y los electrolíticos.

Si todo da bien, desenchufar, volver a unir la pata 5 con la pata 1 y conectar **OUT con PTE20**.

<details>
<summary><b>Sin multímetro: medir con la placa</b></summary>

1. Con el USB desenchufado, armar esta punta de prueba:

   ```
   cable suelto ── 100 kΩ ──┬── PTE20
                            ├── 100 kΩ ── GND
                            └── 100 nF ── GND
   ```

2. En `src/main.cpp` poner `kVoltmeterEnabled` en `true`, compilar y cargar la placa.
3. Con el USB en el puerto KL25Z, correr:

   ```bash
   python3 tools/voltimetro.py
   ```

4. Comprobar la punta: en GND da hasta 0,2 V y en P3V3 unos 3,3 V. Si da cerca de 6 V, la resistencia a GND no hace contacto: no seguir.
5. Tocar cada punto de la tabla con el cable suelto. El LED parpadea si hay más de 3,6 V, algo normal en 5VF.
6. Al terminar, sacar la punta, volver `kVoltmeterEnabled` a `false`, compilar y cargar de nuevo.

</details>

## 4. Usar

1. Enchufar el instrumento y elegir **MusiConnect** como entrada en el programa de grabación.
2. Ajustar el potenciómetro para que los golpes más fuertes queden cerca de −6 dB.
