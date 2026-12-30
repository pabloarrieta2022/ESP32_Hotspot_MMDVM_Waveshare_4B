$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force codecs | Out-Null
Write-Host "Optional upstream decoder for DMR / YSF DN / NXDN / D-Star. Amateur non-commercial use only; see upstream THIRD_PARTY_NOTICES and permissions."
$answer = Read-Host "Download upstream voice.js and notices? (S/N)"
if ($answer -notmatch '^[SsYy]$') { exit }
$base = "https://raw.githubusercontent.com/javastraat/esp32_mmdvm_hotspot/main"
try {
  Invoke-WebRequest "$base/tools/voice-wasm/dist/voice.js" -OutFile "codecs/voice.js.tmp"
  if ((Get-Item "codecs/voice.js.tmp").Length -lt 1024) { throw "Unexpected decoder size" }
  Move-Item -Force "codecs/voice.js.tmp" "codecs/voice.js"
  Invoke-WebRequest "$base/THIRD_PARTY_NOTICES.md" -OutFile "codecs/THIRD_PARTY_NOTICES.md"
  Get-FileHash "codecs/voice.js" -Algorithm SHA256
  Write-Host "Decoder saved; restart relay. Check capabilities in logs."
} catch { Remove-Item "codecs/voice.js.tmp" -ErrorAction SilentlyContinue; throw }
