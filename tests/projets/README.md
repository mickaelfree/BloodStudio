# De vrais projets dans le studio

Un développeur arrive avec son jeu, pas avec une fiche. Ce banc prend 54 projets Roblox publics, à une révision fixe, et passe chacun par les vraies commandes du studio.

```sh
bash tools/build-tools.sh outils
build/bloodstudio-outils projets                       # reçoit ce qui manque, rejoue tout, dit les écarts
build/bloodstudio-outils projets --seul Iris           # un seul
build/bloodstudio-outils projets --sans-robot          # deux fois plus vite : le robot prend des minutes sur les plus grands
build/bloodstudio-outils projets --write               # écrit dans la liste ce qui a été vu
```

Code 0 : tout est comme la liste le dit. Code 1 : un écart, ou un projet qui n'a pas pu être reçu. Sans réseau, chaque projet absent est dit `IGNORÉ` et le banc n'est pas réussi.

- **Rien d'eux n'est dans ce dépôt** : `liste.txt` garde l'adresse, la révision, la licence écrite (MIT, Apache-2.0, MPL-2.0) et le résultat attendu. Les copies et les détails vont dans `build/projets`, ou dans `--dossier`.
- Ce sont des données. Leurs scripts ne jouent que dans le simulateur, sans réseau ni clé ; aucun de leurs programmes ne se lance.
- Git reçoit la révision exacte ; une copie changée est refusée.

## Les étapes

| Étape | Ce qui est fait |
| --- | --- |
| `import` | le projet Rojo, tel qu'il sort de Git, ou la place |
| `check`, `api` | `studio check`, `studio api check` |
| `build`, `relire` | construit deux fois, puis relu et reconstruit : les mêmes octets |
| `play` | deux joueurs arrivent, l'un part, 16 secondes, avec `bloodstudio-luau` s'il est là |
| `vm` | la même partie dans la machine en Blood, qu'un studio copié a seule |
| `robot`, `context` | le faux joueur ; la carte du code |
| `change`, `undo` | le premier bloc avance de 3, puis tout redevient comme avant |
| `add` | le kit `monnaie` |
| `desk` | la fenêtre, sans écran, en image |

| Mot | Sens |
| --- | --- |
| `refus_juste` | le projet a vraiment ce défaut, ou demande ce qu'aucun outil ne peut donner |
| `refus_faux` | le projet a raison, le studio a tort |
| `plantage` | un programme s'arrête sans réponse |
| `lent` | plus de dix secondes, ou arrêté après 150 |
| `mensonge` | la réponse dit oui, et ce n'est pas vrai |
| `absent` | l'étape n'a pas de sens ici (aucun bloc), ou celle d'avant a échoué |
| `refus` | à juger par une personne |

`studio robot` répond 0 dès qu'il a joué : les défauts qu'il accuse ne sont pas jugés ici.

## Avant les corrections (base `fe79f805`)

```
étape     marche refus_juste refus_faux refus plantage lent mensonge absent
import        34           0          0    20        0    0        0      0
check         31           0          0     3        0    0        0     20
api           24           0          0    10        0    0        0     20
build         34           0          0     0        0    0        0     20
relire        34           0          0     0        0    0        0     20
play          23           0          0    10        0    1        0     20
vm            32           0          0     0        2    0        0     20
robot         24           0          0     0        0   10        0     20
context       34           0          0     0        0    0        0     20
add           34           0          0     0        0    0        0     20
change         9           0          0     1        0    0        0     44
undo           9           0          0     0        0    0        1     44
desk          34           0          0     0        0    0        0     20
```

Dans ce premier passage, la fenêtre refusait 15 jeux en répondant 0 : le banc ne le voyait pas, ils sont comptés `marche`. Le seul `mensonge` venait du banc : il annulait après un changement refusé, et `undo` rendait alors autre chose. Il est corrigé.

## Après

