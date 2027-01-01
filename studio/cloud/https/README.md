# https : une demande HTTPS en Blood

`bloodstudio-https` prend la place de `curl` pour `studio/cloud`. Il ne dépend que de la bibliothèque C du système : pas d'OpenSSL.

```sh
cd studio/cloud/https && blood build --release https.main --opt 2 -o ../../../build/bloodstudio-https
export STUDIO_HTTPS=$PWD/../../../build/bloodstudio-https
```

Ce paquet est seul, hors de `studio/workspace.blood` : ni `cloud` ni `forge` ne reçoivent le droit d'ouvrir une connexion.

## À savoir avant d'y confier une clé

Le TLS vient du paquet `tls` de Blood 0.0.29, couche `tls.Unaudited`. Ses auteurs écrivent : « early pre-alpha and unaudited. Do not use it in production. »

- TLS 1.3 seulement. Un serveur limité à TLS 1.2 est refusé (35). On ne sait pas encore si tous les serveurs de Roblox et de son réseau de fichiers acceptent TLS 1.3.
- Le certificat est toujours vérifié : chaîne jusqu'à une autorité du système ou de `SSL_CERT_FILE`, dates, nom. Aucune option ne l'évite.
- Les certificats révoqués ne sont pas reconnus (ni OCSP ni CRL). `curl`, avec les réglages de ce dépôt, ne les cherche pas non plus.
- Une adresse `http://` n'est acceptée que pour `127.0.0.1`. Aucune redirection n'est suivie.
- Proxy : `http://[nom:mot@]hôte[:port]`, avec `NO_PROXY`. Une autre sorte de proxy est refusée, jamais contournée.

## Demande

Sur l'entrée standard : des lignes `nom valeur`, une ligne vide, puis le corps. Noms : `method`, `url`, `key`, `auth` (valeur entière de `Authorization`), `content`, `gzip`, `limit` (octets de réponse), `connect` et `most` (secondes). La clé n'est ni dans les arguments, ni dans l'environnement de ce programme, ni sur le disque.

Sur la sortie : la réponse, comme `curl --include`. Rien d'autre n'est écrit, même en cas d'erreur.

| Sortie | Sens |
| --- | --- |
| 0 | réponse entière, quel que soit son statut HTTP |
| 2, 3 | demande ou adresse refusée |
| 5, 6, 7 | proxy, nom ou connexion : rien n'est parti |
| 8 | réponse qui n'est pas du HTTP/1.1 clair |
| 18, 52, 56 | réponse coupée, absente, connexion perdue |
| 28 | trop long |
| 35, 60, 77 | TLS, certificat refusé, autorités illisibles : rien n'est parti |
| 55 | demande non envoyée en entier |
| 63 | réponse trop grande |

## Écarts connus avec curl

- Des champs après un corps découpé sont ignorés ; `curl --include` les mélange au corps.
- Une réponse coupée dans ses en-têtes donne 56 ; `curl` donne 0, et `cloud` la refuse ensuite.
