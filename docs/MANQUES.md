# Ce qui manque le plus, le 1er janvier 2027

Le propriétaire a donné 36 vidéos par leurs seuls titres. 20 ont été retrouvées avec une adresse sûre, 17 non (un titre en couvrait deux). YouTube refuse la lecture aux robots, et ce refus n'est pas contourné : seuls titres, images publiques, extraits et textes publics ont été lus. Chaque manque a ensuite été **joué** dans le studio, puis rejoué par quelqu'un qui cherchait à le démentir : 25 annoncés, 22 tenus, 3 démentis, 6 ajoutés.

## Ce qui manque le plus maintenant

Revu le soir du 1er janvier 2027, après avoir relancé les 412 lignes de [ETAT-MISSION.md](ETAT-MISSION.md). Les quinze manques du studio, avec leur commande, y sont ; ici, ce qui pèse pour le but : faire un jeu Roblox beaucoup plus vite.

| | Manque | Ce que l'essai a montré | État |
| --- | --- | --- | --- |
| 1 | **Une mesure dans le vrai Roblox** | rien n'y a été comparé : marche, chute, coût sur un téléphone et image viennent de notre simulateur | `vrai-roblox`, attend une clé et l'accord du propriétaire |
| 2 | **Savoir si c'est amusant** | des jeux sont dans `games/`, et personne n'y a joué : rythme, difficulté, sons et envie de revenir sont des calculs | aucun outil ne le dira : des joueurs |
| 3 | **L'idée qui perd ce qui la rend différente** | « en deux ventes, une pioche qui change la façon de jouer, un filon rare » donne une mine juste, à 89 sur 100, sans marchand, sans filon rare, sans pioche spéciale. La fiche sait dire les trois | libre, premier des quinze |
| 4 | Ce qu'un jeu coûte à fabriquer | la mission demande cinq jeux à moins de 20 000 tokens et 80/100, faits par des sessions neuves | `mesure-mission`, en cours |
| 5 | Des réponses qui changent quand la machine est occupée | un défaut grave devient « à regarder », une note prend 15 secondes ou 6 minutes | `balance-stable` pour `balance` ; libre pour le robot |
| 6 | Assez de contenu, avec de vrais chiffres | le studio dit quoi ajouter ; ses attentes viennent de son modèle, pas de jeux qui marchent | les chiffres, à chercher |
| 7 | Un robot qui joue comme un joueur | il voit maintenant une vente morte, une monnaie que rien ne donne, un argent doublé ou effacé. Mais dans un jeu à sac il n'achète rien sans argent offert, et ne voit pas un objet caché ou enterré | libre |
| 8 | Le beau, sans œil humain | le studio compte ce qui clignote, ce qui est illisible, ce qui est vide ; pas ce qui est laid | à chercher : des défauts qu'un programme peut compter |
| 9 | Boss, donjon et étages depuis une fiche | les kits existent et sont prouvés ; il faut encore les ajouter et les régler à la main | écrit sur `fiches-grandes`, à réunir |

## Comblé depuis

