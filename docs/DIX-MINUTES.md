# Commencer en dix minutes

[Sommaire](../README.md#toutes-les-pages)

La machine doit être prête : [les cinq lignes de l'étape 1](DEMARRAGE.md#1-préparer-la-machine), une seule fois. Ensuite, tout se copie dans l'ordre. Une épreuve suit cette page mot à mot.

## 1. Faire un jeu, une seconde

```sh
build/studio game tests/game/RoyaumeMine.fiche games/MonJeu
```

La réponse commence par `"ok":true`.

## 2. Y jouer

```sh fenêtre
build/studio desk games/MonJeu
```

Clique sur **Jouer**. Z Q S D pour marcher, Espace pour sauter, un clic sur un rocher pour le frapper, Échap pour arrêter. Sans écran, l'image de la carte :

```sh
build/studio desk games/MonJeu --image games/MonJeu/build/fenetre.png
```

## 3. Le changer

Ajoute ces deux lignes à la fin de sa fiche :

```ajout games/MonJeu/studio.fiche
zone Cratere prix 90000
  objet Lave gain 300 coups 9 nombre 4
```

```sh
build/studio game games/MonJeu
build/studio theme games/MonJeu pirate
build/studio play games/MonJeu
```

`play` joue les parties d'essai : si une chose est cassée, il dit laquelle.

## 4. Demander au studio

Tu n'as pas à connaître les commandes. Dis ce que tu veux, avec tes mots, même avec des fautes : la réponse est trois commandes à copier, et ce que chacune change.

```sh
build/studio aide "ajouter un boss"
build/studio aide "my boss is too hard"
build/studio add games/MonJeu boss
```

Sans un mot, le studio regarde le dossier et dit quoi faire maintenant :

```sh
build/studio
```

## Et après

Ta propre idée, jusqu'à la publication : [les dix étapes](DEMARRAGE.md). Toutes les commandes : [COMMANDES](COMMANDES.md).
