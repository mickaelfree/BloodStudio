# Des dialogues écrits comme une pièce de théâtre

```
studio add JEU dialogue            le kit qui les joue, une fois
studio dialogue JEU --neuf Mia     commence dialogues/Mia.dialogue avec un exemple
studio dialogue JEU                contrôle, joue tous les chemins, écrit les scripts du jeu
studio dialogue JEU --sec          la même chose sans rien écrire
studio dialogue JEU --arbre [Mia]  dessine les dialogues
studio dialogue X.yarn             un seul fichier, sans jeu ; .dialogue aussi
```

Ensuite `studio build`, `check`, `play` et `make` refont tout seuls les dialogues changés ; un défaut grave les arrête, avec sa ligne. Un bloc `Parler_Mia` dans une carte ouvre `dialogues/Mia.dialogue`. Un marchand `Heros_Mia` du kit `heros` aussi.

```
Mia (joie) : Bonjour {joueur} !
une fois
  Mia : Première visite ? Tiens, un cadeau.
  donner 20 Or
aller à questions

== questions
Mia : Que veux-tu savoir ?
- Une soupe (20 Or) [si Or >= 20]
  prendre 20 Or
  Mia : Voilà, bien chaude.
  mettre soupes + 1
  aller à questions
- Qui es-tu ? [une fois]
  Mia : Quelqu'un qui écoute.
  aller à questions
- Au revoir
```

Un exemple entier, cent répliques et une quête : [`exemples/Marche.dialogue`](exemples/Marche.dialogue).

## Ce qui s'écrit

| Ligne | Sens |
| --- | --- |
| `Mia : Bonjour {joueur} !` | qui parle, ce qui est dit ; `{…}` : le joueur, une monnaie, un nom retenu, un calcul |
| `Moi : …` | le joueur parle, sous son nom |
| `> Le vent se lève.` | un récit, sans personne |
| `- Oui [si Or >= 20]`, `- Oui [une fois]` | un choix ; sa suite est dessous, plus à droite |
| `si …`, `sinon si …`, `sinon` | `>= > <= < == !=`, `et ou non`, `+ - *`, parenthèses, `oui`, `"texte"` |
| `une fois`, puis `sinon` | la première visite, puis les autres ; gardé dans la sauvegarde |
| `au hasard`, puis des lignes `- …` dessous | une seule est tirée |
| `== nom`, `aller à nom`, `fin` | un passage, y aller, finir ; un passage qui se termine finit le dialogue |
| `donner 20 Or`, `prendre 20 Or` | le serveur paie, ou refuse |
| `mettre ami = oui`, `mettre visites + 1` | un nom retenu, le même dans tous les dialogues du jeu |
| `quete parler`, `quete bois 3` | le mot `Kind` d'une quête du kit `quetes` avance de 1, ou de 3 |
| `si quete Pommes finie`, `si quete Pommes >= 2` | où en est la quête dont l'`Id` est `Pommes` |
| `scene Arrivee` | une scène du kit `cinematique` ; l'endroit `Parle` est le bloc de qui parle |
| `visage joie`, ou `Mia (joie) : …` | le visage du kit `heros`, pour la réplique suivante |
| `signal porte` | prévient un script : `Dialogue.on("porte", { player, name => … })` |
| `si attribut Niveau > 3`, `si vu questions` | un attribut du joueur ; un passage déjà lu |
| en tête : `sur Heros_cuistot` | un autre bloc que `Parler_NOM` |
| en tête : `personnages Mia = Mia la fruitière, Léo` | le nom montré ; tout autre nom est alors une faute |
| `# …` ou `// …` | une note |

Une phrase trop longue continue à la ligne, plus à droite. `\{` écrit une accolade.

## Les défauts

Le rapport donne la ligne, ce qui ne va pas et quoi écrire. Un défaut `grave` : rien n'est écrit dans le jeu, et le code de sortie est 2.

| Code | Grave | Sens |
| --- | --- | --- |
| `ecriture` `choix.vide` `replique.vide` `genre` `somme` `nom` `nom.pris` | oui | une ligne qui ne se lit pas, un texte vide, un nombre comparé à un oui |
| `nom.inconnu` | oui | passage, monnaie, quête, scène, visage ou nom que le jeu n'a pas, avec le plus proche |
| `prendre.sans` | oui | un joueur sans assez d'argent peut arriver à ce paiement |
| `impasse` | oui | aucun choix permis, et rien ensuite |
| `boucle` | oui | le dialogue tourne en rond sans choix |
| `jamais.atteinte` `choix.jamais` | | ce que personne ne peut lire |
| `sans.sortie` | | aucun choix ne mène à la fin |
| `gain.sans.fin` | | un gain à reprendre à chaque conversation |
| `trop.long` | | ne tient pas dans la boîte sur un petit téléphone |
| `nom.proche` `personne` `kit.absent` | | un personnage mal écrit, aucun bloc dans la carte, un kit manquant |

