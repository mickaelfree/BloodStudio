# Ce qu'une commande dit pendant qu'on l'attend

Après 0,7 seconde, `build/studio` écrit une ligne, puis une autre toutes les quatre à dix secondes :

```
note : robot Mine : reste environ 12 s (16 s la dernière fois)
note : parties : 4 sur 20, reste environ 6 s
note : film, images dessinées : 162 sur 711, reste environ 28 s, puis le montage
note : robot Mine : en cours depuis 4 s, première fois ici : durée inconnue
```

- Ces lignes vont sur la sortie d'erreur et commencent par `note : `. La réponse, sur la sortie, ne change pas.
- Le temps vient de ce qui est déjà fait, ou de la dernière fois sur ce jeu. Sans l'un ni l'autre, la ligne dit depuis quand la commande travaille, ou ce qu'elle prend sur d'autres jeux. Une commande très en retard ne promet plus rien.
- Les durées sont dans `~/.cache/blood-studio/durees.txt`, sans nom de dossier. Le retirer ne change que ces lignes.
- `BLOOD_STUDIO_SUIVI=0` les éteint. Un programme du studio lancé par un autre ne dit rien ; un système sans `/proc` non plus.

Un outil qui sait où il en est écrit lui-même une ligne `note : …` : `studio` la montre tout de suite. `suivi.Pas` la compose, comme dans `studio/film/shoot.blood`.

Mesurer : `cd tools/mesure && blood run --release -- mot`.
