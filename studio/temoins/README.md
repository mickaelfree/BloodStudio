# temoins : les vrais programmes, essayés en Blood

Ce que prouvaient dix essais Python sur les programmes de `build/`. Chaque essai lance un vrai programme, lui donne des octets exacts et relit ce qu'il rend. Rien n'est construit ici, sauf la référence de `transpile`.

```sh
make game-tools art
cd studio && blood test temoins                 # 33 essais, 5 secondes
blood test temoins -k temoins.audio             # un seul sujet
BLOODSTUDIO_BUILD=/autre/build blood test temoins   # juger d'autres programmes
```

Ce qui manque (`bloodstudio-art`, `temoins/photo-c` : `build/studio proof build photo-c`, avec pango, `bloodstudio-luau`, `ffmpeg`, `luau-analyze`) est écrit « IGNORÉ » avec `--show-output` : ce n'est pas une réussite. Les machines en Blood (`bloodstudio-paint`, `bloodstudio-vm`) jouent toujours ; les anciennes ne sont que des témoins.

## Ancien et nouveau

Une faute remise dans une copie des sources, le programme refait, puis l'ancien essai et le nouveau.

| Ancien essai | Ici | Faute remise | Python | Blood |
| --- | --- | --- | --- | --- |
| `test_cli.py` | `cli_tests` | une face du dessin en moins | vue | vue |
| | | `Anchored` attendu faux | vue | vue |
| `test_ui.py` | `ui_tests` | téléphone large de 391 | vue | vue |
| `test_transpile.py`, `test_transpile_naval.py` | `transpile_tests` | un fichier de plus de 8192 octets accepté | vue | vue |
| | | le refus d'un nombre trop grand dit autre chose | vue | vue |
| `test_transpile_script.py` | `transpile_tests` | un espace de trop dans l'en-tête | vue | vue |
| `test_audio.py` | `audio_tests` | la pièce plus faible de 0,1 dB | vue | vue |
| `test_sculta_rig.py` | `sculta_tests` | un mouvement en moins | vue | vue |
| `test_sculta_pipeline.py` | `sculta_tests` | 5000 triangles permis pour un accessoire | vue | vue |
| | | `--no-fs` lit quand même les fichiers | **pas vue** | vue |
| `test_art.py` | `art_tests` | une planche 8 × 8 annoncée | vue | vue |
| | | l'en-tête du plan changé | vue | vue |
| `test_photo.py` | `photo_tests` | l'ancien outil ne vérifie plus les sommes | vue | vue |
| | | `bloodstudio-paint` accepte un octet après la fin, ou une partie inconnue | jamais regardé | vues |
| `studio/scene/verify.py` | `commands_tests` | une rotation fausse dans `--export` | vue | vue |
| `studio/xml_stats/verify.py` | `commands_tests` | une profondeur de trop dans `--stats` | vue | vue |
| `studio/inspect/check_cli.py` | `commands_tests` | un refus avec le code 0 ; un décalage faux dans `--inspect` | vues | vues |
| `test_bench.py`, `bench.py --check-only` | `tools/mesure` | 5 images rattrapées au lieu de 4 ; un p95 faux | vues | vues |

Quatre fautes essayées n’ont été vues par aucun des deux, car la réponse reste la même : une limite et une somme de contrôle vérifiées deux fois par le programme, une profondeur égale sur cette scène, une durée de son qui donne les mêmes octets.

`test_art.py` était ignoré en entier sans `make art` ; celui-ci le dit aussi.

## Ce qui n'est pas repris

- Le validateur glTF de Node : absent de la machine, l'ancien essai le sautait toujours. Le GLB est relu ici (longueurs, squelette, mouvements, poids), pas validé par un autre programme.
- `bench.py --pin` : `taskset -c 5` devant la commande fait pareil. Le rapport ne note plus le nom du processeur ni l'empreinte des sources.

- `check_cli.py` avec les fichiers de `rbx-test-files`, `verify.py --rustudio` : ni ces fichiers ni Rustudio ne sont ici. Cette moitié reste dans les anciens essais.

## Python qui reste dans `tests/` et `tools/`, et pourquoi

| Fichiers | Raison | Part avec |
| --- | --- | --- |
| `test_project`, `test_dashboard`, `dashboard` | fenêtre Python (`desktop/`) et sa page `Comparatif.html` | l'ancienne fenêtre |
| `test_sculta_bridge`, `test_sculta_voxel` | `bridge/`, que seule `studio/native/sculta.c` appelle | l'ancienne fenêtre |
| `test_photo` (un essai), `test_photo_variants` | le raccourci et le panneau photo de `studio/native` | l'ancienne fenêtre |
| `build_native`, `tabler`, `package_linux`, `check_desktop`, `compare_desktop`, `measure_native`, `measure_two_previews`, `check_naval` | construire, emballer, mesurer `studio/native`. Pour le studio sans fenêtre : `studio pack make` | l'ancienne fenêtre |
| `build_luau` | `studio proof build luau` fait le même programme, à l'octet près ; seul celui-ci fait `luau-source.zip`, mis dans l'archive de la fenêtre | l'ancienne fenêtre |
| `test_pipeline`, `run_pipeline`, `test_mesh_pipeline`, `mesh_pipeline`, `blender_roblox`, `package_agents` | le serveur Node (`agents/`) les appelle ou en est l'objet | `agents/` |
| `test_parallel_bench`, `parallel_bench`, `play_bench`, `check_cycle`, `rustudio_baseline`, `verify_upstream` | comparent avec Rustudio, absent ici : un portage ne pourrait pas être prouvé. Aucune commande du studio ne les lance | au choix du propriétaire |
| `build_photo`, `build_sculta`, `bench` | remplacés (`studio proof build photo sculta-blood` rend les mêmes octets ; `tools/mesure`) ; seul le `Makefile` les appelle encore | le branchement du `Makefile` |
