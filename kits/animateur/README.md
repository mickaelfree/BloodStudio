# Kit `animateur`

Un texte dit ce que fait un corps, quand, et comment il passe d'un geste à l'autre. Les kits `mouvements`, `armes`, `attaques` et `vehicule` continuent de demander leurs gestes comme avant : le graphe les montre.

```
build/studio add games/NOM animateur
build/studio graphe games/NOM                    le graphe, une vie de douze secondes, une image .svg
build/studio graphe games/NOM --a 2.8 --json     un instant ; tout, pour une IA
```

Dans la fenêtre : page Gestes, bouton Graphe. Dans une partie : `Show: true` dans AnimateurSettings écrit l'état dans l'attribut `AnimateurEtat` de chaque corps.

## Le texte

Il est dans `code/shared/AnimateurGraphes.blood`, un texte par nom. `#` commence une remarque. Une faute est dite avec sa ligne, en rouge ; ce graphe ne joue pas, et le kit `mouvements` reprend le corps.

| Ligne | Sens |
| --- | --- |
| `etat marche geste marche` | joue `anims/marche.anim` ; en plus : `de 0.1 a 0.5`, `boucle`, `tient`, `rythme 1.5`, `rythme monte/3`, `heure VALEUR` (de 0 à 1) |
| `etat coup geste action` | le geste demandé par le jeu : `Mouvements.play`, une touche, une attaque |
| `etat va ligne allure` puis `point 5 marche` | mélange selon une valeur |
| `etat bouge plan devant cote` puis `point 0 5 chasse_d` | mélange selon deux valeurs ; `proche` prend le plus près, `ensemble` garde la même heure |
| `point … inverse`, `tourne -90`, `decale 0.5` | joué à l'envers ; dessiné de profil et remis de face ; décalé, pour poser le même pied |
| `etat x graphe NOM` | un graphe dans un état |
| `etat x vide`, `etat x roblox`, `etat x dure 0.3` | rien ; les animations de Roblox ; un temps, pour des nombres |
| `valeur coup 0 1 0.3 0` | un nombre qui suit l'état : temps, nombre, temps, nombre |
| `passage repos,bouge > saut si air et monte > -3 fondu 0.08` | `*` : depuis partout. En plus : `fin`, `apres 0.5`, `sur REPERE`, `garde` (même heure), `rang 0` (avant les autres), `courbe doux`, `droit` ou `vite` |
| `couche haut haut` | une couche par-dessus : `tout haut buste tete bras bras_d bras_g jambes` ; `ajoute`, `contre GESTE`, `force 0.5` ou `force VALEUR`, `si …` |
| `regard 70 40 si …` | la tête et le buste vont vers ce qui compte, jusqu'à ces degrés |
| `pieds si …` | les pieds vont sur le sol qui est là |

Une condition : `a > 2 et non b ou c`. Les noms que le corps donne :

