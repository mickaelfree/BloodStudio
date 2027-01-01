# Journal de Ruche des Vents

## Le jeu

Des îles de cire et de miel flottent dans le ciel : un jardin dessus, des alvéoles ambrées dessous, qui gouttent. Au milieu, la Grande Ruche.

- **Dix premières secondes** : la Grande Ruche éteinte devant soi, trois abeilles autour de la tête. On touche un tournesol, elles foncent dessus.
- **Cinq minutes** : on porte son miel à la ruche, on allume des alvéoles une par une, l'essaim grossit. Le vent change d'île toutes les 40 secondes et y paie le miel deux fois. Première île ouverte.
- **Dix à vingt-cinq minutes** : verger, givre, lune. Les souffles portent d'une île à l'autre, et au retour on se pose sur le marchand, qui vend tout.
- **Demain** : les alvéoles allumées ont travaillé pendant l'absence (huit heures au plus), et le cadeau attend.
- **Fin** : « Essaimer » recommence argent et ruche contre 50 % de gains en plus.
- **À deux** : le vent est le même pour tous ; une fleur frappée ensemble donne son miel à chacun.

Écrit pour ce jeu : `Vent`, `Ruche`, `Essaim`, `VentScreen`, `RucheScreen`, l'écran `Vent.ui`, et toute la carte et ses 34 modèles, dessinés par un programme Blood :

```sh
cd games/RucheDesVents/atelier && blood run atelier.main -- ..
```

Changer `atelier/src/atelier.blood`, pas les `.scene`.

![Douze vues](vues/douze-vues.jpg)

Six vues viennent de la bande-annonce, avec les vrais scripts ; six de la place, dessinée par `render_cli`.

## Les défauts du studio, du plus grave au moins grave

