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

## Le même serveur en Blood

`witness/` est ce serveur, en Blood, avec HTTPS. Il accepte les mêmes arguments, routes et commandes, et l'ancienne suite `run.sh` passe contre lui.

```sh
cd tests/cloud/witness && blood build --release witness.main --opt 2 -o ../../../build/cloud-proof/witness
build/cloud-proof/witness PLACE.rbxl [PORT] [PLACE_ID]
```

Il affiche trois lignes : l'adresse HTTP, l'adresse HTTPS, et le fichier de l'autorité à mettre dans `SSL_CERT_FILE`. Les certificats et leurs clés sont refaits à chaque départ ; aucune clé n'est écrite. `WITNESS_IDLE=60` l'arrête après 60 secondes sans visite.

En plus dans les routes : l'examen de la clé (`/api-keys/v1/introspect`), le compte public `ana_01` (156) et le groupe 666 avec leurs expériences, une par page, les votes, et les chiffres de l'expérience 777 (`figures.blood`), toujours les mêmes. Une page publique qui reçoit la clé dans un en-tête répond 400.

En plus dans `/_test/config` : `papers` (la réponse de l'examen de la clé, en JSON), `certificate` (`expired`, `future`, `other`, `stranger`, `named` pour `maison.invalid`) et `tunnel` (répondre comme un proxy, sans rien laisser sortir). En plus dans une panne : `raw` (la réponse, signe par signe), `early` (répondre avant le corps), `chat` (changer de clés TLS pendant un envoi), `rude` (partir sans l'au revoir de TLS).

`witness/tattle.blood` prend la place de `curl` ou de `git` dans `PATH` et note qu'on l'a appelé : c'est ainsi que `blood test cloud` montre que les commandes locales n'appellent personne.
