# Toutes les commandes

[Sommaire](../README.md#toutes-les-pages)

Cette page est faite par `build/studio aide --page`, depuis `studio/mcp/commands.blood` et `studio/mcp/registry.blood` : ne pas la changer à la main. Chaque ligne est un exemple, lancé pour de vrai par `studio/mcp/commands_tests.blood`.

Ne pas chercher ici : `build/studio aide "ce que je veux faire"` donne trois commandes à copier, en français ou en anglais, même avec des fautes. `build/studio` tout seul dit quoi faire maintenant.

`JEU` est le dossier d'un jeu, comme `games/NOM`. `ID` et `REVISION` viennent de `build/studio query JEU`. Sans autre mot, une commande part de la racine du dépôt.
## faire, lire, changer, jouer et noter un jeu, et voir ses images

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio game` | montre les mots d'une fiche de jeu et les huit genres ; studio game combat : ceux de ce genre et une fiche entière ; studio game aide objet : tout sur un mot | rien |
| `build/studio game tests/game/RoyaumeMine.fiche JEU` | fait un jeu entier depuis une fiche : carte, écrans, scripts, et le joue | écrit les fichiers du jeu ; garde ceux changés à la main |
| `build/studio game JEU` | refait le jeu après un changement de sa fiche studio.fiche. D'abord : `changer JEU/studio.fiche` | écrit les fichiers du jeu ; garde ceux changés à la main |
| `build/studio play JEU` | joue les parties d'essai sans Roblox et dit ce qui rate | rien |
| `build/studio play JEU --count` | dit quelle fonction coûte le plus, quand le jeu rame | rien |
| `build/studio next JEU` | dit la seule chose la plus utile à faire maintenant | rien |
| `build/studio note JEU` | donne une note sur 100 et chaque point perdu | rien |
| `build/studio note JEU --visite` | raconte ce qu'un nouveau joueur voit et fait, seconde par seconde | rien |
| `build/studio fix JEU` | montre ce qui se corrige tout seul | rien |
| `build/studio fix JEU --write` | corrige tout seul ce qui est sûr, rejoue, et défait ce qui nuit | avec write, change les sources ; défait ce qui nuit |
| `build/studio desk JEU` | ouvre la fenêtre : voir, changer et jouer le jeu à la main, seul ou à deux (F7) | ce que tu changes dans la fenêtre |
| `build/studio lien JEU` | envoie chaque changement enregistré dans Roblox Studio ouvert, par le plugin Rojo ; avec --retour, ce qui bouge là-bas revient | rien ; avec retour, les cartes et les écrans |
| `build/studio context JEU boutique prix` | montre les seuls endroits à lire pour un changement : script, ligne, réglage | rien |
| `build/studio context JEU --map` | montre tout le jeu sur une page | rien |
| `build/studio context JEU --who Coins` | dit qui se sert d'un nom : une valeur, un objet, un événement | rien |
| `build/studio mcp planche JEU Histoire` | montre une partie en une image : douze moments | écrit build/mcp |
| `build/studio aide "faire pleuvoir la nuit"` | donne les trois commandes à copier pour ce que tu veux faire | rien |
| `build/studio ecris JEU studio.fiche nouveau.txt --at REVISION` | remplace un fichier par un autre texte, réuni avec ce que les autres ont écrit depuis | change le fichier |
| `build/studio play JEU --rates` | rejoue seulement les parties qui ont échoué la dernière fois | rien |
| `build/studio play --mots` | liste les mots qu'une partie d'essai peut employer | rien |

## vérifier, construire la place, tout fabriquer, petit jeu neuf, copie, fichier retiré, notes gardées ; marchent même sans ouvrir

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio new JEU` | crée un tout petit jeu vide, qui se construit déjà | crée le dossier du jeu |
| `build/studio check JEU` | vérifie toutes les sources, en une seconde | rien |
| `build/studio make JEU` | fait tout : la place, les images, les sons, les vidéos et une page à montrer | écrit build/ |
| `build/studio build JEU` | écrit le fichier à ouvrir dans Roblox Studio | écrit build/ |
| `build/studio pret JEU` | dit ce qui est fait et ce qui reste avant de publier, et la commande suivante | rien |
| `build/studio pret risque JEU` | cherche les dangers avant de publier : triche, clé oubliée, règles de Roblox | rien |
| `build/studio pret niveaux JEU` | dit si un vieux téléphone tient le jeu : dessins, triangles, lampes | rien |
| `build/studio context JEU --notes` | relit pourquoi le jeu est ainsi | rien |
| `build/studio context JEU --note "decision: les prix de départ restent bas" studio.fiche:depart` | garde le pourquoi d'un choix, lié à un réglage ou un objet | écrit notes/NOM.note |
| `build/studio retour JEU place.rbxl` | ramène dans le jeu ce que tu as changé dans Roblox Studio ; --write l'écrit | rien sans --write |
| `build/studio sauve JEU` | garde un exemple de ce qu'un joueur a sauvé, avant une nouvelle version | écrit saves/ dans le jeu |
| `build/studio sauve verifie JEU` | dit ce que les joueurs d'hier perdraient avec le jeu d'aujourd'hui. D'abord : `build/studio sauve JEU` | rien |
| `build/studio tables JEU` | met chaque liste du jeu dans un tableur : prix, ennemis, objets | écrit build/tables |
| `build/studio tables JEU rend JEU/build/tables/BoutiqueSettings.Items.csv` | montre ce que le tableur a changé ; --write l'écrit dans le jeu. D'abord : `build/studio tables JEU` | rien sans --write |
| `build/studio contenus JEU` | liste tes images, sons et matières : où ils servent, leur poids, leur licence | rien |

## robot, revoir une partie, trente jours, jeu fini ou non, tests, noms de Roblox

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio robot JEU` | un faux joueur essaie tout le jeu, puis triche, et dit les défauts | rien |
| `build/studio robot JEU --preuves JEU/build/preuves` | donne pour chaque défaut la partie la plus courte qui le montre | écrit le dossier donné |
| `build/studio fautes JEU 2 --sans-parties` | plante des fautes dans des copies et dit lesquelles les parties voient | rien |
| `build/studio test JEU` | lance les règles du jeu et les épreuves de tests/ en Blood natif. D'abord : `une épreuve dans JEU/tests, comme studio new en écrit une` | écrit build/native |
| `build/studio replay JEU Histoire` | enregistre une partie et en fait une page à revoir | écrit build/replay ; change travaille sur une copie |
| `build/studio replay JEU Histoire --at 2` | montre l'état et l'image d'une partie à une seconde précise | écrit build/replay ; change travaille sur une copie |
| `build/studio replay JEU Histoire --change code/shared/RecolteSettings.blood:Reach=6` | rejoue la même partie avec un réglage changé et dit ce qui diffère | écrit build/replay ; change travaille sur une copie |
| `build/studio balance JEU` | joue trente jours pour trois joueurs : trop cher, trop vite, trop lent, et de meilleurs prix | rien |
| `build/studio balance JEU --write` | écrit les meilleurs prix dans la fiche ; ensuite studio game JEU | avec write, change les prix de studio.fiche si les nouveaux sont bons |
| `build/studio balance JEU --contenu soiree` | dit quoi ajouter pour que le jeu dure une soirée, une semaine ou un mois | rien |
| `build/studio api check JEU` | trouve les noms que Roblox ne connaît pas, avec la ligne et le bon nom | rien |
| `build/studio api show Part.Size` | dit ce que Roblox sait d'une classe ou d'une propriété, avec un exemple | rien |
| `build/studio plan idee idee.txt` | lit une idée : la fiche qui la suit, ses promesses, les mots perdus et les kits prêts | rien |
| `build/studio demande JEU --idee idee.txt` | dit si c'est le jeu demandé : chaque geste de l'idée, la partie et la seconde qui le montrent, ou ce qui manque | rien |
| `build/studio plan verifie JEU` | dit si le jeu est fini : note, parties, code écrit, et ce qui manque | rien |
| `build/studio script` | apprend à écrire un script de jeu, en une page avec cinq exemples | rien |
| `build/studio ligne JEU "ServerScriptService.Boutique:97: attempt to index nil"` | dit de quelle ligne à toi vient une erreur de Roblox | rien |
| `build/studio code JEU errors` | trouve les fautes sûres des scripts, sans jouer | rien |
| `build/studio code JEU uses Monnaie.take` | montre tous les emplois d'une fonction | rien |
| `build/studio code JEU rename Boutique.known connue` | montre une fonction renommée partout dans les scripts ; --write l'écrit | rien sans --write |
| `build/studio arret JEU Boutique --stop Boutique.give` | arrête une partie à une ligne et montre toutes les valeurs | rien |
| `build/studio arret JEU Boutique --erreur` | arrête la partie à la première erreur, et remonte à sa cause | rien |
| `build/studio watch JEU` | vérifie et rejoue tout seul après chaque enregistrement ; --une-fois : une seule fois | rien |
| `build/studio veille JEU --une-fois` | dit une fois ce qui est cassé, puis les parties touchées | rien |
| `build/studio comportement JEU Comportement --at 5` | dit pourquoi un ennemi fait ce qu'il fait, à une seconde d'une partie. D'abord : `build/studio add JEU comportement` | rien, sauf des images dans build/ |
| `build/studio poids JEU` | dit ce qui ferait ramer un téléphone, le plus lourd d'abord, avec le remède | rien |

## objets un par un, carte, relief, thème, lumière, jeu de plateforme vu de côté, outils ajoutés

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio state JEU` | compte ce que le jeu contient, et dit ses problèmes | rien |
| `build/studio query JEU --name Rocher` | trouve des objets du jeu par nom, zone, classe ou réglage | rien |
| `build/studio change JEU move ID 3 0 0` | montre ce que donnerait un objet déplacé ; ID vient de studio query | rien |
| `build/studio change JEU --at REVISION --write move ID 3 0 0` | déplace un objet ; ID et REVISION viennent de studio query | avec write, change les sources et note le contraire |
| `build/studio change JEU --at REVISION --write set ID Transparency 0.5` | change un réglage d'un objet : taille (Size), couleur (Color), matière… | avec write, change les sources et note le contraire |
| `build/studio change JEU --at REVISION --write delete ID` | supprime un objet ; ID et REVISION viennent de studio query | avec write, change les sources et note le contraire |
| `build/studio undo JEU` | annule la dernière commande, quelle qu'elle soit, même après fermeture. D'abord : `un change --write` | rend les octets d'avant |
| `build/studio redo JEU` | refait le changement annulé. D'abord : `un undo` | refait le changement |
| `build/studio theme JEU pirate` | change tout le style d'un mot : mine, foret, bonbon, espace, pirate, arene, grimoire | change les fichiers que personne n'a changés à la main ; les autres sont dans kept |
| `build/studio theme JEU` | liste les styles, les couleurs et les lumières | rien |
| `build/studio theme JEU --lumiere nuit` | change seulement la lumière et le ciel : matin, midi, soir, nuit, fete, grotte, neige | écrit maps/Lumiere.light |
| `build/studio theme JEU --lumiere orage` | met un ciel gris et lourd d'orage ; les gouttes de pluie, elles, n'existent pas encore | écrit maps/Lumiere.light |
| `build/studio theme JEU abysse` | change les huit couleurs de tous les écrans, par un nom prêt | change les couleurs des écrans et du kit palette |
| `build/studio theme JEU "fond=#132B36 panneau=#24464F texte=#E8F6F2 accent=#C58A35 accent2=#2A7F96 bon=#1F8F78 mauvais=#B5483A rare=#E0B04A"` | donne aux écrans tes huit couleurs | change les couleurs des écrans et du kit palette |
| `build/studio theme --ambiances JEU/build/ambiances` | montre chaque lumière sur le même décor, pour choisir | écrit le dossier donné |
| `build/studio map JEU` | redessine la carte depuis la fiche, et marche dedans | change les fichiers de la carte que personne n'a changés à la main |
| `build/studio chemins JEU` | calcule par où passer dans la carte, montre ce qu'on n'atteint jamais et où l'on tombe sans retour, et l'écrit pour le jeu | écrit code/server/CheminsCarte.blood et une image |
| `build/studio chemins JEU places coffre` | propose les meilleures places d'un coffre, d'un ennemi ou d'un guet : loin, caché, en hauteur | rien |
| `build/studio terrain ile` | essaie un vrai terrain Roblox, avec son eau et ses matières, et le mesure pour un téléphone | rien |
| `build/studio terrain ile ILE.rbxl` | écrit ce terrain dans une place Roblox ; une place déjà là garde tout le reste | écrit la place donnée |
| `build/studio terrain geste ILE.rbxl "creuser 10 20 30 12"` | creuse, gonfle, lisse ou peint un coin du terrain d'une place, et rien d'autre. D'abord : `build/studio terrain ile ILE.rbxl` | écrit la place donnée |
| `build/studio terrain jouer ILE.rbxl - "depart 0 300" "attend marche"` | marche, nage ou creuse dans ce terrain, sans Roblox. D'abord : `build/studio terrain ile ILE.rbxl` | rien |
| `build/studio world` | montre la fiche d'une carte avec du relief, à remplir | rien |
| `build/studio world studio/world/exemples/vallee.world games/Nouveau` | fait une carte avec du relief : île, montagnes, canyon, ville, forêt, grotte, prouvée à pied. D'abord : `build/studio new games/Nouveau && rm games/Nouveau/maps/Arena.scene` | écrit monde.world, monde.made, et des fichiers de maps/ et models/ ; garde ceux changés à la main ; une carte non prouvée n'est pas écrite |
| `build/studio world studio/world/exemples/volantes.world games/Nouveau` | fait des îles volantes dans le ciel, reliées par des ponts. D'abord : `build/studio new games/Nouveau && rm games/Nouveau/maps/Arena.scene` | écrit monde.world, monde.made, et des fichiers de maps/ et models/ ; garde ceux changés à la main ; une carte non prouvée n'est pas écrite |
| `build/studio world studio/world/exemples/ile.world --plans plans.rbxl` | montre trois plans de la même carte, pour choisir avant de faire | écrit le fichier donné |
| `build/studio plugin add JEU vegetation --write` | ajoute l'outil qui sème des plantes et des rochers au hasard | avec write, crée outils/NOM dans le jeu |
| `build/studio plugin run JEU vegetation "zone=0 -40 80 60" modeles=Rocher` | montre ce que sèmerait l'outil dans une zone ; --at REVISION --write le fait. D'abord : `build/studio plugin add JEU vegetation --write` | rien sans --write |
| `build/studio plugin list JEU` | liste les outils ajoutés au jeu, leurs droits et leurs paramètres | rien |
| `build/studio plugin remove JEU vegetation --write` | enlève un outil ajouté ; ce qu'il a posé reste. D'abord : `build/studio plugin add JEU vegetation --write` | avec write, supprime outils/NOM dans le jeu |
| `build/studio niveau` | montre la fiche d'un jeu de plateforme vu de côté | rien |
| `build/studio niveau studio/niveau/exemples/LaLanterneVolee.niveau games/Nouveau` | fait un jeu de plateforme en 2D, vu de côté, depuis des niveaux dessinés en lettres | écrit les fichiers du jeu |
| `build/studio niveau graine 42 3` | invente un niveau de plateforme d'un nombre et d'une difficulté, de 1 à 5 | rien |
| `build/studio renomme JEU Or Argent` | change un nom partout : monnaie, article, zone, script, fonction; montre, puis --at REVISION --write | rien sans --write |
| `build/studio deplace JEU Annonces code/shared` | change un script de place et répare ce qui l'appelle; montre, puis --at REVISION --write. D'abord : `build/studio regles JEU` | rien sans --write |
| `build/studio sortir JEU Boutique:price Prix` | fait d'une fonction un module, avec ce qu'il lui faut; montre, puis --at REVISION --write | rien sans --write |
| `build/studio fusionne JEU AttaqueOmbre:Ombre.calme AttaqueTerre:Terre.calme Calme` | fait une seule fonction de deux presque pareilles; montre, puis --at REVISION --write. D'abord : `build/studio add JEU attaques` | rien sans --write |
| `build/studio reglage JEU code/server/Boutique.blood:79 Delai` | fait d'un nombre écrit dans un script un réglage qui a un nom; montre, puis --at REVISION --write | rien sans --write |
| `build/studio retire JEU Casse` | enlève un fichier dont rien ne se sert, sinon dit qui s'en sert; montre, puis --at REVISION --write | rien sans --write |
| `build/studio inutile JEU` | dit ce dont plus rien ne se sert : scripts, sons, modèles, écrans | rien |
| `build/studio doublons JEU` | trouve les fonctions écrites plusieurs fois | rien |
| `build/studio risque JEU Or` | dit tout ce qui dépend d'un nom et quelles parties le montrent, avant d'y toucher | rien |
| `build/studio point JEU "avant pirate"` | garde ce moment du jeu sous un nom | écrit le nom dans .studio/ |
| `build/studio point JEU retour "avant pirate"` | ramène le jeu à un moment gardé. D'abord : `build/studio point JEU "avant pirate"` | rend les octets d'avant |
| `build/studio tuiles studio/tuiles/exemples/donjon.tuiles JEU` | fait un donjon, une ville ou une côte de carreaux : murs, coins et toits se joignent seuls | écrit une carte et sa fiche |
| `build/studio piece liste JEU` | liste les objets faits une fois et posés cent fois : en changer un les change tous | rien |
| `build/studio world peindre games/Nouveau --do "heure 18"` | change le monde d'un geste : lieu, chemin, colline, arbres, heure. D'abord : `build/studio new games/Nouveau && rm games/Nouveau/maps/Arena.scene && build/studio world studio/world/exemples/vallee.world games/Nouveau` | écrit monde.world, monde.semis, maps/, models/ et code/ du monde ; une carte non prouvée n'est pas écrite |
| `build/studio retouches JEU` | montre ce que tu as changé à la main et qui reste quand le jeu est refait | rien |

## kits et objets prêts du dépôt

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio add JEU` | liste les morceaux prêts : sauvegarde, boutique, animaux, quêtes, boss… | rien |
| `build/studio add JEU --detail` | liste les morceaux prêts avec leurs réglages et ce qu'il leur faut ; longue | rien |
| `build/studio add JEU quotidien` | ajoute un morceau prêt au jeu ; studio add JEU en donne la liste | ajoute des fichiers |
| `build/studio add JEU --update` | montre ce que les kits du jeu ont corrigé depuis ; --write l'écrit | rien sans --write |
| `build/studio find épée` | cherche un objet prêt : modèle, son, écran, animation, matière, dessin, carte | rien |
| `build/studio find kit musique --add JEU` | branche dans le jeu l'objet trouvé, avec ses mots exacts | ajoute des fichiers ; un thème ou une carte change aussi ceux du jeu |
| `build/studio find --licences JEU` | dit ce que le jeu a pris ici sans licence écrite | rien |
| `build/studio kit neuf` | montre la fiche d'un kit, avec chaque mot expliqué | rien |
| `build/studio kit neuf peche.fiche peche` | fait un kit entier depuis une fiche : serveur, fenêtre, réglages, textes, et le joue. D'abord : `build/studio kit neuf > peche.fiche` | écrit le dossier donné |
| `build/studio kit verifie kits/boutique` | dit ce qui ne va pas dans un kit, ou dans tous avec kits | rien |
| `build/studio kit essai kits/boutique menu` | essaie un kit dans un jeu neuf avec d'autres, puis le jette | rien |
| `build/studio kit extraire JEU` | nomme les morceaux d'un jeu qu'on peut en sortir ; avec un nom et un dossier, en fait un kit | rien, sauf le dossier donné |
| `build/studio kit publier peche kit-a-donner --licence MIT` | prépare un kit à donner à quelqu'un, avec sa version et sa licence ; n'envoie rien. D'abord : `build/studio kit neuf > peche.fiche && build/studio kit neuf peche.fiche peche` | écrit le dossier donné |
| `build/studio kit recevoir kit-a-donner` | montre un kit reçu d'un dossier ou d'une adresse, et ses droits ; --write le copie dans kits/. D'abord : `build/studio kit neuf > peche.fiche && build/studio kit neuf peche.fiche peche && build/studio kit publier peche kit-a-donner --licence MIT` | rien sans --write |
| `build/studio regles JEU` | fait un script et des essais de règles en français : quand un joueur touche Lave : dégâts 20 | écrit le script des règles et une partie par règle |
| `build/studio regles JEU --noms` | donne les noms du jeu qu'une règle peut employer | rien |
| `build/studio messages JEU` | écrit les deux côtés de chaque message entre joueur et serveur, contrôles compris ; dit ce que le serveur ne contrôle pas | écrit code/server/Messages.blood et code/client/Messages.blood |
| `build/studio dialogue JEU --neuf Mia` | commence un dialogue avec un personnage, par un exemple à changer | écrit dialogues/Mia.dialogue |
| `build/studio dialogue JEU` | vérifie les dialogues, joue tous leurs chemins et écrit leurs scripts. D'abord : `build/studio dialogue JEU --neuf Mia` | écrit les scripts des dialogues |

## un autre jeu depuis celui-ci, trois directions, prendre une pièce

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio variant JEU tests/variant/BatailleNavale.fiche games/Nouveau` | fait un autre jeu sur la même progression, d'une autre allure | écrit le dossier to ; garde ses fichiers changés à la main |
| `build/studio variant --help` | montre la fiche d'une variante | rien |
| `build/studio variant prendre JEU carte games/Autre` | prend la carte, un kit ou un son d'un jeu pour un autre | ajoute, change ou retire des fichiers de project : written et removed |
| `build/studio ways tests/game/RoyaumeMine.fiche games/Trois` | fait trois petits jeux différents de la même idée, côte à côte | crée le dossier to ; un refus n'y laisse rien |
| `build/studio ways diff JEU games/Autre` | dit en quoi deux jeux diffèrent, en images et en gestes | rien |
| `build/studio ways take JEU` | liste les pièces d'un jeu qu'un autre peut prendre | rien |
| `build/studio ways take JEU boutique games/Autre` | prend une pièce d'un jeu pour un autre, essayée d'abord sur une copie | avec write, ajoute ou change ceux de fichiers, et studio.kits |

## écrans, appareils, langues

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio ui JEU` | liste les styles et les écrans finis | rien |
| `build/studio ui JEU arene inventaire` | ajoute un écran fini, avec ses scripts : inventaire, réglages, boutique… | ajoute des fichiers |
| `build/studio ux JEU` | joue sur six appareils et dit ce qui gêne : bouton trop petit, texte coupé, écran caché | rien |
| `build/studio ux JEU --fix Boutique` | montre la correction d'un écran ; --write l'écrit | rien sans --write |
| `build/studio lang JEU` | relève tous les textes, garde les traductions et dit ce qui manque. D'abord : `build/studio add JEU langues` | écrit langues/ dans le jeu |
| `build/studio ecrans voir JEU Boutique` | montre où est chaque élément d'un écran, et ce qui ne va pas sur six appareils ; studio ecrans : les gestes pour le changer | rien |

## matières, dessins en pixels, attaques à voir et à faire, mouvements, bandes-annonces

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio texture --list` | liste les matières prêtes et leurs réglages | rien |
| `build/studio texture pierre JEU/build/textures` | fait une matière sans couture : pierre, planches, herbe… en quatre images | écrit build/textures |
| `build/studio texture --sol JEU/build/sol foret-sousbois` | montre un grand sol dans une matière, et si la répétition se voit | écrit le dossier donné |
| `build/studio pixel recettes` | liste les dessins en pixels tout prêts | rien |
| `build/studio pixel JEU IconeEpee` | dessine en pixel art la fiche pixels/IconeEpee.pixel. D'abord : `build/studio find pixel IconeEpee --add JEU` | écrit build/pixels ; avec code ou freeze, aussi dans le jeu |
| `build/studio pixel peint JEU IconeEpee icone "trait 2 2 6 6 or4"` | ajoute un geste à un dessin en pixels ; pixel gestes les liste, annule reprend le dernier. D'abord : `build/studio find pixel IconeEpee --add JEU` | écrit pixels/NOM.pixel et build/pixels |
| `build/studio pixel photo JEU Phare docs/guide/jeu.png --taille 48 48` | fait un vrai dessin en pixels d'une photo, d'un rendu ou d'un faux pixel art | écrit pixels/NOM.pixel |
| `build/studio pixel compare docs/epreuve/essais-creation/masque.png docs/epreuve/essais-creation/fond.png` | dit ce qui manque à un dessin à côté de son modèle : silhouette, valeurs, couleurs, vides | rien |
| `build/studio pixel convertit docs/epreuve/essais-creation/fond.png JEU/pixels/fond.aseprite` | passe un dessin d'Aseprite à Pixelorama ou en image, avec ses calques | écrit le fichier donné |
| `build/studio vfx JEU lame` | montre une attaque du jeu, moment par moment. D'abord : `build/studio add JEU attaques` | écrit build/vfx |
| `build/studio vfx JEU fiche tempete.fiche --write` | crée une attaque en quelques mots : feu, foudre, glace…. D'abord : `build/studio add JEU attaques` | avec write, change les réglages des attaques |
| `build/studio effets etapes studio/effets/fiches/soin.effet JEU/build/soin` | montre un grand effet, construit couche par couche | écrit le dossier donné |
| `build/studio effets ajouter studio/effets/fiches/choc-au-sol.effet JEU` | met un grand effet dans le jeu : foudre, tornade, portail, jet de feu, soin… | ajoute les modules de l'effet ; les images dans build/effets |
| `build/studio anim JEU` | liste les mouvements du jeu. D'abord : `build/studio anim JEU --neuf bonjour.geste` | rien |
| `build/studio anim JEU --neuf bonjour.geste` | fait un mouvement de deux lignes : saluer, montrer, applaudir, fêter… ; pas encore de danse | écrit anims/bonjour.anim |
| `build/studio anim JEU bonjour` | vérifie un mouvement et le montre en douze moments. D'abord : `build/studio anim JEU --neuf bonjour.geste` | écrit build/anims |
| `build/studio film JEU --modele simulateur Annonce` | prépare une bande-annonce avec les moments les plus vifs du jeu | ajoute un fichier dans films/ |
| `build/studio film JEU Annonce --rapide` | fait la vidéo du jeu ; sans --rapide, en grand et plus long. D'abord : `build/studio film JEU --modele simulateur Annonce` | écrit build/films |
| `build/studio film JEU Annonce --vertical --rapide` | fait la vidéo debout, pour téléphone : TikTok, Shorts. D'abord : `build/studio film JEU --modele simulateur Annonce` | écrit build/films |
| `build/studio film JEU Annonce --still 1` | montre une seule image de la vidéo, en une seconde. D'abord : `build/studio film JEU --modele simulateur Annonce` | écrit build/films |
| `build/studio graphe JEU` | montre comment les mouvements d'un corps s'enchaînent. D'abord : `build/studio add JEU animateur` | écrit une image dans build/ |
| `build/studio rig geste bonjour.glb JEU` | met dans le jeu une animation de Blender ou de Mixamo. D'abord : `build/studio anim JEU --neuf bonjour.geste && build/studio rig sortir JEU/anims/bonjour.anim bonjour.glb` | écrit anims/ et build/anims |
| `build/studio anim geste JEU/anims/bonjour.anim --do "copier 0 0.5"` | change un mouvement : tirer une main, copier une pose ; --write l'écrit. D'abord : `build/studio anim JEU --neuf bonjour.geste` | rien sans --write |
| `build/studio anim joue JEU course` | joue un mouvement avec les scripts du jeu et dit l'écart avec le dessin. D'abord : `build/studio add JEU mouvements` | rien |
| `build/studio vfx JEU effets` | liste les effets du jeu, leur forme et leurs couches. D'abord : `build/studio add JEU attaques` | rien |
| `build/studio vfx JEU regler lame taille=2` | règle un effet : taille, couleur, courbes, couches ; --write l'écrit. D'abord : `build/studio add JEU attaques` | rien sans --write |
| `build/studio vfx JEU prise lame` | joue un effet une fois et dit ce qu'il coûte à un téléphone. D'abord : `build/studio add JEU attaques` | écrit build/vfx/prises |
| `build/studio vfx JEU comparer lame` | montre un effet à côté de son second essai. D'abord : `build/studio add JEU attaques` | écrit build/vfx |
| `build/studio vfx JEU garder lame` | met le second essai d'un effet à la place du premier ; --write l'écrit. D'abord : `build/studio add JEU attaques && build/studio vfx JEU regler lame taille=2 --essai --write` | rien sans --write |

## modèles en volume, armes 3D, personnages et créatures, squelettes

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio model JEU Tonneau` | fait et montre le modèle 3D écrit dans models/Tonneau.sculta. D'abord : `écrire models/Tonneau.sculta` | écrit build/models |
| `build/studio objets kits/decors/depart.objets JEU/build/objets` | fait des objets de décor par centaines : arbres, lampes, étals, maisons où l'on entre, clôtures | écrit le dossier donné |
| `build/studio armes` | montre la fiche d'une arme ou d'une série d'armes | rien |
| `build/studio armes kits/armes/armes/depart.armes JEU/build/armes` | fait des armes 3D, une ou des centaines : épées, haches, lances, arcs, bâtons | écrit le dossier out, dans build/ ; ArmesCatalogue.blood s'y copie dans code/shared avec create |
| `build/studio perso kits/heros pilote -o JEU/build/perso` | montre une tenue de face, de côté, de dos et en mouvement | écrit build/perso |
| `build/studio perso kits/heros` | liste les tenues et les créatures prêtes | rien |
| `build/studio perso creatures betes.creatures JEU/build/creatures` | fait une créature ou des centaines : dragon, oiseau, poisson, slime, insecte, golem… | écrit le dossier donné |
| `build/sculta-blood render forme.sculta --strict --no-fs --view iso --size 768 --out forme.png` | montre tout de suite une forme écrite en Sculta | écrit l'image donnée |
| `build/studio maillage JEU` | dit ce que pèsent les modèles entiers du jeu | rien |
| `build/studio model JEU Tonneau edit` | liste les pièces d'un modèle et ce qui se change ; --do le change. D'abord : `écrire models/Tonneau.sculta` | rien sans --write |
| `build/studio rig lire bonjour.glb` | dit ce que contient un modèle FBX, GLB, DAE ou OBJ, et ce que Roblox refuserait. D'abord : `build/studio anim JEU --neuf bonjour.geste && build/studio rig sortir JEU/anims/bonjour.anim bonjour.glb` | rien |
| `build/studio rig corps bonjour.glb corps` | fait un modèle Roblox d'un corps qui a ses propres os. D'abord : `build/studio anim JEU --neuf bonjour.geste && build/studio rig sortir JEU/anims/bonjour.anim bonjour.glb` | écrit le dossier donné |
| `build/studio rig sortir JEU/anims/bonjour.anim bonjour.glb` | donne un mouvement, une carte ou une place à Blender. D'abord : `build/studio anim JEU --neuf bonjour.geste` | écrit le fichier donné |

## bruits et musiques

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio sons JEU orbe` | fait une page pour écouter les sons d'un groupe et les choisir ; sans groupe : tous | écrit build/ |
| `build/bloodstudio-audio list` | liste les sons prêts, avec leurs mots | rien |
| `build/bloodstudio-audio sfx --preset coin --out piece.wav` | fabrique un bruit : hit, jump, coin, explosion, laser, click, footsteps | écrit out, dans build/ |
| `build/bloodstudio-audio music --preset loop --bars 2 --out boucle.wav` | compose une musique courte : loop, adventure ou battle | écrit out, dans build/ |
| `build/bloodstudio-audio edit --in piece.wav --pitch -3 --out grave.wav` | retouche un son : couper, adoucir, hauteur, vitesse, niveau. D'abord : `build/bloodstudio-audio sfx --preset coin --out piece.wav` | écrit out, dans build/ |
| `build/bloodstudio-audio export --in piece.wav --format ogg --out piece.ogg` | change un son de format : wav, ogg, mp3. D'abord : `build/bloodstudio-audio sfx --preset coin --out piece.wav` | écrit out, dans build/ |
| `build/studio vfx JEU ecouter lame` | mélange les sons d'un effet à leur heure, dans un fichier. D'abord : `build/studio add JEU attaques` | écrit build/vfx |

## icône et miniatures du jeu, retouches, planches d'effets, intérieurs

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio vitrine JEU` | fait l'icône et quatre miniatures, prises dans les parties | écrit build/vitrine |
| `build/studio media dit docs/guide/jeu.png` | dit ce qu'est une image, un son ou une vidéo, et si Roblox le prend | rien |
| `build/studio media fais docs/guide/jeu.png docs/guide/fenetre.png film.mp4` | coupe, réunit et change de taille des images, des sons et des vidéos | écrit le fichier donné |
| `build/studio media roblox miniature docs/guide/jeu.png miniature.jpg` | met une image aux limites de Roblox : miniature, icône… | écrit le fichier donné |

## à plusieurs dans un jeu : qui est là, réserver, ce qui a changé, couper un travail en parts

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio suivi JEU` | avant puis après un outil d'ailleurs qui écrit dans le jeu : undo sait alors l'annuler | écrit dans l'historique du jeu |

## compte et expériences, recevoir et convertir un jeu, ce qui attend un accord

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio import place.rbxl games/Nouveau` | fait un jeu d'un fichier .rbxl, .rbxm ou d'un projet Rojo | crée le dossier du jeu |
| `build/studio reprise place.rbxl` | explique en une page un jeu fait par quelqu'un d'autre : ce qu'il contient, comment il marche, ses dix plus gros risques | rien |
| `build/studio reprise parties JEU` | propose trois premières parties pour un jeu reçu ; --write les écrit. D'abord : `build/studio import place.rbxl JEU` | rien sans --write |
| `build/studio reprise rendre JEU examples/JumpLab` | remet les scripts changés dans les sources du projet Rojo ; --write les écrit. D'abord : `build/studio import examples/JumpLab JEU` | rien sans --write |
| `build/studio convert JEU` | réécrit les scripts Luau de src/ en Blood, sans changer le jeu. D'abord : `build/studio import place.rbxl JEU` | change les fichiers de src/ |
| `build/studio convert JEU --to luau` | réécrit les scripts de src/ en Luau. D'abord : `build/studio import place.rbxl JEU && build/studio convert JEU` | change les fichiers de src/ |
| `build/studio push JEU` | montre le brouillon qui partirait sur Roblox ; --yes et la révision montrée l'envoie. D'abord : `écrire la ligne « place NUMÉRO » dans JEU/studio.game` | la version brouillon en ligne ; demande ta clé |
| `build/studio push JEU --live 123456` | montre ce que tous les joueurs recevraient ; --yes et la révision montrée le publie. D'abord : `écrire la ligne « place NUMÉRO » dans JEU/studio.game` | le jeu que voient les joueurs ; demande ta clé |
| `build/studio pull games/Nouveau 123456` | reçoit un jeu qui est sur Roblox, ou sa version la plus récente | le dossier du jeu ; demande ta clé |
| `build/studio versions JEU` | compare la version en ligne et celle d'ici. D'abord : `écrire la ligne « place NUMÉRO » dans JEU/studio.game` | rien ; demande ta clé |
| `build/studio rollback JEU 1 123456` | montre ce qu'une version plus ancienne enlèverait ; --yes et la révision montrée la remet en ligne. D'abord : `écrire la ligne « place NUMÉRO » dans JEU/studio.game` | le jeu que voient les joueurs ; demande ta clé |
| `build/studio assets JEU` | télécharge les formes et les images d'un jeu reçu. D'abord : `build/studio import place.rbxl JEU` | les images et les formes, gardées hors du jeu |
| `build/studio stats JEU` | lit les chiffres d'un jeu publié : joueurs, et où ils s'arrêtent. D'abord : `écrire la ligne « place NUMÉRO » dans JEU/studio.game` | rien ; demande ta clé |
| `build/studio enligne JEU` | les prix et les nombres qui changent en ligne sans republier : le fichier, Roblox et le brouillon côte à côte. D'abord : `build/studio add JEU enligne` | rien ; demande ta clé |
| `build/studio enligne JEU change prix_pioche 50` | montre un nouveau prix, puis le met en brouillon avec --yes RÉVISION ; ensuite publie, rend, essai. D'abord : `build/studio add JEU enligne && build/studio enligne JEU ajoute prix_pioche "BoutiqueSettings.Items[Pioche].Price" 10 200` | rien sans --yes ; demande ta clé |
| `build/studio stats --try JEU achat` | essaie sur une copie une idée pour que les joueurs restent | rien : tout est dans une copie |
| `build/studio compte JEU` | dit s'il y a une clé, un compte et un jeu lié ; ne montre jamais la clé | rien |
| `build/studio compte cle` | garde ta clé Open Cloud sur cet ordinateur ; tape-la dans le terminal, jamais dans la commande | un fichier de ton dossier personnel, lisible par toi seul |
| `build/studio compte essaie JEU` | demande à Roblox ce que la clé permet, et dit ce qui manque | rien ; demande ta clé |
| `build/studio compte lier JEU 123456` | montre le lien entre le jeu et son numéro de place ; --write l'écrit | rien sans --write ; demande à Roblox |
| `build/studio compte jeux ana_01` | liste les jeux publics d'un compte Roblox | rien ; seul ce nom part vers Roblox |
| `build/studio envoi JEU` | montre les images, sons, passes et produits qui partiraient sur Roblox ; n'envoie rien | rien |

## en ligne, à plusieurs, et le studio lui-même

| Commande | Ce qu'elle fait | Ce qu'elle change |
| --- | --- | --- |
| `build/studio context JEU --zones 3` | partage le jeu en groupes qui se touchent peu, un par personne ou par agent | rien |
| `build/studio sync JEU` | reçoit la dernière version depuis Git | les fichiers du jeu, et build/ |
| `build/studio share JEU` | montre ce qui partirait sur Git pour les autres ; --yes et la révision montrée l'envoie | une version dans Git, et en ligne |
| `build/studio plan idee.txt plans` | coupe une page d'idées en fiches et en tâches, sans rien lancer | écrit le dossier donné |
| `build/studio plan usine usine tests/game/RoyaumeMine.fiche tests/game/SkyJump.fiche` | fabrique beaucoup de jeux d'un coup, et reprend après une coupure | écrit le dossier donné ; prend toute la machine |
| `build/studio mcp --config claude` | donne le texte à mettre dans une IA pour qu'elle pilote le studio | rien |
| `build/studio mcp --help` | liste les outils que le studio donne à une IA | avec open, allonge la liste des outils de cette session |
| `build/studio cost JEU` | compte les tokens et les appels d'une session | rien |
| `build/studio ensemble who JEU` | dit qui travaille dans le jeu, où, sur quoi, et les endroits réservés | rien |
| `build/studio ensemble take JEU maps/ --by ana --task "la carte"` | réserve un fichier ou un dossier : les autres n'y écrivent plus | note la réservation, aucun fichier du jeu |
| `build/studio ensemble give JEU --by ana` | rend les endroits réservés | rend la réservation, aucun fichier du jeu |
| `build/studio ensemble news JEU --by ana --read studio.fiche` | dit ce que les autres ont changé depuis la dernière fois | retient ce qui a été dit, aucun fichier du jeu |
| `build/studio ensemble parts JEU "rends la boutique moins chère et montre le cadeau du jour"` | coupe un travail dit en une phrase en parts qui ne se touchent pas | rien |
| `build/studio ensemble copy JEU games/Copie --by ana` | fait ta copie du jeu, à réunir ensuite avec les autres | crée un dossier ; le jeu d'avant ne change pas |
| `build/studio ensemble join JEU games/Copie --by ana` | montre comment réunir des copies, et chaque désaccord ; --write le fait. D'abord : `build/studio ensemble copy JEU games/Copie --by ana` | rien sans --write ; avec, les fichiers du jeu |
| `build/studio git` | garde des versions d'un jeu sans installer Git | rien |
| `build/studio swarm . 100` | dit quelles tâches du studio peuvent partir en même temps | rien |
| `build/studio compat .` | dit ce que le studio lit, change et réécrit de chaque fichier Roblox | rien sans --write |
| `build/studio pack make studio.tar.gz` | met tout le studio dans une archive, pour un Linux où rien n'est installé | écrit l'archive donnée |
| `build/studio proof h0 --help` | lance les vraies épreuves du studio | rien |

## Seulement pour une IA

Ces outils n'ont pas de commande `studio` : une IA les appelle par `build/studio mcp` ([le guide](../studio/mcp/README.md)).

| Outil | Ce qu'il fait |
| --- | --- |
| `files` | Les fichiers d'un jeu, 200 par page. |
| `read` | Lit un fichier texte d'un jeu, avec sa révision. Avant edit. |
| `create` | Crée un fichier qui n'existe pas, depuis text ou from_path. |
| `remove` | Retire un fichier, si sa révision n'a pas changé. Une copie reste dans build/mcp. |
| `try` | Essaie des ordres dans le jeu qui tourne, sans rien écrire : une valeur de réglage, un saut, un prix. Une ligne par ordre : set FICHIER:CLÉ VALEUR, give Joueur Or 500, go Joueur X Y Z, say Joueur MOTS, wait SECONDES, key TOUCHE. Ensuite change pour garder la bonne valeur. |
| `stop` | S'arrête dans un script pendant une partie, et remonte aux causes. stop : FICHIER:LIGNE si COND après N ; then : les ordres qui suivent (pas; vars; Cash = 5; continuer). Ou wrote Cash=90 : qui l'a écrit ; message NOM ; object NOM : pourquoi il ne change pas ; line FICHIER:LIGNE : pourquoi elle ne passe jamais. Un seul à la fois. |
| `world_paint` | Change le monde d'un jeu un geste à la fois, comme la fenêtre : deplacer Phare 40 -60, lieu Camp 10 20, chemin Depart Camp par 10 60, pinceau monter 12 6 X Z, pinceau garnir Sapin 12 6 X Z, heure 18, oter lieu Camp, annuler, refaire. Un geste par ligne, tout ou rien. plan.corriger dit ce qui ne va pas et quoi faire. |
| `games` | Les jeux de ce dossier, copies comprises. |
| `see` | Montre une image d'un jeu, réduite à width points, 768 sans rien. Les outils qui dessinent montrent déjà la leur. |
| `script_page` | Écrire un script de jeu : la langue, cinq exemples qui marchent, les pièges ; une page. À lire avant le premier script. |
| `model_edit` | Change un modèle par gestes : move PIECE X Y Z, pull PIECE top 0.5, round PIECE sharp 0.1, paint PIECE mat=wood, knob NOM VALEUR… Sans do : les pièces, leurs valeurs, le coût. Sans write : montre seulement. |
| `sculta_eval` | Mesure une forme écrite en Sculta, sans rien écrire. scene : chaque pièce. |
| `sculta_check` | Un fichier de forme tient-il dans les limites de Roblox ? |
| `sculta_import` | Ce qu'il y a dans un .obj ou un .glb du jeu. |
| `sculta_rig` | Squelette, poids et mouvements d'une créature. kind, ou path : un .rig du jeu. out : un .glb ; preview : un .png, montré. |
| `sculta_weights` | Les poids de la peau d'une créature. override : « SOMMET OS POIDS » pour essayer. |
| `gesture` | Change un geste anims/NOM.anim : do, un changement par ligne, comme `tirer main_d 0.25 0.9 1.4 3.2` (partie, instant, à droite, devant, en haut), `copier 0 0.8`, `retourner 0.8`, `repere contact 0.3 main_d son=Coup`. Le corps s'arrête à ses limites, notes le dit. Sans write : montre seulement. detail : ce qui ne va pas, à son instant. |
| `gesture_played` | Joue un geste avec les scripts du jeu, sur une copie : ses moments, les erreurs, et l'écart entre le jeu et le dessin (far, limb, at). |
| `sculta_animate` | Met une créature dans un moment de clip. out : un .glb ; preview : un .png, montré. |
| `sound` | Écrit un son prêt dans out. name : comme sound_list le donne. |
| `audio_presets` | Les bruits et les musiques calculés que audio_sfx et audio_music savent faire. |
| `audio_layer` | Mélange des sons en un seul. paths : un fichier par ligne. |
| `audio_loudness` | Mesure un son : niveau, crêtes, et ce que Roblox en accepte. |
| `ui_devices` | Les appareils et les thèmes des écrans écrits en texte. |
| `ui_check` | Vérifie le texte d'un écran : text, ou path dans le jeu. |
| `ui_preview` | Montre un écran écrit en texte sur un appareil : text, ou path dans le jeu. |
| `ui_export` | Écrit un écran dans out, pour Roblox Studio ou en image : text, ou path dans le jeu. |
| `screen_see` | Où est chaque élément d'un écran du jeu, ses chemins, et ce qui ne va pas sur les six appareils. do : essaie des gestes sans rien écrire. |
| `screen_change` | Dessine un écran du jeu, une ligne par geste, tout ou rien : place CHEMIN X Y L H, nudge CHEMIN DX DY, set CHEMIN CLÉ VALEUR, unset, rename, copy, delete, order CHEMIN N, into CHEMIN PARENT, add PARENT CLASSE NOM X Y L H, align left\|center\|right\|top\|middle\|bottom\|spreadx\|spready CHEMIN…, next CHEMIN Up\|Down\|Left\|Right CHEMIN, theme NOM. Seuls les mots du geste changent. |
| `screen_undo` | Annule le dernier geste de screen_change, ou de la fenêtre, dans cet écran. |
| `screen_actions` | Ce qu'un bouton peut faire dans ce jeu, à écrire après Does. |
| `render_photo` | Recadre et retouche un PNG du jeu en miniature 1920×1080 ou en icône 512×512, montrée. zoom de 100 à 300 ; x et y de 0 à 100 ; brightness, contrast et saturation de -100 à 100 ; vignette, rays et glow de 0 à 100. |
| `craft_export` | Assemble les calques d'un document craft du jeu en un PNG, montré. |
| `thumbs_brief` | Des textes de miniature ou d'icône à donner à un dessinateur. N'appelle rien. |
| `thumbs_generate` | Prépare la demande d'une miniature à un service payant, et la montre. N'appelle jamais le service. |
| `thumbs_compare` | Deux miniatures : laquelle attire, et est-ce sûr ? |
| `thumbs_critique` | Joint une critique à une analyse, deux fichiers JSON du jeu. |
| `effects` | Les effets d'un jeu qui a le kit attaques : leur forme, leur élément, leurs couches. |
| `effect` | Règle un effet : tous ses nombres, courbes et couches, avec ce que chacun accepte. set : MOT=VALEUR ou COUCHE.MOT=VALEUR, et ajoute=NOM:image\|lumiere\|secousse\|arret\|son, enleve=NOM. Un nom neuf commence par forme=orbe. second : règle un essai à côté, hors du jeu. Sans write : montre seulement. |
| `effect_cost` | Joue un effet une fois : ses moments, et ce qu'il coûte, seul et en version simple, pour un téléphone. |
| `effect_compare` | Montre six moments d'un effet, à côté de son second essai. |
| `effect_keep` | Le second essai d'un effet prend sa place dans le jeu. Sans write : montre seulement. |
| `effect_sound` | Mélange les sons d'un effet à leur heure, et la musique avec music, dans un fichier ; dit lequel en couvre un autre. |
| `vfx_gen` | Une planche d'effet de seize images, montrée. |
| `vfx_check` | Une planche d'effet de 1024 points est-elle bonne ? |
| `vfx_presets` | Les effets à réglages que vfx_chain sait faire. |
| `vfx_chain` | Un effet entier dans le dossier out : planche, aperçu montré, réglages de l'émetteur Roblox. |
| `interior_gen` | L'intérieur d'un vaisseau de six à douze pièces, dans le dossier out : OBJ, glTF, SVG et JSON. |
| `interior_check` | Le plan JSON d'un intérieur tient-il debout ? |
| `roblox_account` | Le jeu est-il lié à une expérience, y a-t-il une clé sur cet ordinateur, et quel compte. Ne lit pas la clé, ne demande rien à Roblox. |
| `roblox_games` | Les expériences publiques d'un compte Roblox, avec leurs numéros. Demande à Roblox sans la clé : seul ce nom sort d'ici. |
| `transpile_blood` | Traduit en Luau une à huit fonctions Blood. N'écrit et ne lance rien. |