`devant cote allure vitesse pas monte` (studs par seconde) · `air sol nage grimpe assis` · `vie` (de 0 à 1) `mort touche` · `action entier` (un geste du jeu ; il tient tout le corps) · `arme vise calme` · `temps` (dans l'état). Tout attribut du personnage est aussi un nom.

## Pour un script

```
let Animateur = require(game.GetService("ServerScriptService").Animateur)
Animateur.set(character, "colere", true)      un nom du graphe, pour tous les écrans ; un message quand il change
Animateur.look(character, point)              il regarde là
Animateur.graph(character, "garde")           un autre texte
Animateur.join(model)                         un personnage du jeu, avec des articulations
```

Sur un écran seulement : `AnimateurCorps` a `state`, `go` (y va par les passages), `look`, `hold` (la main reste sur une Attachment), `input`, `overlay` (un autre kit change la pose avant les pieds et les mains).

Un pas, un saut, une blessure, une mort : aucun message, chaque écran les trouve seul.

## Mesures

Le simulateur du studio, soixante images par seconde, parties de `kits/tests/animateur`. « Avant » est le kit `mouvements` seul.

| | Avant | Avec le graphe |
| --- | --- | --- |
| Pied porteur, huit directions de 3 à 16 studs/s : glisse au pire | 20,3 studs/s (R15), 14,5 (R6) | 0,7 (R15), 1,8 (R6) |
| Coup d'un autre joueur, sa vitesse en retard de 0,1 à 0,3 s : pied loin du dessin | 0,7 à 1,35 stud | 0 |
| Main ou pied qui saute en une image, six vies tirées au sort | 1,8 stud au pire | 0,34 (le choc dessiné d'un coup) |
| Debout de côté sur une pente de 20 degrés : pied dans le sol, en moyenne | 0,22 stud | 0,001 (R15), 0,2 (R6) |
| Marches d'un stud, à 5 studs/s : pied dans la marche, en moyenne | 0,16 à 0,30 stud | 0,01 à 0,03 (R15), 0,08 (R6) |
| Cinquante corps de près, instructions de toute la partie | 32,1 millions | 27,0 millions |
| Cinquante corps à 110 studs | 8,5 millions | 13,5 millions |

Cinquante corps font environ 120 000 instructions par image de près et 60 000 de loin ; `studio/vm` suppose qu'un téléphone en tient 200 000. De loin le graphe coûte plus qu'avant. De près, les seize corps les plus proches (`Full`) ont tout ; les autres bougent une image sur deux, sans correction des pieds.

## Limites

- Rien n'a tourné dans Roblox, ni sur un vrai téléphone. Le simulateur n'a pas de physique : les corps des épreuves sont menés à la main.
- La mort garde le corps entier en l'ancrant là où il tombe : à essayer dans Roblox Studio. `Death: false` rend celle de Roblox.
- La jambe du R6 est un seul bloc : elle ne se couche pas sur une pente.
- Un corps déjà animé par un numéro envoyé sur Roblox (`Numbers`) garde cette animation.
- `branchements/` : `git apply` donne à `mouvements`, `attaques` et `ennemis` ce qui leur manque. Sans eux, les kits marchent ensemble, mais les poses d'`attaques` et celles du graphe s'écrivent l'une sur l'autre, et `ennemis` garde ses trois nombres.

## Ce que font les originaux

Lus : Godot `b729a56c` (`scene/animation`, MIT) et ozz-animation `744eb9d9` (`include/ozz/animation/runtime`, `samples/foot_ik`, MIT). Aucune ligne n'en est copiée.

| L'original | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| Godot : états, fondu, courbe, priorité, condition, expression | oui | `etat`, `passage … si … fondu … courbe … rang` | `Textes` |
| passer tout de suite, à la même heure, à la fin ; recommencer | oui | rien, `garde`, `fin` | `Textes` |
| casser une boucle à la fin | oui | `fin` sur une boucle | non éprouvé à part |
| `travel`, `start` | oui | `go` | `Textes` |
| machine dans une machine | oui | `etat … graphe` | `Textes` |
| machine « groupée » | non : sert à l'éditeur de Godot | | |
| mélange à une et deux dimensions, triangles, le plus proche, synchronisé | oui | `ligne`, `plan`, `proche`, `ensemble` | `Textes`, `Cotes` |
| triangles faits à la main | non : peu de points, ils se trouvent seuls | | |
| `OneShot` : un geste par-dessus, arrêt, fondus | oui | une couche avec un état `vide` | `Autres`, `Changes` |
| le relancer au hasard (`autorestart`) | un peu | `apres`, sans hasard | |
| `Blend2/3`, `Add2/3`, `Sub2`, filtres par os | oui | couches, `ajoute`, `force`, parties du corps | `Textes` ; une force négative n'est pas éprouvée |
| `TimeScale`, `TimeSeek` | oui | `rythme`, `heure` | `Textes` |
| avance donnée par le dessin | oui | celle de `mouvements` | `ChainR15` |
| sons et appels dans une piste | oui | repères, dits une fois | `Moments` |
| regard avec limites, os à deux segments | oui | `regard`, `hold`, `MouvementsMembres` | `Regard` |
| chaînes longues, ressorts (cheveux, capes) | un peu | manque : nos corps n'ont pas ces os | |
| reciblage d'un squelette à l'autre | non : R6 et R15 sont faits ensemble | | |
| ozz : échantillons, mélange pondéré, partiel, additif | oui | les mêmes couches | `Textes`, `Changes` |
| pied au sol : bassin abaissé, cheville penchée | oui | `pieds` | `Pentes` |
| repères lus dans les deux sens | oui | `rythme` négatif, `inverse` | `Moments` en avant seulement |
| compression, calcul par quatre, fils d'exécution, maillage | non : Roblox s'en charge | poses lues une fois et partagées de loin | `Foule50Loin` |
