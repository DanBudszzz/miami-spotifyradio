<div align="center">

<img src="assets/app-icon0.png" width="112" alt="Icono de Miami YTRadio">

# Miami YTRadio

**Tu música de YouTube Music, en directo en la radio de Miami Simulator, en una PS5 con jailbreak.**

[![Release](https://img.shields.io/github/v/release/tepaseointenso/miami-ytradio?label=release&color=C9349B)](../../releases/latest)
[![Licencia: GPL-3.0](https://img.shields.io/badge/licencia-GPL--3.0-7B208F)](LICENSE)
![Plataforma: PS5](https://img.shields.io/badge/plataforma-PS5%20(jailbreak)-3B146B)
![Estado: proyecto hobby](https://img.shields.io/badge/estado-proyecto%20hobby-FF9B55)

[English](README.md) · **Español**

<img src="docs/images/web-es.jpg" width="66%" alt="Página de configuración">&nbsp;<img src="docs/images/web-phone-es.jpg" width="23%" alt="Página de configuración en el móvil">

</div>

---

## Contenido

- [Qué es](#qué-es)
- [Funciones](#funciones)
- [Requisitos](#requisitos)
- [Instalación](#instalación)
- [Cómo se usa](#cómo-se-usa)
- [Solución de problemas](#solución-de-problemas)
- [Limitaciones conocidas](#limitaciones-conocidas)
- [Compilar desde el código](#compilar-desde-el-código)
- [Sobre este proyecto](#sobre-este-proyecto)
- [Créditos y licencia](#créditos-y-licencia)

## Qué es

Miami YTRadio es un payload para PS5 con jailbreak que añade **una emisora más a la rueda de radio de Miami
Simulator**, tanto en los vehículos como cuando tu personaje escucha música con audífonos en el juego. La emisora reproduce **YouTube Music**: tus playlists, tus canciones que te gustan, playlists públicas o
cualquier canción que busques.

La propia consola hace todo el trabajo: busca, descarga y decodifica la música, así que no hace falta tener un
ordenador encendido. Se controla desde una página web que sirve la PS5, en el móvil, en el ordenador o en el
navegador de la consola.

## Funciones

| | |
|---|---|
| 📻 **Emisora propia** | La última de la rueda, con su icono y con el nombre de la playlist que suena. En la rueda se ven el tema, el artista y la pista *L2 / R2*. |
| 🔐 **Tu cuenta de YouTube** | Inicio de sesión con código de TV, sin contraseñas ni cookies. Tus playlists, también las privadas y «Música que me gusta», aparecen en la página. |
| 🔎 **Búsqueda de canciones** | Busca una canción o un artista y tócala: suena al momento y después la radio sigue con tu playlist. |
| 🔗 **Sin cuenta también** | Pega el enlace de una playlist pública u oculta, o de una canción suelta. |
| 🎮 **Atajos del mando** | Con la rueda abierta sobre la emisora, **R2** pasa a la siguiente y **L2** vuelve a la anterior. |
| 🏷️ **Título en vivo** *(experimental, apagado)* | Si lo activas, el texto de la rueda se actualiza sin cerrarla. Ver [Título en vivo](#título-en-vivo-experimental). |
| 📱 **App en la pantalla de inicio** | El icono *Miami YTRadio* abre el navegador de la consola con un código QR, para configurarla desde el móvil en segundos. |
| 🌐 **Español e inglés** | La página, las notificaciones y los textos de la rueda siguen el idioma de la consola. |

<div align="center"><img src="docs/images/app-qr-es.jpg" width="72%" alt="La app de la pantalla de inicio: un código QR para configurar la radio desde el móvil"></div>

## Requisitos

| | |
|---|---|
| **Consola** | PS5 con jailbreak, un cargador de payloads ELF en el puerto **9021** (por ejemplo elfldr) y **kstuff** cargado. Probado en firmware **10.01**; firmwares más nuevos sin probar. El payload **no** necesita ShadowMount ni KrakenMount (solo para abrir el juego, si tu copia se ejecuta desde una imagen montada). |
| **Juego** | **Miami Simulator, `PPSA38500`, versión 01.002.001.** Otras versiones no son compatibles: el payload las detecta y no hace nada. |
| **Red** | La PS5 con Internet. El móvil o el ordenador tienen que estar en la **misma red** que la consola para abrir la página. |
| **Cuenta de YouTube** | Opcional. Sin cuenta funcionan la búsqueda, las playlists públicas u ocultas y los enlaces de canciones. |

> [!NOTE]
> Miami YTRadio funciona por sí solo. Si usas otro mod o parche de radio que añada una emisora personalizada,
> desactiva esa emisora: los dos usan la misma emisora oculta del juego.

## Instalación

1. **Descarga** `miami-ytradio.elf` de la [última release](../../releases/latest).
2. **Envíalo a la consola** con tu cargador de payloads en el puerto 9021. Sirve cualquiera de estas opciones:
   - una app para enviar payloads desde el ordenador (por ejemplo PS5Upload);
   - tu gestor de payloads en la consola;
   - desde una terminal:
     ```bash
     nc <IP-de-la-PS5> 9021 < miami-ytradio.elf
     ```
   Se puede enviar antes o después de abrir el juego.
3. **Espera la notificación.** La PS5 muestra la dirección de configuración, por ejemplo
   `http://192.168.1.50:9201`. La primera vez aparece además el icono **Miami YTRadio** en la pantalla de inicio.
4. *(Opcional)* **Carga automática.** Para que arranque solo tras cada jailbreak, añádelo a la lista de carga
   automática de tu gestor de payloads.

**Repositorio para Payload Manager:** también puedes añadir este proyecto como repositorio en Payload Manager, para
que aparezca ahí con sus actualizaciones. Añade una fuente nueva con esta dirección:

```
https://raw.githubusercontent.com/tepaseointenso/miami-ytradio/main/payloads.json
```

**Para actualizar**, envía la versión nueva de la misma forma. Sustituye sola a la que está funcionando: no hace
falta reiniciar el juego y la emisora nunca se duplica. Aun así, conviene guardar la partida antes.

## Cómo se usa

### 1. Abre la página de configuración

Tienes tres formas:
- **Desde el móvil:** abre el icono *Miami YTRadio* en la pantalla de inicio de la PS5 y escanea el código QR.
- **Desde el ordenador o el móvil:** escribe la dirección de la notificación, por ejemplo `http://192.168.1.50:9201`.
- **En la consola:** abre el icono y pulsa *Configurar aquí, en la consola*.

### 2. Elige qué suena

| Pestaña | Qué hacer |
|---|---|
| **Mis playlists** | Pulsa **Conectar con YouTube**, abre en el móvil la dirección que aparece, escribe el código y acepta. Aparecen tus playlists; toca una para que suene. |
| **Buscar** | Escribe una canción o un artista y toca un resultado. Suena al momento y después la radio vuelve a tu playlist. |
| **Pegar enlace** | Pega un enlace de YouTube o YouTube Music a una playlist o una canción y pulsa **Reproducir**. |

### 3. Escúchala en el juego

Sube a un vehículo, o ponle los audífonos a tu personaje, y abre la rueda de radio. **La emisora es la última de la rueda.** Desde la página puedes pausar,
cambiar de canción, ajustar el volumen o elegir un tema de la cola cuando quieras.

Con la rueda abierta sobre la emisora, **R2** / **L2** cambian de canción. El tema y el artista de la rueda se
actualizan la próxima vez que la abras.

### Título en vivo (experimental)

Viene apagado. Si lo activas, el texto de la rueda cambia a la canción nueva sin cerrarla. Para eso, el payload hace
que el juego salte un instante a la emisora vecina y vuelva. Suele funcionar, pero a veces las emisoras o sus nombres
pueden desordenarse, así que úsalo bajo tu responsabilidad.

Para activarlo, crea en la consola el archivo `/data/vi-ytm/radio/radio.txt` (por ejemplo con un cliente FTP) con esta
línea, y reinicia el juego o vuelve a enviar el payload:

```
live_label=1
```

Para apagarlo, cámbialo a `live_label=0` o borra el archivo.

### Privacidad

- La sesión de YouTube se guarda **solo en la consola** (únicamente un token de renovación) y se renueva sola.
  *Cerrar sesión* la borra de la consola.
- La página nunca muestra el token. Cualquiera en tu red local puede abrirla y elegir qué suena, así que **nunca abras
  el puerto 9201 a Internet**.

## Solución de problemas

| Problema | Qué probar |
|---|---|
| La emisora no aparece en la rueda | Comprueba la versión del juego (01.002.001). Sube a un vehículo y abre la rueda: la emisora es la **última**. Si hace falta, vuelve a enviar el payload. |
| La página no abre | Usa la dirección exacta de la notificación y comprueba que el móvil o el ordenador están en la misma red que la PS5. |
| «No se pudo reproducir la canción» | Prueba con otra canción. Si no suena ninguna, puede que YouTube haya cambiado algo por su parte. |
| La rueda muestra la canción anterior | Es normal: el texto se actualiza la próxima vez que abras la rueda. Puedes probar el [título en vivo](#título-en-vivo-experimental) experimental. |
| Se desordenan las emisoras o los nombres | Apaga el título en vivo (`live_label=0`) y reinicia el juego. |

Los registros están en `/data/vi-ytm/payload.log` (integración con el juego) y `/data/vi-ytm/radio.log` (YouTube y
reproducción).

## Limitaciones conocidas

- Depende de cómo funciona YouTube hoy. Si YouTube cambia sus servicios, la búsqueda o la reproducción pueden dejar de
  funcionar hasta actualizar el código.
- Solo es compatible con una versión del juego, porque usa las direcciones de memoria de esa versión.
- De las playlists largas se cargan hasta unas 1500 canciones con cuenta (1000 sin ella). La música empieza con la
  primera página.
- Los mixes de artista de YouTube Music no se pueden cargar.
- Los directos y los vídeos de más de 20 minutos no salen en la búsqueda.
- Al reiniciar el payload se conserva la canción, pero empieza desde el principio.
- Con el título en vivo activado, la canción nueva empieza con menos de un segundo de retraso mientras se refresca
  la rueda, y a veces las emisoras pueden desordenarse.

## Compilar desde el código

Probado en macOS (Apple Silicon) con Homebrew. Necesitas:

- el [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk);
- las versiones para PS5 de curl y OpenSSL de [PacBrew](https://github.com/ps5-payload-dev/pacbrew-repo) (v0.40.2);
- el código de [FFmpeg 7.0.2](https://ffmpeg.org/releases/ffmpeg-7.0.2.tar.xz), compilado solo para audio con
  `tools/build-ffmpeg.sh`;
- LLVM y lld de Homebrew: `brew install llvm lld`.

```bash
PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk FFMPEG_SRC=/ruta/a/ffmpeg-7.0.2 FFMPEG_MIN=/ruta/a/ffmpeg-min bash tools/build-ffmpeg.sh
PS5_PAYLOAD_SDK=/ruta/a/ps5-payload-sdk RADIO_PORTS=/ruta/a/pacbrew FFMPEG_MIN=/ruta/a/ffmpeg-min bash tools/build.sh
# resultado: build/miami-ytradio.elf

bash tools/test-host.sh   # pruebas que se ejecutan en el ordenador
```

El funcionamiento interno está descrito en [docs/TECHNICAL.md](docs/TECHNICAL.md).

## Sobre este proyecto

> [!IMPORTANT]
> **Es un proyecto personal, hecho como hobby.** Lo hice por diversión, completamente con Claude (IA), a partir
> del trabajo de *Custom radio* del proyecto VI-Patch. Lo comparto **tal cual, sin garantías**,
> y **no puedo asegurar que lo vaya a seguir actualizando**. Una actualización del juego, del firmware o de YouTube
> puede romperlo en cualquier momento. Úsalo bajo tu responsabilidad y guarda la partida antes de probarlo.

> [!NOTE]
> **Probablemente no lo actualice muy seguido**, porque no tengo mucho tiempo. Los fallos e ideas son bienvenidos como
> *issues*, pero las respuestas y los arreglos dependen de ese tiempo.
>
> **Cualquiera es libre de modificarlo y crear versiones mejoradas**, siempre que **dé los créditos** a este proyecto
> (y al trabajo en el que se basa) y mantenga la licencia GPL-3.0.

## Créditos y licencia

Miami YTRadio se apoya en el trabajo de otras personas:

- el parche **Custom radio** de [VI-Patch](https://github.com/ZiZc3/VI-Patch), de ZiZc3 y sus colaboradores;
- el cliente de YouTube de [ytps5](https://github.com/haasele/ytps5), de BlackBearReloaded;
- el SDK y las librerías de la comunidad homebrew de PS5, y librerías libres como FFmpeg, curl, OpenSSL, yyjson y
  QR Code generator.

Detalles en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Publicado bajo la licencia [GPL-3.0](LICENSE).

<sub>Proyecto no oficial hecho por un fan, sin relación ni respaldo de ninguna empresa. Todas las marcas pertenecen a sus
respectivos dueños.</sub>
