# Chaque kit dans un jeu de chaque genre

`build/studio proof ajouts` ajoute chacun des 57 kits à huit jeux faits par leur fiche (`tests/game`), puis vingt paires de kits que l'on prend ensemble. À chaque fois :

- `studio check` ne dit rien ;
- toutes les parties du jeu passent encore, celles du kit aussi, ou `studio add` dit pourquoi il ne la donne pas ;
- les scripts ne se plaignent de rien de neuf ;
- aucun bouton ni mot du kit n'est sous ceux du jeu (`studio ux`, parties `screens`) ;
- la note perd six points au plus, et jamais pour une partie qui échoue ou un réglage qui ne mène à rien (parties `note`, un genre par kit, sans le robot).

`same thing` plante deux kits sur la même touche, à la même place et sous le même nom : `studio add` doit le dire.

Une partie seule dure une demi-minute : `build/studio proof "ajouts/simulateur 1"`. Le tout dure onze à douze minutes sur quatre cœurs ; le genre `tir` en prend le tiers, car ses adversaires pensent sans arrêt.

Ce qui est connu, et tenu par quelqu'un d'autre, est dans `AWAITED` (`studio/proof/ajouts.blood`) : compté « ignoré », jamais réussi. Une ligne corrigée se retire de la liste.

## Avant, après

Kits × genres, 456 cellules. Seuls les kits qui rataient quelque part sont écrits ; les autres passaient et passent partout. « après » : avec le patch ci-dessous.

| Kit | Ratait dans | Pourquoi | Après |
| --- | --- | --- | --- |
| `quetes` | simulateur, petit | quatre quêtes parlent de « Rock » | passe : elles comptent tout objet récolté |
| `heros` | simulateur, combat, tycoon, course, tir | `Bunny`, `Fox`, `Brute`, `King` inconnus du jeu | passe : les noms du jeu |
| `boss`, `nuit`, `donjon` | combat | `Brute`, `King` inconnus du jeu | passe : les noms du jeu |
| `actions`, `boss`, `butin`, `clients`, `course`, `creuser`, `donjon`, `ennemis`, `evenements`, `manches`, `nuit`, `vagues` | tir | la partie du kit touche un objet hors de l'arène, où le joueur est ramené | la partie n'est pas donnée, et `studio add` dit pourquoi et quoi écrire |
| `maison` | tir | le joueur mené à sa maison est ramené dans l'arène | attendu : kit `tir` |
| `comportement` | combat | ses corps prennent les numéros des ennemis du jeu ; « corps Brute » inconnu | attendu : kit `comportement` |
| `creuser` | tycoon | la mine d'exemple est creusée dans `Parcelle_3` | attendu : kit `creuser` |
| `donjon` | course | les deux kits lisent les blocs `Porte_` | attendu : kits `course` et `donjon` |
| `arbre` | tycoon | la partie `Renaissance` de la fiche ne connaît pas ce qu'un autre kit fait perdre | attendu : `studio/game` |
| `arbre` | tycoon, obby, course, gestes, tir | il se plaint à chaque départ que rien n'écoute `Power` | attendu : kit `arbre` |

Dernier passage, patch appliqué : 66 parties, 50 réussies, 16 « ignorées » (les lignes « attendu », et trois boutons ou mots couverts, kits `zones`, `obby` et `tours`), 0 ratée, en 11 min 13 s. Sans le patch, les parties où `heros`, `boss`, `nuit` et `donjon` rencontrent d'autres noms, et celles du tir, sont ratées.

Avant, le genre `tir` a été mesuré sur un match d'une minute ; après, sur `NeonTeams`, dont la longue partie `Partie` est jouée à part, avec six kits (`match`). `ameliorations` et `rebirth` ne rataient que par ce match d'une minute, qui payait pendant leur partie.

## À appliquer

| Fichier | Ce qu'il fait |
| --- | --- |
| `studio-add.patch` | `studio/forge` : `studio add` prend dans le jeu les noms que les lignes `link` de `kit.txt` demandent (`renamed`), dit ce qui attend un autre kit avec la commande (`waits`), et ne donne pas une partie qui sort d'une arène fermée |
| `textes-quetes.csv` | les quatre lignes de `kits/langues/textes.csv` qui changent |

Depuis la racine : `git apply tests/ajouts/studio-add.patch`, puis `build/studio proof build studio`. Une fois appliqué, le retirer d'ici.
