#!/usr/bin/env python3
"""Generate static Spanish (Latin America) prompts, 8 kHz unsigned 8-bit PCM.
Requires espeak-ng and ffmpeg only on development PC. Runtime is offline."""
import os,subprocess,tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
phrases=['','Radio','Mundo','Red','Sistema','Configuración','Reloj','Ciudad seleccionada','Centrar origen','Demostración','Sonido activado','Sonido desactivado','Hotspot iniciado']
bin=os.getenv('ESPEAK_BIN','espeak-ng');path=os.getenv('ESPEAK_DATA_PATH')
pcm=bytearray();cue=[]
with tempfile.TemporaryDirectory() as tmp:
 for p in phrases:
  if not p:cue.append((0,0));continue
  wav=Path(tmp)/'voice.wav'
  cmd=[bin]+(['--path='+path] if path else [])+['-v','es-419','-s','162','-w',str(wav),p]
  subprocess.run(cmd,check=True)
  b=subprocess.check_output(['ffmpeg','-v','error','-i',str(wav),'-ac','1','-ar','8000','-f','u8','-'])
  cue.append((len(pcm),len(b)));pcm.extend(b)
out=root/'src/display/w4b_voice_data.h'
lines=['#pragma once','#include <stdint.h>','// Offline prompts synthesized with eSpeak NG 1.52, voice es-419.','namespace W4BUI {','struct VoiceCue{uint32_t offset,length;};','static const VoiceCue VOICE_CUES[]={'+','.join('{%d,%d}'%v for v in cue)+'};','static const uint8_t VOICE_PCM[]={']
for i in range(0,len(pcm),32):lines.append('  '+','.join(str(x) for x in pcm[i:i+32])+',')
lines+=['};','}'];out.write_text('\n'.join(lines)+'\n');print('voice prompt assets:',len(pcm),'bytes')
