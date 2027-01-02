# D'une page d'idée à plusieurs jeux

```sh
build/studio plan jeu idee.txt games/NOM         # une idée : le jeu entier, ses prix, joué et noté, et ce qui lui manque
build/studio plan jeu games/NOM                  # après un changement de sa fiche : refait, joué et noté encore
build/studio plan change games/NOM "le boss est trop dur" --write   # ce changement dans la fiche, le jeu refait et prouvé
build/studio plan banc                           # ce qu'un agent neuf lit et écrit pour les cinq jeux d'essai
build/studio plan idee.txt build/plan            # des fiches et des tâches ; rien n'est lancé
build/studio plan idee idee.txt                  # une seule idée : sa fiche, ses promesses, les kits prêts ; n'écrit rien
build/studio plan mots idee.txt build/plan/fiches/NOM.fiche   # les gestes et les mots de l'idée qu'une fiche garde, sans faire le jeu
build/studio plan usine build/usine build/plan   # fait, joue et juge tous les jeux de ces fiches
build/studio plan verifie games/NOM --plan build/plan   # est-ce fini, et est-ce le jeu demandé ?
```

Aucune de ces commandes n'appelle une IA, n'ouvre une session ni ne parle à Roblox.

## Un seul jeu

`plan jeu` écrit la fiche, règle ses prix, fait le jeu et le juge comme `verifie`. Il rend en vingt lignes : fini ou non, la note, ce qu'il faut, quatre choses qui seraient mieux, les noms que le studio a choisis à la place de l'idée, et la fiche à changer. Un dossier plein est refusé. Sortie : 0 c'est fini, 2 il reste quelque chose.

## Le banc

La mission demande : 80 sur 100 pour moins de 20 000 tokens. `plan banc` refait les pas d'un agent, écrits dans un journal (`essai/journal/`), avec les vrais programmes, dans un dossier vide qu'il jette ensuite.

- **La règle** : 1 token pour 2 octets, chaque réponse arrondie au-dessus. Mesurée sur une vraie session : sept réponses de 3 à 47 Ko, de 2,05 à 2,28 octets par token, enveloppe des appels comprise. Ce que l'agent pense n'est pas compté.
- Un jeu compte s'il a 80, sous 20 000 tokens, avec toutes ses parties, sans défaut grave, et s'il garde la moitié des mots et des gestes de l'idée.
- Les secondes vont sur la sortie d'erreur, ou dans `--temps-dans FICHIER` : la réponse, elle, est la même à chaque fois.
- `--outils DOSSIER` mesure d'autres programmes, `--journal FICHIER` d'autres pas : c'est ainsi que l'avant et l'après se comparent.

1er janvier 2027, `avant.txt` sur la base `fe79f805`, `apres.txt` sur cette version :

| Idée | Tokens | Commandes et lectures | Note | Secondes |
| --- | --- | --- | --- | --- |
| simulateur | 25 905 → 6 846 | 13 → 6 | 90 → 89 | 51 → 29 |
| combat | 26 239 → 6 963 | 13 → 6 | 84 → 83 | 94 → 51 |
| tycoon | 28 428 → 7 027 | 13 → 8 | 87 → 87 | 50 → 30 |
| obby | 28 157 → 6 942 | 13 → 6 | 83 → 83 | 51 → 32 |
| course | 28 010 → 6 670 | 13 → 6 | 87 → 89 | 76 → 47 |

« Combat » a 89 et aucun défaut avec le robot de `task/balance-stable` ; sans lui, un rocher du bord de la carte est pris pour une porte fermée.

Ces deux journaux ont été joués par un agent qui connaissait le dépôt, pas par une session neuve d'un petit modèle : voir `essai/README.md`. Plus des deux tiers de ce qui reste est `CLAUDE.md`.

### Comme un joueur le dirait

`essai/joueurs/` : cinq idées plus dures, et le même banc. `studio/demande/clear.blood` lit d'abord le texte : il répare les fautes de frappe (« ramase », « ya des lou ») et met l'anglais en français, dans l'ordre du français. Ce qu'il a lu autrement est dit. Un mot juste n'est jamais changé : une épreuve relit les quarante idées et les guides du dépôt.

