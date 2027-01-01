# Écrans avec un style

Ce dossier tient les dessins et les scripts de jeu. L'outil qui les ajoute est dans `studio/styles`.

Onze écrans prêts à jouer, en huit styles, ajoutés à un jeu en une commande.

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
| `recompense` | `Recompense` | un cadeau et ce qu'il contient ; il donne 100 de la monnaie du jeu à la première arrivée de chaque joueur, anciens compris |
| `reglages` | `Options` | musique, sons, moins d'animations |
| `accueil` | `Accueil` | premier écran : nom du jeu, nouveautés, jouer |
| `pets` | `Compagnons` | œufs aux chances affichées, pets gardés, sortis, libérés |
| `quetes` | `Quetes` | quêtes du jour et longues, progrès, récompense à prendre |
| `echange` | `Echange` | échange entre deux joueurs, confirmé deux fois par chacun |
| `fin` | `FinPartie` | résultat, étoiles, gains, rejouer |

Styles : `arene`, `bonbon`, `grimoire`, `pirate`, `slime` (gelée qui coule), `chantier` (tôle, bandes jaunes), `bd` (encre et trames), `temple` (pierre en gradins). Chacun a ses images dans `STYLE/images/` : sept écrans et la page étirable. `bash tests/studio_styles.sh DOSSIER` les refait toutes (`DOSSIER/STYLE/invocation/telephone.png`, `DOSSIER/STYLE/boutique/telephone.png`, `DOSSIER/STYLE/page.png`).

Après l'ajout, changer seulement `code/shared/NOMReglages.blood`. Le serveur décide des prix, des tirages et des gains. Avec le kit `sauvegarde`, tout est gardé d'une visite à l'autre, l'argent compris. Sans lui, le jeu prévient que rien n'est gardé. Le kit `monnaie`, ajouté après, reprend le même argent.

Les fichiers communs, `Ecran….blood`, arrivent avec le premier écran et sont ensuite au jeu : un nouvel écran ne les change pas. Un écran dont le nom est déjà pris dans le jeu est refusé, et rien ne change.

## Parler aux écrans depuis un script

- Ouvrir : `player.SetAttribute("OpenPanel", "Magasin")` dans un script du joueur. Un script du serveur ne rouvre pas une fenêtre que le joueur a fermée : pour lui, la valeur n'a pas changé. Une seule fenêtre à la fois, kits compris.
- Achat fait : `ServerStorage.MagasinAchat.Event` donne le joueur et l'objet. L'effet de l'objet est à écrire.
- Ce que le joueur a : attributs `Objet_ID` et `Heros_NOM` ; ce qu'il porte : `Porte_Objets` et `Porte_Heros`.
- Jauges : attributs `Energie`, `EnergieMax`, `Experience`, `ExperienceMax`, `Niveau`, écrits par le serveur. Une jauge sans attribut est cachée.
- Cadeau : `ServerStorage.RecompenseMontrer.Fire(player, Table { Titre: "…", Texte: "…", Gains: […] })`. Cet ordre montre ; il ne donne rien. Seul le cadeau d'arrivée donne : `Bienvenue: false` dans `RecompenseReglages.blood` l'enlève. Sinon, ajuster les parties des kits qui comptent l'argent.
- Accueil : il s'ouvre à l'arrivée. `ServerStorage.AccueilJoue.Event` donne le joueur qui appuie sur JOUER, une fois par visite.
- Quêtes : `ServerStorage.QueteAvance.Fire(player, "Monstres", 1)` fait avancer toutes les quêtes dont `Compte` est `"Monstres"`. Minutes, jours de visite, argent gagné, achats et œufs se comptent seuls. `QuetePrise.Event` : une récompense a été prise.
- Fin de partie : `ServerStorage.FinMontrer.Fire(player, Table { Victoire: true, Etoiles: 3, Lignes: […], Gains: […] })`. Un gain `Argent: true` est donné par le serveur ; les autres, à donner soi-même. Sans table, il montre un exemple et ne donne rien. `FinRejouer.Event` : le joueur veut rejouer.
- Pets : attributs `PetsOut` (noms, avec des virgules) et `PetsGain` (1.25 pour 25 % de plus). `CompagnonsEclos.Event` : un œuf a donné un pet.
- Échange : `EchangeFait.Event` donne, pour chacun des deux joueurs, ce qu'il a donné et reçu.
- Sons : numéros vides dans les réglages, donc silence. Mettre la musique du jeu dans le `SoundGroup` `Musique` pour que le réglage agisse.

## Avec les kits

- `sauvegarde` et `monnaie` : `EcranDonnees` les trouve seul. Sans `monnaie`, l'argent est l'attribut `Money` du joueur.
- `pets` : l'écran `pets` montre les œufs et les pets du kit (`PetsSettings`) et cache le panneau du kit. Sa partie `play/Pets.play` clique l'ancien panneau : l'enlever. Sans ce kit, l'écran a ses propres pets, mais ils ne marchent pas derrière le joueur.

- `menu` : les écrans entrent seuls dans sa grille et leurs boutons disparaissent du jeu.
- `quetes` et `echange` : un jeu prend le kit ou notre écran. Ajouter le second est refusé, sans rien changer.

## L'échange

On échange la monnaie, les objets de `Magasin`, les héros d'`Invocation` et les pets. Les objets propres au `Sac` n'y sont pas : ils sont redonnés à chaque visite.

