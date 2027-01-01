# Écrans avec un style

Ce dossier tient les dessins et les scripts de jeu. L'outil qui les ajoute est dans `studio/styles`.

Six écrans prêts à jouer, en quatre styles, ajoutés à un jeu en une commande.

```sh
make game-tools                                   # une fois
build/studio ui games/MonJeu                      # la liste
build/studio ui games/MonJeu bonbon boutique      # ajoute l'écran et ses scripts
build/studio ui games/MonJeu --film boutique      # ses images, avec les vrais scripts
```

| Écran | Nom dans le jeu | Ce qu'il fait |
| --- | --- | --- |
| `invocation` | `Invocation` | tirage de héros, chances affichées, garantie, cartes révélées |
| `boutique` | `Magasin` | rayons, objets, prix, achat |
| `inventaire` | `Sac` | objets et héros possédés, un équipé à la fois |
| `barre` | `Jauges` | vie, énergie, expérience, niveau |
| `recompense` | `Recompense` | un cadeau et ce qu'il contient |
| `reglages` | `Options` | musique, sons, moins d'animations |

Styles : `arene`, `bonbon`, `grimoire`, `pirate`. Chacun a trois images dans `STYLE/images/` : invocation, boutique et page étirable. `bash tests/studio_styles.sh DOSSIER` les refait toutes (`DOSSIER/STYLE/invocation/telephone.png`, `DOSSIER/STYLE/boutique/telephone.png`, `DOSSIER/STYLE/page.png`).

Après l'ajout, changer seulement `code/shared/NOMReglages.blood`. Le serveur décide des prix, des tirages et des gains. Avec les kits `sauvegarde` et `monnaie`, tout est gardé d'une visite à l'autre. Sans eux, le jeu prévient que rien n'est gardé.

## Parler aux écrans depuis un script

- Ouvrir : `player.SetAttribute("OpenPanel", "Magasin")`. Une seule fenêtre à la fois, kits compris.
- Achat fait : `ServerStorage.MagasinAchat.Event` donne le joueur et l'objet. L'effet de l'objet est à écrire.
- Ce que le joueur a : attributs `Objet_ID` et `Heros_NOM` ; ce qu'il porte : `Porte_Objets` et `Porte_Heros`.
- Jauges : attributs `Energie`, `EnergieMax`, `Experience`, `ExperienceMax`, `Niveau`, écrits par le serveur. Une jauge sans attribut est cachée.
- Cadeau : `ServerStorage.RecompenseMontrer.Fire(player, Table { Titre: "…", Texte: "…", Gains: […] })`. Il montre ; il ne donne rien.
- Sons : numéros vides dans les réglages, donc silence. Mettre la musique du jeu dans le `SoundGroup` `Musique` pour que le réglage agisse.

## Images étirables

Les écrans sont dessinés sans aucune image. Pour alléger un jeu, `build/studio ui --page STYLE page.png` dessine une page (1024 × 1024) de boutons, panneaux, cartes, rubans, pastilles et étoiles. L'envoyer soi-même à Roblox, puis écrire son numéro dans `Page`, dans `code/shared/EcranImages.blood`. Rien n'est envoyé par l'outil. Une pièce plus petite que son image garde son dessin sans image. Les jauges n'ont pas d'image : elles n'ont que deux boîtes.

## Ajouter un style

`STYLE/style.txt` : une phrase, puis `screen MOT NOM phrase`. `STYLE/pieces.ui` donne les pièces que les écrans demandent :

- fenêtres : `Voile`, `Decor`, `Fenetre`, `Boite`, `Ruban`, `Aura` (facultatif) ;
- boutons : `Bouton`, `BoutonFort`, `BoutonDoux`, `Fermer`, avec `Taille` (UIScale) et `Dessus` qui contient `Voile` (CanvasGroup) ;
- places : `Case`, `Creux`, `Etiquette`, `Compteur`, `PlaqueNom`, `Jauge` avec `Plein`, `Curseur` ;
- cartes de 136 × 214 : `CarteRare`, `CarteEpique`, `CarteLegendaire`, `CarteMythique`, `Dos` ;
- textes : `TexteBouton`, `TexteTitre`, `TexteFort`, `TexteNote`, `TexteCase`, `TexteSeul`.

Le dessin d'une pièce va dans son `Frame Peau`, dont `LayoutOrder` est son numéro dans la page. Une pièce de `communs.ui` redessinée par le style le remplace.

## Essais

`bash tests/studio_styles.sh [DOSSIER]` : environ une minute. Il ajoute chaque écran, relit les fichiers Roblox avec Lune, joue les scripts sur six tailles, avec des mots longs, de grands nombres, des fermetures soudaines, une manette et un client qui triche. `DOSSIER` reçoit toutes les images.

Une histoire (`.film`) est une suite d'ordres, expliqués en tête de `studio/styles/film.blood`.

## Limites

- Essayé dans le simulateur de Blood Studio, pas encore dans Roblox.
- Le simulateur partage les attributs écrits par un client avec le serveur ; Roblox ne le fait pas.
- Les polices sont des versions proches et libres de celles de Roblox : une coupure de ligne peut changer un peu.