**Tous les chemins.** Deux moments avec la même ligne et les mêmes valeurs n'en font qu'un : un dialogue qui tourne se termine. Ce que le dialogue ne décide pas (argent, quêtes, attributs) part de chaque valeur qui change une réponse, et les visites suivantes sont jouées aussi. L'exemple de cent répliques, 6 116 moments : 0,05 s. `tout_joue` est faux au-delà de 120 000 moments ; les répliques jamais atteintes ne sont alors pas dites.

## Les langues

Chaque réplique est une ligne de `studio lang`, une seule fois. Sa clé dit qui parle : `DialogueTextes.Lines.Mia_Bonjour`, `Choix_…` pour une réponse, `Recit_…`. Les trous se traduisent avec la phrase, et un nombre garde ses pluriels.

## Les fichiers `.yarn`

`dialogues/Garde.yarn` se lit comme un autre, d'après la [description publique de Yarn](https://github.com/YarnSpinnerTool/YarnSpinner/blob/main/Documentation/Yarn-Spec.md). Le nœud `Start` est joué d'abord, sinon le premier.

| Repris | Dit dans `non_repris`, ou en défaut |
| --- | --- |
| nœuds, répliques, `->` et leur retrait, `=>`, `#étiquettes` et `//` (retirés) | `[wave]…[/wave]` : le texte reste, la forme part |
| `<<if>> <<elseif>> <<else>> <<endif>>`, aussi en fin de ligne | condition d'une possibilité `=>` : tirée quand même, elle ne dit alors rien |
| `<<once>> <<endonce>>`, `<<once if …>>` | `when:` et les groupes de nœuds, `<<detour>>`, `<<return>>`, `<<enum>>`, `<<wait>>` |
| `<<jump>>`, `<<stop>>`, `<<set>>`, `<<declare>>` | `<<jump {…}>>`, un nœud d'un autre fichier, `/` et `%` |
| `visited("X")`, `{$nom}` | `visited_count`, `dice` et les autres fonctions ; nombres à virgule |
| `<<give 20 Gold>>`, `<<take …>>`, `<<quest …>>`, `<<scene …>>` ; un autre mot devient un `signal` | les mots après celui d'un `signal` |
| | `[[texte\|nœud]]`, l'ancienne forme |

Après `<<stop>>`, les noms retenus restent : ils sont au joueur, pas à la conversation.

## Avant, après

Pour les cent répliques de l'exemple, 219 lignes sont écrites ; l'outil en fait 431 de script. Sans le kit, il fallait en plus le serveur, l'écran et sa manette : environ 860 lignes.

## D'où viennent les idées

Lus, jamais copiés, tous sous licence MIT :

| Outil | Révision | Pris |
| --- | --- | --- |
| [Yarn Spinner](https://github.com/YarnSpinnerTool/YarnSpinner) | `be40c83c` | le format `.yarn`, `once`, `=>` |
| [ink](https://github.com/inkle/ink) | `4011b8c0` | un choix qui ne se propose qu'une fois, des suites emboîtées |
| [Dialogue Manager](https://github.com/nathanhoad/godot_dialogue_manager) | `18a0b913` | `Nom : texte`, une humeur avec la réplique |

Laissés de côté : voix enregistrées, appels de fonctions depuis une réplique, éditeur à nœuds, import d'un dialogue dans un autre.

## Limites

- Jamais essayé dans Roblox Studio. Le simulateur ne fait pas marcher un joueur vers le bloc : une partie écrit d'abord `go Ana X Y Z`.
- Nombres entiers seulement.
- `nom.inconnu` ne contrôle pas `attribut`, `signal` ni un nom écrit par `Dialogue.set`.
- Une monnaie donnée par un dialogue ne passe pas par les bonus du kit `monnaie` : 20 est 20.
- Changer un fichier fait recommencer au début une conversation laissée au milieu. Les cadeaux « une fois » restent pris tant que leur première phrase ne change pas.

| Fichier | Rôle |
| --- | --- |
| `lire.blood` `yarn.blood` `calcul.blood` | les deux formats, les conditions |
| `arbre.blood` `pas.blood` | l'arbre et son dessin ; la suite de pas que le jeu suit |
| `jouer.blood` `controle.blood` `jeu.blood` `lettres.blood` | tous les chemins, les noms, ce que le jeu a, la largeur des textes |
| `ecrire.blood` `main.blood` | les scripts du jeu, la commande |
