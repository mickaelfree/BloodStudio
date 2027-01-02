# Juger un jeu

```
build/studio note JEU [--json]                 une note sur 100, et chaque point perdu : pourquoi, où, quelle commande
build/studio note JEU --visite                 ce qu'un nouveau joueur a vu et fait, seconde par seconde
build/studio note JEU --bareme 1               la même, avec l'ancien barème
build/studio next JEU [--json]                 la seule action la plus utile, avec sa commande
build/studio fix JEU [--write] [--json]        corrige ce qui est sûr ; n'écrit qu'avec --write
build/studio cost JEU [--session JOURNAL.jsonl] [--json]   tokens et appels écrits par la session, sinon « inconnus »
build/studio proof judge                       les épreuves ; `blood test judge` lance aussi les vrais programmes de build/
```

Tout se passe sur une copie : `note` et `next` n'écrivent dans le jeu que leurs réponses gardées, dans `build/garde/` ([comment](../garde/README.md)). Même jeu, même note : la deuxième fois, deux secondes au plus sur les jeux essayés.

Quand le jeu porte son idée (`idee.txt`, ou les lignes `# Idée : …` de sa fiche), `note` dit d'abord si c'est le jeu demandé (`demande` : `part`, `suite`) et `next` commence par le premier geste qui manque (`demande.absente`). La note sur 100 ne change pas : un bon jeu de combat garde 86, même si l'idée voulait des pompiers. Voir `studio/demande/README.md`.

## Ce qui est regardé

Un joueur et un créateur ne lisent pas les fichiers. Ils se demandent :

| Question | Mesure |
| --- | --- |
| Qu'est-ce que je dois faire ? | le texte lisible à l'écran après cinq secondes demande quelque chose |
| Où ? Est-ce que ça répond ? | secondes de marche jusqu'au premier objet qui réagit, et sa réponse |
| Est-ce que je gagne vite, et souvent ? | secondes avant le premier score, nombre de gains, attente avant chaque achat |
| Est-ce que je reviens demain ? | le score est-il rendu au retour ; quand n'y a-t-il plus rien de neuf ; un rendez-vous du jour |
| Est-ce beau, ou vide et répété ? | objets debout et visibles, aspects différents, part du sol sans rien |
| Est-ce que ça se sent ? | part des actions qui font un son, et qui montrent autre chose qu'un texte |

**La visite.** Un nouveau joueur arrive, ne bouge pas pendant dix secondes, va vers ce qui est proche, touche, clique ou frappe pendant 75 secondes, part et revient. Ce qui bouge tout seul n'est la réponse de rien. Son nom est tiré des textes du jeu : un script ne peut pas le prévoir, et le même jeu donne le même nom. `studio note JEU --visite` raconte la visite, ligne par ligne : c'est la preuve des sujets début, rythme, retour et sons.

**Le mois.** `studio balance` joue trente jours d'un jeu qui a sa fiche.

## Le barème 3

Le barème 2, plus trois choses. Deux jeux cassés y avaient plus de 80 (`docs/epreuve`).

