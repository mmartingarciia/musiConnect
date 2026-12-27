# MusiConnect

Interfaz de audio USB para conectar instrumentos a una computadora, con una **NXP FRDM-KL25Z** como controlador.

**Estado:** fase 1 funcionando: la guitarra pasa por el preamp y el ADC interno, y la computadora la recibe como micrófono USB. Sigue la fase 2, con el PCM1808.

## Cómo funciona

```
Fase 1:  Instrumento → Preamp → ADC interno del KL25Z → USB → Computadora
Fase 2:  Instrumento → Preamp → PCM1808 → KL25Z → USB → Computadora
```

Es solo de entrada: el sonido se escucha por los parlantes o auriculares de la computadora.

- **Fase 1:** prototipo con el ADC que ya trae el KL25Z.
- **Fase 2:** ADC externo, para bajar el ruido. El preamp y la parte USB se reutilizan.

## Decisiones

| Tema | Decisión | Estado |
|---|---|---|
| Controlador | FRDM-KL25Z | Definido |
| Dirección | Solo entrada hacia la computadora | Definido |
| Canales | Mono | Definido |
| Fuentes | Guitarra, bajo, teclado y línea; sin micrófonos | Definido |
| ADC | Interno primero, externo después | Definido |
| Resolución | 16 bits en fase 1, 24 bits en fase 2 | 24 bits definido; 16 propuesto |
| Frecuencia de muestreo | 48 kHz | Propuesto |
| Ganancia | Analógica con potenciómetro, ×1 a ×11 | Definido |
| Software USB | TinyUSB, sin mbed | Definido |
| Versión de audio USB | UAC1 | Definido |
| Compilación | CMake | Definido |
| Soporte de placa | El que trae TinyUSB | Definido |
| Lenguaje | C++ | Definido |
| Fuentes de audio en el código | Interfaz común `AudioSource` | Definido |
| Op-amp | LM358P en fase 1 (ya disponible) | Definido |
| ADC externo | PCM1808 como maestro, con oscilador de 12,288 MHz | Propuesto |

## BOM

Valores simulados, sin medir en un circuito real.

### Fase 1

| Cant. | Componente | Para qué |
|---|---|---|
| 1 | FRDM-KL25Z (ya disponible) | Controlador, ADC y USB |
| 1 | LM358P (ya disponible) | Buffer y ganancia |
| 1 | Jack hembra 6,35 mm mono | Entrada |
| 1 | Resistencia 1 MΩ | Impedancia de entrada |
| 2 | Resistencia 1 kΩ | 1 de protección en la entrada, 1 para el divisor de salida |
| 2 | Diodo 1N4148 | Limitar sobretensiones |
| 1 | Capacitor de película 22 nF | Acople de entrada |
| 2 | Resistencia 10 kΩ | 1 para el punto medio, 1 para la ganancia |
| 1 | Resistencia 18 kΩ | Punto medio |
| 1 | Resistencia 4,7 kΩ | Divisor de salida |
| 1 | Potenciómetro lineal 100 kΩ | Ganancia |
| 2 | Capacitor electrolítico 10 µF | 1 para el punto medio, 1 para la ganancia |
| 1 | Resistencia 10 Ω | Filtro de alimentación |
| 1 | Capacitor electrolítico 100 µF | Filtro de alimentación |
| 1 | Capacitor cerámico 100 nF | Desacople del op-amp |
| 2 | Resistencia 100 kΩ | Punta del voltímetro (solo para el armado) |
| 1 | Capacitor cerámico 100 nF | Punta del voltímetro (solo para el armado) |
| 1 | Capacitor de película o C0G 4,7 nF | Filtro anti-aliasing |
| 1 | Protoboard, cables y cable USB de datos | Armado |

### Fase 2 (se suma)

| Cant. | Componente | Para qué |
|---|---|---|
| 1 | Módulo PCM1808 con MD0, MD1 y FMT accesibles | ADC externo |
| 1 | Oscilador activo de 12,288 MHz, salida de 3,3 V | Reloj del ADC |
| 1 | Capacitor cerámico 100 nF | Desacople del oscilador |
| 1 | Capacitor 1 µF | Acople hacia el ADC, si el módulo no lo trae |

Un cristal suelto de 2 patas **no** reemplaza al oscilador activo.

## Preamp (fase 1, con LM358P)

![Esquemático del preamp](hardware/preamp/esquematico.svg)

Alimentado con los 5 V del USB, filtrados con 10 Ω y 100 µF.

