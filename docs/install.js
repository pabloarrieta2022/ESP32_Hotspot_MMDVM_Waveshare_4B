const confirmBoard = document.querySelector("#confirm");
const install = document.querySelector("#install");
const component = document.querySelector("esp-web-install-button");
const status = document.querySelector("#status");

// Immutable Release 1.0.0, checked against the previously validated W4B images.
const expected = Object.freeze({
  version: "v1.0.0",
  size: 5671648,
  sha256: "266a48f141a9f93aa41961b4874d673f81c6dffebcef781604b2d0b647ca9549",
  part: "firmware/firmware.factory.bin?v=v1.0.0"
});
async function checkFirmware() {
  const manifestUrl = new URL(component.getAttribute("manifest"), location.href);
  const response = await fetch(manifestUrl, {cache: "no-cache"});
  if (!response.ok) throw new Error("manifest");
  const manifest = await response.json();
  const build = manifest.builds?.[0];
  if (manifest.version !== expected.version ||
      manifestUrl.searchParams.get("v") !== expected.version ||
      manifest.builds?.length !== 1 || build?.chipFamily !== "ESP32-S3" ||
      build.parts?.length !== 1 || build.parts[0].offset !== 0 ||
      build.parts[0].path !== expected.part) {
    throw new Error("manifest");
  }
  const firmwareUrl = new URL(build.parts[0].path, manifestUrl);
  if (firmwareUrl.origin !== location.origin ||
      firmwareUrl.pathname !== new URL(expected.part, manifestUrl).pathname) {
    throw new Error("manifest");
  }
  status.textContent = "Descargando y comprobando la integridad del firmware 1.0.0…";
  const firmware = await fetch(firmwareUrl, {cache: "no-cache"});
  if (!firmware.ok || firmware.headers.get("content-type")?.includes("text/html")) {
    throw new Error("firmware");
  }
  const image = await firmware.arrayBuffer();
  if (image.byteLength !== expected.size) throw new Error("integridad");
  const sha = Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256", image)),
      byte => byte.toString(16).padStart(2, "0")).join("");
  if (sha !== expected.sha256) throw new Error("integridad");
}

if (!window.isSecureContext) {
  status.textContent = "Abrí la dirección HTTPS del instalador en Chrome o Edge.";
} else if (!("serial" in navigator) || /Android|iPhone|iPad/i.test(navigator.userAgent)) {
  status.textContent = "Para instalar por USB, abrí esta página en Chrome o Edge de escritorio.";
} else {
  try {
    await checkFirmware();
    await import("./vendor/install-button.js");
    await customElements.whenDefined("esp-web-install-button");
    component.hidden = false;
    status.textContent = "Firmware 1.0.0 verificado (SHA-256). Confirmá el modelo y elegí el puerto USB.";
    const syncButton = () => { install.disabled = !confirmBoard.checked; };
    confirmBoard.addEventListener("change", syncButton);
    syncButton();
  } catch (error) {
    install.disabled = true;
    component.hidden = true;
    status.textContent = error.message === "firmware" ?
      "No está disponible el archivo de instalación de esta versión." :
      error.message === "integridad" ?
      "El archivo no coincide con la Release 1.0.0. Instalación bloqueada." :
      "No se pudo preparar el instalador. Recargá la página y volvé a probar.";
  }
}
