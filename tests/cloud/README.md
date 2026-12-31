# Faux Roblox local

`lune run tests/cloud/server.luau PLACE.rbxl [PORT] [PLACE_ID]` imite Open Cloud sur `127.0.0.1`. La première ligne affichée est l'adresse. Sans port, un port libre est choisi. La place vaut `123456` par défaut.

```sh
export STUDIO_ROBLOX_URL=http://127.0.0.1:PORT ROBLOX_API_KEY=fake-key
```

- `PLACE.rbxl` contient toujours la dernière version. `PLACE.rbxl.versions/` garde chaque version et `state.json`. Un fichier modifié pendant l'arrêt devient une nouvelle version en ligne.
- Une autre clé donne 401, la place `403403` donne 403, une place inconnue 404. `FAKE_ROBLOX_KEY` change la clé attendue.
- Un envoi crée sa version tout de suite, même si le client n'entend jamais la réponse.

## Commandes de test

| Route | Effet |
| --- | --- |
| `POST /_test/edit?published=true` | Le corps devient une nouvelle version, comme si quelqu'un avait enregistré dans Studio. `place=ID` choisit une autre place. |
| `GET /_test/state` | Places, versions, publié ou brouillon. |
| `GET /_test/log` | Requêtes reçues. `key` dit si la clé était présente. `DELETE` lit puis vide. |
| `POST /_test/config` | `{"polls":3}` : lectures avant la fin d'une opération. `{"operationError":"texte"}` : l'opération échoue. |
| `POST /_test/fault` | Prépare une panne, voir dessous. |
| `POST /_test/reset` | Oublie pannes, réglages et journal. Garde les versions. |

Une panne : `method`, `path` (début du chemin), `times` (1 par défaut), `skip` (requêtes à laisser passer avant), puis `status`, `headers`, `body`, `wait` (secondes), `cut` (réponse coupée au milieu, après exécution) ou `apply` (exécuter avant de répondre la panne).

```sh
curl -d '{"path":"/assets","status":429,"headers":{"retry-after":"1"}}' $STUDIO_ROBLOX_URL/_test/fault
```

`bash tests/cloud/run.sh` joue tous les cas avec le vrai `curl`.