| Étape | marche | refus_juste | refus_faux | plantage | lent | mensonge | absent |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `import` | 53 | 1 | 0 | 0 | 0 | 0 | 0 |
| `check` | 49 | 4 | 0 | 0 | 0 | 0 | 1 |
| `api` | 38 | 14 | 1 | 0 | 0 | 0 | 1 |
| `build` | 53 | 0 | 0 | 0 | 0 | 0 | 1 |
| `relire` | 53 | 0 | 0 | 0 | 0 | 0 | 1 |
| `play` | 30 | 17 | 4 | 0 | 2 | 0 | 1 |
| `vm` | 49 | 0 | 0 | 0 | 4 | 0 | 1 |
| `robot` | 42 | 0 | 0 | 0 | 11 | 0 | 1 |
| `context` | 53 | 0 | 0 | 0 | 0 | 0 | 1 |
| `change` | 17 | 0 | 0 | 0 | 0 | 0 | 37 |
| `undo` | 17 | 0 | 0 | 0 | 0 | 0 | 37 |
| `add` | 53 | 0 | 0 | 0 | 0 | 0 | 1 |
| `desk` | 53 | 0 | 0 | 0 | 0 | 0 | 1 |

`change` n'a pas de sens pour 37 projets : leurs scripts font la carte en jouant.

## Les causes, par nombre de projets

| Projets | Cause | Maintenant |
| --- | --- | --- |
| 23 | `desk` refusait un jeu sans carte (`UNKNOWN_ZONE`) en répondant 0 : 15 au premier passage, 23 une fois les autres importés | la fenêtre s'ouvre et dit que la carte se fait en jouant |
| 14 | `import` s'arrêtait au premier paquet, sous-module ou dossier vide absent | le jeu est pris, `manque` dit quoi, et la commande à lancer |
| 11 | les faces d'un bloc inconnues du simulateur | jouées |
| 7 | `SetCoreGuiEnabled` ne faisait rien | gardé, par joueur |
| 6 | fausses accusations d'`api check` : un type du script nommé comme une classe, une valeur facultative, des octets dans un motif, un test, un module fait pour les joueurs | plus dites |
| 4 | `UserSettings()` | joué |
| 3 | `require` par un chemin | `./` `../` `@self` `@game` |
| 3 | `.toml` refusés | lus, 192 vrais fichiers comparés à Rojo |
| 2 | la machine en Blood rendait la fonction d'`ipairs` à la mémoire : plantage, ou 724 erreurs qui n'existaient pas | corrigé ; les deux machines disent la même chose, au signe près, sur 50 jeux |
| 2 | un bloc sans place ni taille écrite ne se déplaçait pas ; `Position` d'un projet Rojo perdue | déplacé ; placé |
| 2 | `check` disait absent un module que Cmdr déplace en jouant | plus dit |
| 1 chacun | `<?xml …?>` en tête, `Position` dans un XML, propriété plus récente que le studio | lus |

Un dossier nommé `mon-jeu.v2` est aussi accepté : son jeu s'appelle `mon_jeu_v2`.

## Ce que le simulateur ne fait toujours pas, compté

`UserGameSettings` n'a que ses réglages ouverts, `GuiBase3d.Color3` (4 projets) ; `GuiBase2d.SelectionGroup`, `InsertService:LoadAsset`, `TextChatMessageProperties`, `UIStroke.LineJoinMode`, `ScrollingFrame.VerticalScrollBarInset` (3) ; `Attachment.Axis`, `GetTextBoundsAsync`, `GetGuiObjectsAtPosition`, `SetStateEnabled` (2). Arrêtent un jeu : `MemoryStoreService:GetQueue`, `getfenv`, `Path2D`, `EditableImage`, `Player:WaitForDataReady` (1 chacun).

## Pas résolu

- `robot` prend de dix secondes à plus de 150 sur 11 projets ; `last-bus-home` demande plus que la mémoire permise à une partie.
- Ce que Roblox fait de `BoolValue.Value = objet` n'est pas su : `api check` le dit faux, le simulateur continue avec un avertissement.
- Un script mis au premier plan d'un `Actor` par un clone est encore accusé (`rcs-rojo`).
- `wally install` reste à lancer par le développeur : sans ses paquets, un jeu s'arrête là où il les demande.
- Les jugements `juste` et `faux` sont ceux d'une seule lecture.
