# Journal de La Forge des Abysses

## Le jeu

Une serre de fer et de verre au fond de la mer. On y monte une forge, salle par salle, sur quatre étages. L'eau gagne sans arrêt et éteint d'abord les machines les plus basses. On la repousse en se tenant sur une lourde vanne.

- **Dix premières secondes** : on arrive les pieds dans l'eau, la cale est noyée, on prend la vanne et la mer s'en va ; on allume le foyer.
- **Cinq minutes** : enclume, soufflet, pompe ; les fissures crachent et paient qui les ferme, un ami aussi ; première grande marée vers 2 min.
- **Dix minutes** : la galerie de gauche est pleine, on vise celle du fond, que l'eau atteint moins vite.
- **Demain** : la forge a tourné sans nous, le cadeau du jour attend, et le carnet a sept créatures. Chacune passe à son heure, la même partout ; le Léviathan une fois par heure.
- **Fin** : « Plonger plus bas » recommence tout contre 50 % de gains en plus.

Écrit pour ce jeu : `Eau`, `EauScreen`, `Mer`, `Creatures`, `Manette`, l'écran `Eau.ui`, et toute la carte, dessinée par un programme Blood :

```sh
cd games/ForgeDesAbysses/atelier && blood run atelier.main -- ..
```

Changer `atelier/src/atelier.blood`, pas les `.scene`. `atelier` n'entre pas dans la place.

## Les défauts du studio, du plus grave au moins grave

| | Ce qui s'est passé | Commande | Ce qu'il faudrait |
| --- | --- | --- | --- |
| 1 | Un tycoon avec `avec rebirth` efface toutes les machines, et l'écran ne le dit pas : il ne liste que `Reset`. Corrigé ici dans le texte. | `studio ux JEU --images DOSSIER`, écran Rebirth | `Rebirth.add_reset(f, nom)` |
| 2 | L'icône, la miniature et la vidéo de `studio make` viennent d'un ancien dessin : plein jour, verre opaque, aucune lumière, et toute pièce tournée devient un gros cube. Les nervures des serres y sont des caisses volantes. Ces images ne sont pas montrables. `studio film` dessine juste. | `studio make JEU`, puis `build/media/Icon.png` à côté de `studio film JEU Bande --still 15.5` | faire ces images avec `studio/render`, comme le film |
| 3 | La note enlève 9 points pour des modèles « posés nulle part » qui sont posés : sous un étage de 200 studs carrés, tout est cru enterré. | `studio note games/ForgeDesAbysses` ; `studio/judge/player.blood:257` | chercher le sol sous le modèle, pas le plus haut au-dessus |
| 4 | Rien dans le kit `tycoon` ne permet d'arrêter une machine. | `code/server/Tycoon.blood` : `still`, `refresh`, `plots` | prendre ces trois fonctions dans le kit |
| 5 | Changer un seul mot d'un écran (le titre de la boutique) enlève 11 points : « les trente jours seraient ceux d'un autre jeu ». Les prix, eux, sont ceux de la fiche. Et `studio balance` joue bien ce jeu. | `studio note JEU`, « Pas mesuré » | ne comparer que les nombres qui comptent |
| 6 | Les prix proposés pour un tycoon cassent l'ordre d'achat : Verrière 1,2 M avant Alambic 250 K, Pompe à vapeur 75 M avant Forge de lave 3 M. Trois boutons seulement se montrent, dans l'ordre : le joueur resterait bloqué des heures. | `studio balance JEU` sur la première fiche | garder des prix qui montent |
| 7 | Une fiche ne fait qu'un tycoon plat : une rue, quatre terrains identiques, des blocs sur une grille. Aucun mot pour l'étage, la salle ou la forme du terrain. Le nom « forge au fond de la mer » donnait une mine avec des wagons. | `studio game FICHE JEU` | un plan de terrain au choix ; un thème `abysses` |
| 8 | Tous les écrans des kits sont roses et ronds, quel que soit le jeu. Il a fallu repeindre 13 fichiers `.ui` et 8 scripts où des couleurs sont écrites en dur. | `grep -rn fromRGB kits/*/code/client` | une palette par jeu, lue par les écrans et les scripts |
| 9 | `studio ux` demande `SelectionGroup` et `SelectionBehavior` ; un `.ui` les refuse : `unknown property SelectionGroup`. Fait par un script, `Manette.blood`. | ajouter `SelectionGroup true` à un `.ui`, puis `studio check JEU` | les accepter, et les mettre dans les kits |
| 10 | La première image passe de 200 000 instructions : `start` vaut 210 512 et `worst` 413 536 dans chaque partie, dont une lecture de toute la table des langues. | `studio play JEU --count` | étaler le départ des kits |
| 11 | La note prend plus de deux minutes et n'affiche rien avant la fin. Arrêtée à 110 s, elle ne rend aucune ligne. | `time studio note JEU` | dire l'étape, et rendre les sujets déjà jugés |
| 12 | Une image de film à 150 s dans une partie coûte 35 s, et la bande de 20 s en `--rapide` 3 min 32 : chaque prise rejoue la partie depuis le début. | `studio film JEU Bande --rapide` | garder l'état du jeu entre deux prises |
| 13 | Dans un film, `wait` après `touch` ne retient pas le joueur : il part aussitôt vers l'action suivante. Tenir la vanne quatre secondes passe dans `studio play`, pas à l'image. La vanne a reçu un élan de 1,8 s, et le jeu y gagne. | `studio film JEU --partie Film` | un mot `reste`, ou rester pendant un `wait` |
| 14 | `vise` ne connaît que les noms de la carte : une créature faite par un script ne se filme pas de près. | `vise Seiche` : « rien ne porte ce nom dans la carte » | chercher aussi dans la partie jouée |
| 15 | La ligne `# lumiere` d'une carte est annoncée « pour le programme qui fabrique la place », mais rien ne la lit. Lumière et brume faites dans `Mer.blood`. | `grep -rn '# lumiere' studio --include=*.blood` | la lire dans `studio build` |
| 16 | Une carte n'a que des blocs droits : ni boule, ni cylindre, ni angle. Les nervures des serres et les créatures sont faites par un script. | `studio/scene/commands.blood` | `shape` et un angle libre |
| 17 | Les grands nombres des kits restent bruts : `30/25000000`, `759692719`. Le kit `tycoon`, lui, écrit `1.9M`. | écrans Boutique, Rebirth, Monnaie | une seule fonction pour tous |
| 18 | `studio ux --images` n'écrit que du SVG. Il a fallu un navigateur pour les voir. | `studio ux JEU --images DOSSIER` | un PNG, comme `mcp planche` |
| 19 | Les mots des kits tombent au même endroit : la bannière de quête couvre le haut de l'écran, le mot du tycoon passe sous les premiers pas sur un petit téléphone. Déplacés ici. | `studio robot JEU` | des places réservées, partagées par les kits |

