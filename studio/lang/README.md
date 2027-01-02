# Un jeu qui parle la langue du joueur

```
studio add JEU langues            le kit, une fois
studio lang JEU                   relève les textes, garde les traductions, écrit les langues du jeu
studio lang JEU --source fr       dit la langue du jeu (sinon : la fiche, puis l'anglais), retenue ensuite
studio lang JEU --dry             le rapport seul
studio lang JEU --play [LANGUE]   joue play/ et dit les textes vus à l'écran sans traduction
studio lang JEU --ux [LANGUE]     les textes qui ne tiennent pas : langue, écran, appareil ; --images DOSSIER
studio lang JEU --width [LANGUE]  mesure chaque texte dans la boîte où il paraît, sur six écrans
studio lang JEU --why TEXTE       par quel chemin un texte arrive à l'écran, du label au réglage
studio lang X.fiche --fiche Y     la fiche dans la langue de sa ligne « langue en » ou « langue fr »
studio lang JEU --double COPIE    une copie aux textes deux fois plus longs, pour studio ux
studio lang kits --table          ce qui changerait dans le tableau des kits ; --write l'écrit
studio lang kits                  la même chose pour tous les kits : kits/langues/textes.csv
```

Une personne ou une IA complète les cases vides de `langues/textes.csv`, puis relance `studio lang JEU`.

## Les fichiers du jeu

| Fichier | Contenu |
| --- | --- |
| `langues/textes.csv` | le tableau : `Key,Context,Example,Source`, puis une colonne par langue |
| `langues/pluriels.csv` | `Source,Language,Number,Form,Text` : l'autre forme d'un texte pour certains nombres |
| `langues/anciens.csv` | les traductions des textes partis ; elles reviennent avec eux |
| `langues/langue.txt` | la langue du jeu |
| `code/shared/LanguesTextes.blood`, `Langue_fr.blood`… | les mêmes, pour le kit ; faits par l'outil |

`textes.csv` est au format d'envoi de Roblox : [colonnes](https://create.roblox.com/docs/production/localization/manual-translations#cloud-localization-table), [trous](https://create.roblox.com/docs/production/localization/translate-dynamic-content), [codes des langues](https://create.roblox.com/docs/production/localization/language-codes), [envoi et limites](https://create.roblox.com/docs/production/localization/add-translations#with-file-upload).

- `%d` devient `{1:int}`, `%s` et `${x}` deviennent `{1}`. Roblox refuse de mêler nombres et textes dans une ligne : un seul `%s` rend tous les trous simples.
- `Example` dit où est le texte. Une ligne ajoutée à la main, sans cette place, n'est jamais retirée.
- Une ligne avec un `Context` est gardée pour Roblox ; le kit ne s'en sert pas.
- `Number` est le rang du nombre entier qui décide (1 : le premier), `Form` une forme d'Unicode : `zero one two few many other`.

## Le rapport

