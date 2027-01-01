# tools : ce qui sert au dépôt, pas aux jeux

`build/bloodstudio-outils` remplace les scripts Python et JavaScript de ce dossier. Il est fait par `bash tools/build-tools.sh outils`.

| Commande | Ce qu'elle fait | À la place de |
| --- | --- | --- |
| `luau SOURCES [--objects-only]` | le moteur Luau officiel et le zip de ses sources, vérifiées | `build_luau.py` |
| `comparatif` | `build/Comparatif.html`, une page de mesures sans réseau | `dashboard.py` |
| `graphique [SORTIE.svg]` | le dessin de `results/AGENTS.md` | `agent_chart.mjs` |
| `blender-status`, `blender --in A --out B` | un maillage nettoyé par Blender, s'il est là | `mesh_pipeline.py` |
| `amont RUSTUDIO` | ces sources sont-elles celles du portage ? | `verify_upstream.py` |
| `banc-play PLACE` | le temps de Rustudio pour jouer une place de confiance | `play_bench.py` |
| `jumplab` | copie, construction et partie par l'ancien serveur Node | `run_pipeline.py` |
| `fenetre LICENCES` | le zip de l'ancienne fenêtre | `package_linux.py` |
| `agents` | le zip de l'ancien serveur Node | `package_agents.py` |

Code 0 quand tout va bien, 1 sinon, 2 pour un mot inconnu de `blender`. Les fichiers sont écrits entiers ou pas du tout.

## Comparé à l'ancien, octet pour octet

- `luau`, parti de rien des deux côtés : 63 fichiers pareils, le moteur, les 61 objets et le zip.
- La compression du zip refait celle de zlib au niveau 9 : 351 cas pareils, dont 250 fichiers du dépôt. Celle de Blood est plus serrée, donc différente.
- `fenetre` : le même zip de 104 766 045 octets. L'ancienne fenêtre ne se construit plus sur cette base, un programme vide relié aux mêmes bibliothèques a pris sa place. `package_linux.py` s'arrêtait avant la fin : il coupait la liste des programmes au `_` de `render_cli`. Il a été corrigé dans la copie pour comparer.
- `agents`, seul puis à côté de deux autres fichiers ; `graphique` ; `comparatif` avec trois jeux d'options ; `jumplab` ; `amont` sur les 925 fichiers : pareils.
- `blender` : 136 appels, même réponse et même code. Blender était un faux : le vrai n'a pas été essayé.
- `banc-play` : même appel, même rapport sauf les temps. Rustudio était un faux aussi.

Ce qui change : une erreur est dite en français sur la sortie d'erreur, et `--out` ne s'abrège plus.

`cd tools/outils && blood test` garde les sommes que Python a données. Si Python manque, une épreuve écrit `IGNORÉ`, avec `--show-output` : zlib n'est alors pas comparé.

## Chaque fichier : qui s'en sert

**Installe ou construit, reste** : `cloud-setup.sh`, `install-blood.sh`, `install-rojo-lune.sh`, `fetch-luau.sh`, `build-tools.sh`, `integrate.sh`. `mesure/` est en Blood.

| Fichier | Servi aujourd'hui par | Ce qu'il devient |
| --- | --- | --- |
| `build_luau.py` | `make luau` | peut partir une fois `make luau` branché |
| `run_pipeline.py` | `make pipeline` | peut partir une fois `make pipeline` branché |
| `agent_chart.mjs` | `results/AGENTS.md` | peut partir une fois la page changée |
| `verify_upstream.py` | `docs/PORTING.md` | peut partir une fois la page changée |
| `play_bench.py` | rien | peut partir |
| `build_engine.mjs`, `check_naval.py`, `offline_editor.mjs` | rien | peuvent partir, sans remplaçant |
| `check_cycle.py`, `compare_desktop.py` | leur seule épreuve, dans `tests/` | peuvent partir avec elle |
| `dashboard.py` | `make dashboard`, `tests/test_dashboard.py` | part avec son épreuve ; `benchmark.html` reste, la page en est faite |
| `mesh_pipeline.py` | `agents/mesh.mjs`, `tests/test_mesh_pipeline.py`, deux lignes de `studio mcp` | part avec le serveur Node |
| `blender_roblox.py` | `blender` | reste : Blender ne lit que du Python |
| `playtest.luau` | `agents/workspace.mjs` | part avec le serveur Node |
| `package_agents.py` | rien | peut partir |
| `package_linux.py`, `build_native.py`, `check_desktop.py`, `measure_native.py`, `measure_two_previews.py`, `tabler.py` | l'ancienne fenêtre | attendent l'accord du propriétaire |
| `agent_bench.mjs`, `parallel_bench.py`, `rustudio_baseline.py` | `docs/PERFORMANCE.md`, `results/` ; demandent Rustudio | restent, pas encore en Blood |
| `validate_gltf.mjs` | `docs/RIG.md` | reste : il appelle le validateur de Khronos, en JavaScript |
| `windows/` | `results/AGENTS.md` | reste : des temps pris à la main sous Windows |

Dans `agents/`, ce qui est en Blood sert : `bloodstudio-copies`. Le reste ne sert qu'à l'ancienne fenêtre, à ses épreuves et au lanceur `BloodStudio-Agents` :

| Fichier | Servi par |
| --- | --- |
| `bloodstudio.mjs`, `protocol.mjs`, `workspace.mjs` | la fenêtre (`studio/native/agents.c`), `BloodStudio-Agents.*`, `jumplab` |
| `compare.mjs` | la fenêtre, `tests/compare.test.mjs` |
| `art.mjs`, `mesh.mjs` | `workspace.mjs` |
| `ui.mjs`, `index.html`, `interface.css`, `interface.js` | `bloodstudio.mjs ui` |
| `export-xml.js` | son épreuve, `offline_editor.mjs` et le zip `agents` |