| | Ce qui s'est passé | Commande | Ce qu'il faudrait |
| --- | --- | --- | --- |
| 1 | Le robot s'arrête : `index 36565 out of bounds for len 0`, `robot/ground.blood:527`. La version d'avant finissait sur ce jeu. Un trajet vide est interrogé ; l'appel fautif n'est pas isolé. 15 points de note perdus. | `studio robot games/RucheDesVents` | une épreuve avec cette carte |
| 2 | `studio note` a dépassé 5 minutes sans une ligne, avec d'autres essais en route. Coupée, elle laisse un robot tourner seul et fausser les mesures suivantes. | `timeout 300 studio note JEU`, puis `ps` | dire l'étape ; arrêter ses enfants |
| 3 | « payé Pic de givre, et la barrière du Jardin de lune reste fermée » : faux. Le mot « de » suffit à rapprocher deux noms. | `studio/robot/promise.blood:54`, `COMMON` | ajouter de, des, du, la, le, les |
| 4 | Vingt-deux sols « jamais atteints » derrière cette barrière : faux. Le faux joueur du film y va à pied par le pont. | `studio robot JEU` (version d'avant) | rejouer le chemin une fois la zone ouverte |
| 5 | L'icône proposée a la main « touche ici » sur le visage. L'outil donne pourtant `visage 100`. Icône non retenue. | `studio vitrine JEU`, `Icone.png` | cacher les écrans du monde, ou mesurer après eux |
| 6 | La vitrine promet ce que le jeu n'est pas : « SURVIS ! » devant des abeilles amies, « PRESQUE RATÉ ! » pour un vol sans danger. Corrigé par `--texte`. | `studio vitrine JEU` | ne pas compter comme ennemi ce que rien ne nomme ainsi |
| 7 | Une fiche ne fait qu'un couloir de zones droites. Il a fallu écrire 460 lignes pour des îles autour d'un centre. | `studio game FICHE JEU`, première image | un plan en étoile ou en archipel pour `simulateur` |
| 8 | Aucun angle libre, ni cylindre, ni coin dans une `.scene` ou une `.place` : les hexagones sont faits de bandes, 4 blocs au lieu de 1. | `turn` n'accepte que 0 à 3 | un angle, et les formes de Roblox |
| 9 | Un kit ajouté est en anglais dans un jeu français. Une cinquantaine de textes à traduire à la main, dans `sac`, `tutoriel` et `reglages`. | `studio add JEU sac`, fiche avec `langue francais` | prendre `kits/langues/textes.csv` |
| 10 | Le kit `langues` dépasse la limite d'une image : 695 350 instructions pour 200 000. | `studio play JEU --count` | étaler la lecture |
| 11 | Changer un nom ou un texte enlève 11 points : « les trente jours seraient ceux d'un autre jeu ». Les prix sont ceux de la fiche. | `studio note JEU`, « Pas mesuré » | ne comparer que les nombres qui comptent |
| 12 | L'Optimisateur gagne 0 par minute au jour 30, reste 80 heures sans acheter, puis le studio conseille de baisser des prix que les deux autres paient en une heure. | `studio balance JEU` | revoir ce joueur, ou ne pas en tirer de conseil |
| 13 | `studio game` refuse un dossier qui contient déjà des fichiers de l'auteur : il faut faire le jeu, puis ajouter. | `studio game FICHE JEU` | accepter ce qui ne se recouvre pas |
| 14 | Une monnaie « Écus » s'affiche « Ecus » partout. D'où Florins et Ambre, sans accent. | `monnaie Écus` dans une fiche | un nom montré, à part de l'identifiant |
| 15 | Tous les kits sont roses et violets : presque tous les écrans et plusieurs scripts repeints par remplacement. | `grep -rn fromRGB kits/*/code/client` | une palette par jeu |
| 16 | Dans une partie, un joueur posé par un script sur un bloc ne déclenche pas `Touched`. Le serveur regarde donc aussi où il se tient. | un souffle de retour dans `play/Souffles.play` | le contact à l'arrivée, si Roblox le fait |
| 17 | `ReglagesTextes` : « arithmetic on number and nil », vu une fois par le robot quand on quitte et revient, jamais rejoué. | `studio robot JEU` | garder la taille avant le départ de l'écran |
| 18 | `studio vitrine` sans jeu répond « unknown command » au lieu de son aide. | `studio vitrine` | l'aide |

Ce qui a bien marché : la fiche donne un jeu joué en une seconde ; `studio play` a trouvé une vraie attente de dix secondes dans `Ruche` ; `--still` a servi à cadrer toute la bande ; `studio lang` a relevé les 182 textes.

## Mesures

| Outil | Résultat |
| --- | --- |
| `studio check`, `studio api check` | aucun défaut |
| `studio play` | 20 parties sur 20 |
| `studio ux` | 0 grave, 1 moyen, 0 léger |
| `studio robot` | la version d'avant : 0 grave, 0 moyen, 0 léger, 26 à regarder ; la version d'aujourd'hui s'arrête |
| `studio note` | 68 sur 100 au barème 2 |
| `studio balance` | îles ouvertes en 5, 11, 16 et 24 min pour le Régulier ; premier essaimage après 3 h |
| `studio lang` | 182 textes, français et anglais, aucun manquant |

Les 32 points qui manquent : 15 pour l'arrêt du robot (défaut 1), 11 non mesurés (défaut 11), 4 pour les sons, muets tant que leurs fichiers ne sont pas envoyés, 2 pour des textes de 17 à 19 points sur une télévision, où la règle en veut 20.

`balance` ne connaît ni le panier, ni la marche, ni le vent, ni la nuit : le vrai rythme est sans doute plus lent. Environ 400 endroits où deux faces sont dans le même plan restent à reprendre ; cela peut clignoter.

Pas prouvé : rien n'a été essayé dans Roblox, ni sur un vrai téléphone. Personne n'a écouté les sons. Les images par seconde ne sont pas mesurées. La bande-annonce a été faite en petit (`--rapide`), pas en 1920 x 1080.

`images/Icon.photo` et `Thumbnail.photo` sont encore ceux de la fiche, à refaire. Les quatre miniatures de la vitrine sont bonnes :

```sh
build/studio vitrine games/RucheDesVents --style or --texte danger "PRENDS LE VENT" --texte coup "TON ESSAIM BUTINE" --texte vide "D'ÎLE EN ÎLE" --texte foule "TES ABEILLES TRAVAILLENT"
```

Temps : environ 45 minutes, dont une quinzaine à construire le studio deux fois. Environ 85 appels d'outils. Tokens : inconnus.