| Manque | Avant | Maintenant |
| --- | --- | --- |
| Un boss qui prévient et change de phase | un coup de 10 toutes les 2 s ; signal et blessure au même instant | sept attaques annoncées par une forme au sol, phases, colère, gain selon les coups donnés (`boss`) |
| Un donjon à plusieurs | la porte ne s'ouvrait pas quand la salle est vide | vote, équipes, salles tirées au sort et fermées, relever un ami, coffres (`donjon`) |
| Un rendez-vous commun | rien ne se passait à heure fixe | le même événement au même moment dans tous les serveurs (`evenements`) |
| Des objets par centaines | un par un | 323 objets dans la recherche, 63 depuis une fiche en 1,1 s (`studio objets`) |
| Des créatures par centaines | quatre animaux en blocs | 200 créatures en 13 s, qui marchent, volent, dorment, et se battent (`studio perso creatures`) |
| Des pentes et des routes courbes | des blocs droits seulement | `angle`, `shape`, `arc`, `ahead` ; tours et circuits prouvés à pied (`studio world`) |
| Les couleurs des écrans | tout le style, ou rien | une palette en un mot, huit couleurs, ou celles d'une image (`studio theme JEU abysse`) |
| Six langues | français et anglais | 667 textes des kits en six langues ; aucun relu par quelqu'un dont c'est la langue |
| Une musique qui suit | la même boucle partout | calme, tension, combat, boss, lieux et nuit (`musique`) |
| La première image | aucun service `Lighting` dans la place livrée | la lumière du jeu est dans la place, avant tout script (`studio theme JEU --lumiere nuit`) |
| Le contenu qui manque | seule réponse du studio : monter les prix | `studio balance JEU --contenu soiree` dit les zones, outils et niveaux à ajouter |
| La vue de côté | rendait un obby en 3D | `studio niveau` : des niveaux dessinés en lettres, chaque saut prouvé |
| Deux défauts d'image | TurboRun : 168 endroits qui clignotent ; une porte perdue sans un mot | zéro dans les onze fiches ; les ouvertures bouchées sont dites |
| Des armes | une par une | 240 armes différentes en 48 s, ou une depuis un dessin (`studio armes`) |
| Ce qu'un jeu promet | un prix changé par erreur n'était pas vu | des promesses écrites, tenues à chaque instant et essayées par le robot |
| Un combat qui a du poids | poings, pieds et épée : 0 dégât, recul 0 ; un mur de 40 studs jamais contourné | pied 20, épée 60, recul, garde, parade ; le mur contourné en 5,1 s ; vingt ennemis arrivent (`ennemis`, `mouvements`) |
| Des miniatures | une carte vide, sans joueur | une icône et quatre moments des parties, refusés s'ils sont illisibles en petit (`studio vitrine`) |
| Ce qui fait venir et revenir | ni codes, ni amis, ni classement entre serveurs | `codes`, `classement` |
| Une mine qu'on creuse | rien ne se creusait | 100 × 100 × 200 blocs, 2 249 pièces après mille blocs (`creuser`) |
| Un joueur enfermé, un argent doublé ou effacé au retour | 80 à 86 sur 100, et validé | 56 à 70, ou refusé par `plan verifie` : « départ fermé », « Or est donné une seconde fois à chaque retour » |
| Un jeu à sac bien noté | la visite ne vendait jamais : 12 points « pas essayés » | elle revient chez le marchand : 75 devient 87, et la sauvegarde est essayée |
| Arrêter une commande | dix programmes continuaient derrière | TERM, INT et KILL : 0 trois secondes après |
| Un style coupé en plein travail | un jeu cassé, et la reprise disait « ok » | le jeu est intact, ou `studio undo JEU --arret` le rend, même empreinte |
| Un reçu Robux payé deux fois | jamais vu, et jamais redemandé | redemandé au retour, et « recu-repaye » est un grave |
| Une variante qui renomme tout | un filon rare gardait son ancien nom | il prend le nom donné |
| Garder un jeu en ligne | un article renommé était perdu | `avant ANCIEN NOM` dans la fiche, annonces, mise à l'écart, changement de version (`direct`) |
| Des scènes dans le jeu | une ligne de texte | caméra, acteurs, texte, passer (`cinematique`) |
| Les attaques | six | douze, et une nouvelle depuis une fiche courte (`studio vfx JEU fiche`) |

Gardés pour plus tard, avec leur raison : le chargement par morceaux (`StreamingEnabled`), après le simulateur ; deux corps qui se tiennent ; la mesure d'un effet raté, dans `studio vfx` après `attaques-mieux` ; l'offre en Robux au bon moment, après une première publication.

Démentis : « la première minute n'est pas regardée » (`note-exigeante` le fait), « nos cartes s'arrêtent à 480 studs » (une carte `.scene` de 2048 se construit), « un numéro de son en brouillon » (l'envoi par Open Cloud publie tout de suite).

## Déjà là, ou en cours

Relier une IA (139 outils, deux fois moins de texte lu qu'avant), mémoire d'un jeu, interfaces sur six appareils, huit styles, matières, fabrication de sons, animations d'un corps, cartes prouvées à pied, sauvegarde avec verrou, combat vérifié par le serveur pour les attaques et les ennemis, mesures et comparaison de versions, tir et armes (`kit-tir`, `armurerie`), jeu de minage simple.

La recherche suivante est demandée par `docs/PROMPT-RECHERCHE.md`.
