# VI-YTM · Radio de YouTube Music para Miami Simulator (PS5)

**[English version](README.en.md)**

Payload para PS5 con jailbreak que añade a la rueda de radio de **Miami Simulator** una emisora más que reproduce
**YouTube Music**: tus playlists, «Música que me gusta», playlists públicas o canciones que buscas. La propia PS5
busca, descarga y decodifica el audio; no hace falta tener un ordenador encendido. Todo se controla desde una página
web que sirve la consola, desde el móvil, el ordenador o el navegador de la propia PS5.

<p align="center">
  <img src="docs/images/web-es.jpg" width="62%" alt="Página de configuración">
  <img src="docs/images/web-phone-es.jpg" width="22%" alt="Página de configuración en el móvil">
</p>

> [!IMPORTANT]
> **Aviso: proyecto personal hecho con IA.** Este payload se ha desarrollado con ayuda de inteligencia artificial
> (Claude, de Anthropic) a partir del parche **Custom radio** de [VI-Patch](https://github.com/ZiZc3/VI-Patch).
> Es un proyecto personal: lo comparto tal cual, **sin garantías** y **sin compromiso de seguir actualizándolo**.
> Si una actualización del juego, del firmware o de YouTube lo rompe, puede que no haya arreglo. Úsalo bajo tu
> propia responsabilidad.

## Qué hace

- **Emisora propia en la rueda de radio**, la última, con icono de YouTube Music y con el nombre de la playlist que
  suena. Debajo aparecen el tema, el artista y la pista «L2 Cambiar canción R2».
- **Tu cuenta de YouTube**: inicio de sesión con código de TV (sin cookies ni contraseñas). Ves tus playlists, también
  las privadas, «Música que me gusta» y mixes.
- **Buscar canciones**: la que eliges suena al momento y después la radio sigue con tu playlist.
- **Sin cuenta**: pega el enlace de una playlist pública u oculta, o de una canción.
- **Controles**: anterior, siguiente, pausa, volumen (0–200 %) y elegir un tema de la cola, desde la web.
  - En el juego, con la rueda abierta sobre la emisora: **R2** pasa a la siguiente y **L2** vuelve a la anterior.
  - Conduciendo: **L3 + cruceta derecha/izquierda**.
- **Título en vivo**: el texto de la rueda se actualiza sin cerrarla.
- **App en la pantalla de inicio** («Radio YT Music»): abre el navegador de la consola con un código QR y la dirección
  para configurar la radio desde el móvil.
- **Idioma de la consola**: la web, las notificaciones y los textos salen en español o en inglés.
- **Convive con [another payload](another payload project)** sin tocar su configuración ni su memoria.

<p align="center"><img src="docs/images/app-qr-es.jpg" width="70%" alt="Página de la app en la PS5, con código QR"></p>

## Requisitos

| | |
|---|---|
| **Consola** | PS5 con jailbreak, un cargador de payloads ELF en el puerto **9021** (elfldr) y **kstuff**. Probado en firmware **10.01**. |
| **Juego** | **Miami Simulator `PPSA38500`**, el mismo build que usa **VI-Patch 1.9.2**. Con otra versión del juego el payload no toca nada y lo indica en el registro. |
| **Red** | La PS5 con Internet. Para configurarla desde el móvil o el ordenador, que estén en la misma red que la consola. |
| **Cuenta** | Opcional. Sin cuenta funcionan las playlists públicas, las ocultas, las canciones por enlace y la búsqueda. |

**No hace falta VI-Patch.** VI-YTM ya trae la parte de radio que necesita. Si también usas VI-Patch, no actives su
grupo «Custom radio» a la vez: los dos usan la misma emisora oculta del juego.

## Instalación

1. Descarga `vi-ytm.elf` de la última [release](../../releases/latest).
2. Envíalo al cargador de payloads (puerto 9021) con PS5Upload, Payload Manager o desde un ordenador:
   ```bash
   nc <IP-de-la-PS5> 9021 < vi-ytm.elf
   ```
   Se puede enviar antes o después de abrir el juego. Para que arranque solo, guárdalo en tu gestor de payloads con
   carga automática.
3. La PS5 muestra una notificación con la dirección de configuración: `http://<IP-de-la-PS5>:9201`. La primera vez
   también aparece la app **Radio YT Music** en la pantalla de inicio.
4. Abre esa dirección y elige qué suena:
   - **Con tu cuenta**: pulsa **Conectar con YouTube**, abre en el móvil la dirección que aparece, escribe el código
     y elige una playlist.
   - **Buscar**: escribe una canción o un artista y tócala.
   - **Pegar enlace**: una playlist o canción de YouTube o YouTube Music.
5. En el juego, sube a un vehículo y abre la rueda de radio: la emisora es la última.

**Para actualizar**, envía el payload nuevo: la copia nueva cierra la anterior y ocupa su sitio. No se duplica la
emisora ni hace falta reiniciar el juego. Aun así, guarda la partida antes, por si acaso.

## Uso y privacidad

- La sesión de YouTube se guarda solo en la consola (`/data/vi-ytm/auth.json`, únicamente el token de renovación) y
  se renueva sola. **Cerrar sesión** la borra de la consola. No se revoca en Google a propósito: el permiso es el de
  «YouTube para TV» y revocarlo también cerraría YouTube en tus televisores.
- La web no muestra nunca el token. Cualquiera en tu red local puede abrir la página, ver tus playlists y elegir qué
  suena. No abras el puerto 9201 a Internet.
- La playlist, su nombre, el volumen y el tema actual se guardan en `/data/vi-ytm/settings.json` y se recuperan al
  volver a arrancar.
- Para desactivar el título en vivo de la rueda, crea `/data/vi-ytm/radio/radio.txt` con la línea `live_label=0`.

## Limitaciones conocidas

- Si YouTube cambia sus clientes o sus respuestas, la búsqueda o la descarga del audio pueden dejar de funcionar
  hasta adaptar el código.
- Solo funciona con el build del juego indicado; las direcciones de memoria son las de esa versión.
- Se cargan como mucho unas 1500 canciones por playlist con cuenta (1000 sin ella). Empieza a sonar con la primera
  página.
- Los mixes de artista de YouTube Music no se pueden cargar. Los mixes de una canción traen unas 13 canciones.
- Al actualizar o reiniciar el payload se conserva el tema, pero no el punto dentro de la canción.
- El tema y el artista salen en la rueda con el mismo tamaño de letra que el nombre de la emisora.
- **Título en vivo**: para refrescarlo, la radio salta un instante a la emisora vecina y vuelve. Con la rueda abierta,
  la canción nueva empieza tras ese salto, menos de un segundo después. Si algo falla, se desactiva solo para esa
  partida y el título nuevo aparece al reabrir la rueda.
- Los vídeos en directo y los de más de 20 minutos no salen en la búsqueda.

## Compilar desde el código

Probado en macOS (Apple Silicon) con Homebrew.

- [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) (`PS5_PAYLOAD_SDK`).
- Librerías portadas de [PacBrew](https://github.com/ps5-payload-dev/pacbrew-repo) v0.40.2 (`RADIO_PORTS`): curl,
  OpenSSL, FFmpeg y sus dependencias.
- LLVM y lld de Homebrew (`brew install llvm lld`).

```bash
PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk RADIO_PORTS=/ruta/a/pacbrew bash tools/build.sh
# resultado: build/vi-ytm.elf
bash tools/test-host.sh        # pruebas en el ordenador (decodificación, validación de enlaces)
```

Los detalles internos (cómo se engancha al juego, memoria, convivencia con another payload, diagnóstico y herramientas) están en
[docs/TECHNICAL.md](docs/TECHNICAL.md).

## Créditos

Este proyecto existe gracias al trabajo de otras personas:

- **[VI-Patch](https://github.com/ZiZc3/VI-Patch)** de **ZiZc3**: toda la integración con el juego sale de su grupo
  **Custom radio**. Eso incluye la emisora oculta, la inyección de audio en el reproductor del juego, el nombre en la
  rueda, el icono, L2/R2 y el salto para el título en vivo. Está en `vendor/vipatch`, adaptado para no chocar con another payload.
- **[lowbit](https://github.com/lowbit)**: el trabajo detrás del nombre del tema en la rueda, L2/R2, la emisión en
  vivo y el nivel de volumen de Custom radio (según los créditos de VI-Patch).
- **[ytps5](https://github.com/haasele/ytps5)** / youtube-tv de **BlackBearReloaded**: el cliente de YouTube (InnerTube,
  descifrado de URLs e inicio de sesión con código de TV), en `vendor/yt` (GPL-3.0-or-later).
- **[another author / another payload](another payload project)**: referencia para convivir con su generador de fotogramas.
- **[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk)** y **PacBrew** (ps5-payload-dev, john-tornblom y
  colaboradores): la base para compilar payloads y las librerías portadas.
- **[QR Code generator](https://github.com/nayuki/QR-Code-generator)** de Project Nayuki (MIT) y
  **[yyjson](https://github.com/ibireme/yyjson)** (MIT).
- **FFmpeg**, **curl** y **OpenSSL**: decodificación de audio y conexiones HTTPS.
- La idea de la app web en la pantalla de inicio sigue el método de Payload Manager y Kraken Mount (`param.json` con
  `deeplinkUri`).
- Desarrollado con ayuda de **Claude** (Anthropic).

Más detalle de licencias en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licencia

[GPL-3.0](LICENSE). Incluye código adaptado de VI-Patch y de ytps5/youtube-tv, que conservan la autoría de sus
autores.

Proyecto no oficial, sin relación con the developer Games, Take-Two, Sony ni Google/YouTube. Miami Simulator, PlayStation y
YouTube son marcas de sus respectivos dueños.
