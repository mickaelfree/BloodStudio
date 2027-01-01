# Ce qui n'est pas en Blood

Relevé le 1er janvier 2027 avec `build/studio proof audit`, puis en cherchant qui nomme chaque fichier. Rien n'est supprimé ici : la dernière colonne dit ce qui permettrait de le faire. `studio/native`, `desktop/`, `bridge/` et `agents/` attendent une décision du propriétaire.

## Peut partir

| Fichier | Qui l'appelle encore | Remplaçant en Blood | Preuve |
| --- | --- | --- | --- |
| `studio/photo/` (`png_io.c` et son Blood) | `studio proof build photo-c` seulement ; deux listes de fichiers à emballer, `tools/package_linux.py` et `tools/outils/bundle.blood` | `studio/paint`, construit aussi sous le nom `bloodstudio-photo` | `blood test paint` : 0 valeur différente sur 180 images du dépôt et 160 formes de PNG ; 200 fichiers abîmés, mêmes refus ; les 6 essais de `tests/photo.test.mjs`. Le supprimer enlève aussi le témoin : plus rien à comparer ensuite |
| `studio/scene/verify.py` | `Makefile` (`test`) | `studio/temoins/commands_tests.blood` | même faute vue des deux côtés. Perdu : l'option `--rustudio` |
| `studio/xml_stats/verify.py` | `Makefile` (`test`) | le même | même faute vue des deux côtés |
| `studio/inspect/check_cli.py` | `Makefile` (`test`), `tests/test_binary_roundtrip.py` | le même, pour la partie sans `rbx-test-files` | mêmes fautes vues. Il faut d'abord changer `test_binary_roundtrip.py`, qui importe ce fichier |
| `studio/inspect/check_typed.py` | `Makefile` (`test`), `tests/test_binary_roundtrip.py` | `studio/inspect/typed_tests.blood` et les autres essais du paquet | les deux fichiers d'essai sont les mêmes à l'octet près (empreintes écrites) ; cinq fautes remises dans le lecteur : quatre vues par l'ancien, cinq par le nouveau. Perdu : `--rustudio`. `test_binary_roundtrip.py` l'importe : le changer d'abord |
| `studio/styles/build.sh` | `tools/build-tools.sh`, `tools/integrate.sh`, `tests/studio_styles.sh` | `studio proof build styles` | depuis le 1er janvier 2027 il ne fait plus qu'appeler ce remplaçant : changer les trois appels, puis le retirer |

## Sert encore

| Fichier | Qui l'appelle | Remplaçant | Ce qui manque |
| --- | --- | --- | --- |
| `bloodstudio-luau` (Luau officiel, C++ hors du dépôt, et `studio/native/luau.cpp`) | `game`, `play`, `make`, `note`, `robot` et d'autres, comme juge | `bloodstudio-vm`, déjà sous ce nom dans l'archive de `studio pack` | décider que l'officiel n'est plus qu'un témoin |
| `studio/render/gl.c` | `studio/view`, `studio/native` | `studio/render/card.blood` | une fenêtre qui n'a pas son propre contexte OpenGL : part avec l'ancienne |
| `studio/view/share.c`, `studio/panels/paint.h` | `studio/view`, `studio/native` | `studio/desk`, `studio/render/easel.blood` | l'accord pour l'ancienne fenêtre |
| `studio/import_scene/verify_document.py` | `tools/check_desktop.py`, `tests/test_roblox_objects.py` | aucun | il compare avec Rustudio, absent ici : un portage ne se prouverait pas |
| `studio/import_scene/verify_color.py` | `Makefile` (`RUSTUDIO=`) | aucun | pareil |
| `studio/inspect/check_classes.py`, `check_hierarchy.py` | `Makefile` (`FIXTURES=`) | les essais Blood du paquet couvrent des fichiers faits à la main | les fichiers de `rbx-test-files`, absents ici |
| `studio/rbxl/defaults.luau` | personne ; lancé à la main pour suivre un Roblox plus neuf | aucun | la base de réflexion vient de Lune ; il faudrait la lire dans la liste publique de l'API |
| `studio/rbxlx/verify.luau` | `studio/proof/grafted.blood` | volontaire | un lecteur que nous n'avons pas écrit : à garder |
| `studio/transpile/roblox.d.luau` | essais de `transpile`, avec `luau-analyze` | volontaire | des déclarations, pas un programme |
| `studio/film/bloodshot/construire.sh` | à la main, et `tests/studio_film.sh` | le montage de `studio film` | facultatif : à garder ou à retirer avec Bloodshot |

## `modules/`, `tools/`, `tests/sim`

| Fichier | Qui l'appelle | Remplaçant ou raison |
| --- | --- | --- |
| `modules/*/rust/` | `tools/mesure` | volontaire : le Rust d'origine, auquel le Blood est comparé |
| `tools/dashboard.py`, `build_luau.py`, `run_pipeline.py`, `play_bench.py`, `mesh_pipeline.py`, `verify_upstream.py`, `agent_chart.mjs` | `tools/package_linux.py`, `agents/mesh.mjs` ou personne | `tools/outils` a les sept en Blood. `mesh_pipeline.py` est appelé par `agents/` ; les autres attendent seulement l'accord |
| `tools/build_native.py`, `check_desktop.py`, `compare_desktop.py`, `measure_native.py`, `measure_two_previews.py`, `package_linux.py`, `tabler.py`, `check_naval.py` | `Makefile`, l'ancienne fenêtre | partent avec elle |
| `tools/package_agents.py`, `blender_roblox.py`, `agent_bench.mjs`, `offline_editor.mjs` | `agents/` ou à la main | partent avec lui |
| `tools/parallel_bench.py`, `check_cycle.py`, `rustudio_baseline.py`, `build_engine.mjs`, `validate_gltf.mjs` | à la main | comparent avec Rustudio, Node ou le validateur glTF, absents ici |
| `tools/cloud-setup.sh`, `install-blood.sh`, `install-rojo-lune.sh`, `fetch-luau.sh` | le premier pas sur une machine | volontaire : Blood n'est pas encore là |
| `tools/build-tools.sh`, `integrate.sh` | `Makefile`, `tests/`, les sessions | `studio proof build` ; il ne fait pas encore le programme commun `build/leger/ensemble` |
| `tools/playtest.luau` | `agents/workspace.mjs` | part avec lui |
| `tests/sim/gui/*.sh`, `window/try.c` | `tests/studio_play_gui.sh` | essai de l'ancienne fenêtre ; `studio/desk/parity_tests.blood` joue déjà ses écrans dans la nouvelle |
| `tests/sim/**/*.luau` | `studio play` | volontaire : ce sont des jeux d'essai, écrits comme un joueur les écrit |
