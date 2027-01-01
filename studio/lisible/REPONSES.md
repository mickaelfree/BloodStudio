# Les réponses, mesurées

Chaque commande de `studio/mcp/commands.blood` qui répond en JSON, lancée pour de vrai sur un petit jeu le 1er janvier 2027. JSON : ce qu'un programme reçoit. Avant et après : ce qu'une personne lit dans un terminal, en lignes et en octets, avant et après les règles de `lisible.blood` (un écran, les nombres côte à côte, la suite à la fin). Les réponses collées ici viennent de `STUDIO_REPONSES=DOSSIER blood test -k "each example runs" mcp`.

148 commandes, 206958 octets de JSON ; en texte, 2833 → 2173 lignes et 155351 → 134076 octets. Seules `add JEU` et `add JEU --detail`, des listes que l'on demande, passent un écran de 40 lignes. Les autres commandes de la liste répondent par un texte à elles : seules celles qui passaient un écran ont changé, plus bas.

| Commande | JSON (o) | lignes | octets |
| --- | ---: | ---: | ---: |
| `build/bloodstudio-audio edit --in piece.wav --pitch -3 --out grave.wav` | 162 | 5 → 3 | 84 → 87 |
| `build/bloodstudio-audio export --in piece.wav --format ogg --out piece.ogg` | 160 | 5 → 3 | 82 → 85 |
| `build/bloodstudio-audio music --preset loop --bars 2 --out boucle.wav` | 164 | 5 → 3 | 86 → 89 |
| `build/bloodstudio-audio sfx --preset coin --out piece.wav` | 162 | 5 → 3 | 84 → 87 |
| `studio add JEU` | 5500 | 63 → 63 | 4751 → 4751 |
| `studio add JEU --detail` | 53016 | 317 → 318 | 37009 → 37227 |
| `studio add JEU --update` | 239 | 4 → 5 | 92 → 116 |
| `studio add JEU quotidien` | 324 | 8 → 9 | 322 → 349 |
| `studio anim geste JEU/anims/bonjour.anim --do "copier 0 0.5"` | 685 | 26 → 23 | 559 → 602 |
| `studio anim joue JEU course` | 150 | 1 → 1 | 109 → 109 |
| `studio api check JEU` | 129 | 5 → 3 | 69 → 75 |
| `studio api show Part.Size` | 365 | 10 → 10 | 312 → 321 |
| `studio arret JEU Boutique --erreur` | 85 | 5 → 2 | 63 → 65 |
| `studio arret JEU Boutique --stop Boutique.give` | 1165 | 18 → 18 | 978 → 1000 |
| `studio assets JEU` | 160 | 6 → 2 | 80 → 78 |
| `studio change JEU --at REVISION --write delete ID` | 772 | 18 → 15 | 613 → 579 |
| `studio change JEU --at REVISION --write move ID 3 0 0` | 705 | 13 → 10 | 457 → 423 |
| `studio change JEU --at REVISION --write set ID Transparency 0.5` | 691 | 13 → 10 | 449 → 415 |
| `studio change JEU move ID 3 0 0` | 727 | 11 → 10 | 478 → 450 |
| `studio check JEU` | 184 | 1 → 2 | 78 → 104 |
| `studio code JEU errors` | 48 | 3 → 2 | 49 → 46 |
| `studio code JEU rename Boutique.known connue` | 355 | 6 → 6 | 296 → 304 |
| `studio code JEU uses Monnaie.take` | 300 | 5 → 5 | 255 → 265 |
| `studio compte JEU` | 617 | 8 → 7 | 308 → 303 |
| `studio compte cle` | 155 | 1 → 1 | 136 → 136 |
| `studio compte essaie JEU` | 174 | 1 → 1 | 155 → 155 |
| `studio compte lier JEU 123456` | 122 | 1 → 1 | 103 → 103 |
| `studio convert JEU --to luau` | 37 | 2 → 3 | 34 → 58 |
| `studio demande JEU --idee idee.txt` | 449 | 7 → 6 | 447 → 398 |
| `studio deplace JEU Annonces code/shared` | 1107 | 16 → 15 | 776 → 748 |
| `studio desk JEU` | 148 | 5 → 5 | 129 → 127 |
| `studio dialogue JEU` | 556 | 7 → 7 | 495 → 483 |
| `studio dialogue JEU --neuf Mia` | 151 | 3 → 3 | 153 → 154 |
| `studio doublons JEU` | 497 | 7 → 6 | 320 → 292 |
| `studio ecrans voir JEU Boutique` | 13662 | 60 → 40 | 7577 → 4989 |
| `studio ecris JEU studio.fiche nouveau.txt --at REVISION` | 978 | 20 → 19 | 646 → 618 |
| `studio effets ajouter studio/effets/fiches/choc-au-sol.effet JEU` | 362 | 9 → 10 | 382 → 408 |
| `studio effets etapes studio/effets/fiches/soin.effet JEU/build/soin` | 63 | 2 → 2 | 67 → 67 |
| `studio enligne JEU change prix_pioche 50` | 198 | 1 → 1 | 179 → 179 |
| `studio ensemble copy JEU games/Copie --by ana` | 116 | 5 → 5 | 125 → 124 |
| `studio ensemble give JEU --by ana` | 34 | 2 → 2 | 30 → 30 |
| `studio ensemble join JEU games/Copie --by ana` | 228 | 7 → 5 | 150 → 121 |
| `studio ensemble news JEU --by ana --read studio.fiche` | 35 | 2 → 2 | 36 → 34 |
| `studio ensemble parts JEU "rends la boutique moins chère et montre le cadeau du jour"` | 839 | 10 → 10 | 853 → 848 |
| `studio ensemble take JEU maps/ --by ana --task "la carte"` | 76 | 5 → 5 | 77 → 82 |
| `studio ensemble who JEU` | 34 | 2 → 2 | 36 → 34 |
| `studio film JEU --modele simulateur Annonce` | 80 | 3 → 3 | 82 → 82 |
| `studio film JEU Annonce --rapide` | 369 | 12 → 8 | 264 → 212 |
| `studio film JEU Annonce --still 1` | 96 | 4 → 4 | 86 → 84 |
| `studio film JEU Annonce --vertical --rapide` | 379 | 12 → 8 | 273 → 220 |
| `studio find --licences JEU` | 433 | 10 → 9 | 226 → 223 |
| `studio find kit musique --add JEU` | 494 | 10 → 10 | 467 → 467 |
| `studio find épée` | 2058 | 12 → 12 | 1371 → 1369 |
| `studio fusionne JEU AttaqueOmbre:Ombre.calme AttaqueTerre:Terre.calme Calme` | 1951 | 27 → 26 | 1402 → 1374 |
| `studio game tests/game/RoyaumeMine.fiche JEU` | 510 | 17 → 17 | 450 → 448 |
| `studio import place.rbxl games/Nouveau` | 46 | 2 → 3 | 32 → 68 |
| `studio inutile JEU` | 787 | 10 → 9 | 528 → 502 |
| `studio kit essai kits/boutique menu` | 289 | 11 → 11 | 262 → 261 |
| `studio kit extraire JEU` | 172 | 1 → 1 | 104 → 104 |
| `studio kit neuf peche.fiche peche` | 953 | 22 → 22 | 820 → 820 |
| `studio kit publier peche kit-a-donner --licence MIT` | 389 | 10 → 10 | 364 → 348 |
| `studio kit recevoir kit-a-donner` | 820 | 16 → 16 | 728 → 712 |
| `studio kit verifie kits/boutique` | 142 | 6 → 4 | 117 → 114 |
| `studio lang JEU` | 1208 | 26 → 26 | 968 → 986 |
| `studio mcp --config claude` | 251 | 4 → 4 | 175 → 176 |
| `studio mcp planche JEU Histoire` | 139 | 4 → 4 | 139 → 137 |
| `studio model JEU Tonneau edit` | 821 | 23 → 19 | 674 → 678 |
| `studio new JEU` | 25 | 2 → 3 | 25 → 51 |
| `studio niveau studio/niveau/exemples/LaLanterneVolee.niveau games/Nouveau` | 4157 | 31 → 29 | 4080 → 4108 |
| `studio pack make studio.tar.gz` | 783 | 15 → 11 | 625 → 612 |
| `studio piece liste JEU` | 106 | 2 → 2 | 39 → 37 |
| `studio pixel JEU IconeEpee` | 384 | 10 → 10 | 355 → 353 |
| `studio pixel compare docs/epreuve/essais-creation/masque.png docs/epreuve/essais-creation/fond.pn` | 1267 | 22 → 20 | 1117 → 1115 |
| `studio pixel convertit docs/epreuve/essais-creation/fond.png JEU/pixels/fond.aseprite` | 89 | 4 → 3 | 81 → 78 |
| `studio pixel peint JEU IconeEpee icone "trait 2 2 6 6 or4"` | 384 | 10 → 10 | 355 → 353 |
| `studio pixel photo JEU Phare docs/guide/jeu.png --taille 48 48` | 317 | 12 → 9 | 312 → 303 |
| `studio pixel recettes` | 2066 | 83 → 40 | 2338 → 1220 |
| `studio plan idee idee.txt` | 1347 | 37 → 37 | 1296 → 1230 |
| `studio plan idee.txt plans` | 992 | 12 → 12 | 839 → 839 |
| `studio plan usine usine tests/game/RoyaumeMine.fiche tests/game/SkyJump.fiche` | 569 | 21 → 10 | 541 → 565 |
| `studio play --mots` | 4187 | 44 → 44 | 3824 → 3824 |
| `studio play JEU --count` | 1789 | 22 → 22 | 1175 → 1175 |
| `studio play JEU --rates` | 1252 | 4 → 5 | 93 → 119 |
| `studio plugin add JEU vegetation --write` | 1285 | 18 → 18 | 1069 → 1077 |
| `studio plugin list JEU` | 484 | 8 → 8 | 366 → 366 |
| `studio plugin remove JEU vegetation --write` | 243 | 5 → 5 | 231 → 225 |
| `studio plugin run JEU vegetation "zone=0 -40 80 60" modeles=Rocher` | 2603 | 64 → 40 | 2479 → 1512 |
| `studio point JEU "avant pirate"` | 339 | 6 → 5 | 164 → 136 |
| `studio point JEU retour "avant pirate"` | 267 | 4 → 3 | 114 → 88 |
| `studio pull games/Nouveau 123456` | 174 | 1 → 1 | 155 → 155 |
| `studio push JEU` | 662 | 10 → 4 | 649 → 474 |
| `studio push JEU --live 123456` | 631 | 10 → 4 | 618 → 443 |
| `studio query JEU --name Rocher` | 1175 | 13 → 13 | 773 → 771 |
| `studio redo JEU` | 570 | 11 → 8 | 281 → 252 |
| `studio reglage JEU code/server/Boutique.blood:79 Delai` | 2396 | 24 → 23 | 1910 → 1882 |
| `studio renomme JEU Or Argent` | 3157 | 49 → 40 | 2301 → 1579 |
| `studio reprise parties JEU` | 1899 | 54 → 40 | 2085 → 1669 |
| `studio reprise rendre JEU examples/JumpLab` | 64 | 2 → 2 | 32 → 30 |
| `studio retire JEU Casse` | 615 | 11 → 10 | 414 → 386 |
| `studio retouches JEU` | 37 | 2 → 2 | 33 → 31 |
| `studio retour JEU place.rbxl` | 269 | 7 → 6 | 258 → 256 |
| `studio risque JEU Or` | 2261 | 41 → 40 | 1682 → 1658 |
| `studio rollback JEU 1 123456` | 597 | 9 → 4 | 600 → 436 |
| `studio share JEU` | 144 | 3 → 1 | 146 → 46 |
| `studio sortir JEU Boutique:price Prix` | 1474 | 23 → 22 | 1081 → 1053 |
| `studio state JEU` | 889 | 14 → 13 | 618 → 615 |
| `studio stats --try JEU achat` | 671 | 12 → 10 | 618 → 620 |
| `studio stats JEU` | 121 | 1 → 1 | 102 → 102 |
| `studio suivi JEU` | 289 | 5 → 4 | 117 → 90 |
| `studio swarm . 100` | 1091 | 16 → 16 | 1042 → 1046 |
| `studio sync JEU` | 103 | 2 → 2 | 93 → 42 |
| `studio tables JEU` | 1281 | 14 → 14 | 1136 → 1136 |
| `studio tables JEU rend JEU/build/tables/BoutiqueSettings.Items.csv` | 113 | 4 → 3 | 70 → 67 |
| `studio terrain geste ILE.rbxl "creuser 10 20 30 12"` | 72 | 4 → 3 | 82 → 79 |
| `studio terrain ile` | 817 | 30 → 23 | 720 → 707 |
| `studio terrain ile ILE.rbxl` | 836 | 31 → 24 | 737 → 725 |
| `studio terrain jouer ILE.rbxl - "depart 0 300" "attend marche"` | 182 | 6 → 6 | 182 → 178 |
| `studio texture --list` | 4175 | 77 → 40 | 4321 → 2374 |
| `studio texture --sol JEU/build/sol foret-sousbois` | 217 | 6 → 6 | 205 → 206 |
| `studio texture pierre JEU/build/textures` | 1858 | 53 → 40 | 1894 → 1103 |
| `studio theme --ambiances JEU/build/ambiances` | 15966 | 46 → 40 | 4330 → 3982 |
| `studio theme JEU` | 2162 | 18 → 18 | 1848 → 1848 |
| `studio theme JEU "fond=#132B36 panneau=#24464F texte=#E8F6F2 accent=#C58A35 accent2=#2A7F96 bon=#` | 235 | 8 → 5 | 215 → 233 |
| `studio theme JEU --lumiere nuit` | 103 | 4 → 5 | 107 → 134 |
| `studio theme JEU --lumiere orage` | 101 | 4 → 5 | 105 → 132 |
| `studio theme JEU abysse` | 236 | 8 → 5 | 216 → 234 |
| `studio theme JEU pirate` | 484 | 14 → 14 | 450 → 466 |
| `studio tuiles studio/tuiles/exemples/donjon.tuiles JEU` | 835 | 39 → 34 | 787 → 792 |
| `studio ui JEU` | 9435 | 106 → 40 | 8461 → 3057 |
| `studio ui JEU arene inventaire` | 335 | 8 → 9 | 336 → 360 |
| `studio undo JEU` | 571 | 11 → 8 | 281 → 252 |
| `studio variant JEU tests/variant/BatailleNavale.fiche games/Nouveau` | 2936 | 20 → 20 | 2689 → 2672 |
| `studio variant prendre JEU carte games/Autre` | 124 | 5 → 5 | 94 → 94 |
| `studio versions JEU` | 174 | 1 → 1 | 155 → 155 |
| `studio vfx JEU ecouter lame` | 144 | 6 → 5 | 103 → 133 |
| `studio vfx JEU effets` | 943 | 14 → 15 | 594 → 631 |
| `studio vfx JEU fiche tempete.fiche --write` | 428 | 10 → 9 | 408 → 400 |
| `studio vfx JEU garder lame` | 341 | 24 → 24 | 351 → 375 |
| `studio vfx JEU prise lame` | 990 | 35 → 32 | 906 → 944 |
| `studio vfx JEU regler lame taille=2` | 3434 | 37 → 34 | 2837 → 2970 |
| `studio vitrine JEU` | 1152 | 7 → 7 | 506 → 506 |
| `studio ways diff JEU games/Autre` | 264 | 9 → 6 | 254 → 240 |
| `studio ways take JEU` | 378 | 6 → 6 | 332 → 332 |
| `studio ways take JEU boutique games/Autre` | 411 | 9 → 9 | 301 → 297 |
| `studio world peindre games/Nouveau --do "heure 18"` | 5072 | 269 → 40 | 6326 → 1686 |
| `studio world studio/world/exemples/ile.world --plans plans.rbxl` | 339 | 17 → 14 | 398 → 365 |
| `studio world studio/world/exemples/vallee.world games/Nouveau` | 3317 | 72 → 41 | 2829 → 1848 |
| `studio world studio/world/exemples/volantes.world games/Nouveau` | 3000 | 67 → 41 | 2558 → 1838 |

