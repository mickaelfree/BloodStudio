# `studio tables` : régler un jeu par ses listes

Boutique, butin, quêtes, ennemis, pets : ce qui ne mène à rien se voit tout de suite, et chaque liste s'ouvre dans un tableur.

```sh
build/studio tables games/NOM check                       # code 2 s'il y a une faute sûre ; `look` : à voir
build/studio tables games/NOM                             # chaque liste en CSV, dans build/tables/
build/studio tables games/NOM rend FICHIER.csv            # montre les cases changées
build/studio tables games/NOM rend FICHIER.csv --write    # les écrit ; un seul studio undo
```

`studio check` dit les mêmes fautes : les sûres dans `issues`, les autres dans `traps`.

## Ce qu'il dit

| Code | Sens | Sûr |
| --- | --- | --- |
| `reglage.inconnu` | aucun script ne lit ce mot à cette place ; le nom proche est donné | oui avec un nom proche ; à voir sans : il ne casse rien |
| `reglage.type` | un texte à la place d'un nombre ou de true/false | oui ; l'inverse est à voir |
| `reglage.borne` | sous le minimum, au-dessus du maximum, ou pas entier | oui |
| `reglage.double` | le même mot deux fois dans une table, avec deux valeurs | oui |
| `id.double` | deux lignes d'une liste ont le même `Id` ou `Code` | oui |
| `lien.absent` | l'objet, le pet, l'ennemi, la zone, la monnaie, le son, la touche… désigné n'existe pas | oui, sauf si le jeu contient une place ou un modèle qui ne se lit pas |
| `objet.perdu` | rien dans les listes ne le donne | à voir |
| `kit.origine` | des valeurs que le kit a écrites, que le jeu n'a pas changées, et qui ne mènent plus à rien | à voir, jamais `ok: false` |

- **Une ligne par cause**, avec le premier endroit et le nombre (`count`), de la plus grave à la moins grave. Une seule ligne par kit pour ce qui vient de lui, à la fin.
- **Deux nombres** : `breaks`, ce qui casse le jeu ou le fait mal jouer ; `to_look`, le reste. `ok` est faux dès que `breaks` n'est pas 0. `studio check` les donne aussi, pour tout ce qu'il a trouvé, avec `issues` avant `traps`.
- **Le piège** : renommer une chose du kit laisse ses autres listes sur l'ancien nom. Ces valeurs-là sont « d'origine » : elles sont dites, sans arrêter le jeu.

Une ligne de script n'est jamais accusée ici : un champ lu et absent est à `studio api`.

- Un mot à soi : `// mots Saison Rarete : lus par code/server/Saisons.blood`, n'importe où dans le fichier. Un mot déjà lu par un script du jeu n'en a pas besoin.
- Une table ouverte par un nom calculé (`about.Acts[ship.Id]`) est lue tout entière : ses noms ne sont pas signalés, ni ce qui est dessous. Deux exceptions, qui sont de vraies fautes : un mot que le kit ne connaît pas dans une chose qu'il décrit (`Items[Bottes].Sped`), et un mot à une lettre d'un mot lu à cette place. Mesuré le 2 janvier 2027 sur 88 jeux (`games/`, fiches, chaque kit seul, tous ensemble) : 2058 fautes plantées, 1975 vues avant et après.
- Une faute voulue : `// admis lien.absent : pourquoi`, sur la ligne ou celle d'avant.

## D'où il le sait

Les mots viennent des scripts, lus par `studio/lsp`, du fichier d'origine du kit et de sa page de commentaires. Ce que désigne un réglage est dit par le kit lui-même, dans son `kit.txt` :

```
link Items.*.Tool tool
link Now.*.What RecolteSettings:Objects.@ if Kind harvest
bound Items.*.Price 0.. whole
given Items.@ Drops.*.*.Item
```

`*` : chacun d'une liste ou d'une table. `@` : les noms d'une table. `|` : ce qu'un texte dit avant sa première barre. `,` : le dernier mot de chaque partie d'un texte (`"6 Walker, 4 Flyer"`). Sans `Fichier:`, c'est le fichier de réglages du kit. On peut désigner des places, des `"mots"`, `Enum.KeyCode`, `tool` et `block PREFIXE_` (un objet du jeu), `said` (un mot de n'importe quel script). Un kit absent du jeu n'est jamais réclamé, ni un exemple d'origine dont la carte n'est pas faite.

## Dans un tableur

Une ligne par objet, une colonne par réglage, la page du kit en tête (lignes `#`). Par défaut `;` et virgules, pour un tableur en français ; `--point` pour `,` et points. Au retour, le séparateur, l'espace des milliers, `VRAI`, l'ancien Windows et les lignes triées sont compris. `1.000` est refusé quand on ne peut pas savoir.

- La première colonne dit de quelle ligne il s'agit : ne pas la changer. Une ligne neuve la laisse vide et donne un `Id`.
- Une case vide ou une ligne enlevée n'efface rien ; `left` le dit.
- Les couleurs et les calculs n'ont pas de colonne : ils restent dans le fichier.
- Une seule case fausse, et rien n'est écrit.

## Mesures

Le 1er janvier 2027, 4 cœurs. `studio tables JEU measure N` les refait : N fautes de chaque sorte (mot, lien, type, doublon), à des places prises à distance égale parmi toutes.

| Mesure | Avant | Après |
| --- | --- | --- |
| 1 329 fautes plantées une par une dans 14 fiches et un jeu de tous les kits | 0 sur un échantillon de 60 | 1 312, toutes sûres |
| Fausses alarmes sur les 14 jeux sains, et sur les 52 kits ensemble | | 0 |
| Dans `games/` : 5 réglages que personne ne lit, tous vrais, « à voir » | | 5 |
| Un jeu d'une fiche / un jeu de tous les kits | | 0,04 s / 0,4 s |
| 200 objets rendus avec 30 prix changés | | 30 lignes changées, 0,25 s |

## Limites

- `Target` du kit `tutoriel` n'est pas suivi : il peut nommer un bouton, un écran ou un bloc.
- `CodesListe` est contrôlé, et n'a pas de tableau : `studio change` n'écrit que les fichiers `*Settings`.
- Ajouter le premier objet d'une liste vide se fait dans le fichier.
- Une quête juste mais trop longue pour le jeu n'est pas vue.

## Une fiche qui prend ses articles dans un tableau

`articles objets.csv` dans la fiche, le fichier à côté d'elle : colonnes `nom`, `prix`, puis au choix `monnaie`, `force`, `vitesse`, `saut`, `autour`, `ligne`, `charge`, `repos`, `aimant` ; 200 articles au plus. Un tableau de `studio tables` se lit aussi. Le jeu garde une copie du tableau et ses lignes dans sa fiche, entre `# articles objets.csv` et `# fin objets.csv` : changer `games/NOM/objets.csv`, puis `build/studio game games/NOM`.
