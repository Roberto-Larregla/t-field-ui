<p align="center">
  <img src="docs/img/banner-es.jpg" alt="T-Field UI para Meshtastic: comunicación, mapa y navegación en terreno" width="100%">
</p>

# T-Field UI

[English](README.md) · **Español**

[![Pruebas](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/pruebas-de-t-field-1-0.yml/badge.svg)](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/pruebas-de-t-field-1-0.yml)
[![Firmware](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/firmware-de-t-deck-1-0.yml/badge.svg)](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/firmware-de-t-deck-1-0.yml)

Interfaz de terreno para la **LILYGO T-Deck Plus** con **Meshtastic**: mensajes, mapa con coordenadas UTM, rutas GPX, seguimiento del equipo y SOS. Reemplaza la interfaz de pantalla estándar de Meshtastic y funciona con cualquier otro nodo Meshtastic, la app del teléfono y los repetidores.

La interfaz está en **español e inglés**, con tema **claro, oscuro o automático** (oscuro entre la puesta y la salida del sol).

> **Versión 1.0**, probada en la T-Deck Plus. Descárgala en [Releases](https://github.com/Roberto-Larregla/t-field-ui/releases/latest). Si algo no funciona, avisa en [Issues](https://github.com/Roberto-Larregla/t-field-ui/issues).

![Pantallas de T-Field UI](docs/img/pantallas.png)

## Qué hace

- **Inicio:** fichas de color que son también los accesos (1 Mensajes, 2 Equipo, 3 Mapa, 4 Ajustes, SOS). Hora; el arco del sol de la salida a la puesta (de noche, el de la luna); batería (un rayo si está enchufada) y GPS propios (mientras busca señal, tres puntos que se encienden por turno y, si aún no hay posición, un satélite que cruza el arco); distancia, flecha hacia cada compañero, diferencia de altura, batería y señal (verde, ámbar o roja); últimos chats y respuestas rápidas; la ficha Mapa avisa cuando se está grabando una ruta.
- **Mensajes:** cada chat o canal en una pestaña (se cambia con ← →), conversación a todo el ancho con la distancia de quien escribe (se desliza con el dedo, o con la bola: ↑ ↓ recorren los mensajes anteriores), respuestas rápidas a un toque (el lápiz las edita; mantener una abre el editor en esa), contador de bytes (el límite de Meshtastic) y puntos compartidos que se abren en el mapa. Tocar el nombre de quien escribió abre su ficha (Borrar vuelve al chat). Los días se separan (Hoy, Ayer, el día de la semana, la fecha); junto a la hora de tus mensajes, ✓ cuando salen de la radio y ✓✓ cuando el destinatario confirma (solo en directos: en un canal Meshtastic no confirma quién lo recibió); una falla se dice en palabras: «Sin confirmar» si nadie confirmó, «Error de clave» si el otro equipo no pudo descifrarlo. Borrar los mensajes de un chat (dos pulsaciones; la pestaña queda), de todos, o los mensajes de más de 1, 7 o 30 días.
- **Mapa:** mapa base desde la tarjeta SD o cuadrícula UTM; puntos (P1, P2…), rutas grabadas en GPX (R1, R2…; «Grabar» pide un segundo toque), regla de varios tramos y rastro de cada compañero. Va limpio, sin nombres encima: al tocar un marcador (o recorrerlos con ← →) aparece su ficha con distancia y desnivel, y el botón de **capas** muestra u oculta cada capa (mi equipo, otros nodos de la red, puntos compartidos, mis puntos) y elige cuáles llevan nombre, por capa o, dentro de una, uno por uno. Quien está fuera de la vista aparece en el borde con una flecha.
- **Equipo:** una ficha por compañero con distancia y rumbo (flecha), desnivel, batería y señal (verde, ámbar o roja); «Mi equipo» y toda la red, que se deslizan hacia abajo cuando no caben (con "5–8 de 12"); ficha de cada nodo con sus acciones, pedir posiciones a todos y ruta de señal. Deslizar hacia abajo estando arriba pone la lista al día (en «Mi equipo», además, pide las posiciones); en toda la red van arriba los disponibles (oídos en la última hora) y abajo, en gris, los demás. Una batería de hace más de una hora va en gris y la ficha dice de cuándo es; al pedir la posición de un compañero también se pide su batería si es vieja.
- **SOS:** por el canal y directo a cada miembro, mostrando quién lo recibió. Un SOS que llega de otro equipo deja una franja roja arriba, en todas las pantallas y también bloqueada, hasta verlo (tocarla abre el chat); enciende la pantalla y suena aunque el sonido esté en «nada». Si lo cancelan, la franja queda ámbar.
- **Ajustes:** cuatro modos de un toque (Terreno, Ahorro, Noche y Campamento: brillo, apagado de pantalla, luz del teclado, tema y cada cuánto se envía la posición); mantén apretado un modo para cambiar lo que ajusta, y si cambias algo a mano, el modo queda "personalizado". Abajo, Configuración: pantalla (con la calibración del táctil, como en Meshtastic: se toca la punta de una flecha en cada esquina), GPS (arriba, el estado del GPS: satélites en uso, 2D o 3D, precisión, última lectura, altitud, posición UTM y HDOP/PDOP; cada cuánto se envían la posición y la batería), mensajes (con el sonido y el tono), mapa, canal privado con invitación cifrada, SOS, nodo y hora, y radio, con interruptores para las opciones de sí o no.
- **Modo oscuro:** no encandila de noche y atenúa el mapa base. En la pantalla IPS de la T-Deck no ahorra batería: eso lo hace el brillo.
- **Teclado y bola:** todo se puede usar sin tocar la pantalla. Borrar vuelve atrás; en un cuadro de texto, solo después de tocarlo, apretar la bola sobre él o empezar a escribir (aparece el cursor): ahí borra. Enter, o apretar la bola, pasa a la opción siguiente sin activarla; tocar fuera del cuadro, o mover la bola arriba o abajo, deja de escribir. La bola responde al primer movimiento y un roce de lado al bajar no cambia un valor.
- **Bloqueo de pantalla:** al apagarse, la pantalla vuelve bloqueada. Mantener la bola un segundo (o tocar el candado del inicio) la bloquea, y mantenerla otra vez la desbloquea. La pantalla de bloqueo muestra la hora, la batería, el GPS, la ruta que se graba o el SOS activo, y los chats con mensajes nuevos: quién escribió y qué dijo. Bloqueada, los toques no hacen nada y solo las teclas y la bola despiertan la pantalla, que se vuelve a apagar a los 10 s.

## Instalación

Hay dos caminos: grabar el firmware ya compilado (lo más simple) o compilarlo.

### Firmware listo (recomendado)

Se necesita la T-Deck, un cable USB-C **de datos** (algunos solo cargan) y un computador con Chrome o Edge.

1. **Meshtastic estándar:** en el [Web Flasher de Meshtastic](https://flasher.meshtastic.org) elige la T-Deck y la versión 2.8 más nueva (T-Field UI v1.0 se basa en la 2.8.3), marca «Full Erase and Install» e instala. Así queda preparada la memoria del equipo.
2. **Descarga** el archivo `t-field-ui-v1.0-t-deck.factory.bin` de [la última versión](https://github.com/Roberto-Larregla/t-field-ui/releases/latest).
3. **Modo descarga:** apaga la T-Deck, mantén presionada la **bola**, enciéndela y suelta la bola después de 2 o 3 segundos. La pantalla queda negra.
4. **Graba:** abre [esptool-js](https://espressif.github.io/esptool-js/), pulsa Connect y elige el puerto «USB JTAG/serial». En Flash Address escribe `0x0`, elige el archivo y pulsa Program. No uses Erase.
5. Apaga y vuelve a encender la T-Deck, sin apretar la bola. Aparece el inicio de T-Field UI.

Para pasar a una versión nueva, repite los pasos 2 a 5: los ajustes del equipo se conservan.

### Compilar el firmware

T-Field UI se instala compilando el firmware de Meshtastic con una versión de [`device-ui`](https://github.com/meshtastic/device-ui) (la librería que dibuja la pantalla de Meshtastic) que muestra T-Field UI. En el firmware cambia una sola línea.

#### Qué se necesita

- Una LILYGO **T-Deck Plus**. La T-Deck sin «Plus» también sirve, pero no tiene GPS.
- Un cable USB-C **de datos** (algunos cables solo cargan).
- Un computador con Windows, macOS o Linux, [VS Code](https://code.visualstudio.com) y la extensión [PlatformIO](https://platformio.org/install/ide?install=vscode). Si prefieres la terminal, basta con [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html).
- [Git](https://git-scm.com/downloads).
- Opcional: una tarjeta microSD para mapas base, rutas y puntos.

Si la T-Deck nunca ha tenido Meshtastic, instala primero el firmware estándar con el [Web Flasher de Meshtastic](https://flasher.meshtastic.org) («Full Erase and Install»). Así queda preparada la memoria del equipo.

#### 1. Descargar el firmware de Meshtastic

En una terminal:

```sh
git clone https://github.com/meshtastic/firmware.git
cd firmware
git checkout fe89ac1ddbbe02cdcc4d15a33f1967f5dcd55daa
git submodule update --init
```

T-Field UI se compila con ese commit.

#### 2. Apuntar el firmware a la versión de device-ui con T-Field UI

Abre `platformio.ini` (en la carpeta `firmware`) y busca la sección `[device-ui_base]`. Reemplaza la línea que empieza con `https://github.com/meshtastic/device-ui/archive/` por:

```ini
	https://github.com/Roberto-Larregla/device-ui/archive/bc5efa47995eaaa460a2ee91b3f176d9ad3ab178.zip
```

Deja la tabulación al comienzo de la línea. Nada más cambia en el firmware: la radio, la malla, el GPS y el cifrado siguen siendo los de Meshtastic.

#### 3. Compilar e instalar

1. Abre la carpeta `firmware` en VS Code. La primera vez, PlatformIO descarga lo que necesita; puede tardar.
2. Elige el entorno **`env:t-deck-tft`** (barra de PlatformIO, abajo en la ventana).
3. Pon la T-Deck en modo de descarga: apágala, mantén presionada la **bola**, enciéndela y suelta la bola después de 2 o 3 segundos. La pantalla queda negra.
4. Conecta la T-Deck al computador con el cable USB-C y pulsa **Upload** (la flecha → en la barra de PlatformIO).
5. Al terminar, apaga y vuelve a encender la T-Deck.

Desde la terminal, los pasos 2 y 4 son: `pio run -e t-deck-tft -t upload`

El firmware conserva los ajustes de Meshtastic del equipo (región, canales, nombre). Para volver a la interfaz estándar, instala de nuevo el firmware oficial con el Web Flasher.

Si la compilación se detiene con `IncompatiblePlatform` y `PlatformIO Core v6.2.0-post.1`, es un problema conocido de la segunda pasada de la plataforma ESP32. Ejecuta esto una vez y vuelve a compilar:

```sh
~/.platformio/penv/bin/python -m ensurepip
~/.platformio/penv/bin/python -m pip install "pioarduino==6.2.0"
```

En Windows la carpeta es `%USERPROFILE%\.platformio\penv\Scripts\`.

### Tarjeta microSD (opcional)

Formatea la tarjeta en FAT32 o exFAT. T-Field UI lee los mapas base de `/maps` y crea la carpeta `/tfield` para sus archivos:

```
/maps/<nombre>/<z>/<x>/<y>.png     mapa base: teselas PNG de 256 × 256 px
/maps/<nombre>/<nombre>.pmtiles    o un solo archivo PMTiles (teselas PNG)
/tfield/rutas/                     rutas grabadas (GPX)
/tfield/puntos.gpx                 puntos (GPX)
```

Cada carpeta de `/maps` es un mapa base: el botón de arriba del mapa muestra el actual y permite elegir otro. El mapa abre en un zoom que el mapa base trae; se puede acercar hasta dos niveles más allá del último (sus teselas se ven ampliadas) o alejar hasta dos antes del primero (sus teselas se juntan, reducidas). Sin tarjeta, o fuera de las teselas, el mapa muestra una cuadrícula UTM. Los GPX se abren en QGIS, Google Earth y la mayoría de las apps de GPS.

La tarjeta se busca solo al encender: si la pones con la T-Deck encendida, reiníciala. Sin tarjeta, «Grabar», «Marcar» y «Rutas» aparecen en gris con el aviso «sin tarjeta SD»; los puntos que comparte el equipo se ven igual, pero se pierden al apagar.

Para hacer teselas con tus propios mapas en [QGIS](https://qgis.org): *Caja de herramientas de Procesos › Herramientas ráster › Generar teselas XYZ (Directorio)*, formato PNG, zoom 10 a 17. Copia la carpeta resultante en `/maps`.

### Primera configuración en el equipo

Ajustes es la ficha 4 del inicio (o la tecla `4`).

1. **Ajustes › Pantalla:** idioma, tema y brillo. Los modos de arriba cambian varios ajustes de una vez.
2. **Ajustes › Radio:** la **región LoRa** de tu país (ver la [lista de Meshtastic](https://meshtastic.org/docs/configuration/region-by-country/)) y el **preset**. Todos los equipos del grupo necesitan la misma región y el mismo preset. Aplicar reinicia la radio.
3. **Ajustes › Nodo y hora:** nombre corto (4 caracteres), nombre largo y zona horaria.
4. **Equipo › Toda la red:** abre la ficha de cada compañero y elige **Agregar a equipo**. Desde ahí aparecen en el inicio con distancia y rumbo. Agregar a alguien también crea el **canal privado del equipo** (si aún no existe) y le envía la invitación: la posición exacta viaja solo por ese canal (ver Limitaciones). Si esa persona también te tiene en su equipo, se une sola; si no, toca «Unirse» en el mensaje. La invitación va cifrada de extremo a extremo, así que sale cuando tu T-Deck ya conoce la clave pública de ese nodo (cuando lo ha escuchado anunciarse). En la ficha de cada compañero se ve si ya está en el canal.
5. **Ajustes › Canal privado:** el nombre del canal, cambiar su clave o invitar de nuevo.
6. **Ajustes › SOS:** elige quién recibe tu SOS.

## Limitaciones conocidas

- **Posición y batería (Meshtastic 2.8):** por privacidad, Meshtastic ya no comparte la posición en un canal público como LongFast (como mucho, con ~700 m de error) ni la batería, salvo que se pida. T-Field comparte la batería según el modo (cada 30 min como mínimo: Meshtastic no la envía más seguido en un canal público) y la posición exacta solo por el canal privado del equipo. Los nodos fuera de ese canal no ven tu posición.
- **Sonido:** en Ajustes › Mensajes se elige qué suena (todos los mensajes, solo los directos o nada) y el tono, que se escucha al elegirlo. Suena con el parlante de la T-Deck; el volumen lo fija Meshtastic. Los puntos compartidos no suenan. Un SOS recibido suena siempre, también con «nada».
- **Canal privado y puntos compartidos:** los botones «Unirse» y «Ver en el mapa» funcionan entre equipos con T-Field UI. Las otras apps de Meshtastic reciben los puntos como waypoints estándar.
- **Mensajes directos:** van cifrados de extremo a extremo, así que cada equipo necesita la clave pública del otro, que se aprende cuando el otro se anuncia en la red. Si aparece «Error de clave», uno de los dos no la tiene o guarda una antigua (pasa cuando el otro equipo se reinstaló con borrado total): borra ese nodo de la lista de nodos del equipo que tiene la clave antigua (con la app de Meshtastic) y espera a que vuelva a anunciarse.
- **Sin Bluetooth:** T-Field no usa el Bluetooth ni la app Meshtastic: con el Bluetooth encendido, Meshtastic no le pasa nada a la pantalla. Si la T-Deck arranca con él encendido, T-Field lo apaga y la T-Deck se reinicia.
- **Si se reinicia sola:** Ajustes › Nodo y hora dice por qué fue el último reinicio que nadie pidió (falla del programa, watchdog, caída de voltaje, batería agotada o Meshtastic) y cuándo; si se trabó, también qué estaba haciendo (por ejemplo «desbloqueando», o si acababa de despertar del sueño de Meshtastic).
- **Grabar una ruta** le pide al GPS una posición cada pocos segundos mientras graba, lo que gasta más batería; al detenerla vuelve el intervalo anterior.

## Para desarrolladores

- `include/tfield/`, `src/`: la interfaz (C++17, LVGL 9). No sabe nada de Meshtastic: un adaptador llena sus datos (`set_team`, `add_message`, `set_position`…) y responde a sus ganchos (`on_send_text`, `on_sos`, `on_settings`, `on_save_file`…).
- El adaptador es [`TFieldView`](https://github.com/Roberto-Larregla/device-ui/blob/master/source/graphics/TFT/TFieldView.cpp), en el fork de device-ui. El `library.json` del fork fija el commit de T-Field UI que usa.
- `sim/` y `tests/`: un simulador y pruebas automáticas, con CMake. Corren en cada push ([Pruebas](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/pruebas-de-t-field-1-0.yml)). [Firmware](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/firmware-de-t-deck-1-0.yml) compila el firmware de la T-Deck con el código actual; con una etiqueta `vX.Y` (o al lanzarlo a mano con la versión) publica además la versión en [Releases](https://github.com/Roberto-Larregla/t-field-ui/releases) con su `.factory.bin`. [Simulador web](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/simulador-web-de-t-field-1-0.yml) deja el simulador del navegador en la rama `simulador`.
- Límites pensados para la T-Deck (ESP32-S3, 8 MB de PSRAM): 60 mensajes por chat y 600 en total, rastro de 200 puntos por compañero, 10 teselas del mapa base en memoria. Solo se redibuja lo que cambia.

<details>
<summary>Regenerar las fuentes</summary>

Desde la carpeta `fonts/` (cada archivo `.c` guarda en su encabezado el comando exacto con que se hizo):

```sh
npm i -g lv_font_conv
lv_font_conv --no-compress --bpp 4 --size 12 --font src/AtkinsonHyperlegible-Regular.ttf \
  -r 0x20-0x7E -r 0xA0-0xFF -r 0x2013,0x2014,0x2022,0x2026,0x2039,0x203A,0x2212 \
  --format lvgl --lv-include lvgl.h --lv-font-name tfield_font_12 -o tfield_font_12.c
```

Los pictogramas (`tfield_pictos.c`) salen de Tabler Icons con `pictos.py` (necesita `rsvg-convert` y Pillow):

```sh
npm pack @tabler/icons@3 && tar xzf tabler-icons-*.tgz
python3 pictos.py package/icons/outline > tfield_pictos.c
```

Las curvas de nivel del arranque y de las pantallas vacías (`tfield_topo.c`) son de lugares reales de Chile: `topo.py` las traza desde los recortes de `relieve/` (Terrain Tiles de Mapzen en AWS, sobre todo SRTM en Chile; [atribución](https://github.com/tilezen/joerd/blob/master/docs/attribution.md)). Necesita numpy, scipy, contourpy y Pillow: `python3 topo.py`.

La imagen de pantallas al inicio de este README se arma con las capturas del simulador, desde la raíz del repositorio:

```sh
./build/sim_png /tmp/es es claro && ./build/sim_png /tmp/eso es oscuro
python3 sim/raw2png.py /tmp/es && python3 sim/raw2png.py /tmp/eso
python3 sim/composite.py /tmp/es /tmp/eso docs/img/pantallas.png es
```

(lo mismo con `en` para `docs/img/screens-en.png`). Para poner la pantalla de inicio actual en el aparato de los dos banners (`banner-es.jpg`, `banner-en.jpg`) y en `social-preview.png`, con capturas de tema claro en español e inglés (necesita OpenCV):

```sh
./build/sim_png /tmp/en en claro && python3 sim/raw2png.py /tmp/en
python3 sim/banner.py /tmp/es /tmp/en
```
</details>

## Créditos

- **Autor:** Roberto Larregla.
- Desarrollado con la ayuda de **Claude**.
- [LVGL](https://lvgl.io) (MIT) y [Meshtastic](https://meshtastic.org) (GPL-3.0).
- Fuente [Atkinson Hyperlegible](https://www.brailleinstitute.org/freefont/), del Braille Institute (SIL Open Font License 1.1, ver `fonts/OFL.txt`).
- Pictogramas de [Tabler Icons](https://tabler.io/icons) (MIT).

## Licencia

GPL-3.0, la misma de `meshtastic/device-ui`. Ver [LICENSE](LICENSE).