| Idée | Tokens | Note | Gestes joués | Mots gardés |
| --- | --- | --- | --- | --- |
| courte (pêche) | 7 014 → 6 905 | 76 → 76 | 50 → 100 | 83 → 83 |
| avec des fautes | 7 342 → 7 013 | 90 → 90 | 70 → 100 | 54 → 100 |
| en anglais | 7 068 → 6 977 | 90 → 76 | 43 → 100 | 58 → 100 |
| deux genres | 7 262 → 7 162 | 89 → 89 | 53 → 100 | 66 → 100 |
| impossible | 7 328 → 6 098 | 90 → pas de jeu | 0 | 30 |

- **Impossible** : avant, un jeu de crayons à casser, noté 90. Maintenant `plan jeu` ne fait rien et dit les gestes que le studio ne sait pas faire.
- **76 pour la pêche** : `studio balance` ne joue pas les gestes (`action`), et conclut que personne ne gagne rien. **76 en anglais** : le visiteur de la note vide son sac une fois, au début, et ne retourne jamais au marchand : 12 points « pas essayés ». Les deux mesures sont fausses, pas les jeux.

## Changer un jeu d'une phrase

`plan change` lit la demande comme les idées, fautes et anglais compris, et en fait des lignes de la fiche : plus facile, plus dur, moins cher, plus cher, un prix, une zone ou un article de plus, un style, « les joueurs partent », « ça rame ». Sans `--write`, il montre les lignes. Avec, il garde le jeu d'avant sous un nom (`studio point`), écrit, refait, joue, note, et donne la commande de retour. Ce qu'il ne comprend pas ne change rien.

Cinq demandes sur un jeu de combat déjà fait, de la question à `studio aide` au jeu prouvé (`essai/changer/`, 2 janvier 2027, `CLAUDE.md` non compté) :

| Demande | Tokens | Pas | Note après |
| --- | --- | --- | --- |
| le boss est trop dur | 4 888 → 662 | 5 → 2 | 90 |
| ajoute une zone neige | 4 130 → 685 | 5 → 2 | 90 |
| les joueurs partent au bout de deux minutes | 5 440 → 754 | 7 → 2 | 90 |
| mets tout en pirate | 707 → 775 | 3 → 3 | 90 |
| ça rame sur téléphone | 3 296 → 468 | 4 → 2 | 90, rien à alléger |

- « Les joueurs partent au bout de deux minutes » : le premier achat d'un débutant arrivait après 3 min 45 ; son prix baisse pour qu'il arrive vers une minute. C'est un calcul : aucun vrai joueur n'a été suivi. Sans durée, ou après dix minutes, il ajoute de quoi tenir une soirée.
- « Ça rame » dit ce qui pèse et le remède, sans rien changer. Essayé seulement sur un jeu léger.
- Un jeu reçu, sans fiche, est refusé : la réponse mène à `studio context`.

## Le plan

La page est du texte libre. Un titre, ou une ligne de liste, qui dit « un obby », « une course », « un jeu »… est un jeu ; le reste vaut pour tous. Une ligne `Zones : Plage, Jungle et Volcan` donne les noms.

Le dossier reçoit `fiches/NOM.fiche`, `swarm/tasks/*.task` et `plan.json`. Chaque fiche est relue par `studio game` avant d'être rendue : elle est juste. Les prix de chaque genre sont réglés par `studio balance` ; une machine de tycoon ne coûte jamais moins que celle d'avant.

`plan.json` dit, pour chaque jeu :

- `second` : l'autre moitié du jeu, quand l'idée en a deux ;
- `gestesManquants` : chaque geste de l'idée sans sa ligne, avec la ligne à écrire ; la tâche commence par eux ;
- `fidele` : les mots que la fiche garde de l'idée, sur 100 ;
- `pasEncore` : chaque geste de l'idée que la fiche ne fait pas, avec ses mots et ce qu'il faut ;
- `choisi` : ce que la page ne disait pas ;
- `garde` : les mots de l'idée que la fiche porte ;
- `pasCompris` : chaque mot de sens qui n'a servi à rien ;
- `refuse` : ce qui n'entre pas dans la fiche ;
- `autresGenres` : un genre que l'idée mêle et que la fiche ne peut pas avoir aussi ;
- `kitsManquants` : ce qu'aucun kit ne sait faire ;
- `kitsPrets` : les kits qui sont là et que la fiche ne sait pas nommer : `studio add JEU KIT`.

