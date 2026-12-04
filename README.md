# VI-YTM: emisora YouTube Music para Miami Simulator (PS5)

Payload independiente para PS5 con jailbreak que añade a la rueda de radio de Miami Simulator (`PPSA38500`) una emisora
**YT Music** que reproduce una playlist pública de YouTube Music. La propia PS5 resuelve, descarga y decodifica el
audio; no hace falta ordenador ni NAS para escuchar. La playlist y los controles se manejan desde una web que sirve la
consola.

Convive con another payload: no toca su configuración, sus presets (Media incluido) ni la memoria que usa.

## Requisitos

- PS5 con jailbreak, cargador de payloads en el puerto 9021 (elfldr) y kstuff. Probado en firmware 10.01.
- Miami Simulator `PPSA38500`, el mismo build del juego que VI-Patch 1.9.2 (base del ejecutable `0x400000`).
- Conexión a Internet en la PS5.

## Instalación y arranque

1. Compila (ver abajo) o usa `build/vi-ytm.elf`.
2. Envía `vi-ytm.elf` al cargador (puerto 9021), con PS5Upload o con
   `nc 192.168.1.50 9021 < build/vi-ytm.elf`. Se puede enviar antes o después de abrir el juego.
3. Al arrancar, la PS5 muestra una notificación con la dirección de configuración, y la primera vez el payload crea
   en la pantalla de inicio la app **Radio YT Music** (`VYTM00001`, como las de Payload Manager o Kraken Mount).
   Esa app abre el navegador de la consola en `http://127.0.0.1:9201/app`: un código QR y la dirección para configurar
   la radio desde el móvil o el ordenador (misma red Wi-Fi), o un botón para hacerlo en la propia consola.
   Abre `http://<IP-de-la-PS5>:9201/` (sin `/app`: la interfaz completa, sin QR) y elige qué suena:
   - **Con tu cuenta**: pulsa **Iniciar sesión con YouTube**, introduce el código que aparece en
     `google.com/device` desde el móvil y elige una de tus playlists (también privadas, «Música que me gusta» y mixes).
   - **Sin cuenta**: pega el enlace de una playlist pública o de una canción y pulsa **Cargar playlist**.

   La URL, el nombre, el volumen y la posición en la playlist se guardan en `/data/vi-ytm/settings.json` y se
   recuperan en el siguiente arranque.
4. En un vehículo, abre la rueda de radio: la emisora es la última de la rueda, con el nombre de la playlist elegida («YT Music»
   con una canción suelta), con el icono de YT Music y la etiqueta
   como la de las emisoras del juego: el nombre, el tema, el artista y, abajo, «L2 Cambiar canción R2».

Volver a enviar el payload **lo actualiza**: la copia nueva pide a la anterior que salga y ocupa su sitio. Nunca hay
dos copias, la emisora no se duplica y no hace falta reiniciar el juego.

## Uso

### Cuenta de YouTube

- Inicio de sesión por código de TV (el método de la app de YouTube para televisores; `vendor/yt/yt/auth.cpp`, de
  youtube-tv). No hacen falta cookies. La sesión (solo el token de renovación) queda en `/data/vi-ytm/auth.json` y se
  renueva sola.
- **Cerrar sesión** borra la sesión solo de la consola. No se revoca en Google a propósito: el permiso es el de
  «YouTube para TV» y revocarlo podría cerrar también YouTube en tus televisores.
- La web no muestra nunca el token; cualquiera en tu red local puede, eso sí, ver tus playlists y elegir qué suena.

- Web (`:9201`): cuenta y playlists, **buscar canciones** (la elegida suena al momento y luego sigue la playlist), cargar playlist o canción por enlace, anterior/siguiente, pausa, reproducir, detener, volumen (0–200 %; con
  100 % se oye al nivel de las demás emisoras, por encima puede saturar) y elegir un tema de la cola.
- Rueda de radio abierta sobre YT Music: **R2** = siguiente, **L2** = anterior. El título se actualiza sin cerrar la
  rueda.
- En marcha: **L3 + cruceta derecha/izquierda** = siguiente/anterior.
- Al cambiar a otra emisora, YT Music queda en espera y sigue donde estaba al volver.

## Cómo funciona

- `src/main.cpp`: servicio, web, cola, configuración y controles (UDP local 9112; el puerto 9118 es el candado de
  instancia única).
- `src/account.cpp`: sesión y páginas de la cuenta con el cliente TVHTML5 (biblioteca de YouTube Music
  `FEmusic_liked_playlists` + `FEplaylist_aggregation`, playlists `VL<id>` paginadas de 15 en 15, mixes por `/next`).
- `src/source.cpp` y `vendor/yt`: cliente InnerTube. La playlist se lee con el cliente WEB y el audio se obtiene del
  primero que funcione entre ANDROID_VR, VISIONOS, TVHTML5 y WEB (hoy responde VISIONOS, itag 251 Opus). Descarga por
  bloques de 256 KB y precarga del siguiente tema.
