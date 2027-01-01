# cloud : Roblox Open Cloud

La clé vient de [`compte`](../compte/README.md) : `ROBLOX_API_KEY`, sinon celle gardée sur cet ordinateur. Une seule fonction, `way` dans `transport.blood`, choisit le programme qui parle HTTPS, avec `HTTPS_PROXY` et les certificats du système :

| `STUDIO_HTTPS` | Programme |
| --- | --- |
| absent ou `curl` | la commande `curl` |
| `/chemin/complet/bloodstudio-https` | le programme de [`https/`](https/README.md), tout en Blood |

`curl` reste le choix par défaut : les auteurs de Blood 0.0.29 écrivent que leur TLS n'est pas audité et ne doit pas servir en production. Confier une vraie clé au programme Blood est une décision du propriétaire.

| Fonction | Requête | Permission de la clé |
| --- | --- | --- |
| `latest` | `GET /assets/v1/assets/{place}/versions` | `asset:read` |
| `download`, `download_version` | `GET /asset-delivery-api/v1/assetId/{place}[/version/{n}]`, puis le fichier sans la clé | `legacy-asset:manage` |
| `assets` | la même, pour des formes et des images, plusieurs à la fois | `legacy-asset:manage` |
| `upload` brouillon | `PATCH /assets/v1/assets/{place}`, puis `GET /assets/v1/operations/{id}` | `universe-places:write` |
| `upload` publié | même requête | `universe:publish` |
| `rollback` | `POST /assets/v1/assets/{place}/versions:rollback` | `universe-places:write` |
| `history` | la même que `latest` : vingt versions, leur date, et celle que les joueurs voient | `asset:read` |
| `passport` | `POST /api-keys/v1/introspect`, la clé dans le corps | aucune |
| `person_named`, `person_numbered`, `experiences`, `experiences_numbered`, `universe_of` | pages publiques de `users`, `games` et `apis.roblox.com` | sans la clé |
| `create` | `POST /universes/v1/universes/create`, puis `PATCH /cloud/v2/universes/{u}/places/{p}` pour le nom | `universe:write`, `universe.place:write` |

- Une lecture qui reçoit 429 ou 503 attend `retry-after` (60 s au plus ; sans cet en-tête, 5 s ou 1 s), quatre fois au plus. Une écriture n'est jamais renvoyée.
- `unknown: true` : la modification a peut-être eu lieu. Vérifier avec `latest` avant de recommencer.
- Aucune redirection n'est suivie. Un fichier vient seulement de `https://*.rbxcdn.com` ou `https://*.roblox.com`.
- Avec `curl`, l'envoi passe par `sh`, pour donner à `curl` ses options et le fichier sur deux tuyaux. Il ne marche donc pas sous Windows sans `sh`. Le programme Blood n'a pas besoin de `sh`.
- L'attente entre deux lectures lance la commande `sleep`, par les deux voies.

`STUDIO_ROBLOX_URL=http://127.0.0.1:PORT`, ou `https://127.0.0.1:PORT`, vise le faux Roblox de [`tests/cloud`](../../tests/cloud/README.md). Une autre valeur est refusée.

`cd studio && blood test cloud` joue les mêmes cas par les deux voies, en clair et avec TLS, et vérifie que le serveur a vu les mêmes demandes. Il faut `make game-tools` avant. Sans `curl`, Blood est joué seul et le test le dit.

À confirmer au premier essai réel : si `download` rend le dernier brouillon ou la dernière version publiée, si `rollback` crée une version publiée, et l'effet de `isPublish: false` dans `create`.
