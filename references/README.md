# Ce que les autres font mieux

55 dépôts et 20 fichiers de Rustudio, lus pour savoir quoi améliorer ici. Rien n'en est installé, lancé ni copié dans le produit.

- `projets.blood` : une ligne par dépôt, avec la révision, la licence, ce qui a été lu et la décision.
- `rustudio.blood` : les 20 fichiers, ce que nous avons à la place, l'écart et l'épreuve à écrire.
- `essais.blood` : les écarts qui se montrent dans un petit jeu.

```sh
cd references && blood check && blood test            # refuse une décision sans révision, licence, lecture ou preuve
blood build --release references.main --opt 2 -o ../build/references && cd ..
build/references                                      # le registre
build/references essais                               # « ouvert » ou « fermé » pour chaque écart jouable
```

**Joué** : montré par un vrai jeu. **Lu** : vu dans le code, pas encore essayé.

## Les dix écarts

| | Écart | Preuve | Tâche |
| --- | --- | --- | --- |
| 1 | **Une faute de frappe passe partout.** `part.Anchord = true` ne fait aucune erreur : `check`, `play` et `note` ne disent rien. Dans Roblox, le script s'arrête. | Joué : E1. `studio/sim/existing_world.blood:336`. Référence : `UnknownProperty` de Luau, classes parentes de rbx-dom. | **À créer** : un contrôle des noms dans `studio check`, et une erreur dans le simulateur |
| 2 | **Un appel Roblox mal traduit, et `check` dit oui.** En Blood sans `//! luau`, le traducteur connaît une liste fixe de méthodes. `FireAllClients` y est : bien traduit. `GetDataStore` et `SetAsync` n'y sont pas : ils reçoivent un point au lieu de deux-points, et le jeu s'arrête, avec le message « table index is nil » et une ligne qui n'est pas celle du fichier écrit. | Joué : E2. `studio/transpile/script_emit.blood:24`. Référence : `FunctionRequiresSelf` de Luau. | **À créer** : traduire juste, ou refuser avec la ligne |
| 3 | **Après un arrêt brutal du serveur, le joueur perd toute sa visite.** Le verrou tient 300 s, le kit attend 40 s, puis joue sans jamais sauver, même une fois le verrou périmé. ProfileStore prévient l'autre serveur et reprend la main après environ 40 s. | Joué : E3, encore sans sauvegarde à 360 s. `kits/sauvegarde/code/shared/SauvegardeSettings.blood`. | **À créer** : reprise du verrou dans `kits/sauvegarde` |
| 4 | **Le serveur voit ce qu'un client change chez lui** : bloc, attribut. Un jeu peut passer ici et casser dans Roblox. | Joué : E4. Référence : `replicate.rs`, et les 34 tests à plusieurs joueurs de Rustudio. | `clients-isoles` |
| 5 | **Les tables des messages arrivent trop entières.** Roblox perd les clés en texte d'une liste et change une clé nombre en texte. | Joué : E5. `studio/sim/existing_classes.blood:379`. Référence : `remote_xfer.rs`, `remote.md`. | `clients-isoles` |
| 6 | **Les événements différés ne sont pas simulés.** Les modèles de place de Roblox sont en `Deferred` : l'ordre des scripts y change. | Joué à la main, voir plus bas. Référence : `deferred.md`. | `clients-isoles`, ou une tâche après elle |
| 7 | **Aucune limite.** Un message léger de 10 240 octets arrive (limite 1000), 5000 messages passent en une image (environ 500 par seconde), 5 Mo se sauvent (limite 4 Mo), un client lit la sauvegarde. | Joué : E7 ; les 5 Mo à la main. Référence : `UnreliableRemoteEvent.yaml`, `error-codes-and-limits.md`. | `clients-isoles` ; utile à `studio-robot` |
| 8 | **Le serveur MCP en Blood existe déjà** : `pkg/mcp`, son transport stdio et son client, à la version 0.0.29 que nous utilisons. Il sait aussi le protocole de 2026 ; notre serveur Node s'arrête à 2025-06-18. | Lu : étiquette `v0.0.29` du dépôt Blood, `agents/protocol.mjs`. Pas encore construit ici. | `mcp-blood` |
| 9 | **Une liste d'épreuves toute faite pour la VM** : 58 fichiers de conformité de Luau (motifs, boucles, coroutines, `buffer`, tri…). | Lu : `tests/conformance` de Luau, licence MIT. | `vm-blood`, comme témoin |
| 10 | **Réduire un modèle abîme sans le dire.** `limit_tris` fond les points par cases de plus en plus grandes, puis rend une boîte. Aucune mesure de l'erreur. meshoptimizer rend l'erreur avec le résultat. | Lu : `sculta/src/lowpoly.blood:100`, `meshoptimizer.h` 505-519. | `vehicule-3d` |

## Suite

- **30 pas par seconde au lieu de 60** : 58 `Heartbeat` en deux secondes. Joué à la main ; `StepFrequency.yaml` et `fixed_sim.rs` disent 60. Pour `clients-isoles`.
- **L'autre moteur du simulateur efface une sauvegarde** quand `UpdateAsync` rend `nil` ; Roblox ne change rien. Lu : `studio/sim/runtime.blood:452`. L'écart 2 empêche aujourd'hui d'y arriver.
- **Recherche dans un grand jeu** : `is:BasePart Anchored=false`, pages avec total. Modèle : `query.rs` et `tree.rs`. Pour `etat-jeu`.
- **Journal qui survit à une coupure** : une marque de fin et une somme par changement, comme le WAL de SQLite. Pour `etat-jeu`.
- **Plusieurs temps pour un même fait** : pas, seconde de jeu, ordre d'écriture, comme Rerun. Pour `rejouer`.
- **Bloodshot vise Blood 0.0.30**, nous sommes en 0.0.29. Pour `films-bloodshot`.

Écart 6 à la main : un jeu dont `tree.txt` donne `SignalBehavior Enum 2` à Workspace. Le script branche un `BindableEvent`, l'envoie, puis écrit « after ». Notre simulateur écrit « handler » puis « after » ; en `Deferred`, c'est l'inverse.

## Limites

- Les règles de Roblox viennent de sa documentation et des tests de Rustudio. Aucun essai n'a été fait dans le vrai Roblox.
- Les grands fichiers n'ont été lus qu'en partie : les lignes lues sont écrites. Une ligne « à lire » n'a pas été lue, même si sa révision et sa licence sont connues.
- Fichiers et lignes d'ici : révision `20881b5`.
