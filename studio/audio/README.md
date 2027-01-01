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

The seven presets are layered sounds since this version: same names, new recipes.

## De vrais sons de jeu, en couches

```sh
build/bloodstudio-audio list                        # les 69 sons, avec ce qu'ils doivent évoquer
build/bloodstudio-audio sons MonJeu orbe vague      # page MonJeu/build/sons.html pour écouter et choisir
build/bloodstudio-audio judge                       # mesures de chaque son et paires trop proches
build/bloodstudio-audio sound --name orbe_charge --take 2 --out a.wav --image a.png
```

1. **Écouter.** La page marche seule, sans réseau. Trois prises par son : équilibrée, plus lourde, plus vive.
2. **Choisir.** Le bouton enregistre `sons.txt`, à mettre dans le dossier du jeu. Une ligne par son : `orbe_charge 2` ou `orbe_charge aucune`.
3. **Relancer la commande.** Elle écrit les prises gardées dans `build/sons/`, trois variantes de chacune.
4. **Envoyer sur Roblox**, par une personne, puis mettre les numéros dans `code/shared/SonsSettings.blood` du kit `sons`.

| Fichier | Contenu |
| --- | --- |
| `synth.blood` | les couches : air, masse grave, notes, grains, corps frappés, choc, écho, niveau |
| `attacks.blood`, `everyday.blood`, `combat.blood` | les recettes |
| `catalog.blood` | la liste : mots, durée, niveau |
| `measure.blood`, `judge.blood` | mesures, image du spectre, défauts |
| `page.blood` | la page et le choix |

`judge` refuse : une crête au-dessus de -0.5 dB, un niveau faux, une fin coupée, une couture de boucle, un coup en retard, plus de 6 dB perdus sur un petit haut-parleur, deux sons presque aussi proches que deux variantes d'un même son. **Ces mesures ne disent pas qu'un son est beau : il faut l'écouter.**

## Checks

Roblox checks expect WAV, OGG or MP3, 22.05/44.1/48 kHz, mono or stereo, at most 7 minutes and 20 MiB, with true peak at most −0.5 dBTP and integrated loudness between −28 and −8 LUFS.

Optional AI generation reads `BLOODSTUDIO_AUDIO_API_URL` and `BLOODSTUDIO_AUDIO_API_KEY` from the environment. Do not commit those values. The hook accepts HTTPS endpoints, or HTTP on loopback for local tests.

The same operations are available to agents through the MCP tools `audio_presets`, `audio_sfx`, `audio_music`, `audio_edit`, `audio_layer`, `audio_loudness`, `audio_export` and `audio_ai` when the native audio binary is present.
