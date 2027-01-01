# Bandes-annonces et vidéos courtes, avec Bloodshot

Blood Studio copie aujourd'hui un petit tour de caméra de 4 s. Le but : une vraie bande-annonce d'un jeu, en une commande, avec la version à jour de Bloodshot (github.com/anomalyco/bloodshot, MIT, écrit en Blood 0.0.29).

```
studio film DOSSIER PLAN            fabrique build/films/PLAN.mp4 depuis films/PLAN.film
studio film DOSSIER PLAN --still 3  une seule image, à 3 s
studio film DOSSIER PLAN --vertical 1080 x 1920, pour les vidéos courtes
```

Un plan décrit des prises : caméra, durée, ce qui se joue, effet, son, texte à l'écran. Les images du jeu viennent de `studio/render` (ce que le joueur verra) ; Bloodshot fait le montage, les titres, le son et, si on le demande, des images 3D plus riches, annoncées comme telles. Aucune image ne promet ce que le jeu ne fait pas.

Une même graine donne le même fichier. Une prise cassée n'oblige pas à refaire les autres.

Mode d'emploi et réglages d'un plan : [studio/film](../studio/film/README.md).