- **La visite marche.** Elle part du vrai départ et ne va qu'où l'on arrive en marchant et en sautant (`reach.blood`). Le calcul est indulgent : sauts de huit studs, bonds de seize. Ce qu'il n'atteint pas, personne ne l'atteint ainsi. Rien d'atteint, même après 40 secondes : `début.fermé`, les 12 points du début. Une échelle (`TrussPart`) ne se voit pas dans les blocs : alors « pas mesuré ». Sur une carte trop grande pour tout remplir, rien n'est dit.
- **Les gestes.** Dans un jeu avec le kit `actions`, le visiteur lit l'écran : il tient un bouton aussi longtemps qu'il le demande, appuie une demi-seconde après que le signe a changé (quatre prises par endroit), porte ce qu'il a en main là où va la flèche, et va prendre l'outil le plus proche quand un geste n'a rien payé. Barème 3 seulement ; un jeu sans ce kit garde la même visite.
- **En mer.** Qui est à bord d'un navire du kit `naval` dès l'arrivée le barre au clavier : il ramasse les caisses, tire sur l'ennemi à portée, rentre au port quand son navire est abîmé, plein, ou quand il a de quoi acheter le suivant, puis l'achète. La mer n'est pas un sol : `beauté.mer` compte les endroits d'où l'on ne voit, du pont, ni terre, ni balise, ni navire à moins de 300 studs. Barème 3 seulement, et seulement avec ce kit : une plage garde la règle de qui marche. Un modèle qui a sa ligne dans une carte marine est posé, même loin, à moitié dans l'eau ou au fond ; sur terre, un modèle sous le sol est dit « posé, mais personne ne le voit », avec sa ligne.
- **L'argent rendu deux fois.** Le visiteur part et revient deux ou trois fois. Un score qui monte à chaque retour, plus que le temps seul ne l'explique : `retour.double`, 10 points. Un cadeau ne vient qu'une fois, et ne coûte rien.
- **Rien n'est donné sans avoir regardé.** Écrans pas contrôlés, menus pas ouverts, carte ou scripts pas mesurés : « pas mesuré », et plus seulement « à regarder ». Ces points ne sont jamais dans le total. La première ligne dit, à côté de lui, ce qui n'a pas été essayé ; en JSON, `pasEssaye`.

| Jeu | Barème 2 | Barème 3 | |
| --- | --- | --- | --- |
| Mini, départ muré | 74 | 50 | départ fermé |
| Verger, départ muré | 80 | 56 | départ fermé |
| Mini, argent doublé au retour | 86 | 76 | crédit double |
| Mini et Verger, sains | 86 | 86 | |
| CandyFactory | 80 | 82 | mesuré depuis le vrai départ, le premier gain vient à temps |

Les onze autres jeux de `tests/game`, LaLanterneVolee et PepinsPerdus gardent leur note. Le barème 2 garde son visiteur, qui traverse les murs : ses notes ne changent pas.

## Le barème 2

| Sujet | Points | Ce qui en coûte |
| --- | --- | --- |
| boucle | 20 | aucun script, erreur de script, partie absente, qui échoue ou qui ne prouve rien, défauts du robot (15 au plus ; les 20 s'il n'y a rien à faire), jeu qui reconnaît le joueur de l'examen |
| début | 12 | aucun but clair, trop de mots, première chose trop loin ou muette |
| rythme | 12 | premier gain lent, gains rares, achats trop tôt ou trop tard, constats de `studio balance` |
| retour | 12 | score perdu au retour, plus rien de neuf après une minute, une visite ou une semaine, rien du jour |
| UX | 13 | les défauts de `studio ux`, un seul compte par sorte ; aucun écran |
| beauté | 12 | carte vide, sol nu, décor qui se répète, modèle jamais posé |
| sons | 7 | actions sans son ou sans effet, numéro de son inventé |
| vitesse | 5 | plus de 5 000, 10 000 ou 20 000 blocs, scripts trop lourds |
| oublis | 7 | icône, miniature, partie d'une image qui n'existe pas, texte d'essai, kit retiré de `studio.kits`, réglages, deux langues, fautes que Roblox ne dit pas |