### Les mots de l'idée

« Des abeilles sur des îles volantes : on récolte le miel, on le vend, et la nuit on défend la ruche contre des ours » donne `Abeille_Et_Miel` : une fiche de deux genres : objet et monnaie `Miel`, ennemi `Ours`, arène `Ruche`, zone `Île volante`, animal `Abeille`. Dit perdus : `vend` (il faut le kit `sac`) et `nuit` (le kit `nuit` le fait, à ajouter).

- `sense.blood` suit la phrase : ce qui vient après « on récolte » se prend, après « contre » se combat, après « dans » est un lieu. Il connaît des verbes et des petits mots, pas des objets. Après « on », un verbe inconnu donne quand même son objet.
- Il manque des noms ? Le plan en fait d'autres avec ceux de l'idée (`Ours énorme`). Ceux du décor ne servent qu'en dernier, et la tâche les cite, à remplacer.
- Le nom du jeu vient de deux mots de l'idée. Sans nom commun dans l'idée, le second mot vient d'une empreinte du texte.
- Deux genres dans l'idée : une fiche mêlée si `studio game` accepte cette paire et si elle garde plus de mots, ou autant quand chaque moitié a son geste et son objet. Sinon, celui dont la fiche garde le plus de mots ; ce que l'autre demandait est dit perdu et va dans `suite-NOM`. Trois genres : deux au plus.
- Un geste que la fiche ne fait pas (creuser, remplir un sac, vendre, des salles qui s'ouvrent, vu de côté, se cacher…) est perdu **même si une chose du jeu porte son nom** : un sac ne devient jamais un caillou à frapper.
- La note : mots gardés sur tous les mots, un geste absent comptant pour trois mots. « On creuse une mine bloc par bloc, on remplit son sac, on remonte vendre » avait 60, elle a 9.
- `words.blood` dit quels kits existent. Un test lit `kits/` : quand un kit arrive, il donne la ligne à changer.
- Un objet prend la forme que `studio find` trouve à son nom, jamais une forme devinée. Sinon la tâche le dit.

| Tâche | Modèle | Fichiers |
| --- | --- | --- |
| `jeu-NOM` : finir la fiche, arriver à 80 | petit | `games/NOM/` |
| `kit-NOM` : un nouveau geste, une seule fois même si deux jeux le veulent | grand | `kits/NOM/` et ses épreuves |
| `suite-NOM` : le jeu prend ses nouveaux kits | grand | `games/NOM/`, après les deux autres |

Deux tâches d'une même vague ne partagent aucun fichier. `vagues` n'en met jamais plus que `--agents N`, ni plus de 100, le plafond de `swarm/README.md` (un test compare les deux). `studio swarm DOSSIER 100` relit ces tâches. Les lancer demande l'accord du propriétaire, puis le chef.

### Les gestes de l'idée

`deeds.blood` connaît douze verbes : éteindre, planter, arroser, soigner, réparer, nourrir, brosser, nettoyer, allumer, pêcher, livrer, sauver. Chacun devient ses lignes `action`, `porter`, `remplir`, `propage`, `change`, et non plus une chose à frapper. Si l'idée ne demande ni de récolter ni de combattre, le jeu est du genre `gestes` ; dans un combat, ils vont dans la première zone.

`essai/vingt.txt`, les vingt idées faites une par une : huit demandent un de ces verbes (jardin, hôpital, sous-marin, chevaux, pompier, facteur, pirates, refuge). Avant : aucune fiche ne le faisait ; maintenant : les huit. Les jeux ont été faits et joués, toutes leurs parties passent. Les verbes ont été écrits après avoir lu ces idées : ce n'est pas une mesure indépendante. Les douze autres sont inchangées : se cacher, voter, s'habiller, poser des manèges et passer sans être vu restent perdus.

## Vérifier

`verifie` rend `"ok":true` quand la note est de 80, que les parties passent et que le jeu est celui de l'idée. L'idée et la première fiche sont lues dans la tâche `jeu-NOM` du plan (`--plan DOSSIER`, sinon `swarm/tasks/` d'ici).

- `promesses` : les gestes de l'idée, jugés par `studio demande` ; chaque geste absent ou jamais joué est dans `manque`, en premier. Quand tous se voient dans une partie, une fiche recopiée telle quelle passe. Sans `--plan`, l'idée est celle que la fiche porte, dans ses lignes `# Idée : …`.
- `fidele` : `part` sur 100, `pasEncore`, `gardes`, et `perdus` avec la raison. Un mot dont le kit est dans `studio.kits` du jeu est gardé.
- `--fiche`, dans la tâche `jeu-NOM` : les mots qui attendent un kit ne font pas échouer celui qui écrit la fiche ; `mieux` dit que le jeu n'est pas encore celui de l'idée. `suite-NOM` est jugée sans ce mot. Un mot du nom choisi par le plan ne compte pas.
- `apport` : les lignes changées depuis la fiche du plan, et `motsRendus`, les mots perdus que l'agent a remis.
- Pas fini : moins de la moitié des mots gardés ; ou une fiche recopiée alors qu'il manque des mots que personne d'autre ne fera.
- Sans tâche à lire, les deux sont `null` et `mieux` le dit.

Il manque encore des mots après une tentative : `mieux` les cite et le jeu passe. L'agent dit alors pourquoi ils n'ont pas de place.

Un mot gardé veut dire que son nom est dans le jeu, pas qu'on y fait le geste : c'est `promesses` qui le dit. Rien ne dit que le jeu est drôle.

## L'usine

```sh
build/studio plan usine DOSSIER FICHE… --coeurs 4 --memoire 4000 --temps 600 --films
```

Pour chaque fiche : le jeu, trente jours de trois joueurs, la note (six appareils et le faux joueur compris), la partie la plus courte d'un défaut grave, les images, la place et la page. `--films` ajoute la vidéo : environ cinq fois plus de calcul. `--sans-images` laisse l'icône et les vues, qui prennent 40 s par jeu : la place, la note et les trois joueurs arrivent en 4 s.

| Fichier | Contenu |
| --- | --- |
| `jeux/NOM/` | un jeu entier, à ouvrir avec les autres commandes ; `build/usine/` garde les réponses brutes |
| `index.html`, `index.json` | l'état de chaque jeu, sans heure ni date |
| `mesures.json` | temps, mémoire, attente, par étape |

- **Coupée**, même par `kill -9`, la même commande continue. Ctrl-C arrête tous les programmes de l'usine avant de rendre la main ; après un `kill -9`, ceux qui travaillaient finissent leur étape. Une étape finie n'est pas refaite. Un jeu n'apparaît dans `jeux/` qu'entier. Les octets sont ceux d'un passage sans coupure, sauf les millisecondes de `metrics.json`.
- **Un jeu raté** dit pourquoi et n'arrête pas les autres.
- **Un jeu changé à la main** n'est jamais remplacé.
- **Le budget** : une étape ne part que si cœurs et mémoire le permettent. Si la mémoire dépasse, la dernière étape partie est arrêtée, puis refaite seule. Seule, elle dépasse encore : le jeu reste, « à revoir », et le prochain passage le refait. La mémoire est regardée dix fois par seconde : un pic plus court peut échapper.
- **Un changement** de fiche, de kit ou de programme refait le jeu.

Sortie : 0 tout est bon, 2 un jeu à revoir ou raté, 3 pas fini : le temps, ou Ctrl-C.

## Les paliers

Quatre cœurs, sans vidéo, cinq genres à tour de rôle, le 1er janvier 2027 :

| Jeux | Finis | Temps | Jeux par minute | Mémoire au plus | Attente moyenne |
| --- | --- | --- | --- | --- | --- |
| 1 | 1 | 10,2 s | 5,8 | 185 Mo | 0 s |
| 10 | 10 | 36,2 s | 16,5 | 731 Mo | 9,3 s |
| 100 | 100 | 316,9 s | 18,9 | 739 Mo | 149,5 s |

Dernier palier tenu : 100. Au-delà, non essayé. Le prochain goulot est le processeur : `studio note` prend les deux tiers du travail. Refaire : `build/studio plan palier 100 DOSSIER tests/game/*.fiche`.

## Ce qui n'est pas prouvé

- Rien n'a été essayé dans Roblox.
- Trois joueurs sur trente jours : tous les genres, tir compris, par `studio balance`, `rebirth`, arbre, sac et nuits compris.
- À côté de la note, l'index dit les points **pas mesurés** et pourquoi (`nonMesures`, `pasMesure`) : 72 avec 15 points pas mesurés n'est pas 72 sur tout.
- Le plan suit la grammaire, il ne comprend pas. Les noms sont ceux de l'idée, les gestes restent ceux du genre : un verbe qui n'est pas dans `deeds.blood` y est un coup donné. Il est alors dit perdu.
- Une idée en anglais est lue par mots seulement : le rôle des choses n'est suivi qu'en français.
- Les jeux d'un palier portent d'autres noms mais viennent des mêmes fiches.
- L'essai avec de petits modèles est prêt, pas fait : [essai/README.md](essai/README.md).

## Vingt idées que personne n'avait prévues

`essai/vingt.txt` : vingt idées écrites par un agent qui n'a ouvert aucun fichier du dépôt. Les deux plans sont jugés par la même commande, `plan mots`.

| | Mots gardés | Mots perdus et dits | Idées sous la moitié | Noms de jeu différents |
| --- | --- | --- | --- | --- |
| avant (`c3eab85`) | 22 sur 157, 14 % | 5 phrases, pour 135 mots | 19 | 8 |
| à l'aveugle (`4aa3dca`), avant d'avoir lu une idée | 99 sur 157, 63 % | 58 sur 58 | 3 | 20 |
| après les avoir lues | 90 sur 150, 60 % | 60 sur 60 | 4 | 20 |

La ligne à l'aveugle est la seule mesure indépendante. La dernière est plus basse : neuf mots étaient « gardés » par des noms absurdes (`objet Vite`, `zone Limité`). Les vingt jeux ont de 90 à 92 sur 100, comme les cinq demandes figées. Une autre mesure demande vingt autres idées.

## Vingt idées de plus, souvent à deux moitiés

`essai/vingt-2.txt`, écrites avant le changement par l'agent qui l'a fait : il connaissait le code, ce n'est donc pas une mesure indépendante. Il a ensuite corrigé une phrase qu'elles ont montrée (« des sangliers viennent piétiner »).

| Fiches | Juge | Mots gardés | Note moyenne | Idées sous 50 |
| --- | --- | --- | --- | --- |
| avant | ancien | 92 sur 150, 61 % | 60 | 2 |
| après | ancien | 91 sur 150, 60 % | 59 | 4 |
| avant | nouveau | 84 sur 150, 56 % | 42 | 13 |
| après | nouveau | 89 sur 150, 59 % | 48 | 11 |

Six fiches sur vingt sont mêlées. Avec l'ancien juge, rien ne monte : il comptait un sac ou une porte comme gardés. Les gestes manquants sont dits, pas ajoutés : la note baisse parce que le juge est plus dur, pas parce que les jeux sont moins bons. Le nouveau juge seul se compare à lui-même.

Les vingt jeux faits par l'usine ont de 75 à 89 sur 100. Trois sont sous 80, tous des tycoons : la même fiche qu'avant pour deux d'entre eux.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `words.blood` | les mots reconnus, les noms proposés, les kits manquants |
| `idea.blood` | la page lue, le genre, le nom |
| `sense.blood` | les choses de l'idée et ce qu'on en fait |
| `deeds.blood` | les gestes de l'idée et leurs lignes |
| `faith.blood` | les mots gardés et les mots perdus |
| `fiche.blood` | la première fiche |
| `tasks.blood`, `plan.blood` | les tâches, leurs vagues, le dossier |
| `usine.blood` | les étapes, le budget, la reprise |
| `machine.blood` | programmes, mémoire, cœurs |
| `result.blood`, `index.blood` | ce qu'on sait d'un jeu, l'index |
| `judge.blood` | `verifie` |
| `one.blood` | `jeu` |
| `bench.blood` | `banc` |
| `change.blood` | `change` |
| `palier.blood` | `palier` |
