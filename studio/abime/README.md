# `studio abime` : des fichiers abîmés devant chaque commande qui lit un fichier d'ailleurs

```sh
studio abime                         # tous les lecteurs, 28 essais chacun
studio abime rbxl png --essais 500   # deux lecteurs, longtemps
studio abime jeu-regles --depuis 11 --essais 1 --garde /tmp/fautes   # refaire un essai, et garder son fichier
studio abime --liste
```

Aucun hasard : le numéro 11 d'un lecteur est le même fichier partout. Ce sont les vrais programmes, lancés chacun dans un dossier à lui, sans dossier personnel, sans clé et sans réseau.

Ce qui est abîmé : fichier coupé, octets changés ou à zéro, longueurs énormes sur deux ou quatre octets, morceaux doublés ou enlevés, noms qui sortent du dossier (`../`, chemin entier, `\`, NUL) ; dans un texte, aussi les nombres énormes, l'imbrication profonde (60 000), une ligne d'un million de signes, des octets qui ne sont pas du texte. Les sommes d'un PNG sont refaites, sinon la première cacherait tout le reste.

Une faute, c'est : plus de 5 s ; un arrêt brutal ; un code autre que 0, 1 ou 2 ; un refus sans un mot ; un fichier écrit hors du dossier de sortie ; ou le fichier sain refusé. Chaque programme a 2 Gio d'adresses au plus, si `prlimit` est là ; sinon la réponse dit que la mémoire n'est pas bornée.

Les bibliothèques ont déjà leurs propres essais, bien plus nombreux : `media`, `mesh`, `audio`, `rbxl`, `rbxlx`, `pixel`, `pack`. Ici, c'est la commande entière.

Un lecteur de plus : une ligne dans `readers` (`main.blood`), et son fichier sain dans `samples.blood`.

## Un gros jeu reçu

`studio abime place 20000 FICHIER.rbxl` fabrique une place de 20 000 objets comme les gens en envoient : vieilles classes, unions, maillages, scripts de 200 000 octets dont certains désactivés, noms vides, en double, avec `/`, `"`, emoji ou 300 signes. `received_tests.blood` la reçoit, change un objet de chaque nom et relit la place construite : un seul a changé, le bon, et `undo` rend les mêmes octets.