1. L'un propose, l'autre dit oui. Un non bloque la demande 30 secondes.
2. Tout changement annule les confirmations des deux et ferme le bouton 3 secondes.
3. PRÊT, puis CONFIRMER, chacun. La confirmation porte le numéro de l'offre vue : une offre plus récente la refuse.
4. Le serveur revérifie tout, puis prend tout d'un coup. Avant ce moment, rien n'a quitté personne.
5. Avec `sauvegarde`, ce qui est pris attend dans la sauvegarde de chacun, puis une seule écriture décide pour les deux. Si un joueur part, ou si le serveur ou la sauvegarde tombe, la visite suivante lit cette décision : chacun reçoit, ou chacun reprend.

Le kit `echange` répond au même besoin, pour la monnaie et les pets, avec un blocage de joueur.

## Images étirables

Les écrans sont dessinés sans aucune image. Pour alléger un jeu, `build/studio ui --page STYLE page.png` dessine une page (1024 × 1024) de boutons, panneaux, cartes, rubans, pastilles et étoiles. L'envoyer soi-même à Roblox, puis écrire son numéro dans `Page`, dans `code/shared/EcranImages.blood`. Rien n'est envoyé par l'outil. Une pièce plus petite que son image garde son dessin sans image. Les jauges n'ont pas d'image : elles n'ont que deux boîtes.

Sur un téléphone, les boutons des kits et ceux de ces écrans peuvent se couvrir quand un jeu a les deux pour la même chose (`boutique` et `Magasin`, par exemple) : n'en garder qu'un, ou ajouter le kit `menu`, qui range tout.

## La place de chacun pendant le jeu

- Le haut au milieu est aux mots du jeu, à l'objectif et au tutoriel : aucun de ces écrans n'y est.
- `Jauges` : à gauche sous l'argent sur un écran tactile, en bas à gauche ailleurs.
- Les boutons d'ouverture : à droite, sur trois rangs. Sur un téléphone couché, ils sont plus petits et restent au-dessus du saut.
- Essayé par deux et par trois avec les kits, sur six appareils. Reste serré : `echange` avec `equipes` et `tutoriel` à la fois, sans `menu`.

## Ajouter un style

`STYLE/style.txt` : une phrase, puis `screen MOT NOM phrase`. `STYLE/pieces.ui` donne les pièces que les écrans demandent :

- fenêtres : `Voile`, `Decor`, `Fenetre`, `Boite`, `Ruban`, `Aura` (facultatif) ;
- boutons : `Bouton`, `BoutonFort`, `BoutonDoux`, `Fermer`, avec `Taille` (UIScale) et `Dessus` qui contient `Voile` (CanvasGroup) ;
- places : `Case`, `Creux`, `Etiquette`, `Compteur`, `PlaqueNom`, `Jauge` avec `Plein`, `Curseur` ;
- cartes de 136 × 214 : `CarteRare`, `CarteEpique`, `CarteLegendaire`, `CarteMythique`, `Dos`. Dans une carte, `Teinte` est la couleur du rang et `Encre` celle de son nom écrit sur une `Case` (contraste de 4,5 au moins) ;
- textes : `TexteBouton`, `TexteTitre`, `TexteFort`, `TexteNote`, `TexteCase`, `TexteSeul`.

Le dessin d'une pièce va dans son `Frame Peau`, dont `LayoutOrder` est son numéro dans la page. Une pièce de `communs.ui` redessinée par le style le remplace.

Un style peut aussi donner :

- son propre écran, `STYLE/boutique.ui` par exemple, avec les mêmes noms et d'autres places. `slime`, `chantier` et `bd` ont chacun leur boutique ; les onglets peuvent être l'un sous l'autre ;
- `Frame Appui` dans `Bouton` : la place, le tour et la taille d'un bouton enfoncé ;
- `Frame Geste` dans `Decor` : d'où vient une fenêtre (`Position`), son tour, sa taille de départ, sa durée en centièmes (`LayoutOrder`) et son rythme (`ZIndex`, numéro dans `Enum.EasingStyle`, de 2 à 6) ;
- `Frame Eclat` dans `Decor` : ce qui vole lors d'un gain ;
- `Marque`, le cadre de ce qui est choisi, `Gemme`, la monnaie, et toute autre pièce de `communs.ui`.

Mettre hors de `Peau` ce qui ne doit pas s'étirer : gouttes, bandes, mousse.

## Les mouvements

`EcranMouvement` les donne à tous les styles : ouverture, `gagne` (la monnaie saute), `manque` (le compteur dit non), `eclate` (un achat), `rare` (une onde, puis des éclats). Moins d'une demi-seconde chacun. Avec `MoinsAnimations`, aucun n'a lieu et l'état final est là tout de suite. À la manette, le choix reste dans la fenêtre ouverte.

## Essais

`bash tests/studio_styles.sh [DOSSIER]` : environ sept minutes sur quatre cœurs pour les huit styles. Il ajoute chaque écran, relit les fichiers Roblox avec Lune, joue les scripts sur six tailles, avec des mots longs, de grands nombres, des fermetures soudaines, une manette et un client qui triche. `DOSSIER` reçoit toutes les images.

Une histoire (`.film`) est une suite d'ordres, expliqués en tête de `studio/styles/film.blood`.

Un écran que seul un script du jeu ouvre a un petit script d'essai dans `essais/code/`. Il ne va jamais dans un jeu.

## Limites

- Essayé dans le simulateur de Blood Studio, pas encore dans Roblox.
- Le simulateur partage les attributs écrits par un client avec le serveur ; Roblox ne le fait pas.
- Les polices sont des versions proches et libres de celles de Roblox : une coupure de ligne peut changer un peu.