La note dit aussi « 3 kits corrigés depuis » (rebirth, tutoriel, boutique) : ce sont des réglages changés ici et proposés autrement par la fiche, pas des corrections.

Ce qui a bien marché : la fiche donne un jeu qui tourne en une seconde ; `studio play` a validé l'eau, les fissures et la marée au premier lancement ; `studio lang` a relevé les 135 textes, même dans les fichiers écrits à la main ; `studio game` n'a touché à aucun fichier changé ; le robot n'a accusé à tort rien de grave.

## Mesures

![Douze vues](vues/douze-vues.jpg)

Les douze vues et la bande-annonce viennent de `studio film`, avec les vrais scripts.

| Outil | Résultat |
| --- | --- |
| `studio check`, `studio play` | oui, 17 parties sur 17, aucune erreur de script |
| `studio robot` | aucun défaut |
| `studio note` | 69 sur 100 au barème 2, 89 au barème 1 |
| `studio balance` | contenu fini le jour 11, 7 ou 5 selon le joueur, sans compter l'eau, les marées ni la plongée |
| `studio lang` | 135 textes, français et anglais, aucun manquant |

Les 31 points qui manquent :

- 9 : modèles crus enterrés, à tort (défaut 3).
- 11 : pas mesurés, parce que des textes ont changé (défaut 5).
- 4 : les sons attendent d'être envoyés sur Roblox ; le jeu est muet jusque-là.
- 2 : « un seul gain » pendant la visite : le faux joueur ne revient pas à la caisse.
- 2 : 26 % de sable sans objet : voulu entre les serres et la falaise.
- 2 : « trois kits corrigés depuis », à tort.
- 1 : la fenêtre du cadeau laisse sortir la manette, car son bouton est à côté d'elle.

Pas prouvé : rien n'a été essayé dans Roblox, ni sur un vrai téléphone. Les images par seconde ne sont pas mesurées. Personne n'a écouté les sons. Les créatures n'ont été vues que de loin. `Icon.png` et `Thumbnail.png` sont à refaire quand le défaut 2 sera corrigé.

Temps : 43 minutes, dont une vingtaine à construire le studio. Environ 75 appels d'outils. Tokens : inconnus.
