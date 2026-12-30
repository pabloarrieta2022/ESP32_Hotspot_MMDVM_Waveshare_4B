const confirmBoard = document.querySelector("#confirm");
const install = document.querySelector("#install");
const component = document.querySelector("esp-web-install-button");
const status = document.querySelector("#status");

async function checkFirmware() {
  const manifestUrl = new URL(component.getAttribute("manifest"), location.href);
  const response = await fetch(manifestUrl, {cache: "no-cache"});
  if (!response.ok) throw new Error("manifest");
  const manifest = await response.json();
  const build = manifest.builds?.find(entry => entry.chipFamily === "ESP32-S3");
  if (manifest.version !== manifestUrl.searchParams.get("v") ||
      build?.parts?.length !== 1 || build.parts[0].offset !== 0 || !build.parts[0].path) {
    throw new Error("manifest");
  }
  const firmwareUrl = new URL(build.parts[0].path, manifestUrl);
  if (firmwareUrl.origin !== location.origin) throw new Error("manifest");
  const firmware = await fetch(firmwareUrl, {method: "HEAD", cache: "no-cache"});
  if (!firmware.ok || firmware.headers.get("content-type")?.includes("text/html")) {
    throw new Error("firmware");
  }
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
    status.textContent = "El navegador te pedirá elegir el puerto USB.";
    const syncButton = () => { install.disabled = !confirmBoard.checked; };
    confirmBoard.addEventListener("change", syncButton);
    syncButton();
  } catch (error) {
    status.textContent = error.message === "firmware"
      ? "No está disponible el archivo de instalación de esta versión."
      : "No se pudo preparar el instalador. Recargá la página y volvé a probar.";
  }
}
