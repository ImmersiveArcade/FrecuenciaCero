# FRECUENCIA CERO

Videojuego de exploración top-down en C++20 con SDL2. Eres un robot de mantenimiento que despierta en una instalación subterránea abandonada, sin memoria de su origen. Tu herramienta es un emisor de cuatro frecuencias que modifica el entorno.

## Dos versiones

| Ejecutable | Destino | Resolución | FPS por defecto | Arquitectura |
|---|---|---|---|---|
| `FRECUENCIA_CERO.exe` | Windows 10 y 11 | 480x270 escalado | 60 | x64 |
| `FRECUENCIA_CERO_LEGACY.exe` | Windows 7 SP1 | 640x480 | 30 | x86 (32 bits) |

La versión Legacy está pensada para un Intel Atom N455 con Intel GMA 3150 y 2 GB de RAM. Cada versión lleva sus propias dependencias: SDL2 y el runtime de C++ están enlazados estáticamente, así que no hacen falta DLL adicionales.

## Requisitos

- MinGW-w64 con GCC 13 o superior y CMake 3.16 o superior.
- SDL2 2.30 para MinGW, versión de desarrollo (`SDL2-devel-2.30.0-mingw.tar.gz`).
- Para la versión Legacy, el toolchain de 32 bits (`i686-w64-mingw32`) y la misma SDL2 compilada para x86.

## Compilar en Windows (MinGW)

1. Descomprime SDL2 en una carpeta, por ejemplo `C:\SDK\SDL2-2.30.0`.
2. Edita `build_windows.bat` si tu carpeta es otra, y ejecuta:

```bat
build_windows.bat x64       rem FRECUENCIA_CERO.exe
build_windows.bat legacy    rem FRECUENCIA_CERO_LEGACY.exe (requiere MinGW i686 y SDL2 i686)
```

Los ejecutables quedan en `build-x64\` y `build-x86\`. Copia el `.exe` junto con la carpeta `assets`.

## Compilar desde Linux (cruzada)

```bash
SDL2_X64=/ruta/SDL2/x86_64-w64-mingw32 SDL2_X86=/ruta/SDL2/i686-w64-mingw32 ./build_all.sh
```

Genera `dist/x64/` y `dist/x86_legacy/`, cada una con su ejecutable y su carpeta `assets`.

## Compilar en Linux (para pruebas)

```bash
sudo apt install libsdl2-dev cmake
cmake -S . -B build -DFC_STATIC=OFF && cmake --build build
./build/FRECUENCIA_CERO
```

## Pruebas y medición

```bash
g++ -std=c++17 -Isrc tests/logic_test.cpp src/world/World.cpp src/game/Entities.cpp src/save/SaveGame.cpp src/core/Config.cpp -o logic_test && ./logic_test
```

- `tests/game_flow_test.cpp`: progresión de sectores, muerte y reinicio, guardado y carga (requiere SDL2).
- `tests/bench.cpp`: coste por fotograma con renderizado por software. Es una referencia relativa en tu máquina, no una medición en el Atom.
- `tests/snapshot.cpp`: genera capturas BMP para revisión visual.

Define `-DFC_LEGACY` para compilar esas pruebas con la configuración Legacy.

## Controles

| Acción | Teclado y ratón | Mando (Xbox / PlayStation) |
|---|---|---|
| Mover | WASD / flechas | Stick izquierdo / cruceta |
| Correr | Shift | L3 / LS (stick izquierdo pulsado) |
| Apuntar | Ratón | Stick derecho |
| Emitir (AZUL, NARANJA) / pulso (VIOLETA, ROJA) | Clic izquierdo | RT / R2 |
| Elegir frecuencia | 1, 2, 3, 4 o Q / R | LB-RB o L1-R1 |
| Interactuar | E o F | A / X |
| Inventario y fabricación | TAB | Y / triángulo |
| Mapa | M | VIEW / SHARE |
| Pausa | ESC | START / OPTIONS |

Las pistas de la pantalla cambian en tiempo real: al usar el mando se muestran las etiquetas del tipo de mando conectado (A/B/X/Y en Xbox, X/O/T en PlayStation), y al volver al teclado vuelven las teclas.

## Frecuencias

- **AZUL**: revela las estructuras ocultas (pasajes `%`) y los recursos cercanos durante la emisión.
- **NARANJA**: apunta un haz que activa interruptores (`S`) y máquinas (`M`). Aturde a las entidades que alcanza.
- **VIOLETA**: empuja cajas (`O`) un tile en la dirección de apuntado. Si no hay caja, empuja a las entidades cercanas.
- **ROJA**: revela cristales ocultos (`k`), emite un pulso de sonido que atrae a las entidades sensibles al ruido y puede provocar distorsiones impredecibles.

La energía se regenera cuando no emites. El módulo **Estabilizador** reduce el consumo, el **Condensador** aumenta la energía máxima, la **Lente** aumenta el alcance y el **Resonador** alarga la revelación del azul.

## Entidades

- **Eco**: sensible al sonido. Corre o usa frecuencias cerca de él y acudirá al origen del ruido.
- **Sombra**: huye de la luz y acecha en la oscuridad cuando el robot no tiene luz cerca.
- **Vigía**: patrulla con un cono de visión y te detecta si corres dentro de ese cono.

## Sectores

Son 10 sectores, cada uno con su propia disposición, interruptores, recursos, terminales y tipos de entidades:

1. Laboratorio abandonado
2. Complejo industrial
3. Jardines subterráneos
4. Instalación de refrigeración
5. Núcleo central
6. Cámara de presión
7. Red de conductos
8. Archivo de memoria
9. Cámara 3 de enfriamiento
10. Bóveda espejo

Cada sector se resuelve activando todos sus interruptores y máquinas con el emisor naranja. Entonces se abren las compuertas y la salida.

## Personalizar controles

En Configuración → CONTROLES... puedes cambiar la tecla o el botón de cada acción:

- Elige una acción y pulsa la nueva tecla o botón. ESC cancela.
- RESTABLECER VALORES POR DEFECTO vuelve a los controles originales.
- Hay tres perfiles (GUARDAR EN PERFIL y CARGAR PERFIL), para tener distintas configuraciones.

Los cambios se guardan en `controls.ini` junto al ejecutable. Las flechas, el stick izquierdo y el D-pad para moverse, y el clic izquierdo para emitir con ratón, son fijos.

## Guardado

Pulsa ESC y elige **GUARDAR PARTIDA**. La partida se guarda en `saves/slot1.sav`, con el estado de los tiles, el mapa explorado, el inventario, los módulos y el sector actual. Desde la versión 2 del formato, las partidas guardadas con versiones anteriores no se pueden cargar. La ranura se escribe en un archivo temporal y se renombra al final, así que un corte no corrompe la partida anterior.

## Estructura del proyecto

```
CMakeLists.txt
assets/                 recursos (los sprites y sonidos son procedurales)
src/
  core/                 tipos, entrada (teclado, ratón, mando), configuración
  render/               fuente bitmap, primitivas, iluminación, partículas, escena
  audio/                audio procedural: drones por sector, tonos de frecuencia, efectos
  world/                sectores, tiles, colisiones, revelado y mapa explorado
  game/                 lógica del juego, entidades con máquinas de estados
  save/                 guardado y carga
  ui/                   HUD, menús, inventario, mapa, ajustes y créditos
  main.cpp              ventana, bucle con delta time, límite de FPS, VSync