`new` nouveau, `changed` même place mais autre texte (l'ancienne traduction part dans `anciens.csv`), `gone` parti, `back` revenu, `broken` trous différents du texte (jamais montré au joueur), `missing` par langue, `own` les textes que le jeu est seul à dire (noms, quêtes) : à traduire par son auteur, `plurals` textes à nombre sans leur forme pour 1, `guessed` traduits mot à mot depuis les noms des fiches (à relire), `glued` morceaux ajoutés un par un, à écrire en une phrase, `left_out` mots qui sont des noms du code, `unread` fichiers illisibles. Français et anglais sont toujours demandés ; une autre langue, dès sa première traduction.

`studio_faults` : une faute dans un tableau du studio (`kits/langues/*.csv`, `kits/NOM/textes.csv`), avec `file` et `line`. Elle n'est pas à la personne : son jeu est fait quand même. De deux lignes pour un texte, la première sert ; une ligne illisible ou un trou perdu est laissé de côté. Dans le tableau du jeu, une ligne en double est refusée avec ses deux numéros : rien n'est écrit par-dessus.

Un texte sans traduction s'affiche en anglais, sinon comme le jeu l'a écrit. Jamais une clé. Une phrase sans traduction reste entière : jamais à moitié dans une autre langue.

## Une phrase entière par langue

| Le script écrit | Le tableau contient |
| --- | --- |
| `"${n} player${if n > 1 { "s" } else { "" }}"` | `{1} player` et `{1} players` |
| `string.format("%d %s", n, if n > 1 { "pets" } else { "pet" })` | `{1:int} pet` et `{1:int} pets` |
| `"${Settings.New} ${nom}"`, avec `New: "New pet:"` | `New pet: {1}` : la traduction place le nom où elle veut |
| `texte ..= " left"` | rien d'entier : le rapport le dit dans `glued` |

Les pluriels suivent Unicode, dans la langue du jeu aussi : `1 players` devient `1 player` en anglais.

## Les langues des kits

![Trois écrans en portugais et en allemand](images/grandes.png)

`kits/langues/textes.csv` a tous les textes des kits en anglais, français, espagnol (Amérique latine), portugais (Brésil), allemand, indonésien et polonais, avec leurs pluriels. Un jeu les reçoit en lançant `studio lang JEU`, même quand `studio game` écrit la phrase autrement en français (`Bravo !` pour `Bien joué !`) : il passe par l’anglais. `kits/langues/noms.csv` a les noms courants des jeux dans les mêmes langues, et tous ceux des fiches de `tests/game` : un essai le vérifie. Les autres noms restent à traduire : le rapport donne dans `own` ce que le jeu est seul à dire.

**Un texte ajouté à un kit** : `studio lang kits --dry` répond `ok:false` et donne dans `paste` sa ligne entière, avec sa place dans le kit. La traduire, la coller dans `kits/langues/textes.csv`, puis `studio lang kits`. `missing`, `broken`, `too_long` disent la ligne (`line`). Tant que `studio_faults` n'est pas vide, `studio lang kits` n'écrit rien. `blood test lang` donne les mêmes lignes, et celles de `noms.csv` : il fait un jeu de chaque genre, le lit dans les six langues, le joue et mesure ses textes.

**Un texte déplacé, changé ou retiré dans un kit, un tableau sorti d'une fusion** : `studio lang kits --table` dit ce qui changerait et n'écrit rien ; `--table --write` l'écrit, et seulement cela. Un essai (`blood test lang -k "up to date"`) refuse un tableau en retard.

| Réponse | Sens |
| --- | --- |
| `moved` `new` `changed` `gone` `back` | ce que les kits disent autrement |
| `joined` | un texte écrit deux fois, avec ses deux lignes : la première sert, la seconde remplit ses cases vides |
| `marks` | lignes laissées par Git (`<<<<<<<`), ôtées ; les deux côtés restent |
| `aside` | textes qui ont une autre traduction encore, gardée dans `anciens.csv` sous le `Context` « autre traduction », jamais montrée |
| `stops` | rien n'est écrit : une case de trop, un guillemet ouvert, un kit qui ne se lit pas, ou une traduction qui serait perdue |
| `paste` | ce qui reste à traduire |

`--width` joue les parties et relève la boîte de chaque texte, puis y écrit chaque traduction avec les largeurs de lettres de `studio ux` (les mêmes nombres, un essai le vérifie), sur ses six écrans. `studio lang kits --width` le fait pour tous les kits, en 13 secondes.

| Réponse | Sens |
| --- | --- |
| `too_long` | vu dans cette boîte, et la traduction n'y tient pas |
| `may_be_too_long` | une boîte que le même script peut remplir avec ce texte ; les nombres y valent 120 |
| `not_seen_longer` | aucune boîte connue : plus long d'un quart que l'anglais et le français |

Deux textes partagent une boîte s'ils viennent du même écran et de la même liste (`Stations`, `Items`). Un nom mis dans une phrase est mesuré traduit. La limite est celle de `studio ux` : 0,3 point sous la taille demandée passe.

Ce qui est déjà trop long dans la langue du jeu n'est pas redit. La largeur des écrans suit `Size`, les marges et les grilles ; une taille changée par un script selon l'écran reste celle de 1280 x 720 : `--ux` la voit.

## Le travail dans une image

Un texte en plusieurs morceaux se lit de beaucoup de façons. Le kit en fait une part par image (`PerFrame`), et un texte en attente reste comme le jeu l'a écrit. Le pire moment du jeu RucheDesVents passe de 764 538 à 238 096 instructions ; sans le kit, il en fait 195 964. Pour mesurer : `studio play JEU --count`.

## La fiche dans une autre langue

`langue en` dans une fiche écrite en français : la même fiche, ligne pour ligne, avec ses noms en anglais. Les noms viennent de `kits/langues/noms.csv` ; `Pioche en fer` y est lu comme `Pioche`, `fer` et l'ordre des mots : `Iron Pickaxe`. Un nom inconnu reste tel quel et sort dans `unknown` : ajouter sa ligne dans `noms.csv`. De l'anglais vers le français, et vers les autres langues, seulement les noms écrits en entier dans la table : l'accord (bleu, bleue) ne se devine pas. Changer la langue d'un jeu en ligne change les noms que les sauvegardes gardent.

## Japonais, chinois, coréen, arabe

![La même boutique en japonais, coréen, chinois et arabe](images/alphabets.png)

| | Essayé dans le simulateur |
| --- | --- |
| Relever, traduire, trous, ordre des mots, nombre dans le mot | oui, les quatre |
| Pluriels | arabe : six formes ; les trois autres n'en ont qu'une |
| Arabe de droite à gauche | un texte écrit à gauche passe à droite (`FromRight`) ; les boutons et les listes ne changent pas de côté |
| Chiffres | toujours 0-9 |
| Fin de ligne | sans espace, le simulateur et `studio ux` coupent entre deux lettres : `between_letters` les compte, ce n'est pas un défaut |
| Largeur des lettres | approchée : 1 par lettre japonaise, chinoise ou coréenne, 0,6 par lettre arabe |

L'image est dessinée par un navigateur avec ses polices. Les polices de Roblox et son sens d'écriture arabe ne se voient que dans Roblox Studio : à y essayer avant de publier. Si l'arabe s'y aligne déjà tout seul, mettre `FromRight: false`.

## Comment un texte est trouvé

Rien n'est écrit sur les kits. `flow.blood` part de ce que montre un écran (`label.Text = …`, `ActionText`, `Kick`, tableau des scores…) et remonte aux textes : variables, fonctions, tables, attributs, messages du serveur. Blood et Luau passent par le même arbre (`studio/convert`). Entre deux tables, le lien est le nom de la clé, mais seulement dans les fichiers d'où l'objet peut venir. Un message est suivi par le nom de son remote, un attribut par la forme de son nom (`Level_*`) (sans nom ni objet connus, aucun n'est pris), et une fonction qui rend ce qu'on lui donne est lue depuis chaque appel. Une fonction appelée sur un module (`Regles.next`) est celle de ce module, jamais celle du même nom ailleurs, sauf si un autre script l'y remplace. Un nom de classe, une touche, l’`Id` d’une règle, un mot qui devient un `Id`, une liste de clés d’une table du même script, `boss_{1}`, un mot comparé par un script, une valeur gardée par `typeof(x) == "number"` ou les réponses d'une fonction qui rend des codes (`no_shot`, `dead`) n’est pas un texte : il sort dans `left_out`. Les choses des gestes (`action Brosser sur Cheval`) sont dans une phrase de règles : leurs noms viennent de `studio.fiche`. En cas de doute, il trouve un peu trop plutôt que pas assez : `--why` dit pourquoi.

