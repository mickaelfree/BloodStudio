# stats : les chiffres d'un jeu publié

```sh
studio stats games/NOM                  # place lue dans studio.game
studio stats games/NOM PLACE_ID --days 7 --until 2027-01-31
studio stats games/NOM --offline        # remet les derniers chiffres, sans Roblox
```

Lecture seule. Chiffres publics et chiffres privés sont deux parties séparées, chacune avec l'heure de sa lecture (`read`, UTC). Les parties simulées de `studio make` restent ailleurs dans `metrics.json`. `origin` vaut `roblox`, ou `essai` avec un faux serveur, et la page le dit.

Les chiffres vont dans `build/stats.json`, sous `roblox` dans `build/metrics.json`, et dans la partie « Sur Roblox » de `build/NOM.html`. `studio make` refait ces deux derniers fichiers : `--offline` les complète ensuite.

| Chiffres | Requête | Clé |
| --- | --- | --- |
| Jeu de la place | `GET apis.roblox.com/universes/v1/places/{place}/universe` | aucune |
| Visites, joueurs, favoris | `GET games.roblox.com/v1/games?universeIds={u}` | aucune |
| Votes | `GET games.roblox.com/v1/games/votes?universeIds={u}` | aucune |
| Revenus, retour, durée, performance | `POST apis.roblox.com/analytics-query-api/v1/universes/{u}/metrics`, puis `GET` du chemin reçu | `ROBLOX_API_KEY`, droit `universe.analytics:read` |

- Chaque période est comparée à la même durée juste avant. Pour juger une version sortie le jour J, `--days N --until` J+N-1 compare avant et après.
- Un retour à 1, 7 ou 30 jours s'arrête 1, 7 ou 30 jours plus tôt : les derniers joueurs n'ont pas encore pu revenir.
- Un vrai zéro est un chiffre : il est écrit 0. Une série sans aucun jour va dans `empty`, « pas encore de données ».
- `latest` : dernier jour reçu, quand Roblox n'a pas fini les derniers.
- Si une partie ne peut pas être lue, la dernière connue du même jeu reste, avec son heure. Si la place change de jeu pendant la lecture, rien n'est gardé.
- `days` compte les jours reçus. Roblox peut omettre un jour sans activité. Les prévisions (`Projected`) sont ignorées.
- `look` : plus mauvais d'un cinquième ou plus que la période d'avant. Rien n'est lancé.
- `ok: false`, statut 2 : un chiffre demandé manque, `missing` dit pourquoi. Les autres sont gardés ; si rien n'est lu, les fichiers ne changent pas.
- Une limite (429) ou une panne courte (503) est attendue quatre fois au plus, 60 s au plus chacune, cinq minutes en tout.

Test : `blood test stats` construit le vrai programme et le lance contre un faux Roblox, en Blood (`fake_tests.blood`, `program_tests.blood`). `STUDIO_ROBLOX_URL=http://127.0.0.1:PORT` vise ce serveur ; une autre adresse est refusée.

**Jamais essayé avec le vrai Roblox.** À confirmer avec la clé du propriétaire : les noms des champs reçus, l'échelle des taux (0,2 ou 20 pour 20 %), l'unité de `DailyRevenue` (Robux, sans doute).
