# cloud : Roblox Open Cloud

La clé est lue dans `ROBLOX_API_KEY`. Le transport est la commande `curl`, avec `HTTPS_PROXY` et les certificats du système.

| Fonction | Requête | Permission de la clé |
| --- | --- | --- |
| `latest` | `GET /assets/v1/assets/{place}/versions` | `asset:read` |
| `download`, `download_version` | `GET /asset-delivery-api/v1/assetId/{place}[/version/{n}]`, puis le fichier sans la clé | `legacy-asset:manage` |
| `assets` | la même, pour des formes et des images, plusieurs à la fois | `legacy-asset:manage` |
| `upload` brouillon | `PATCH /assets/v1/assets/{place}`, puis `GET /assets/v1/operations/{id}` | `universe-places:write` |
| `upload` publié | même requête | `universe:publish` |
| `rollback` | `POST /assets/v1/assets/{place}/versions:rollback` | `universe-places:write` |
| `create` | `POST /universes/v1/universes/create`, puis `PATCH /cloud/v2/universes/{u}/places/{p}` pour le nom | `universe:write`, `universe.place:write` |

- Une lecture qui reçoit 429 ou 503 attend `retry-after` (60 s au plus ; sans cet en-tête, 5 s ou 1 s), quatre fois au plus. Une écriture n'est jamais renvoyée.
- `unknown: true` : la modification a peut-être eu lieu. Vérifier avec `latest` avant de recommencer.
- Aucune redirection n'est suivie. Un fichier vient seulement de `https://*.rbxcdn.com` ou `https://*.roblox.com`.
- L'envoi passe par `sh`, pour donner à `curl` ses options et le fichier sur deux tuyaux. Il ne marche donc pas sous Windows sans `sh`.

`STUDIO_ROBLOX_URL=http://127.0.0.1:PORT` vise le faux Roblox de [`tests/cloud`](../../tests/cloud/README.md). Une autre valeur est refusée. Test : `bash tests/cloud/run.sh`.

À confirmer au premier essai réel : si `download` rend le dernier brouillon ou la dernière version publiée, si `rollback` crée une version publiée, et l'effet de `isPublish: false` dans `create`.
