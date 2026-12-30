# Resolve Arduino core library cross-includes with PlatformIO 6.2/pioarduino 55.03.38.
# Paths calculated from the installed framework; no machine-specific absolute paths.
from pathlib import Path
Import("env")
framework = Path(env.PioPlatform().get_package_dir("framework-arduinoespressif32"))
names = ["FS","Network","NetworkClientSecure","WiFi","SPI","Wire","SD","LittleFS","ESPmDNS",
         "HTTPClient","WebServer","Update","ArduinoOTA","Preferences","Ethernet","DNSServer","AsyncUDP"]
paths = [str(framework / "libraries" / n / "src") for n in names if (framework / "libraries" / n / "src").is_dir()]
# Use global build flags, inherited by library environments.
env.Append(CCFLAGS=["-I" + p for p in paths])
# Header visibility among the vendored libraries (BusIO/GFX, Json, Mesh).
project_libs = Path(env.subst("$PROJECT_DIR")) / "lib"
extra = []
for lib in project_libs.iterdir():
    if not lib.is_dir(): continue
    extra.append(str(lib / "src" if (lib / "src").is_dir() else lib))
    if lib.name.startswith("UniversalMesh-"):
        extra += [str(lib / "lib" / "UniversalMesh"), str(lib / "lib" / "UniversalMeshCoordinator")]
env.Append(CCFLAGS=["-I" + p for p in extra])
