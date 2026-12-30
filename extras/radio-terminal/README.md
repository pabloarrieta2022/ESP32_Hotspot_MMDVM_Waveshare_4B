> ARCHIVO HISTÓRICO para la v0.13.0. No utilizarlo con v0.14.0: la ruta de audio LAN se retiró; el procesamiento de voz es nativo en el ESP32. Consulte ../../docs/RADIO_TERMINAL.md.

# Radio Terminal — LAN vocoder (v0.13.0 RC)

This is an independent local companion to the Waveshare firmware, not a repeater, broadcaster or separate reflector client. The **microphone and speaker are on the Waveshare**, never on the PC. All transmission is through the hotspot's existing reflector connection, not RF retransmission of local microphone on the same modem. Only physical LCD PTT can arm transmission. The service never opens a reflector itself.

## Supported paths in this source candidate

| Mode | Receive/monitor | Local PTT to network |
|---|---|---|
| YSF VW | IMBE native helper | IMBE native helper, existing YSF VW framer |
| YSF DN | Upstream voice.js decoder or authorized AMBE helper | Optional authorized AMBE helper using 9-byte DMR-layout frames, existing YSF DN framer |
| M17 | Codec2 3200/1600 | Codec2 3200 via existing M17 web talk framer |
| DMR, NXDN | AMBE+2 decoder (voice.js or authorized helper) | Not enabled |
| P25 | IMBE native helper | Not enabled |
| D-Star | D-Star decoder in voice.js | Not enabled |
| Cross modes | Existing voice tap for modes that provide it | Not enabled |
| POCSAG | No voice | Not applicable |

The helper uses fixed-point IMBE from https://github.com/nostar/imbe_vocoder and Codec2 from the distribution. This is **LAN-assisted**, not an ESP32 standalone vocoder. Docker is built using the operator's network; source candidate was not built with the upstream IMBE library in the preparation environment. The existing non-commercial firmware license and third-party permissions remain separate. No vocoder binary is included, nor an AMBE encoder. The optional upstream voice.js license/permission does not grant encoder or patent rights. The codec helper source is GPL-2.0-or-later, independent of the hotspot firmware; when distributing a built helper, follow the relevant GPL/LGPL terms and upstream notices.

## Quick startup (Windows with Docker Desktop or Linux Docker)

1. Compile/upload the firmware environment `waveshare-4b`; change the hotspot default administrator password. Keep the hotspot and PC on a trusted private LAN, **do not forward the HTTP interface to the Internet**. HTTP Basic credentials and speech travel unencrypted over HTTP; use a trusted isolated LAN or restricted VPN.
2. In `extras/radio-terminal`, copy `.env.example` to `.env`, set the hotspot private IPv4 and administrator credentials. Windows: `start.bat` creates and opens it once, then run again. Linux: `cp .env.example .env`, edit then `docker compose up -d --build`. No exposed inbound container ports.
3. For YSF DN / DMR / NXDN / D-Star receiving, optionally obtain the upstream `voice.js` from the project's releases/source and place in `codecs/voice.js`; Windows PowerShell `./prepare-codecs.ps1` asks before downloading from upstream. Use a Node-compatible Emscripten module. If it cannot load, the daemon logs the error and omits the capability bits. IMBE and Codec2 work independently of the optional WASM. Review source and licenses before running downloaded code. For a reproducible Docker build set build arg `IMBE_REF` to an audited commit (default master); the selected commit is recorded in `/app/imbe-version`.
4. On LCD: MENU > RADIO TERMINAL. Enable Terminal and Monitor. On web the same flags are under System > Hardware > Radio Terminal. Enable PTT only after verifying sound playback. Volume 0–100% is shared with alerts.
5. `docker compose logs -f` shows codec masks. Expected native RX mask 14 (C2 3200/1600 + IMBE), TX mask 5 (IMBE + C2). With compatible voice.js RX mask 62. A mask without AMBE cannot hear YSF DN. TX mask 7 requires a separate authorized AMBE encoder.
6. **First test YSF VW:** select an isolated test YSF reflector (or compatible private test/echo reflector) in ordinary YSF mode; verify linked. Receive VW traffic and listen on the device. Enable local PTT and hold the touchscreen button while speaking; release to stop. The status distinguishes microphone capture from on-air network TX. Do not test VW on a DN-only bridged talkgroup. If no encoder is advertised, PTT is blocked. Check the helper alone with `docker compose run --rm radio-terminal node /app/test-codec.cjs`.
7. Revert to normal hotspot by disabling Terminal. No new serial pins or modem wiring are required. Monitor can stay enabled while changing screen; pressing PTT always requires the Terminal page.

## Optional authorized AMBE helper
Place a user-provided licensed executable in codecs/ and set AMBE_HELPER=/codecs/your_helper in .env. It is a long-lived separate executable with line-based protocol over stdin/stdout, never a network command. It should respond to CAPS with e.g. `32 2` (RX bit 5 and TX bit 1); RESET_RX/RESET_TX with OK; D5 plus 18 hex characters (9-byte DMR AMBE+2 3600x2450 with FEC, MSB-first) -> exactly 640 hex chars of s16le 8-kHz PCM; E5 plus 640 hex chars PCM -> 18 hex chars coded voice. Only advertise capabilities actually supported. This project's helper does **not** implement an AMBE encoder. A user-supplied device such as a licensed external vocoder requires an adapter following this interface.

## Wire protocol and resource behavior
Authenticated POST /api/w4b-terminal-io, form data: id (random client lease), rx bit mask, tx bit mask, sid (LCD-generated PTT session), seq (strict increasing TX packet), since (voice cursor), pcm (up to 4 x 20ms 8-kHz s16le hex), encoded (up to 4 voice frames). Response contains mic PCM only during local PTT and actual codec capability / session, plus bounded existing voiceTap frames. No inbound remote request can start or extend physical hold. A lease expires after 1.6s, finger refresh after 400ms, max TX 60s or shorter configured TOT; RF/reflector activity, OTA and mode changes abort. Local mic/speaker share one I2S session, separate from chimes, amplifier muted during capture. Buffers in PSRAM (about 10 KiB terminal queues), I2S DMA internal, 4 KiB task created only when audio required. Existing voice tap allocates PSRAM on first demand and retains its bounded ring by upstream design. Audio quality/latency depend on LAN and target RAM; HTTP polling at 65 ms is experimental.
