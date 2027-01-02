# Une icône et des vignettes composées

```sh
build/studio affiche JEU --modele tous               quatre modèles remplis depuis le jeu, en vignette et en icône
build/studio affiche JEU --modele heros-devant --write   écrit les fiches dans images/, à changer à la main
build/studio affiche JEU                             dessine et juge chaque images/NOM.affiche
build/studio affiche JEU --qui                       ce qu'un plan peut montrer : tenues, créatures, modèles, mouvements
build/studio affiche mots                            tous les mots d'une fiche
```

`studio vitrine` prend des photos d'une partie ; `studio affiche` compose. Les images vont dans `build/affiche/`, avec `Planche.png` : chaque affiche en grand, puis à 150 et à 64 points de haut. Rien n'est envoyé. Un jeu de `games/` : huit images en une dizaine de secondes, sans carte graphique.

Modèles : `petit-contre-geant`, `heros-devant`, `deux-camps`, `monstre-derriere`. Le héros vient de `tenues/`, le monstre de `creatures/` ou des modèles du jeu (reine, boss, dragon…), le décor du plus grand modèle, les couleurs du nom du jeu. Ce que le jeu n'a pas est prêté par le kit `heros`, et l'`avis` le dit : une affiche ne promet que ce qui est dans le jeu.

## Une fiche

```
affiche vignette
ciel #10204F #2E6E9E #FFC27A
  rayons 22 72 46
  astre 72 40 30 #FFD79A
mer 66 #3FA8B8 #0B2F4E
plan geant
  creature noyee 0 0 0 tour 24 coup 0.5
  vue 0 -16 46
  place 47 -6 54 92
  deborde
  trait 7 #FFFFFF
  halo 60 #FFD79A
  plonge 8
plan heros
  heros vigie 0 0 0 tour -34 pose saut 0.2 visage colere
  place 6 42 36 50
  trait 7 #FFFFFF
titre DERNIER PHARE
  boite 2 2 46 40
```

Du fond vers l'avant. Chaque plan a son plateau et sa caméra : `vue TOUR PLONGEE ANGLE`. Une plongée de -20 regarde d'en bas et un grand angle grandit ce qui est près. Le plan est dessiné deux fois plus grand, découpé par les numéros d'objets du rendu (pas par la couleur), puis mis entier dans sa `place`, les pieds sur la ligne du bas. Sans `lumiere`, un sujet sombre est éclairci et un sujet pâle retenu.

`studio make` fait aussi les `.affiche`, dans `build/media/`, et ne les refait que si la fiche, ce qu'elle montre ou l'outil a changé : un script changé ne redessine rien. Sa réponse redit ce que le juge changerait, dans `affiches_a_changer`.

## Le juge

Il réduit l'image à 64 et à 150 points de haut. Il refuse : un sujet de moins de 11 points sur 64, des sujets sur moins de 18 % de l'image (28 % pour une icône), des couleurs qui se confondent avec ce qui est autour, un sujet trop sombre, un plan coupé sans `deborde`, un titre sur plus de 16 % d'un sujet, des lettres de moins de 6 points sur 64 ou sans bord. `a_changer` donne la ligne de la fiche et ce qu'il faut y écrire. Code 0 : rien à changer ; 2 : à corriger.

Ce qu'il ne sait pas : si l'affiche donne envie, si le visage est tourné vers nous, si deux sujets se gênent. Les modèles passent le juge sur les quinze jeux de `tests/game/` (120 images). Les seuils viennent des affiches des six jeux de `games/`, regardées une à une, pas de vrais clics.

## Ce qui manque

- Les corps viennent du kit `heros` : un personnage que seuls les scripts du jeu habillent n'est pas repris.
- Les particules, les faisceaux et les écrans d'un modèle ne sont pas dessinés.

| Fichier | Rôle |
| --- | --- |
| `sheet.blood` | La fiche, ses mots, et chaque erreur avec sa ligne. |
| `set.blood` | Le plateau : modèles, créatures et héros posés sous une lumière à nous. |
| `shot.blood` | La caméra, le dessin et la découpe. |
| `sky.blood` | Ciel, rayons, nuages, mer et sol, par formules. |
| `compose.blood` | Traits, halos, ombres, eau et titre en relief. |
| `judge.blood`, `models.blood` | Le juge ; les quatre modèles. |
