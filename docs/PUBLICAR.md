# Publicación profesional en GitHub · Full Touch RC

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial.

[← Inicio](../README.md)

**Repositorio propuesto:** `ESP32-MMDVM-Waveshare-4B`  
**Descripción:** Community port of javastraat/esp32_mmdvm_hotspot for Waveshare 4B · Full Touch · Digital voice · Non-commercial amateur radio.  
**Tag:** `v0.12.0-rc` · **Título:** Full Touch Control — Release Candidate.

Es un nombre sugerido, no un repositorio ya creado. No guardar configuraciones de un equipo en Git.

## 1. Antes de publicar

Mantenerlo privado al principio. Completar [licencia y permisos de logos/dependencias](LICENCIA.md). El paquete de código contiene assets embebidos suministrados; no dar por supuesto que se autoriza publicación. La carpeta .github incluye CI que compila y deja artefactos en Actions, no publica automáticamente releases. Asegurar que las autorizaciones cubren también artefactos accesibles desde Actions antes de hacer el repositorio público.

No aplicar la opción automática de licencia MIT/GPL ni generar README o .gitignore vacíos desde GitHub: todo está incluido.

## 2. Crear y subir

En [GitHub → New repository](https://github.com/new):
- Owner: tu usuario u organización.
- Repository name: ESP32-MMDVM-Waveshare-4B.
- Visibility: Private mientras se completa revisión.
- No marcar «Add README», «Add .gitignore», ni «Choose a license».
- Create repository.

Opción recomendada (Git para Windows, desde CMD en raíz del código descargado):

```cmd
git init -b main
git add .
git status
git commit -m "Full Touch Control v0.12.0 RC for Waveshare 4B"
git remote add origin https://github.com/TU-USUARIO/ESP32-MMDVM-Waveshare-4B.git
git push -u origin main
```

Cambiar TU-USUARIO. GitHub Desktop y Git Credential Manager son alternativas; inicia sesión mediante el mecanismo oficial, no pegar tokens en README o URL. Configurar nombre/email de Git si faltan. Verificar que .github/, docs/ y todos los fuentes están en la raíz (no una carpeta contenedora adicional). Se sube el contenido del directorio que incluye platformio.ini. Si ya tienes un repositorio, no ejecutes git init ni reemplaces su historial: usa la documentación como overlay, revisa git diff y crea un commit. El paquete de código no incorpora historial Git; el repositorio upstream se acredita y enlaza. Si se prefiere un fork formal con historial, crear el fork del upstream y aplicar los archivos/ajustes verificando que no queden otros entornos activos; no combinar a ciegas. Este paquete está diseñado para un repositorio independiente, no oficial.

## 3. Ajustar la portada

- About: pegar descripción anterior.
- Topics sugeridos: `esp32-s3`, `mmdvm`, `dmr`, `ysf`, `amateur-radio`, `hotspot`, `waveshare`, `platformio`, `touchscreen`, `firmware`.
- En Settings > General > Social preview, subir `docs/images/social-preview-v012.png` (1280×640), la cabecera del Full Touch RC con logos y créditos; no equivale a captura de firmware. No es necesario insertar imágenes remotas; el README usa rutas locales que GitHub resolverá.
- Habilitar Issues y, si se desea facilitar feedback, Discussions. La política de seguridad vive en SECURITY.md.
- Proteger main según tu plan tras comprobar CI. El flujo Waveshare 4B build compila en Linux y corre validaciones de host; solo representa pruebas de software.
- No crear badges de éxito físico, descargas o estrellas ficticios. Los badges de README describen datos estáticos reales.

## 4. Crear Release Candidate

Tras revisar licencias, activos, CI y autorización de distribución de las fuentes (la validación del binario queda pendiente):

1. Crear tag en el mismo commit del código entregado. En repositorio local: `git tag -a v0.12.0-rc -m "Full Touch Control RC"`, luego `git push origin v0.12.0-rc`.
2. GitHub > Releases > Draft a new release > seleccionar tag `v0.12.0-rc`.
3. Título **Full Touch Control — Release Candidate**, copiar [RELEASE_NOTES.md](../RELEASE_NOTES.md).
4. Publicar **solo fuentes** para este RC; GitHub genera ZIP/TAR del tag. No adjuntar binarios aún. Cuando exista una compilación validada y revisión de licencias/redistribución, adjuntar firmware y SHA256SUMS.txt del mismo tag, junto con material adicional exigido por dependencias (p. ej. relink cuando aplique).
5. Marcar **Set as a pre-release**. No marcarlo como versión estable. Publicar solo tras verificar correspondencia, créditos y derechos.
6. Cambiar visibilidad a pública únicamente si está autorizada la distribución y se completaron los checks. No incluir una licencia distinta.

Para generar en otra compilación: `python tools/stage_release.py` copia los binarios reales de .pio a bin/ y genera hashes; usar la compilación correspondiente al tag. Fechas de compilación y herramientas pueden modificar bytes. No reutilizar sumas anteriores. Para CI descarga el artefacto del job correspondiente al tag y revisa los avisos/distribución. No asumir que una descarga de Actions es una Release verificada.

## 5. Pruebas de aceptación

Completar [VALIDACION.md](VALIDACION.md).

El RC es para pruebas controladas. Usa [DIAGNOSTICO.md](DIAGNOSTICO.md) para convertir los resultados en issues. Mantener el status prerelease hasta tener pruebas de campo de RX/TX, reinicios prolongados, OTA, audio, clima y conectividad con la Waveshare real.
