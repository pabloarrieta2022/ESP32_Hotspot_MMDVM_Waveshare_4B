# Licencia, atribución y derechos de distribución

> **Proyecto base:** [ESP32 MMDVM Hotspot — PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Port comunitario no oficial para Waveshare 4B, por Pablo Arrieta.


[← Inicio](../README.md)

## Licencia correcta

La licencia a usar para el conjunto derivado es **Amateur Radio Non-Commercial License**, © 2025–2026 PD2EMC y PD8JO. El texto vinculante es [LICENSE](../LICENSE), conservado byte por byte de la base. [Original upstream](https://github.com/javastraat/esp32_mmdvm_hotspot/blob/main/LICENSE).

No es MIT, GPL, Apache, CC BY-NC ni una licencia aprobada por OSI: es una licencia personalizada de código disponible, restringida al uso no comercial y a radioaficionados con licencia. GitHub puede mostrar «Other / Unknown» en la detección automática; no seleccionar otra licencia para obtener una etiqueta verde. No cambiar el texto original.

En términos prácticos: respetar los créditos a los autores originales en código, web y pantalla de arranque; mantener la misma licencia y facilitar el código fuente de las versiones derivadas a los destinatarios; identificar con claridad que se trata de un port no oficial; no comercializar software, hardware con firmware incluido, instalación o soporte sin permiso escrito previo de **ambos** autores. La operación de radio debe respetar la licencia y normativa aplicable.

Los derechos sobre contribuciones propias no autorizan relicenciar trabajo ajeno. La atribución de la adaptación a Pablo Arrieta es adicional, no sustituye autores upstream. Si se desea una licencia diferente o uso comercial, contactar con los titulares upstream. La guía no constituye dictamen jurídico.

## Dependencias

Las bibliotecas de terceros mantienen sus propias licencias y notices; leer [LIBRARIES.md](../LIBRARIES.md) y [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md), incluidos archivos de licencia locales en lib/ y docs/. No aplicar licencia no comercial a esos componentes separadamente. Para artefactos compilados, revisar además las obligaciones de redistribución específicas (incluidos componentes LGPL y toolchain/framework enlazados) y conservar/ofrecer fuentes exactas, archivos e instrucciones de reconstrucción/relink cuando proceda. El hecho de que el upstream publique binarios no demuestra por sí solo el cumplimiento de cada obligación de esta adaptación.

El repositorio incluye fuentes modificadas, dependencias vendorizadas y referencias exactas a plataforma/framework; no incorpora todo el SDK/toolchain externo ni un kit completo de objetos de relink. Por eso **publicar los binarios** requiere completar la revisión de obligaciones de las dependencias y disponibilizar el material adicional que corresponda bajo sus propias licencias.

## Logos y documentación

Los tres WebP fueron aportados para el proyecto y se conservan en tools/branding. El PNG del logo de identidad, ya incluido en tools/visual_assets, y los WebP de LU5FB y Digital Voice Argentina Link se reutilizan en docs/images/logos: identidad ESP32 MMDVM Hotspot, Círculo de Radioaficionados LU5FB, Digital Voice Argentina Link. No afirmar que los titulares autorizan, avalan o patrocinan el port. Antes de hacer público este repositorio, las vistas de interfaz o el firmware (en el que los logos están incorporados a flash), **confirmar permiso de redistribución de sus titulares**. Si no se obtiene, reemplazar esos assets por gráficos propios permitidos, regenerar encabezados y vistas con los scripts de tools/, recompilar y generar los hashes de nuevo. No basta quitar una imagen del README.

Las ilustraciones de conexión, arquitectura y proceso se hicieron para esta guía y no son planos físicos de Waveshare. La documentación enlaza a las fotografías, fichas y esquema del fabricante en vez de copiar sus imágenes. Los mapas derivados de Natural Earth son ilustrativos, con el crédito NASA para la textura terrestre; ver avisos.

## Antes de publicar

- [ ] Confirmar condiciones de la licencia upstream y elegibilidad del publicador.
- [ ] Confirmar permisos de los logos e imágenes aportados.
- [ ] Revisar obligaciones de cada tercero para distribución de fuentes y ejecutables; ofrecer correspondencia/relink donde aplique.
- [ ] Conservar LICENSE, avisos, autores originales y créditos visibles.
- [ ] No publicar datos personales, configuraciones exportadas ni credenciales.
- [ ] No distribuir ni anunciar el producto como oficial o comercial.