| Fichier | Rôle |
| --- | --- |
| `gather.blood` `flow.blood` `text.blood` | lire, suivre, reconnaître un texte |
| `sheet.blood` `merge.blood` | le tableau, et ce qui a changé |
| `table.blood` | le tableau des kits remis à jour |
| `module.blood` | les langues écrites pour le kit |
| `names.blood` | les noms des fiches d'une langue à l'autre |
| `faults_tests.blood` `genres_tests.blood` | les fautes du studio dites sans arrêter un jeu ; un jeu de chaque genre en six langues |
| `try.blood` `fit.blood` | la copie jouée ou allongée ; les écrans dans chaque langue |
| `cli/boxes.blood` `cli/width.blood` `cli/letters.blood` | les boîtes vues dans les parties ; les traductions mesurées dedans |
| `main.blood` | la commande et son rapport |

## Limites

- Les cinq traductions des kits sont écrites puis relues par une IA, pas par une personne dont c'est la langue.
- Le titre d'un bouton de téléphone (`SetTitle`) est dans le tableau ; Roblox le pose dans un écran à lui, que le simulateur n'a pas : à voir dans Roblox Studio.
- Un écran fait dans Roblox Studio, gardé dans le fichier d'un jeu importé, n'est pas relevé ; `--play` voit ses textes.
- Le message de `Kick` et les noms du tableau des scores sont dans le tableau, mais Roblox les montre tels que le serveur les écrit : ils restent dans la langue du jeu.
- La lettre dessinée sur une tuile du kit `menu` reste celle du nom d'origine.
- Dans un trou, un mot qui est aussi le nom d'un joueur présent n'est pas traduit.
- Le simulateur donne les mêmes objets du monde à tous les joueurs : les panneaux du monde en deux langues à la fois ne s'y prouvent pas. Les écrans, si.
- Le choix de langue fait dans le menu de Roblox (`GetTranslatorForPlayerAsync`) n'existe pas dans le simulateur : à essayer dans Roblox Studio.