## Les textes plus longs qu'un écran

Dans un terminal, ou avec `--texte`. `--entier` donne tout, comme avant ; dans un tuyau ou un fichier rien ne change.

| Commande | lignes | octets |
| --- | ---: | ---: |
| `studio --help` | 288 → 40 | 29452 → 3140 |
| `studio mcp --help` | 228 → 40 | 27402 → 3291 |
| `build/bloodstudio-audio list` | 102 → 27 | 6894 → 1100 |
| `studio game` | 86 → 32 | 6172 → 2295 |
| `studio world` | 73 → 34 | 6187 → 1886 |
| `studio balance JEU --contenu soiree` | 68 → 38 | 4045 → 2268 |
| `studio reprise place.rbxl` | 60 → 40 | 4219 → 2194 |
| `studio script` | 57 → 39 | 2809 → 1591 |
| `studio comportement JEU Comportement --at 5` | 55 → 39 | 2497 → 1818 |
| `studio kit neuf` | 54 → 40 | 2306 → 1767 |
| `studio niveau` | 47 → 38 | 2595 → 1882 |
| `studio play --mots` | 44 → 40 | 3824 → 3440 |
| `studio balance JEU` | 45 → 40 | 2410 → 1989 |
| `studio balance JEU --write` | 45 → 40 | 2393 → 1980 |
| `studio armes` | 41 → 39 | 1785 → 1708 |