- `src/decode.cpp`: FFmpeg → PCM estéreo de 16 bits a 48 kHz.
- `src/radio_game.c` + `vendor/vipatch`: integración con el juego, adaptada de
  [VI-Patch](https://github.com/ZiZc3/VI-Patch) (solo el grupo «Custom radio»):
  - un bloque de memoria propio en el juego (`0xE800000`, 256 KB) creado desde el hilo del mando;
  - desbloqueo de la emisora oculta `0xFD094486` en la rueda;
  - la cueva `ri.c` en el reproductor de ondas del juego, que lee nuestro buffer circular (65536 frames);
  - nombre: hook en la búsqueda de textos (`0x1F6B340` → `0xE803400`) que captura el objeto de texto real de la
    emisora; su puntero de texto se redirige a «YT Music~n~<tema>~n~<artista>~n~<L2 Cambiar canción R2>» (artista = canal de
    la playlist sin « - Topic»);
  - texto en vivo (*live label*): con la rueda abierta, salto de un instante a la emisora vecina y vuelta, para que la
    rueda reconstruya la etiqueta;
  - icono: textura de 128×128 creada por un hilo dentro del juego (`assets/ytmusic-icon.rgba`, generado por
    `tools/make_icon.py`).

### Memoria y convivencia con another payload

another payload reserva `0xE7C5500–0xE7C8000` (datos compartidos de la generación de fotogramas) y la cueva de código
`0x8F6A000–0x8F6C000`. VI-Patch original usaba ambas zonas, así que este payload mueve:

| Qué | VI-Patch | VI-YTM |
|---|---|---|
| Estado del cargador del bloque propio | `0xE7C5500` | `0xE7C54E8` |
| Estado de la radio, texto, etiquetas e icono | `0xE7C6CC0–0xE7C6F60` | `0xE804CC0–0xE804F60` |
| Resultado de la captura del nombre | `0xE7C7180` | `0xE805180` |
| Hook del icono | `0x8F6AE70` | `0x8F69800` |

Las cuevas se han reubicado con `vendor/vipatch/relocate_cave.py`, que valida cada desplazamiento con capstone; las
zonas están documentadas en `vendor/vipatch/caves.map`.

## Diagnóstico

- `GET /api/status`: estado del reproductor y bloque `game` con `attached`, `own`, `rc_state` (2 = emisora lista),
  `inject`, `name_hook` y las posiciones del buffer `w` y `r`. Si `r` avanza, el juego está leyendo nuestro audio;
  `under` cuenta las lecturas con el buffer vacío.
- `/data/vi-ytm/payload.log`: integración con el juego (se reescribe en cada arranque).
- `/data/vi-ytm/radio.log`: playlist, YouTube y descargas.

## Limitaciones conocidas

- Sin cuenta, solo playlists o canciones públicas u ocultas. Si YouTube cambia sus clientes, la obtención del audio
  puede dejar de funcionar hasta adaptar `vendor/yt`.
- Se cargan como mucho ~1500 canciones por playlist con cuenta (1000 sin ella); empieza a sonar con la primera página.
- Los mixes de artistas de YouTube Music (p. ej. «Flow Pesado») no se pueden cargar; los mixes de una canción traen una
  tanda de unas 13 canciones.
- Tras actualizar o reiniciar el payload se conserva el tema, pero no el punto dentro de la canción.
- Las direcciones son las de este build del juego; con otra versión del juego el payload no aplica nada y lo dice en
  el registro.
- La etiqueta es texto del juego con el tamaño de letra del nombre: el tema y el artista salen al mismo tamaño que
  «YT Music», no más pequeños como en las emisoras originales.
- El refresco en vivo del texto («hop») escribe en la cola de eventos del juego sin su bloqueo; con cambios seguidos
  llegó a cruzar emisoras y a colgar el juego. Ahora va con frenos: espera 0,8 s sin cambios de texto, como mucho un
  salto cada 2 s, solo con la rueda quieta; con la rueda abierta la canción nueva empieza tras el salto (su silencio cae
  entre canciones), y al primer fallo se apaga para esa partida (el título nuevo aparece entonces al reabrir la rueda). Se puede
  desactivar con `live_label=0` en `/data/vi-ytm/radio/radio.txt`.
- Diseño de la web y de la página del QR: fondo de palmeras al atardecer (`assets/bg.jpg`, incrustado con
  `tools/make_bg.py` en `src/bg_jpg.h` y servido en `/bg.jpg`) con paneles de cristal en la paleta de Miami Simulator.
- Idiomas: la web, las notificaciones, los mensajes y la pista de la rueda siguen el idioma de la consola
  (español de España o Latinoamérica = español; cualquier otro = inglés).

## Compilación

```bash
PS5_PAYLOAD_SDK="$PWD/../sdk/toolchain/ps5-payload-sdk" \
RADIO_PORTS="$PWD/../radio-deps/pacbrew" \
bash tools/build.sh
```

- `tools/namehook.sh`: regenera `src/namehook.h` a partir de `src/namehook.s`.
- `tools/make_icon.py` + `vendor/vipatch/mk_icon_h.py`: regeneran el icono.
- `tools/test-host.sh`: pruebas en el Mac (decodificación WAV/AAC/Opus, cancelación, audio no válido y validación de
  URL).

Licencia GPL-3.0 (incluye código adaptado de VI-Patch).
