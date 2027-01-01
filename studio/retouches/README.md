# Retouches : ce qu'on change à la main tient

On fait un jeu depuis une fiche, on déplace un rocher à la souris, on change la fiche, on essaie un style. Le rocher reste déplacé.

```sh
build/studio retouches games/MonJeu              # ce qui a été changé à la main, numéroté, et ce qui attend
build/studio retouches games/MonJeu rend 3       # la 3 redevient ce que le studio avait fait
build/studio retouches games/MonJeu rend tout
```

Rien à déclarer. L'éditeur, `studio change`, une IA ou un éditeur de texte : tout ce qui change `maps/*.scene`, `maps/*.place` ou `models/*.scene` est vu, objet par objet, au prochain `studio game`, `studio theme` ou `studio map`.

## Ce qui se passe quand le jeu est refait

1. Le studio garde dans `studio.made` ce qu'il avait écrit. La différence avec le disque donne les retouches, comme des intentions : « Rocher 3 de Carriere : +3 0 +2 ».
2. Elles sont refaites sur la nouvelle carte.
3. Celle qui ne s'applique plus **attend**, avec sa raison, et revient d'elle-même quand elle s'applique à nouveau. La réponse la nomme dans `waiting`. Jamais un oubli sans un mot.

| Elle attend quand | Exemple |
| --- | --- |
| l'objet n'existe plus | `il n'y a plus que 2 Rocher`, `Decor_Sapin n'existe plus` après un style |
| sa zone n'existe plus | `Volcan n'existe plus` |
| elle mettrait l'objet dans un mur ou dans le vide | `il serait pris dans Wall_Grotte`. Un objet que vous aviez mis en l'air y retourne |
| elle couperait la carte | `on n'atteindrait plus tout dans cette carte`, prouvé à pied par `studio theme` |
| la nouvelle carte le dit déjà | `cette carte est déjà ainsi` |

Un modèle dont une retouche ne s'applique plus reste entier, comme vous l'avez fait, et il est nommé dans `kept`. Les réglages (`*Settings.blood`), écrans et scripts se réunissent toujours ligne par ligne (`studio/forge`).

## Une ligne de plus dans la fiche ne déplace rien

`studio game` laisse chaque objet où il était dans sa zone ; un objet neuf prend une place libre, sur le même côté du chemin. Une zone plus longue repousse les suivantes, d'un bloc. Si une zone n'a plus de place, elle est redessinée et nommée dans `redrawn`. Pour tout redessiner : `studio map JEU`.

Les blocs sans nom sont numérotés par zone (`Bloc_Carriere_12`).

## `studio.retouches`

Un petit texte, à versionner avec le jeu. Mêmes mots que les pièces.

```
maps/Carriere.place
  change Rocher 3 place +3 0 +2 ; angle 2
  enleve Cuivre 1 # Cuivre n'existe plus
  ajoute modele Arbre place 3 0.5 -12 ; pres Arrive_Carriere
```

`change NOM N` : le N-ième de ce nom dans son fichier ; `place` est un pas. `ajoute … pres` : une place comptée depuis l'arrivée de la zone. Après ` # ` : elle attend. `comme` décrit un bloc sans nom. Seules les lignes qui attendent sont relues : pour enlever une retouche, `rend`.

## Une seule carte

`carte ville` dans la fiche (simulateur ou combat) : une vraie carte de `studio world`, chaque zone dans le lieu de son nom, ses objets sur son sol, un mur et une porte `Wall_ZONE` devant chaque zone payante. Formes : `ville ile plaine vallee foret canyon banquise archipel volantes grotte`. La fiche écrit `monde.world` ; le changer (`graine`, `ambiance`, `teinte`, un lieu) puis `studio game JEU`. Sans la ligne `carte`, un `monde.world` posé à côté de la fiche marche aussi : il lui faut un `lieu` par zone et une `barriere` pour chacune après la première.

Ce monde garde ses couleurs quand le style change ; les écrans, sons et effets suivent le style.

## Dans le code

`remake(liste, disque, neuf, memoire, tient, refusees)` fait tout, sans toucher au disque ; `studio game` et `studio theme` l'appellent. `on_world` pose les zones sur un monde. `two_starts` et `hidden` servent à `studio note`.

## Limites

- Après un style, un décor (`Decor_…`) ou un bloc repeint n'a souvent plus d'équivalent : il attend. Objets de la fiche et ajouts suivent.
- Tycoon, obby, course et tir : les retouches tiennent, mais un changement de fiche peut déplacer le décor du studio (pas de point d'arrivée par zone).
- Une variante (`studio variant`) et un monde seul (`studio world`, sans fiche) gardent encore un fichier retouché en entier.
- `carte` : huit zones au plus, et pas d'arène : elle fait 52 studs, et un lieu de `studio world` s'arrête à 32 de rayon. Une zone trop pleine est refusée, avec ce qu'il faut changer.
- Un objet que le fichier de `models/` ne dit pas en blocs (`.sculta`) compte pour un stud quand on cherche un mur.
