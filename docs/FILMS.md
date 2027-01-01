# La bande-annonce d'un jeu

Le film montre de vraies parties de `play/`, jouées par les vrais scripts. Aucune image ne promet ce que le jeu ne fait pas.

[Sommaire](../README.md#toutes-les-pages)

```
studio film DOSSIER --modele simulateur   écrit films/Bande.film ; ou combat, course
studio film DOSSIER Bande --still 4.5     une seule image, à 4,5 s
studio film DOSSIER Bande --rapide        tout le film, en petit
studio film DOSSIER Bande                 build/films/Bande.mp4, 1920 x 1080
studio film DOSSIER Bande --vertical      1080 x 1920, pour les vidéos courtes
```

Commence par `--still` : une image vient en quelques secondes, un film en une à plusieurs minutes. Une prise déjà faite est gardée ; seules celles qui changent sont refaites. La même graine donne le même fichier.

Un plan, `films/NOM.film`, décrit des prises : caméra, durée, partie, effet, son, texte. Tous ses mots, et le montage plus riche par [Bloodshot](https://github.com/anomalyco/bloodshot) : [studio/film](../studio/film/README.md).

Une petite vidéo sans plan vient déjà avec `studio make`, depuis `videos/*.video`.
