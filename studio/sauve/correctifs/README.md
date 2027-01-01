# Correctifs pour des dossiers tenus par d'autres

À appliquer dans l'ordre, puis `make game-tools`. Chacun se vérifie par `git apply --check FICHIER`.

| Fichier | Ce qu'il change | Son épreuve |
| --- | --- | --- |
| `1-sim.patch` | dans une partie : `date 2027-10-31 20:00`, `date +8h`, `save Ana v1`, `expect-save Ana Money.Amount 50`. Un nom en nombre revient en texte d'un DataStore, comme la documentation de Roblox le dit | `blood test sim` (`saves_tests.blood`), et la partie `Veille` du kit `evenements` |
| `2-forge.patch` | `save Ana v1` lit `saves/v1.json` ; `check` dit ce que perdent les anciens joueurs (`saves`) ; `rollback` s'arrête et dit ce que l'ancienne version ne lira pas, `--lu` passe outre ; `push` rappelle la copie de sécurité | `blood test sim` (`save Ana v1`), `blood test forge` |

`1-sim.patch` seul compile, mais son épreuve a besoin du second pour `save Ana v1`.
