# Garde : tout le studio rejoué

1er janvier 2027, base `851c22e`, machine neuve (Linux, 4 cœurs, 15 Go), Blood 0.0.29. Travail de contrôle : rien n'est corrigé ici.

**Résultat : `make check` est rouge, donc `make test` aussi.** Un essai est faux à chaque fois (défaut 1), deux dépassent 30 s quand toute la suite tourne (défaut 4), un est instable (défaut 5). Tout le reste passe.

## Rejoué sur la base suivante

Après la fusion de `3f8b8d9`, studio reconstruit, les défauts ont été relancés, sauf ce que la table dit « pas rejoué ». Les suites entières ne l'ont pas été : le tableau ci-dessous vaut pour `851c22e`.

| Défaut | Sur `3f8b8d9` |
| --- | --- |
| 1, 3, 6, 7 | toujours là ; 3 touche aussi les nouveaux kits `clients`, `nuit` et `tours` |
| 2 | corrigé pour `studio theme` (0 fichier changé après l'arrêt, 6 sur 6) ; **reste** pour `studio plan usine` |
| 4 | pire : `plan.a page of ideas…` prend 38 s et `plan.a factory that is killed goes on…` 31 s, quatre essais lancés ensemble |
| 5 | revenu, même message |
| 8 | le refus de `--online` est toujours là ; le reste n'a pas été rejoué |
| 9 | pas rejoué |
| 10 | corrigé dans `lang` et `stats` ; `plan` pas rejoué |

Les numéros de ligne plus bas sont ceux de `851c22e`.

Les cibles de `make` ont été jouées morceau par morceau, pas d'un seul appel. Les durées sont des ordres de grandeur : deux morceaux tournaient souvent ensemble, et la suite VM partageait la machine avec d'autres essais.

## Le tableau

| Morceau | Résultat | Secondes |
| --- | --- | --- |
| `tools/cloud-setup.sh` | bon | 31 |
| `make game-tools` ; `native` ; `art` | bon | 300 ; 62 ; 19 |
| studio : `blood check` ; `lint` | bon, des conseils de lint | 12 ; 13 |
| studio : `blood test` | **10 ratés sur 1468** : 1 vrai, 9 dépassements sur une machine surchargée, non retenus | 1169 |
| studio : `blood test --engine native --release` | **4 ratés sur 1468** : défauts 1, 4 et 5 | 913 |
| les 4 ratés, relancés seuls avec `--timeout 120` | 3 bons, 1 raté (défaut 1) | 49 |
| art, https, witness, references, passage, `bench --check-only` | bon | 14 en tout |
| ressenti, pieges, pieges-deux | bon | 17 en tout |
| `proof --all --strict` | 176 réussies, 0 ignorée, 0 ratée | 65 |
| `proof faults` | 48 fautes remises, toutes vues | 143 |
| `proof h0` | recette réussie ; 40 commandes marchent, 16 non (défaut 9) | 21 |
| `proof audit` | fini ; 12 commandes « pas mesurées » (défaut 9) | 340 |
| `tests/studio_*.sh` de `make test` : roblox, sons, stats, ux, robot, styles, find, attaques, anim, models, assets, render, film | 13 bons sur 13 | 5 à 188 chacun |
| convert, rbxlx, sim, roblox/run | bon | 8 ; 9 ; 5 ; 19 |
| tests Python, 49 fichiers, 200 essais | bon, 21 ignorés | 20 en tout |
| `xml_stats`, `check_cli`, `check_typed`, `scene/verify` | bon | 1 |
| `node --test`, 13 fichiers | bon, 3 ignorés | 5 |
| fenêtre, un par un : editor, roblox_editor, play, play_gui, boards, view, effects (ils sont sept) | bon | 2 ; 5 ; 10 ; 17 ; 4 ; 7 ; 20 |
| `compat .` ; `pack make`, `open`, `check` | bon | 37 ; 2 |

`make smoke` et `make smoke-editor` sont couverts par les lignes ci-dessus : mêmes épreuves, mêmes scripts.

### Essais ignorés

| Combien | Pourquoi | Relancés ici |
| --- | --- | --- |
| 3 node | `ROJO_BIN` n'est pas donné, alors que Rojo est dans `build/tools` | oui : bons |
| 14 Python | `BLOODSTUDIO_TEST_DISPLAY` n'est pas donné (et `BLOODSTUDIO_PREVIEW_TEST=1` pour 2) : il suffit de compiler `tests/wayland_test.c` | oui : bons |
| 3 Python | demandent `RUSTUDIO` | non |
| 1, 1, 1, 1 Python | `FIXTURES`, `SCULTA_RUSTUDIO`, Blender, une adresse IPv6 locale | non |

Donc 17 essais sur 24 sont ignorés par `make test` sans raison sur cette machine. Sept restent non prouvés.

## Les dix défauts les plus graves

**1. `make check` rouge : `api.no false alarm on the games, the kits, the examples and the tests`.** À chaque fois, VM et natif.
- Plus petit cas : `build/studio api check kits/tests/vehicule` → `Hands.blood:54 « PreferredInput » ne s'écrit pas`.
- Cause : `kits/tests/vehicule/code/client/Hands.blood:54` écrit une propriété en lecture seule pour faire semblant d'être un téléphone. L'API a raison ; la ligne manque à `TRUE_FAULTS`, `studio/api/api_tests.blood:140`.
- Venu de la fusion `939da2b` : l'essai (`7b12bb7`) vient d'un parent, la ligne (`46cf810`) de l'autre. Trouvé par l'historique des deux lignes, sans `git bisect` : le fichier n'existe pas dans le premier parent.

**2. Ctrl-C n'arrête pas le travail : il finit d'écrire dans le jeu.**
- Plus petit cas : `studio theme JEU pirate`, Ctrl-C après 0,1 s. Aucun fichier changé à l'arrêt, 39 changés 1,5 s plus tard. 6 essais sur 6 (SIGINT et SIGKILL au groupe).
- Relancé aussitôt, le thème répond « ne s'écrit pas … le jeu est revenu comme il était », pendant que l'orphelin pose bien le thème.
- Cause : `studio/forge/main.blood:450-454`, l'enfant part dans son propre groupe de processus. La branche `mcp`, `desk`, `plan` (ligne 446) a déjà `own_group: false`. Ce lancement est là depuis `4e8e35e`.
- Même chose pour `studio plan usine` : des robots et des juges tournent encore 12 s après Ctrl-C. La reprise, elle, marche.

**3. `studio add` casse `studio play` d'un jeu fait par fiche.**
- Plus petit cas : `studio game tests/game/RoyaumeMine.fiche J && studio add J quetes && studio play J` → code 2, `stat Cash = 110 (not found)`.
- Sur ce jeu, 13 kits : ameliorations, butin, collection, course, echange, evenements, mesures, obby, produits, quetes, rebirth, tutoriel, tycoon. De 10 à 14 sur cinq autres fiches (combat, obby, course, tycoon, arène).
- Cause la plus fréquente : la partie livrée avec le kit demande `Cash`, alors que la monnaie s'appelle `Or`. Quelques-unes attendent un objet absent (`tutoriel` : `Coin2`). Rien ne dit que le kit lui-même est faux.
- Possible depuis que les fiches existent (`2b669b1`). `proof kits` n'essaie qu'un jeu neuf et un jeu reçu.

**4. Deux essais trop près de la limite de 30 s.** `plan.a page of ideas gives tasks and good games` (22,5 s au calme) et `balance.simulateur: the same sums with charges…` (12 s au calme) dépassent dans la suite native lancée presque seule.

**5. `desk.what others publish on Git comes by itself…` instable.** Raté deux fois, à chaque fois au milieu d'une suite ; bon 9 fois lancé seul ou presque, dont 4 sur une machine chargée : je n'ai pas su le refaire à volonté.
- Le message des deux ratés montre que le pont est bien arrivé (701 objets) avec la mauvaise phrase.
- Cause probable, lue dans le code : deux chemins voient le même changement. Si `Desk.watch` (`studio/desk/desk.blood:226`) relit le jeu avant la réponse de Git, `Desk.heard_git` (`studio/desk/workshop.blood:182`) ne trouve plus rien de neuf et ne dit pas « Le travail des autres est arrivé ».

**6. `studio swarm` accepte une tâche active qui n'existe pas.** `studio swarm . 100 gardee` (faute de frappe) répond `ok`, et `garde` est de nouveau dans `launch` : deux agents sur la même tâche.

**7. `studio check` et `studio state` disent bon un jeu à qui il manque un module.** Enlever `code/server/Monnaie.blood` : `check` rend `ok: true, issues: []`, `state` rend 0 problème, `play` échoue partout (`Monnaie is not a member`).

**8. Un conflit de carte ne dit pas comment en sortir.** Deux copies changent le même bloc : `studio share` répond `ok: true`, code 0, « Enregistré ici, pas publié ». Un agent qui lit le code croit avoir publié. `sync` refuse aussi, sans suite proposée, et `share --online CARTE`, promis par `studio --help`, est refusé sans `STUDIO_GIT=blood`, que l'aide ne nomme pas (`studio/forge/main.blood:348`).

**9. L'audit ne mesure pas des commandes qu'il pourrait mesurer.** `balance`, `map`, `pixel`, `change`, `undo` et `redo` sont toujours refusées, faute d'un jeu ou de mots valables (`studio/proof/commands.blood` : `change GAME move none 1 0 0`, un jeu sans fiche, sans `pixels/`, sans rien à annuler). `proof audit` et `proof h0` n'en savent donc rien, et sortent pourtant en 0.

**10. Des commandes proposées ne se recopient pas.** Dans un dossier avec une espace, `lang` propose `studio add Forêt à moi langues` sans guillemets (`studio/lang/main.blood:205`), `stats` aussi (`studio/stats/main.blood:139`), ainsi que `plan` dans `suite`. `state`, `query`, `plugin` et `note` les mettent.

## Plus petits

- `studio --help` promet « Every refusal is JSON on the output » : `desk`, `plan` et `api` rendent leur aide en texte.
- `studio api check` d'un dossier vide répond `ok: true` ; les autres commandes disent que ce n'est pas un jeu.
- `studio mcp --root DOSSIER_ABSENT` démarre et répond comme si tout allait bien.
- `build/metrics.json` contient `compose_ms`, un temps d'horloge : c'est le seul fichier qui change entre deux `studio make` pareils.
- `studio query --class ""` rend tout le jeu au lieu de refuser.
- Une fiche n'accepte que quatre thèmes ; `studio theme` en a sept. Après `studio theme JEU pirate`, la fiche dit encore `theme mine`, sans perdre le thème.
- `studio` arrête au bout de dix minutes les commandes qu'il confie à un autre programme (`main.blood:453`), sans rien montrer avant la fin. Lu dans le code, pas essayé.

## Ce qui a tenu

- 60 fiches fausses ou étranges : chaque refus donne la ligne et un exemple ; rien n'est écrit.
- 88 changements au hasard, puis tout annulé et tout refait : mêmes fichiers.
- `game`, `add`, `ui`, `lang`, `balance` et `change` tués à dix moments : relancés, ils donnent le même jeu (`change` répond que la révision a changé, et le changement y est).
- 17 commandes dans deux dossiers, deux fuseaux, deux langues : mêmes octets.
- MCP : neuf chemins interdits essayés sur chaque outil, sauf `push`, `pull`, `rollback` et `make` ; rien n'est sorti de la racine.
- Onze sortes de fichiers du jeu vidés, coupés, remplis d'octets ou de 3 Mo : aucun plantage.

## Pas prouvé

- `pull`, `push`, `versions`, `rollback`, `stats` : seulement le faux Roblox des essais et les refus sans clé. Rien n'a été envoyé.
- `tools/integrate.sh`, `test-desktop`, `test-fusion` et `pack prove` n'ont pas été lancés.
- Une seule machine : les dépassements peuvent différer ailleurs.
