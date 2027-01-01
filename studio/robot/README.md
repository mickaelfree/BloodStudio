# Le robot : un faux joueur essaie tout le jeu

```
studio robot JEU            le rapport, en français
studio robot JEU --json     le même, pour `studio note`
bash tests/studio_robot.sh [DOSSIER]    les épreuves ; rapports dans DOSSIER
```

Aucune partie à écrire. Code 0 : le robot a joué, même s'il a trouvé des défauts. Code 2 : ce dossier n'est pas un jeu qui marche, `{"ok":false,"error":"…"}`. `ok` est faux s'il reste un défaut grave.

## Ce qu'il fait

1. Il arrive et attend une minute : ce qui bouge ou se gagne tout seul n'est l'effet de rien.
2. Il marche vers chaque objet, le touche, le clique ou l'utilise, ouvre chaque menu, appuie sur chaque bouton, essaie les outils et vingt touches.
3. Il gagne de quoi payer le prix suivant, attend cinq minutes, puis quitte et revient.
4. Il reçoit dix millions et essaie tout ce qui se vend, Robux compris (simulés), puis quitte et revient encore, et meurt une fois.
5. Un autre joueur arrive avec un client modifié : clics à 4000 studs, quarante demandes au même instant, quinze mauvaises valeurs à chaque place de chaque RemoteEvent et RemoteFunction. Si le serveur s'arrête, la partie est rejouée jusque-là et le robot passe au suivant.

`secondes` compte le temps **du jeu**, pas celui de l'ordinateur : le même jeu donne les mêmes octets. Repères : 0,1 s pour CoinRush, 3 s avec tous les kits, 15 s pour la plus grande fiche.

## Deux résultats séparés

`joueur` et `etat` ont chacun leur `ok` et leurs défauts ; `par` le dit pour chaque défaut.

- **`joueur`** : ce que prouve un joueur qui marche, saute, appuie sur les boutons visibles et lit l'écran et les scores. Il ne vise que des objets visibles.
- **`etat`** : ce qui demande de lire les attributs ou la console, de recevoir une somme, ou de mentir au serveur.

Un contact n'est envoyé au jeu qu'après un chemin trouvé jusqu'à l'objet. Limite : le joueur connaît la place des objets visibles par le simulateur, pas par une image. Un objet caché derrière un mur mais accessible n'est donc pas signalé.

`partie-impossible` compare avec `play/` : une partie touche un objet directement et passe, même si personne ne peut y aller. Preuve : les jumeaux `minerai` et `minerai-loin`.

## Les défauts

| Code | Niveau | Sens |
| --- | --- | --- |
| `erreur-script` | grave | un script s'arrête pendant une partie honnête |
| `jeu-arrete` | grave | le serveur ne répond plus |
| `achat-vide` | grave | payé, et rien de reçu ; en monnaie, payé deux fois pour être sûr |
| `achat-gratuit` | grave | un prix que l'on obtient sans l'avoir |
| `achat-perdu` | grave | acheté, et perdu au retour |
| `progres-perdu` | grave, à regarder | un score plus bas au retour ; grave s'il sert à payer ou si rien n'est gardé |
| `bloque` | grave | plus rien à gagner alors qu'il reste à acheter, ou rien à faire |
| `zone-jamais-atteinte` | grave, à regarder | un sol où l'on ne peut pas aller ; grave s'il porte un objet |
| `partie-impossible` | grave | une partie de `play/` utilise un objet que le joueur ne peut pas atteindre |
| `objet-jamais-atteint` | moyen | ni en marchant, ni en sautant, ni en tombant |
| `argent-negatif` `argent-faux` | grave | une somme sous zéro, ou qui n'est plus un nombre |
| `argent-triche` `prix-client` | grave | le client choisit la somme reçue, ou le prix payé |
| `clic-loin` `rafale` | grave | payé sans regarder la distance, ou la cadence |
| `expulse` `sans-corps` `mort-sans-retour` | grave | le joueur honnête ne peut pas jouer |
| `contact-double` | moyen | un passage payé pour chaque partie du corps |
| `bouton-sans-effet` `objet-sans-effet` | moyen, à regarder | rien ne change, ou aucun script n'écoute |
| `valeur-cassee` | moyen | un script du serveur s'arrête quand un client ment |
| `attente-infinie` | moyen | `WaitForChild` sur ce qui n'arrive jamais |
| `argent-perdu` `rien-a-gagner` `simulateur` | à regarder | à juger par une personne |

Dans `vu`, `jamais` est la liste des objets que le robot n'a pas pu atteindre.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `probe.blood` | la sonde Luau : obéit, et dit ce que le jeu change |
| `live.blood` | la partie ouverte (`docs/PLAY.md`), et la même partie rejouée |
| `run.blood` | un tour de jeu, et ce qu'il a changé |
| `ground.blood` `walk.blood` `reach.blood` | la carte, les chemins, ce qui n'est jamais atteint |
| `play.blood` `cheat.blood` | le joueur honnête, puis le tricheur |
| `report.blood` | texte et JSON |

Un nouveau défaut à trouver : un petit jeu dans `tests/robot/jeux/NOM`, et sa ligne dans `tests/robot/attendus.txt`, puis le compte dans `games_tests.blood`, qui mesure les défauts trouvés, manqués et les fausses alertes. Un jeu sans ligne est sain : le robot ne doit rien en dire.

## Limites

- Seulement ce que le simulateur sait jouer (`studio/sim/README.md`). Un jeu sans défaut ici reste à essayer dans Roblox Studio.
- Un seul joueur à la fois : ni combat, ni échange entre joueurs.
- Le chemin est généreux : saut de 12 studs, coins arrondis. Un terrain (`Terrain`) n'est pas lu : rien n'est alors dit des lieux. Un maillage, une charnière ou un moteur physique : le verdict devient « à regarder ».
- Un objet touché à distance n'est pas un défaut ici, car un simple `Touched` ne peut pas le savoir sans regarder la place du joueur. Le contrôler soi-même dans un jeu à classement.
- `rafale` demande un gain à chaque demande. Un objet qui casse en trois coups au même instant n'est pas vu.
- Le robot ne sait pas ce qui devait être rare : un cadeau « du jour » redonné à chaque appui passe pour un bouton qui paie.
- Une somme gardée hors de `leaderstats` n'est vue que dans un attribut ou une valeur du joueur, avec un nom de monnaie (`Cash`, `Coins`, `Or`…).
