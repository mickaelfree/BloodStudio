# Objets originaux

118 modèles et 12 icônes faits pour ce projet, à partir de leur usage, sans copier ni regarder un autre objet. Licence : celle du projet, GPL-3.0-only ([LICENSE](../../LICENSE)), écrite en tête de chaque fichier. Le fichier est à la fois l'objet et sa recette.

```sh
build/studio find animal de ferme                       les trouver : ils passent avant ce qui n'a pas de licence
build/studio find modele abeille --add JEU              en mettre un dans un jeu
build/studio model JEU Abeille                          le peindre et le voir
build/studio pixel JEU IconePiece                       dessiner une icône
```

| | |
| --- | --- |
| Décor | Puits, Lampadaire, Banc, Fontaine, Cloture, PanneauBois, Charrette, Epouvantail, BoiteLettres, Parasol, FeuDeCamp, Totem, StatueGardien, ColonneBrisee, Palmier, Cactus, BonhommeNeige, Citrouille, Tombe, Arche |
| Outils, armes, équipement | Pioche, Hache, Marteau, Pelle, ArcChasse, Bouclier, BatonMage, Lance, Faux, CannePeche, Arrosoir, SacADos, LanterneMain, LongueVue, CleAnglaise, CasqueChevalier |
| Animaux | Chat, Chien, Lapin, Renard, Ourson, Poussin, Canard, Vache, Cochon, Mouton, Tortue, Hibou, Pingouin, Grenouille, Abeille, Licorne |
| Ennemis | Gelee, Squelette, GolemPierre, Araignee, Fantome, Gobelin, ChauveSouris, ChampiFache, RobotGarde, Dragonnet, Momie, Crabe |
| Butin et récompenses | PieceOr, GemmeBleue, SacOr, PotionVie, PotionVitesse, Parchemin, CleOr, Couronne, CoupeVictoire, OeufMystere, CadeauRuban, CoffreRoyal, CoeurVie |
| Bâtiments et passages | Maisonnette, TourGuet, MoulinVent, Echoppe, TenteCamp, Grange, PhareMer, Igloo, ChateauFort, PontCorde, UsineCheminees, FuseeDepart, PortailMagie |
| Machines et boutique (tycoon) | Presse, TapisRoulant, FourPain, Distributeur |
| Obby et course | Tremplin, DrapeauEtape, LameTournante, BarreLave, ArcheArrivee, PilePneus, ConeRoute, Kart, CamionBenne, FeuDepart, Podium |
| Thèmes pirate, bonbon, espace, grimoire, mine | CanonBronze, Barque, AncreRouillee, Tonnelet, DonutGeant, CornetGlace, Soucoupe, Satellite, PileLivres, Chaudron, Chandelier, RocheOr, CristauxGrotte |
| Icônes, 18 pixels | IconeAnimal, IconeBouclier, IconeCadeau, IconeCle, IconeCoeur, IconeCoffre, IconeEclair, IconeEpee, IconeEtoile, IconeGemme, IconePiece, IconePotion |

Treize navires, leurs tourelles et leur port sont à part, en modèles entiers : [navires](navires/README.md).

## Quarante objets plus travaillés

Araignee, BatonMage, Bouclier, CadeauRuban, CasqueChevalier, ChampiFache, Chat, Chien, CleOr, CoeurVie, CoffreRoyal, CoupeVictoire, Dragonnet, DrapeauEtape, FourPain, Gelee, GemmeBleue, Gobelin, GolemPierre, Hache, Kart, LameTournante, Lapin, Licorne, Marteau, OeufMystere, Pelle, PieceOr, Pingouin, Pioche, PotionVie, PotionVitesse, Presse, RobotGarde, RocheOr, SacADos, SacOr, Squelette, Tremplin, UsineCheminees.

Chacun a ses proportions écrites avant d'être modelé : `# mesures` (largeur, profondeur, hauteur), `# face` et `# cote`, le contour voulu en points, en studs (`demi` : une moitié, l'autre est son reflet). Trois matières au plus : `Corps`, `Piece`, et un seul `Accent`, qui brille en peinture ; un jeu en blocs n'en montre que la couleur.

Le contour obtenu a été comparé au contour voulu avec `sculta-blood make … --against DESSIN --from front` puis `right`. L'outil dit « bon » à partir de 0,85. Sous ce seuil au 1er janvier 2027 : Squelette (face 0,82, côté 0,81), LameTournante (face 0,84), Kart (face 0,849), Licorne (côté 0,847). Le dessin du contour n'a pas de trou : l'air entre deux jambes compte comme un écart.

Les 78 autres modèles sont plus simples, avec plus de couleurs et des arêtes fines.

## Poids

Dans un jeu, tant que rien n'est envoyé à Roblox, un modèle est fait de blocs : 90 au plus, 45 en moyenne. En maillage peint : moins de 2 500 triangles avant allègement. `blood test find` le vérifie pour tous, avec la couleur de chaque bloc et la fermeture de chaque pièce.

## En ajouter un

1. `modeles/NOM.sculta`. Première ligne : `# SPDX-License-Identifier: GPL-3.0-only`. Deuxième : ce que c'est, puis ` ; ` et à quoi il sert ; c'est ce que `studio find` lit.
2. Une pièce par ligne : deux yeux réunis dans une liste sont taillés ensemble sur une grille plus grosse, et coûtent plus de blocs.
3. `# detail N`, de 6 à 14 : la finesse des pièces rondes. Prendre la plus haute qui reste sous 90 blocs.
4. Écrire d'abord `# mesures`, `# face` et `# cote`, comme dans `Hache.sculta`. Grands volumes, arêtes larges, puis deux ou trois détails utiles.
5. Le sol est à Z = 0, l'avant regarde -Y. Le regarder, peint et dans un jeu, avant de le garder.

Un nom déjà pris ailleurs dans le catalogue change la demande exacte de l'autre : en choisir un neuf.

## Limites

- Style volontairement simple, en formes franches. Pas de squelette : un animal ou un ennemi ne bouge pas ses pattes.
- Dans un jeu en blocs, lampes, flammes et accents ont une couleur, pas de lumière.
- Jamais vus dans Roblox : seulement dans les images et le simulateur du studio.
- GPL-3.0-only convient au dépôt ; pour un jeu vendu, demander au propriétaire du projet.
