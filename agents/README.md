# agents : plusieurs IA sur un jeu, et ce qu'elles ont changé

L'ancien serveur Node qui vivait ici est remplacé par [`build/studio mcp`](../studio/mcp/README.md). Il reste ce que ce serveur-là ne fait pas : comparer deux copies.

```sh
cd agents && blood build --release copies.main --opt 2 -o ../build/bloodstudio-copies
build/bloodstudio-copies JEU COPIE_A COPIE_B
```

Une IA fait sa copie avec l'outil `copy`, y travaille, et cette commande dit qui a changé quoi depuis le jeu de départ. Rien n'est écrit, rien n'est réuni : on reprend soi-même ce qu'on garde.

La réponse est une ligne de JSON, 64 Ko au plus :

- `changes`, `conflicts` : combien de fichiers ont changé, et combien ont été changés différemment des deux côtés.
- `files` : les conflits d'abord. `who` vaut `A`, `B`, `les deux pareil` ou `conflit` ; `a` et `b` valent `pareil`, `ajouté`, `retiré` ou `changé`. `from_a` et `to_a` donnent la première ligne qui diffère, avant et après ; `from_b` et `to_b` de même. Un fichier qui n'est pas un texte donne ses octets.
- `more` : combien de fichiers changés ne sont pas montrés.
- `revision` : change dès qu'un octet change dans un des trois dossiers.

Code 0, ou 2 avec `error` : deux fois le même dossier, un dossier sans `studio.game` ni `*.project.json`, un lien, un lien dur, plus de 25 000 fichiers ou de 256 Mio. `build/` et ce qui commence par un point sont laissés de côté. Une lettre invisible, ou qui retourne le texte, est écrite avec son numéro.

## Preuves

`cd agents && blood test`, après `make game-tools`. Huit épreuves sur la comparaison. Quatre lancent `studio mcp` et gardent ce que seules les épreuves de Node montraient : les octets d'un fichier Windows, trois IA à la fois, un projet Rojo jusqu'à la partie jouée, une image abîmée. S'il manque un programme, l'épreuve écrit `IGNORÉ`, avec `--show-output` : ce n'est pas une réussite.

## Où sont passées les épreuves de Node

| Fichier de `tests/` | Ce qu'il montrait est maintenant dans |
| --- | --- |
| `protocol`, `portable` | `studio/mcp` : `era_tests`, `safety_tests`, `client_tests`, `node_tests` |
| `workspace` | `studio/mcp/safety_tests` ; ici, `promises_tests` ; la lecture d'un projet, `studio/rojo` |
| `compare` | ici, `compare_tests` |
| `transpile-mcp` | `studio/temoins/transpile_tests`, et l'exemple du registre de `studio/mcp` |
| `photo` | `studio/temoins/photo_tests` ; ici, `promises_tests` |
| `mesh-mcp`, `audio-mcp`, `art-mcp`, `ui-mcp` | `studio/mcp/register_tests`, `studio/temoins` |
| `drafts` | rien : la liste `bloodstudio.drafts.json` n'existe plus, `copy` prend tout le jeu |
| `export-xml`, `ui` | rien : la page web n'existe plus ; `build/studio desk` ouvre un jeu à la main |

## Différences avec Node

- `compare.mjs` savait si le jeu avait changé **depuis** la copie. Ici la comparaison se fait avec le jeu d'aujourd'hui : un changement fait dans le jeu après les copies est vu comme `les deux pareil`.
- `copy` enlève de `studio.game` les lignes `place` et `version` : elles sont vues comme `les deux pareil`.
- `render_photo` de Node refusait de remplacer une image. Celui d'ici la refait, et l'enlève avant de travailler : si le travail est refusé, l'ancienne n'est plus là.
- La copie se fait une à la fois pour un même jeu. La deuxième IA reçoit « Recommencer ensuite ».

## À brancher par le chef

`brancher.patch` change ce qui parlait encore de Node hors de ce dossier. Une fois appliqué, l'effacer avec ce paragraphe :

```sh à la main
git apply agents/brancher.patch
git rm .github/workflows/agents.yml BloodStudio-Agents.cmd BloodStudio-Agents.command BloodStudio-Agents.desktop tests/test_native_agents.py tools/agent_bench.mjs tools/offline_editor.mjs tools/package_agents.py tools/playtest.luau tools/run_pipeline.py agents/brancher.patch
```