tests/                  pruebas de lógica, de flujo y generador de capturas
```

## Modo Legacy: qué hace

- Resolución interna 640x480 y escala máxima 2x.
- 30 FPS por defecto, configurable en Ajustes.
- Renderizado con Direct3D 9 (compatible con GMA 3150); si falla, cae a software.
- Iluminación calculada a la mitad de resolución y sin capa de color: sólo oscuridad y luces de intensidad.
- Límites de carga: 20 luces como máximo, 4 entidades por sector, 120 partículas y 6 anillos de onda.
- Sin shaders, sin posprocesado y sin texturas: todo se dibuja con primitivas 2D.
- Código en C++17. El código propio no genera instrucciones SSE; las bibliotecas de SDL2 sí usan SSE2, que el Atom soporta.
- Sin APIs de Windows 8 o posteriores en las importaciones (verificado en el binario).

## Estado de verificación (importante)

Lo que sí se comprobó:
- Ambos ejecutables compilan con MinGW-w64 (x64 y i686), con SDL2 2.30 estático.
- Las importaciones son sólo DLLs del sistema y no hay APIs de Windows 8+ en el binario Legacy.
- El código propio no contiene instrucciones SSE, SSE4 ni AVX.
- Pruebas de lógica y de flujo pasan en C++17, en ambas configuraciones.

Lo que NO se comprobó:
- Ejecución real de los `.exe` en Windows 7 ni en Windows 10/11. Wine no arrancó en el entorno de prueba.
- Rendimiento en Intel Atom N455 con GMA 3150. El coste medido en un equipo moderno (unos 4-6 ms por fotograma) no permite estimar el resultado en ese hardware con fiabilidad.
- Compatibilidad de SDL2 2.30 con Windows 7. No está confirmada; si la versión Legacy no arranca, prueba SDL2 2.28.5.

## Limitaciones conocidas

- Controles reasignables: todavía no hay pantalla de reasignación. Los botones están fijos, aunque la configuración del mando incluye zona muerta, sensibilidad, inversión de eje y vibración.
- Varios mandos: se usa el primer mando detectado. La selección de mando activo no está implementada todavía.
- La resolución interna es fija por versión (480x270 moderna, 640x480 Legacy).
- Carga progresiva: los datos de los cinco sectores son pocos KB y viven en memoria. Lo que se libera al cambiar de sector son las entidades, partículas y luces.
- Calibración de sticks: no implementada.
- Una sola ranura de guardado.
- Ver "Estado de verificación": los ejecutables no se han ejecutado en Windows.