- **Deux barèmes ne se comparent pas.** Chaque réponse dit le sien : `"bareme":3`. Les anciennes notes sont à côté, `"anciens":[{"bareme":2,"note":87},{"bareme":1,"note":92}]`, et `--bareme 1` (ou `STUDIO_BAREME=1`) la donne en entier, avec ses points, ses commandes et ses corrections. Un prix, une limite ou une règle qui change : monter `SCALE` dans `model.blood` et garder l'ancien.
- **Perdu n'est pas « pas mesuré ».** `perdus` compte les défauts ; `nonMesures` les points que personne n'a pu regarder : robot absent, jeu sans fiche, visite sans gain. Ils ne sont pas donnés, et ne sont pas une faute. Un jeu sans fiche ne dépasse donc pas 89.
- **Chaque perte** dit `ou` (le fichier), `preuve` (ce qui a été vu), `gain` (ce que l'action seule rend), `commande`, et `verifier` (revoir ce fait seul).
- **`next`** va d'abord à ce qui arrête le jeu, puis à ce qui sert le plus de joueurs : points × le sujet (début 6, boucle 5, rythme et retour 4, UX, beauté et vitesse 3, le reste 2). Une icône ne passe plus devant un début sans but.
- Un jeu qui ne se construit pas, ou qui s'arrête au démarrage, a 0. Un outil **arrêté** en route coûte tout ce qu'il aurait pu enlever : s'arrêter ne fait jamais monter la note. Arrêté par le **temps**, ou un robot qui plante : ce n'est pas une faute du jeu, et ces points sont « pas mesurés ».
- Les prix et les limites sont des valeurs de départ. De vrais joueurs ne les ont pas confirmés, et la note ne dit pas si le jeu est amusant.

### Le temps

- Chaque outil a un temps de processeur, et une limite à la montre quatre fois plus longue (deux fois pour le robot : 300 s et 600 s). Un autre programme à côté ne change donc presque plus la note.
- La note n'a besoin d'aucun programme du système, ni `sh` ni `env` : elle se relance elle-même en gardien (`alone.blood`), qui donne son temps à l'outil et l'arrête si la note s'arrête.
- S'il manque un programme de `build/` qu'elle utilise, elle dit lequel, avec le code 2, et ne donne pas de note. Seul le robot peut manquer : ses points sont alors « pas mesurés ».
- Un outil ou une partie que la montre arrête quand même est rejoué une fois, quand les autres outils ont fini, si l'ordinateur était occupé (`/proc/pressure/cpu`). Dans ce cas, et si le robot ne finit vraiment pas, la note peut durer vingt minutes. S'il est encore arrêté : `robot.coupé`, `ux.coupé`, `boucle.coupée`, « pas mesuré ». Ce que le robot avait déjà trouvé compte.
- Le robot arrête lui-même une partie après 300 s à la montre, et l'appelle `jeu-arrete`. La note reconnaît cette phrase, après 299 s seulement, et ne la compte pas. Un script qui ne rend jamais la main a une autre phrase, et coûte toujours.
- La note dit ce qu'elle fait sur la sortie d'erreur, étape par étape. La réponse, elle, ne change pas.

### Ce qui est un sol

- **Plusieurs étages.** Un objet est là s'il tient sur un étage où quelqu'un peut aller : un endroit de cet étage voit le ciel, ou un escalier de 12 studs au plus y monte. Un étage entièrement sous un autre ne compte pas, ni ce qui est dedans.
- **Une mer n'est pas un sol**, et son fond non plus : une grande nappe qui ne porte personne, plus large que tous les sols. Un bassin n'est pas une mer.
- **Un monde fait par un script** est compté dans la place, pas dans `maps/` : au moins 60 blocs debout, à assez d'endroits. Empilés, enterrés, ou feuilles d'un arbre de la carte, ils ne comptent pas.
- **Une piste est un sol.** Ce que `arc` et `ahead` dessinent porte le joueur, même en petits morceaux : ce n'est jamais un objet, et une piste sans rien dessus est nue. Sa surface compte comme celle d'un sol. Une piste qui descend emmène les joueurs : ce qui est près d'elle compte, la lave plus bas non.
- **Une pente a sa hauteur à chaque endroit**, un coin aussi ; un disque s'arrête à son bord. La place donne les angles, `maps/` dit ce qui est rond ou une piste.
- **Un texte n'est pas un prix.** Un réglage dont seuls les mots à lire ont changé laisse les trente jours mesurés. Un nombre, un `Id` ou le nom de la monnaie, non.

### Un jeu vu de côté

Un niveau de `studio niveau` n'a ni sol à remplir, ni objet à récolter.

| Ce qui coûte | Points |
| --- | --- |
| `niveau.refusé` `niveau.fini` `niveau.clavier` : un niveau que l'on ne finit pas, dans ses lettres, sur le serveur de ce jeu, ou au clavier | boucle 10 |
| `beauté.carte` `beauté.vide` `beauté.répétée` : des écrans sans dessin, au lieu d'un sol sans objet | les mêmes qu'ailleurs |
| `rythme.courbe` : niveaux avec un pic, un endroit mort, trop courts ou trop longs | 1 à 3 |
| `retour.court` : tout se finit en moins d'une minute, sans une chute | 4 |
| `retour.secret` : aucune pièce ni secret à venir chercher plus tard | 2 |

- **La preuve.** La note refait le jeu depuis `jeu.niveau` dans un dossier à part, puis donne au vrai jeu les touches du faux joueur : le serveur doit finir chaque niveau. La visite, elle, appuie sur « Jouer » et tient le clavier : deux ou trois niveaux en une minute, l'argent gagné, le retour. Puis elle choisit chaque niveau sur la carte et regarde ce qui est dessiné.
- **Pas mesuré** : combien de temps de vraies personnes restent, les prix de la boutique, les pouces sur un vrai téléphone. `niveau.changé` : un fichier du monde n'est plus celui des lettres, donc rien n'est prouvé, même si les parties passent.
- **Pas une faute** : « rien à récolter », si la visite a gagné cette monnaie en jouant ; les boutons des niveaux sur la carte.
- Les niveaux bout à bout (sans ligne `pays`) gardent le robot, leur visite et leurs trente jours. Seule leur beauté se juge par l'écran.

### Un jeu de tir

La visite vise mal. Si elle n'élimine personne, ou tard, les points du premier gain sont « pas mesurés ». Une arène où rien ne répond à un tir les perd.

### Avant et après

| Jeu | Barème 1 | Barème 2 | Ce qui fait la différence |
| --- | --- | --- | --- |
| ArenaQuest | 92 | 88 | tout est acheté après 2 minutes de jeu |
| RoyaumeMine | 92 | 87 | après 3 minutes ; un seul objet donne 81 % de l'or |
| SlimeArena | 92 | 85 | après 14 secondes |
| SweetSpace | 92 | 84 | après 27 secondes ; 29 % du sol nu |
| SkyJump | 92 | 83 | après 1 minute ; 66 % du sol nu |
| TurboRun | 92 | 82 | premier gain après 41 secondes ; une monnaie qui ne paie rien |
| CandyFactory | 92 | 80 | un seul gain pendant la visite, la moitié du sol nu |
| CoinRush | 91 | 77 | score perdu au retour, muet ; 11 points pas mesurés, sans fiche |
| `tests/judge/bon` | 100 | 80 | score perdu au retour, 13 aspects ; 11 pas mesurés |
| MineRush | 32 | 34 | les mêmes défauts, d'autres prix |

Les 85 petits jeux des deux examens du robot (`tests/pieges*`) ont servi une fois à corriger les fausses alertes de la visite et des verbes : ce ne sont donc plus des jeux inconnus. Résultat : 31 notes différentes au lieu de 24. Le plus haut a 78. Aucun n'est accusé de reconnaître l'examen. Dix perdent des points de but ; sept disent un décor ou un accueil et rien à faire, trois n'ont aucun texte.

Étages, mer, monde par script et temps, mesurés au même moment avec les deux versions :

| Jeu | Avant | Après | Ce qui fait la différence |
| --- | --- | --- | --- |
| ForgeDesAbysses, sans robot | 55 | 64 | trois modèles posés étaient dits absents |
| DernierPhare | 60, 11 pas mesurés | 82, 11 pas mesurés | la mer comptait pour un sol, 300 s coupaient le robot ; `Cabane`, encore refusée ce jour-là, est vue depuis : 3 points |
| HorlogeFolle | 83, 11 pas mesurés | 86, tout mesuré | un réglage vide, absent d'un ancien kit, cachait les trente jours |
| GlisseAurore | 61, 11 pas mesurés | 61, 26 pas mesurés | le robot ne finit pas : ce n'est plus une faute. La version c964b533 passe de « 4 objets » à 4 894 blocs debout |

Un anneau de 24 blocs sans rien dessus : 80, sans un mot sur la carte ; maintenant 76, sol nu. LaLanterneVolee : 48, dont 23 pas mesurés ; maintenant 78, dont 6 pas mesurés. PepinsPerdus : 70 ; maintenant 78, dont 7 pas mesurés.

Les onze jeux de `tests/game` et les quatre de `tests/judge` gardent leur note.

`next` sur RoyaumeMine donne `studio balance … --write && studio game …` : 87 → 91, et le contenu dure plus longtemps. Le barème 1 ne bougeait pas.

Temps, même machine, l'un après l'autre : CoinRush 0,31 s → 0,31 s, SweetSpace 2,5 → 2,5, CandyFactory 4,4 → 4,4. Le robot fait presque tout ; rien n'attend derrière lui.

### Tricher

`cheats_tests.blood` a douze tricheurs. Chacun gagne des points au barème 1 et aucun au barème 2 : phrase vide, but illisible, objets sous le sol, objets empilés, modèle enterré, son jamais joué, numéro de son inventé, partie qui touche puis regarde le sol, partie qui donne l'argent et le compte, jeu qui reconnaît le joueur de l'examen (nom écrit, nom caché), `studio.kits` effacé. Une nouvelle triche s'ajoute là d'abord, puis sa règle.

- **Une partie prouve le jeu** si elle échoue quand le joueur ne fait rien : chaque action est remplacée par `wait 1`, et la partie est rejouée.
- **Un objet compte** s'il est debout, visible, au-dessus du sol et seul à sa place. Deux noms pour le même bloc font une sorte.
- **Un but** est une phrase lisible avec un nombre, un verbe d'action français ou anglais, ou le nom d'un objet du jeu. Une phrase qui n'en a pas coûte 3 ; un accueil, ou rien, 5. Une autre langue est acceptée sans être comprise.

## Le barème 1

Six sujets : boucle 30, UX 20, beauté 15, sons 10, vitesse 10, oublis 15. Il lit surtout les fichiers : un but est une phrase de deux mots, un son est bon si son numéro est écrit et joué quelque part dans le code, une carte se compte dans `maps/`. Un outil absent est seulement dit dans `regarder`.

- `gain` est ce que l'action seule rend : ajouter le kit sons ne rend pas les points des fichiers à envoyer.

## Les fautes que Roblox ne dit pas

Le script tourne et fait autre chose. Idée de selene (MPL-2.0), sans son code. Chaque faute a son fichier, sa ligne et sa correction ; la première de chaque sorte coûte, les autres sont dites.

| Code | Faute | Points | `fix` l'écrit quand |
| --- | --- | --- | --- |
| `muette.couleur` | `Color3.new` avec un nombre écrit plus grand que 1 | 3 | trois entiers de 0 à 255, aucun 1, un au moins passe 10 : `fromRGB` |
| `muette.taille` | `UDim2.new` à deux nombres | 3 | `(1, 1)` : `fromScale` ; `(200, 50)` : `fromOffset` ; pas `(1, 50)` |
| `muette.boucle` | `for i = #t, 1 do`, `for i in 10..=1` | 3 | Luau et Blood exact : le pas `-1` |
| `muette.table` | `t == {}` : toujours faux | 3 | jamais : `next(t)` s'arrête si `t` vaut `nil` |
| `muette.attente` | `wait`, `spawn`, `delay` | 1 | `wait(n)` et `delay(n, fonction sans paramètre)`, n écrit, au moins 1/30 s |
| `muette.nom` | nom déconseillé de `references/api.txt` | 1 | seule la casse change : `findFirstChild` → `FindFirstChild` |

- Une valeur calculée ne se juge pas. Un nom que le script déclare est le sien. `1, 0` est une boucle vide voulue ; `UDim2.new(0.5, 0)` donne déjà ce qu'il dit.
- Un nom déconseillé n'est dit que si la classe est sûre : `Instance.new`, `GetService`, un type écrit, ou une suite de membres connus depuis là. `x:findFirstChild()` sans type ne dit rien.
- Blood exact, ancien Blood et Luau passent par l'arbre de `studio/convert`. Une correction est faite deux fois, dans le texte et dans l'arbre : si les deux programmes diffèrent, rien n'est écrit. Les textes et les commentaires ne changent pas.
- Ce qui ralentirait un téléphone ne coûte rien : la cause la plus lourde de `studio poids`, son endroit et son remède sont dans `regarder` (code `vitesse.telephone`, lu par `studio pret`). Ses seuils sont en partie supposés. Les points de vitesse restent ceux de `studio play --count` : les compteurs de `poids` pèsent jusqu'à 1 % de plus.
- Un fichier de kit resté comme donné ne coûte rien : il est dans `regarder`.
- Les noms viennent de `old_names.blood`, fait de `references/api.txt` ; une épreuve les compare. À refaire quand `api.txt` change : `build/bloodstudio-judge names references/api.txt > NOUVEAU`, puis mettre NOUVEAU à la place de `old_names.blood`.

## Les corrections

`fix` corrige les fautes ci-dessus qui n'ont qu'une réponse. Il change aussi les images et vidéos d'une partie qui n'existe pas, s'il n'y a rien à choisir (un seul nom perdu, une seule partie du jeu), les écrans avec `studio ux --fix`, et les textes trop petits pour une télé. Chaque correction est jouée sur la copie. Elle est annulée si la note baisse, si une partie ne passe plus, si un défaut d'écran nouveau ou plus grave apparaît, ou si elle ne change rien. Le reste est montré avec sa commande, jamais avec `fix` lui-même.

Les commandes de `next` n'écrivent jamais sur un fichier du jeu : si `ui/But.ui` existe, elles font `ui/But2.ui`. Hors de la racine du dépôt, elles donnent le chemin entier du studio.

Un jeu avec beaucoup de menus prend une minute : chaque écran est rejoué sur six appareils.

## Limites

- La visite sait où l'on peut aller, mais s'y rend d'un trait : un trou que seul un saut parfait passe lui paraît facile. Elle essaie peu. Si elle ne gagne rien alors que le robot a trouvé quoi faire, les points sont « pas mesurés », pas perdus.
- Un script qui saurait reconnaître la visite par autre chose que le nom (les instants, le chemin) pourrait encore la tromper. Seuls les mots et le nombre de blocs à cinq secondes sont comparés entre deux joueurs.
- Une piste écrite bloc par bloc, ou faite par un script, n'est pas reconnue : ses morceaux de moins de 200 studs carrés restent des objets.
- Un monde : le clavier ne joue que les premiers niveaux ; les autres sont finis par les mêmes touches, données au serveur.
- Le mois est celui de la fiche : un jeu écrit à la main n'a pas ces 11 points.
- Un score qui revient à zéro peut être voulu, pour une partie courte. Il coûte quand même : rien n'est gardé.
- L'aspect d'un bloc est sa taille et sa couleur. Deux modèles faits des mêmes blocs se ressemblent pour la note, et la lumière ne compte pas.
- Personne n'a vérifié ici que Roblox joue les sons. Un numéro d'au moins six chiffres, pas tous pareils, est cru.
- `cost` additionne toute la session du journal, même si elle a fait autre chose que ce jeu.

| Fichier | Rôle |
| --- | --- |
| `model.blood` | ce qui est su d'un jeu, les points, la lecture des réglages |
| `gather.blood` | copier, construire, jouer, lire |
| `visit.blood` | la visite d'un nouveau joueur, avec sa sonde ; les gestes, prouvés par `hands_tests.blood` |
| `levels.blood` | les étages, la mer, ce qui tient debout, ce que les scripts ont bâti |
| `alone.blood` | un outil et son gardien, les programmes qui manquent |
| `reach.blood` | jusqu'où l'on va à pied |
| `shapes.blood` | les blocs penchés, tournés ou ronds, les pistes |
| `worlds.blood` | les niveaux vus de côté : preuve, rythme, écrans |
| `words_only.blood` | un réglage changé : un mot, ou un prix |
| `player.blood` | barème 2 : début, rythme, retour, décor, sons |
| `rules.blood` | ce qui coûte des points dans les deux barèmes |
| `fix.blood` `ui_file.blood` | les corrections |
| `silent.blood` `mend.blood` | les fautes que Roblox ne dit pas, et leur correction |
| `names.blood` `old_names.blood` | les noms déconseillés |
| `cost.blood` `report.blood` `main.blood` | le coût, les textes et le JSON, les commandes |
