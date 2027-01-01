# doctor : ce qui manque à cette machine

```sh
build/studio doctor          # ce qui manque, ce que cela empêche, la ligne à copier
build/studio doctor --json   # pour un programme
```

Il regarde, et ne change rien. Code de sortie : 0 si un jeu se fait et se joue ici, 2 si un programme du studio manque.

| Fichier | Rôle |
| --- | --- |
| `look.blood` | des faits : les programmes de `PATH`, l'écran, Windows ou non |
| `say.blood` | ce que chaque manque empêche, et sa ligne |

- Les lignes `apt-get` et celle du compilateur ont été copiées dans un Ubuntu 24.04 vide : chaque manque a disparu, puis `studio test` a marché.
- Hors d'Ubuntu et de Debian, il donne le nom du paquet sans ligne : aucune autre n'a été essayée.
- Les conseils pour l'écran sous Windows (`wsl --update`) viennent de la documentation de Microsoft, pas d'un essai.
- Si la bibliothèque C du système est trop vieille, il ne démarre pas non plus : le système dit alors `version GLIBC_… not found`. Il faut Ubuntu 24.04 ou plus récent.

Un programme de plus à chercher : un mot dans `TOOLS`, une ligne dans `answer`, un cas dans `doctor_tests.blood`.
