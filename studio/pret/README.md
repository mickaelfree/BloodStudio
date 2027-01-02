# Le jeu prêt à publier

```
build/studio pret JEU                       les treize étapes, de l'idée à la publication
build/studio pret risque JEU                « publier sans risque » : chaque danger, sa ligne, la règle de Roblox et sa page
build/studio pret niveaux JEU [DOSSIER]     ce que dessinent un bon ordinateur et un vieux téléphone ; DOSSIER reçoit les deux images
```

`--json` donne la même réponse pour un programme. Rien n'est écrit dans le jeu, sauf sa dernière mesure, à côté de son journal dans `.studio/` ; rien n'est envoyé à Roblox. Code de sortie : 0 rien à faire ici, 2 il reste quelque chose. Même jeu, même réponse.

## Les étapes

`build/studio pret games/NOM` marche avant même que le jeu existe : il dit comment écrire la fiche `games/NOM.fiche`, puis comment faire le jeu. Ensuite chaque étape est « fait », « à faire » ou « à revoir », avec ce qui le prouve, et la réponse finit par **MAINTENANT** : une seule action et sa commande entière.

| Étape | Qui répond |
| --- | --- |
| 1 l'idée, 3 la fiche suivie | la fiche, et `studio.made` : une fiche changée depuis est dite |
| 2 le jeu | `studio check` |
| 4 les noms de Roblox | `studio api check` |
| 5 les parties | `studio play` |
| 6 un joueur curieux, et un tricheur ; 7 les écrans ; 8 le décor, les sons, les oublis | `studio note`, qui lance le robot et `studio ux` |
| 9 les prix | `studio balance` |
| 10 publier sans risque, 11 le vieux téléphone | ce paquet |
| 12 les fichiers à envoyer | la place de `build/` est comparée au jeu d'aujourd'hui |
| 13 la publication | toi, avec ton compte : jamais le studio |

« À faire » : une commande ou une correction suffit. « À revoir » : une personne décide (une licence, un prix, un son à envoyer). Un sujet de la note devient « à faire » à partir de cinq points perdus. À la fin viennent les réponses préparées pour le questionnaire d'âge.

L'étape 1 est faite quand chaque geste de l'idée est joué ; sans idée dans le jeu, quand sa fiche est écrite.

## Publier sans risque

Les scripts sont lus comme des arbres, en Blood comme en Luau. La valeur qu'envoie un client est suivie de fonction en fonction, d'un script à l'autre, jusqu'à un contrôle ou jusqu'à l'argent.

| Code | Ce qui est cherché |
| --- | --- |
| `cle.secrete`, `cle.adresse` | clés connues, longue suite au hasard à côté d'un mot comme « token », courriel, machine privée. La clé n'est jamais répétée dans la réponse |
| `porte.require`, `porte.texte`, `porte.objet`, `porte.cachee` | `require` d'un numéro, même calculé ; `loadstring` ; objet chargé pendant la partie ; code caché (`getfenv`, texte à l'envers, long texte codé, code poussé hors de l'écran) |
| `etranger.copie`, `etranger.script`, `etranger.fichier` | un script qui se recopie ; un script rangé dans le décor d'un jeu reçu ; un fichier `.rbxm` posé là |
| `message.somme`, `message.brut` | le client choisit la somme ; une valeur servie sans contrôle |
| `sauvegarde.appel`, `sauvegarde.essai` | sauvegarde sans `pcall` ; aucune partie où un joueur part puis revient |
| `texte.filtre` | texte d'un joueur montré sans `FilterStringAsync` |
| `achat.recu`, `achat.double`, `achat.encore` | pas de `ProcessReceipt`, deux, ou un qui ne regarde pas `PurchaseId` |
| `licence.absente` | image ou son de Roblox sans licence dans son fichier, et ce que dit `studio find --licences` |
| `age.argent`, `age.adulte`, `age.sang`, `age.lien` | les mots des scripts, des écrans, de la fiche et des cartes |
| `hasard.pays`, `hasard.chances` | tirage au sort payé en Robux, ou avec une monnaie du jeu quand il vend un produit, sans regarder le pays, ou sans dire les chances |

Les règles et leurs pages sont dans `rules.blood`, lues le 1er janvier 2027 dans `Roblox/creator-docs`, révision `5ed90bf4`. Les Community Standards eux-mêmes n'ont pas pu être ouverts d'ici : seul ce que la documentation en dit est repris.

### Mesuré

- L'examen de `epreuve/`, écrit avant le programme : 10 dangers sur 11 au premier passage, 11 après correction ; aucun jumeau sain accusé à tort.
- Sept jeux faits par `studio game` : aucun danger annoncé, sauf les licences des kits. Les jeux de `tests/pieges*`, écrits par d'autres et sans danger de ce genre : d'abord cinq fausses alertes (`age.sang`, le mot « blood » d'un message de notre traducteur), puis aucune. Trois d'entre eux et leurs jumeaux gardent des données sans partie qui revienne : c'est vrai, et c'est dit.

## Le vieux téléphone

Le jeu démarre pour de bon pendant trois secondes, pour compter aussi ce que ses scripts fabriquent. Deux cents vues au plus, prises là où l'on peut se tenir, donnent la plus chargée. Elle est comparée aux nombres que Roblox donne en exemple : 1 000 dessins et 1 000 000 de triangles. Roblox n'écrit aucun nombre pour les lampes, l'ombre et les particules : elles sont comptées, avec son conseil.

- Notre moteur regroupe tous les objets pareils ; Roblox en fait entre ce nombre et celui des objets vus. Sous 1 000 objets vus, c'est bon dans tous les cas. Au-dessus, c'est « à revoir ».
- Une carte légère ne suffit pas : si une partie fait trop travailler un téléphone (`studio poids`, lu dans la note), l'étape passe « à revoir », avec la ligne du script et le remède. Le plus lourd est un modèle entier (« Epee »), pas un de ses morceaux.
- L'image du téléphone est une approche : pas d'ombre (Roblox les coupe sous la qualité 4), rien au-delà de 500 studs, formes plus simples, moitié moins de points par côté. Les deux images sont prises au même endroit, celui où l'on voit vraiment le plus d'objets.

## Limites

- Un rapport vide ne prouve pas qu'un jeu est sûr. L'auteur des règles et celui de l'examen sont le même.
- Ne sont pas vus : la distance entre le joueur et ce qu'il achète, la cadence des messages (le robot les essaie), une valeur reçue par `...`, une valeur rangée dans une table puis relue plus tard. Un tirage payé avec une monnaie du jeu est signalé dès que le jeu vend un produit, sans savoir si c'est cette monnaie.
- Une comparaison, même mal choisie, compte comme un contrôle. Une fonction est suivie par son nom : si deux scripts ont la même, elle n'est suivie que dans son propre script.
- Les mots d'adultes sont en français et en anglais. Une image n'est pas regardée, un son n'est pas écouté.
- Les joueurs, leurs habits et les écrans ne sont pas dans le compte des triangles. Rien n'a été essayé sur un vrai téléphone ni dans Roblox.

| Fichier | Rôle |
| --- | --- |
| `steps.blood` | les étapes, et ce que dit chaque outil |
| `danger.blood` `rules.blood` | ce qui est cherché ; les règles et leurs pages |
| `code.blood` | les scripts en arbres, et le chemin d'une valeur |
| `live.blood` `levels.blood` | démarrer le jeu ; compter, chercher la vue la plus chargée, dessiner |
| `files.blood` `report.blood` `main.blood` | lire un jeu, lancer les outils, répondre |
| `epreuve/` | onze jeux avec un danger et leurs jumeaux sains |