1. **Punto medio:** 18 kΩ a 5 V y 10 kΩ a GND, con 10 µF a GND. Da unos 1,8 V, el centro del rango útil del LM358.
2. **Entrada:** jack → 1 kΩ → 22 nF → op-amp A. En la entrada del op-amp van 1 MΩ al punto medio y los dos diodos, uno a 5 V y otro a GND.
3. **Buffer:** op-amp A con ganancia 1.
4. **Ganancia:** op-amp B no inversor. Potenciómetro de 100 kΩ en la realimentación; 10 kΩ en serie con 10 µF a GND.
5. **Salida:** 1 kΩ → pin del ADC, con 4,7 kΩ y 4,7 nF a GND (corte en unos 41 kHz).

El divisor de salida es obligatorio: el pin del KL25Z tolera como máximo 3,6 V y el LM358 alimentado con 5 V puede superarlos. **Medir la salida con el voltímetro de la placa antes de conectarla a PTE20** (ver [Armado paso a paso](#armado-paso-a-paso)).

La señal de entrada tiene que ser menor a unos 3 Vpp: con salidas de línea profesionales hay que bajar el volumen del equipo.

### Armado paso a paso

**Conectar y desconectar siempre con el USB desenchufado.** No unir la salida del preamp con PTE20 hasta el paso 6.

| Nombre | Componente | Nombre | Componente |
|---|---|---|---|
| R1 | 1 kΩ | C1 | 22 nF |
| R2 | 1 MΩ | C2 | 10 µF electrolítico |
| R3 | 18 kΩ | C3 | 10 µF electrolítico |
| R4 | 10 kΩ | C4 | 4,7 nF |
| R5 | 10 kΩ | C5 | 100 µF electrolítico |
| R6 | 1 kΩ | C6 | 100 nF |
| R7 | 4,7 kΩ | D1, D2 | 1N4148 (la raya es el cátodo) |
| R8 | 10 Ω | RV1 | Potenciómetro 100 kΩ |

En los electrolíticos, la franja marca la pata negativa.

Patas del LM358P, visto de arriba y con la muesca hacia arriba:

```
 salida A  1 ┤ ∪ ├ 8  5VF
entrada −A 2 ┤   ├ 7  salida B
entrada +A 3 ┤   ├ 6  entrada −B
      GND  4 ┤   ├ 5  entrada +B
```

Nombres de los puntos: **5VF** son los 5 V filtrados, **VREF** es el punto medio y **OUT** es la salida.

#### Paso 1: punta del voltímetro

Primero sacar el cable entre PTE30 y PTE20.

```
punta (cable suelto) ── 100 kΩ ──┬── PTE20
                                 ├── 100 kΩ ── GND
                                 └── 100 nF ── GND
```

Divide el voltaje a la mitad: con 5 V en la punta, al pin llegan 2,5 V. **No tocar con la punta nada de más de 5 V.**

Cargar el firmware con `kVoltmeterEnabled` en `true` (en `src/main.cpp`), conectar el puerto USB del KL25Z y correr:

```bash
python3 tools/voltimetro.py
```

El valor se actualiza en vivo. Al desenchufar el USB el script se corta: volver a correrlo después de conectar.

| LED verde | Significa |
|---|---|
| Apagado | No está midiendo: falta correr el script |
| Fijo | La punta está a 3,6 V o menos |
| Parpadea rápido | La punta está a más de 3,6 V: ese punto no puede ir directo a PTE20 |

**Probar la punta antes de seguir:** en GND da 0 V y en el pin 3V3 de la placa da unos 3,3 V. La medición es aproximada, porque toma como referencia los 3,3 V de la placa.

#### Paso 2: alimentación y punto medio

| Componente | Desde | Hasta |
|---|---|---|
| R8 | 5V de la placa | 5VF |
| C5 | 5VF (+) | GND (−) |
| R3 | 5VF | VREF |
| R4 | VREF | GND |
| C2 | VREF (+) | GND (−) |

**Medir:** 5VF, entre 4,5 y 5,2 V. VREF, entre 1,6 y 1,9 V.

#### Paso 3: primer op-amp

| Componente | Desde | Hasta |
|---|---|---|
| LM358 pata 8 | 5VF | |
| LM358 pata 4 | GND | |
| C6 | Pata 8 | Pata 4, lo más cerca posible |
| Cable | Pata 1 | Pata 2 |
| R2 | VREF | Pata 3 |
| D1 | Pata 3 | 5VF (raya) |
| D2 | GND | Pata 3 (raya) |

**Medir:** pata 1, casi lo mismo que VREF. No medir en la pata 3: la punta carga ese punto y da un valor falso.

#### Paso 4: ganancia

| Componente | Desde | Hasta |
|---|---|---|
| Cable | Pata 1 | Pata 5 |
| RV1, pata del medio y una de las puntas | Pata 7 | |
| RV1, la otra punta | Pata 6 | |
| R5 | Pata 6 | C3 (+) |
| C3 | R5 (+) | GND (−) |

**Medir:** pata 7, casi lo mismo que VREF, y no tiene que cambiar al girar el potenciómetro (esperar unos segundos).

#### Paso 5: salida

| Componente | Desde | Hasta |
|---|---|---|
| R6 | Pata 7 | OUT |
| R7 | OUT | GND |
| C4 | OUT | GND |

**Medir:** OUT, entre 1,3 y 1,6 V. Después, sin señal, unir un momento la pata 5 con 5VF **en lugar de** con la pata 1: OUT da el máximo posible y tiene que ser menor a 3,6 V. Volver a dejar la pata 5 con la pata 1.

#### Paso 6: entrada y conexión a la placa

| Componente | Desde | Hasta |
|---|---|---|
| Jack, punta | R1 | |
| Jack, malla | GND | |
| R1 | Jack, punta | C1 |
| C1 | R1 | Pata 3 |

Solo si todas las mediciones dieron bien: sacar la punta del voltímetro (las dos resistencias y el capacitor), poner `kVoltmeterEnabled` en `false`, cargar el firmware y unir **OUT con PTE20**.

### Mediciones en el circuito armado

Hechas con el voltímetro de la placa, que es aproximado.

| Punto | Medido |
|---|---|
| 5VF | 4,6 V |
| OUT al máximo (pata 5 a 5VF) | 2,6 V |

Cambios respecto del esquemático:

- **R3:** 15 kΩ y 3,3 kΩ en serie, en lugar de 18 kΩ.
- **C4:** 10 nF en lugar de 4,7 nF (corte en unos 19 kHz). Con 1 nF se colaban tonos de interferencia de 122 Hz, 159 Hz y sus múltiplos.

Con una guitarra y la ganancia al máximo, los golpes más fuertes llegan a −1,5 dB del máximo digital. Ahí ya está el límite del preamp, así que conviene ajustar el potenciómetro para que los picos queden cerca de −6 dB.

### Simulación

Tensión en el pin del KL25Z con una señal de 1 kHz:

| Caso | Mínimo | Máximo |
|---|---|---|
| Silencio | 1,47 V | 1,47 V |
| 0,2 Vpp, ×11 | 0,56 V | 2,37 V |
| 1 Vpp, ×1 | 1,06 V | 1,88 V |
| 1 Vpp, ×11 (satura) | 0 V | 2,89 V |
| 3 Vpp, ×1 | 0,23 V | 2,70 V |
| Peor caso (USB a 5,25 V, saturado) | 0 V | 3,50 V |

De 40 Hz a 10 kHz la respuesta varía menos de 0,5 dB; a 20 kHz cae 1,3 dB con ganancia ×11.

El modelo del LM358 es simplificado: no incluye ruido, distorsión de cruce ni tolerancias.

- Repetir los cálculos: `python3 hardware/preamp/simular.py`
- Circuito interactivo: abrir [CircuitJS](https://www.falstad.com/circuit/circuitjs.html), *File → Import From Text*, y pegar `hardware/preamp/preamp.circuitjs.txt`. La resistencia de 100 kΩ representa el potenciómetro al máximo.

## Compilar

Requiere `arm-none-eabi-gcc`, `arm-none-eabi-newlib`, CMake, Ninja y Python 3.

```bash
git submodule update --init
```

```bash
python3 lib/tinyusb/tools/get_deps.py kinetis_kl
```

```bash
cmake -S . -B build -G Ninja
```

```bash
cmake --build build
```

El segundo comando baja el SDK de NXP y ocupa unos 1,6 GB. Solo hace falta la primera vez.

El resultado es `build/musiconnect.bin`: se copia a la unidad USB que muestra la placa al conectarla por el puerto de programación.

## Probar el micrófono

Conectar a la computadora el puerto USB del KL25Z (el que no dice SDA). En Linux:

```bash
arecord -D plughw:CARD=MusiConnect -f S16_LE -r 48000 -c 1 -d 5 build/tono.wav
```

```bash
aplay build/tono.wav
```

Se tiene que escuchar un tono continuo de 440 Hz.

### Probar el ADC sin el preamp

Con la placa desconectada, unir **PTE30** con **PTE20** con un cable. La placa genera el tono en PTE30 y lo lee en PTE20, así que la grabación tiene que tener el mismo tono de 440 Hz. Sin el cable no tiene que aparecer.

Antes de conectar el preamp a PTE20, sacar el cable y poner `kDacToneEnabled` en `false` en `src/main.cpp`. Para repetir esta prueba, `kDacToneEnabled` va en `true` y `kVoltmeterEnabled` en `false`.

## Estructura del código

```
AudioSource → buffer circular → USB
```

`AudioSource` es la interfaz común de las tres fuentes: tono de prueba, ADC interno y PCM1808. La parte USB no sabe cuál está en uso.

La fuente empuja las muestras al buffer a su propio ritmo y el USB se lleva lo que haya. El tono usa una interrupción por muestra; el ADC interno usa DMA y junta bloques de 1 ms.

| Archivo | Qué hace |
|---|---|
| `src/audio/audio_format.h` | Tipo de muestra y frecuencia |
| `src/audio/audio_source.h` | Interfaz: `start()` y `stop()` |
| `src/audio/ring_buffer.h` | Buffer circular de 256 muestras |
| `src/audio/sine_oscillator.h` | Genera la senoidal |
| `src/audio/tone_source.*` | Tono de 440 Hz con el timer PIT |
| `src/audio/internal_adc_source.*` | Lee PTE20 con el ADC interno, a 48 kHz |
| `src/audio/dc_blocker.h` | Centra la señal en cero (pasa-altos de unos 3,7 Hz, por software) |
| `tools/voltimetro.py` | Muestra en la terminal el voltaje que mide la placa |
| `src/test/dac_tone.*` | Solo para pruebas: tono de 440 Hz en PTE30 |
| `src/usb/usb_descriptors.cpp` | Presenta la placa como micrófono UAC1 |
| `src/usb/usb_microphone.*` | Pasa las muestras del buffer al USB |
| `src/main.cpp` | Une todo; el LED queda prendido mientras se graba |
| `src/startup.c` | Ejecuta los constructores globales de C++ antes de `main()` |

- **Buffer lleno:** se descartan las muestras nuevas.
- **Buffer vacío:** se envía silencio.

## Datos de diseño

### Fase 1

- **Pin del ADC:** PTE20 (ADC0_DP0). El datasheet solo garantiza la precisión de 16 bits en los pines DP0/DM0.
- **Resolución real:** 13,1 bits típicos (11,4 mínimos) promediando 4 muestras.
- **Velocidad:** hasta 461 mil conversiones por segundo en 16 bits; 48 kHz con promedio de 4 usa 192 mil.
- **Reloj:** 48 MHz / 1000 = 48 kHz exactos. No hace falta oscilador externo.
- **USB:** 16 bits mono son 96 bytes por milisegundo.

### Fase 2

- **El KL25Z no tiene I2S.** La señal del PCM1808 se recibe con el SPI interno en modo esclavo. Máximo: 6 MHz en SPI0 y 12 MHz en SPI1; a 48 kHz se necesitan 3,072 MHz.
- **PCM1808:** 5 V analógicos y 3,3 V digitales; entrada máxima de 3 Vpp con capacitor en serie; 99 dB típicos de rango dinámico.
- **Modo maestro a 256 × 48 kHz:** MD0 y MD1 en alto, definidos antes de encender.
- **USB:** 24 bits mono son 144 bytes por milisegundo.
- **PTD1** es SPI0_SCK y también el LED azul de la placa: no usarlos a la vez.

## Etapas

**Fase 1**
1. ~~Compilar y cargar un blink con la base de software elegida.~~ Hecho.
2. ~~Enviar por USB un tono generado por el KL25Z.~~ Hecho: 440,000 Hz, sin cortes en 18 segundos de grabación en Linux.
3. ~~Leer el ADC interno a 48 kHz y enviarlo por USB.~~ Hecho: tono de prueba por cable, sin cortes en 11 segundos, con el ruido 58 dB por debajo del tono (a la mitad de la escala).
4. ~~Armar el preamp y medir el ruido.~~ Hecho: guitarra sin saturar, con picos en −8 dB y unos 35 dB por encima del ruido.

**Fase 2**

5. Capturar el PCM1808 y verificar que no se corran los bits.
6. Reemplazar el ADC interno y pasar a 24 bits.

## Pendiente

- El identificador USB (1209:0001) es de pruebas: hay que cambiarlo si el proyecto se distribuye.
- Elegir el op-amp de la fase 2 (el TL084CN disponible es candidato, con 9 V o más).
- Confirmar stock del PCM1808 en Argentina antes de la fase 2.

## Referencias

- [PCM1808](https://www.ti.com/lit/gpn/pcm1808)
- [KL25Z](https://www.nxp.com/part/MKL25Z128VLK4)
- [TinyUSB](https://github.com/hathach/tinyusb)
