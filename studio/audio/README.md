# BloodStudio audio

Procedural sound for Roblox places. The `bloodstudio-audio` program uses Blood `pkg/audio` and `pkg/audio.sfx` for synthesis, editing, loudness checks and WAV encoding. OGG Vorbis and MP3 exports call a local `ffmpeg` when those formats are requested.

```sh
make studio
build/bloodstudio-audio presets
build/bloodstudio-audio sfx --preset jump --seed 1 --out build/jump.wav
build/bloodstudio-audio music --preset loop --bpm 120 --bars 2 --loop --out build/loop.wav
build/bloodstudio-audio loudness --in build/jump.wav
build/bloodstudio-audio export --in build/jump.wav --out build/jump.ogg --format ogg
```

SFX presets: `hit`, `jump`, `coin`, `explosion`, `laser`, `click`, `footsteps`. Music presets: `loop`, `adventure`, `battle`. Editing covers trim, fade, peak normalize, layering, pitch (semitones) and speed.

Roblox checks expect WAV, OGG or MP3, 22.05/44.1/48 kHz, mono or stereo, at most 7 minutes and 20 MiB, with true peak at most −0.5 dBTP and integrated loudness between −28 and −8 LUFS.

Optional AI generation reads `BLOODSTUDIO_AUDIO_API_URL` and `BLOODSTUDIO_AUDIO_API_KEY` from the environment. Do not commit those values. The hook accepts HTTPS endpoints, or HTTP on loopback for local tests.

The same operations are available to agents through the MCP tools `audio_presets`, `audio_sfx`, `audio_music`, `audio_edit`, `audio_layer`, `audio_loudness`, `audio_export` and `audio_ai` when the native audio binary is present.
