# Relecture : un développeur Roblox ouvre Blood Studio pour la première fois

1er janvier 2027, commit `10082eff`, Ubuntu 24.04, 4 cœurs, 16 Go, sans carte graphique. Copie neuve, dossier personnel vide. Les jeux d'essai sont jetés. « Fenêtre » veut dire `bloodstudio-desk … --gestes … --image` en 1280 x 800, chaque image regardée. Personne n'a touché une vraie souris ici ; rien n'a parlé au vrai Roblox.

## 1. Installer

| Étape | Temps | Ce qui ralentit |
| --- | --- | --- |
| `git clone` | 3 s | **La branche par défaut est `main`, en retard de 996 commits.** Son README est en anglais et montre l'ancienne fenêtre GTK. Quelqu'un qui suit la page GitHub n'arrive jamais au studio décrit ici. |
| `tools/cloud-setup.sh` | 13 s, paquets déjà présents | Rien. Le temps d'une machine sans ces paquets n'a pas été mesuré. |
| `make game-tools` | 9 min 17 s | **2 min 43 s sans une ligne** pendant le plus long morceau. Ni nombre de morceaux, ni temps restant. `build/studio` arrive parmi les derniers, à 8 min 40 s : impossible d'essayer avant. |
| en tout | 9 min 30 s | « environ dix minutes » dans le README est juste. |

- Sept lignes d'avertissement `pgo: 2 stale fn(s)… re-collect with --pgo=generate` au milieu : on croit à une erreur.
- Ouvrir la fenêtre avant la fin montre un accueil avec deux genres au lieu de neuf, sans dire pourquoi.
- **`build/studio` et `build/studio aide "…"`, les deux portes d'entrée de `docs/DIX-MINUTES.md`, `DEMARRAGE.md` et `COMMANDES.md`, ne marchent pas.** Le premier rend l'aide anglaise de 115 lignes, le second `unknown command, see studio --help`. Le programme existe : `build/studio mcp aide "ajouter un boss"` répond bien. L'épreuve de `studio/mcp/commands_tests.blood` remplace elle-même `aide` par `mcp aide` quand la commande est inconnue : elle ne peut pas le voir.

## 2. Vingt gestes courants

Attente : du dernier clic à la réponse.

| Geste | Dans la fenêtre | En ligne de commande | Où je me suis trompé, ce que le studio a dit |
| --- | --- | --- | --- |
| Créer un jeu | 3 touches et un nom, 1 s, et l'on joue | 1 commande, 0,7 s | Rien. Le meilleur moment du studio. |
| Changer un prix | Ctrl K, « prix », la ligne, la case : 5 gestes, 1,2 s | un fichier, 1 commande, 0,7 s | `Ctrl A` puis `900` dans la case « 600 » donne **600900**, écrit et joué sans un mot. La liste des lignes ne montre pas les prix : il faut ouvrir chaque ligne. |
| Ajouter une arme | Ctrl K, « arme », Dans le jeu : 3 gestes, 5,5 s | `add JEU armes`, 0,03 s | « ajouter une arme » ne trouve rien, « arme » oui. Les socles arrivent **hors de la carte, dans le vide**. Ensuite **Annuler refuse toujours** : « Le jeu a changé entre-temps ». |
| Un ennemi | impossible : « ennemi » mène à une page qui n'en a pas | `add JEU ennemis`, 0,03 s ; ou une ligne `ennemi` dans la fiche | « Mon jeu » double une ligne déjà là, et n'offre jamais un genre de ligne absent. `add` ne dit pas où sont les ennemis. |
| Une zone fermée | « Une de plus » sous une zone : 4 gestes, 1,3 s | deux lignes, 0,7 s | La nouvelle zone a le même prix que la première. |
| Un pet | comme une zone : 4 gestes | une ligne, 0,7 s | Ctrl K « pet » n'offre que le catalogue, pas les pets du jeu. |
| Un écran | Ctrl K, « ecran », un nom : 5 gestes, 0,5 s | `ui JEU bonbon reglages`, 0,2 s | Un écran vide ; les écrans finis de `studio ui` ne sont pas proposés là. Le nouvel écran ne compte pas dans Annuler de la scène. |
| Changer une couleur | toucher, effacer, écrire `#RRGGBB` : 3 gestes | 3 commandes : `query`, `state`, `change` | « rouge » : « Cette valeur n'est pas acceptée. a color is written #RRGGBB, not rouge ». Ni palette, ni nuancier. |
| Un son | « son » mène à une page d'attaques ; « piece » au bon son : 3 gestes | `find son piece`, 0,07 s | On ne l'entend pas avant de le prendre. Le message « silencieux dans Roblox tant que… » est coupé. |
| Déplacer dix arbres | filtre, premier, Maj dernier, Échap, flèches : 7 gestes | **dix commandes** | « arbre » ne trouve rien : les arbres s'appellent « Souche ». Le cadre prend aussi sol, ciel et murs : 105 objets. Les flèches ne font rien tant que la liste a la main. |
| Écrire un script | **impossible** : aucun bouton, rien dans Ctrl K | un fichier à la main, sans modèle | Un `.luau` : « unknown file type for this folder ». Un `.blood` sans entête : « « namespace » attendu. » Aucune page ne montre un premier script. |
| Trouver cinq fautes | la ligne en bas, puis Console, Voir la ligne | `check` ou `play`, 0,1 à 0,9 s | Voir le tableau suivant. |
| Jouer | F5, 0,5 s | `play`, 1 s, 6 Ko de JSON sur une ligne | Rien dans la fenêtre. |
| Jouer à deux | F7, 1 touche | non | « deux joueurs » dans Ctrl K ne trouve rien ; « jouer a deux », si. |
| Annuler trois choses | Ctrl Z trois fois, 0,3 s chacune, fichiers rendus exactement | 3 commandes, 0,07 s | Sauf après une arme, où plus rien ne s'annule. L'historique dit « Changé ·  ×4 » et « Annulation · », sans dire quoi. |
| Reprendre un jeu Rojo | impossible : « n'est pas un jeu : il n'a pas de fichier studio.game » | `import`, 0,01 s | Le projet que fait `rojo init` perd la place de son sol (`Position`), qui remonte de 10 studs. C'est dit. `play` : « add a .play file », sans nommer `reprise parties`. |
| Deux agents | « À plusieurs, et IA » : 1 geste | `--zones 2`, `--by A` : 0,1 s | Rien : deux changements passent, un conflit est refusé avec le nom et l'objet, chacun annule le sien. Ni Godot ni Blender ne le font. |
| Une miniature | Ctrl K, « miniature » : 2 gestes, 30 à 40 s | `vitrine`, 42 s | Une image sur quatre est fausse (partie 3). La réponse est du JSON, avec le chemin au milieu. |
| Rame-t-il sur un téléphone ? | rien : « telephone », « rame », « lag », « performance » ne trouvent pas | `pret niveaux` 0,4 s, `poids` 1,9 s | « lag » propose « Cacher les réglages ». |
| Quoi faire avant de publier | Ctrl K, « quoi faire » : 2 gestes | `pret`, 21 s | Un jeu neuf, sans rien toucher : « tout est acheté après 5 min ». Et « demander à l'auteur » la licence des kits du studio lui-même. |

### Cinq fautes classiques, et une de plus

| Faute | `check` | `play` | Fenêtre |
| --- | --- | --- | --- |
| `leaderstat` pour `leaderstats` | **rien, « ok »** | la ligne, et « did you mean leaderstats? » | la même phrase |
| `GetService("Player")` | « « GetPlayers » n'existe pas (Player) », à la ligne d'après | « did you mean Players? », à la bonne ligne | non essayé |
| boucle sans attente | la ligne et le remède | juste, mais **14,8 s** | non essayé |
| accolade oubliée | la ligne | la ligne | non essayé |
| `Monnaie.giv` | la ligne et les bons noms | « peut-être Monnaie.give » | **« attempt to call a nil value », sans le nom** |
| `for player in` sans rang | la ligne et le remède | « attempt to index number with 'leaderstats' » | non essayé |

Le fond est meilleur que dans Roblox Studio : la ligne, la cause et souvent le mot juste. C'est la dernière marche qui manque. La Console coupe chaque ligne **avant le message** : `Erreur · code/server/DonneOr.blood:4 (ligne du Luau produit):…`, avec la ligne 4 du Luau alors que la faute est ligne 7. Et un script qui donne 100 d'or, juste, fait échouer deux parties d'essai (`stat Or = 0 (found 100)`), sans dire que c'est peut-être la partie qu'il faut changer.

### Les mots dans Ctrl K

27 mots essayés. 16 ne donnent que « Chercher … dans le catalogue » : ajouter une arme, boss, pet, animal, deux joueurs, telephone, performance, importer rojo, ouvrir un jeu, rame, agent, monstre, price, weapon, deplacer arbres, sauvegarder. « lag » se trompe (mot pris au milieu de « réglages »). Un script du jeu ne se trouve pas non plus par son nom. `studio mcp aide` répond pourtant bien à seize questions sur vingt du même genre : la fenêtre ne l'appelle pas.

### Ce que font les bons outils

Lu dans les résultats de recherche de leur documentation publique : les pages elles-mêmes étaient refusées par le réseau de cette machine. Ce qui n'y était pas écrit est marqué.

| Sujet | Eux | Ici |
| --- | --- | --- |
| Trouver une commande | [Blender](https://docs.blender.org/manual/en/latest/interface/operators.html) : F3 cherche tout opérateur. [VS Code](https://code.visualstudio.com/updates/v1_14) : la palette montre les commandes récentes d'abord et leur raccourci. | Ctrl K, sans raccourcis ni commandes récentes |
| Annuler | [Blender](https://docs.blender.org/manual/en/latest/interface/undo_redo.html) : historique nommé, retour à n'importe quelle ligne ; F9 règle la dernière action | historique souvent sans nom, pas de retour à une ligne |
| Aller à une faute | [VS Code](https://code.visualstudio.com/docs/reference/default-keybindings) : F8 va à la faute suivante, Ctrl . propose la correction | deux clics, par la Console |
| Jouer à plusieurs | [Roblox Studio](https://create.roblox.com/docs/studio/testing-modes) : serveur et jusqu'à huit joueurs. [Godot](https://docs.godotengine.org/en/stable/tutorials/scripting/debug/overview_of_debugging_tools.html) : plusieurs copies du jeu | deux joueurs, en une touche, dans la même fenêtre |
| Commencer | [Rojo](https://rojo.space/docs/v7/getting-started/new-game/) : `rojo init` donne un projet et un premier script | un jeu entier, mais pas de premier script |
| Couleur, sélection de tous les pareils | nuancier partout : de mémoire, non vérifié | `#RRGGBB` seulement |

## 3. Les images

Trois jeux jetables, faits par la fenêtre depuis ses départs : `L` (simulateur, forêt, avec les kits `armes` et `ennemis`), un combat (bonbon), un obby (forêt). Regardé : la carte, la partie, les écrans sur petit téléphone et PC, `studio vitrine`, l'icône, la miniature et le film de `studio make`, une image toutes les deux secondes.

**Carte et partie.** Belle et lisible dès la première seconde. À l'ouverture, la moitié basse de la scène ne montre qu'un mur vert et le vide : la caméra regarde trop bas. Dans la partie, le panneau « Vieux moulin 600 » touche l'étiquette « But : Vieux moulin » : deux fois la même chose, l'une sur l'autre. « Frappe ! » passe derrière l'étiquette quand le prix est long. Les socles du kit `armes` flottent dans le vide, derrière la haie.

**Écrans.** Nets, sans texte coupé sur petit téléphone et PC ; `studio ux` n'a rien trouvé de grave sur les quatre autres. Ce qui est faux : dans un jeu français, `armes` ajouté arrive en anglais (« Weapons », « No weapon yet », « New: Lame du Solstice! »). Une forêt a les mêmes fenêtres rose bonbon qu'un jeu de bonbons. « Animaux » a la lettre A pour image. Sur PC, une fenêtre fait un dixième de l'écran, avec de tout petits textes. Sur petit téléphone, la fenêtre couvre la fin du compteur d'or, juste quand on achète. Les fenêtres Armes, Animaux et Menu sont aux deux tiers vides.

**Miniatures (`vitrine`).** Le meilleur : « Frappe fort », « Presque raté ! ». Le faux : « Ne tombe pas », pour un simulateur de bûcheron, parce que le joueur est allé voir les socles posés dans le vide. Le laid : la peau est verdâtre dès que le décor est vert ; les ennemis sont des blocs verts sans visage ; « Viens explorer » montre surtout un poteau ; les mêmes vêtements et le même sourire partout, sans outil ni arme en main.

**Icône.** `vitrine` : un feuillage coupe le haut de la tête (forêt), un bloc vert cache la poitrine (combat) ; rien ne dit ce qu'on fait dans le jeu. `make` : le même salut sur fond de haie.

**Miniature de `make`.** Le titre couvre les jambes du joueur et la lanterne ; derrière lui, une haie vide et un banc. On ne sait pas ce qu'est le jeu. `make` fabrique aussi les images de `vitrine`, bien meilleures, et les met plus bas sur la page : les siennes, montrées d'abord, sont à remplacer par elles.

**Films (`make`, 15 s, une image toutes les deux secondes).** Bien montés, et le coup se lit. Les panneaux « Grotte 300 » et « Souche 1/3 » sont coupés par le bord de l'image ; « +5 », « -10 » et la vie de l'ennemi sont trop petits pour un téléphone ; aucun mot ne dit le jeu avant la douzième seconde ; la dernière seconde est noire ; à 14 s, le titre est déjà presque éteint. Le « Slime » est un bonhomme vert. Dans l'obby, chaque arche porte un panneau blanc, sans rien d'écrit. Les sons n'ont pas été écoutés : pas de haut-parleur ici.

## 4. Les trente points

Rang : minutes perdues à chaque fois × nombre de fois par jour de travail. Les deux nombres sont des estimations d'une seule relecture, pas des mesures. **C** : tient dans un message, une aide ou un raccourci.

| N° | Min × fois | Entrée exacte | Aujourd'hui | Ce qui devrait sortir | Dossier |
| --- | --- | --- | --- | --- | --- |
| 1 C | 3 × 10 | `build/studio aide "ajouter un boss"`, `build/studio` | `unknown command` ; 115 lignes en anglais | trois commandes à copier ; quoi faire maintenant | `studio/forge` |
| 2 | 10 × 3 | fenêtre : Armes, Dans le jeu, puis Ctrl Z | « Le jeu a changé entre-temps », à chaque fois ; les actions d'avant sont bloquées aussi | l'arme s'en va. `code/shared/ArmesCatalogue.blood` est écrit hors du journal | `studio/journal`, `studio/armes`, `studio/desk` |
| 3 | 10 × 3 | fenêtre : créer un script | rien | « Nouveau script » : un nom, serveur ou joueur, un modèle qui marche | `studio/desk` |
| 4 C | 2 × 12 | une case à 600 : `Ctrl A`, `900`, Entrée | 600900 écrit dans la fiche | 900 | `studio/desk` |
| 5 C | 1 × 20 | Ctrl K, « ajouter une arme », « pet », « boss », « telephone », « rame », « price » | « Chercher … dans le catalogue » seul ; « lag » propose « Cacher les réglages » | la page qui le fait | `studio/desk` |
| 6 C | 2 × 10 | une faute de script en jeu, bouton Console | `Erreur · code/server/DonneOr.blood:4 (ligne du Luau produit):…` : coupé avant le message, mauvaise ligne | `DonneOr, ligne 7 : attempt to call a nil value` en entier | `studio/desk` |
| 7 C | 2 × 8 | `build/studio check`, `robot`, `change` sans dossier ; `studio play --help` ; `studio gmae` | `unknown command` ; `--help/studio.game: No such file or directory` | ses lignes d'aide ; « peut-être game » | `studio/forge` |
| 8 | 1 × 15 | `build/studio play JEU` avec une partie ratée | 5 à 6 Ko de JSON sur une ligne, la faute au milieu, répétée à chaque partie | une ligne par partie, chaque faute une fois ; JSON avec `--json` | `studio/forge` |
| 9 | 2 × 6 | `Monnaie.giv(…)`, puis Jouer dans la fenêtre | `attempt to call a nil value` | la phrase du terminal : « giv n'existe pas… peut-être give » | `studio/desk`, `studio/sim` |
| 10 C | 1 × 10 | Ctrl K, « DonneOr » (un script du jeu) | « Rien pour « DonneOr ». Peut-être : danger, donjon, monter. » | « Ouvrir DonneOr » | `studio/desk` |
| 11 | 5 × 2 | `add JEU armes`, ou l'arme de la fenêtre | quatre socles dans le vide, hors de la carte | des socles près du départ | `kits/armes` |
| 12 C | 5 × 2 | un `.luau` dans `code/server` ; un `.blood` sans entête | `unknown file type for this folder` ; `« namespace » attendu.` | comment l'écrire en Blood, avec les trois lignes du modèle | `studio/forge` |
| 13 C | 1 × 8 | couleur : `rouge` | « Cette valeur n'est pas acceptée. a color is written #RRGGBB, not rouge » | la case devient rouge | `studio/desk` |
| 14 | 2 × 4 | déplacer dix objets au terminal | dix commandes ; `write: move ID DX DY DZ` | `move ID,ID… 3 0 0`, ou `--name Souche` | `studio/ops` |
| 15 | 1 × 8 | `studio change JEU set Sol_Clairiere Color …` | « is not the id of an object », puis `REVISION_NEEDED` : trois commandes pour une couleur | un nom unique suffit ; la révision est prise seule si elle manque et que personne d'autre n'écrit | `studio/ops` |
| 16 | 1 × 8 | Maj et tirer un cadre sur des arbres | 105 objets : sol, ciel et murs compris | ce qui est entier dans le cadre ; « les pareils » d'un bouton | `studio/desk` |
| 17 | 3 × 2 | Mon jeu, « ennemi » dans un simulateur | la liste, sans ennemi ni moyen d'en mettre | « Ajouter » : zone, objet, ennemi, boss, article, œuf | `studio/desk` |
| 18 C | 1 × 6 | case Objets, « arbre » | liste vide, aucun mot | « Aucun objet ne s'appelle arbre », et les noms proches | `studio/desk` |
| 19 | 5 × 1 | un jeu neuf, sans rien toucher, « Quoi faire » | 89 : « tout est acheté après 5 min », « 102 sons sur 102 sans fichier » | un départ aux prix déjà réglés | `studio/desk/exemples/depart` |
| 20 | 5 × 1 | un script juste qui donne 100 d'or | deux parties ratées, `stat Or = 0 (found 100)` | « ce script change l'or : la partie est peut-être à refaire », et la commande | `studio/forge`, `studio/play` |
| 21 | 5 × 1 | `studio add JEU armes` dans un jeu français | « Weapons », « No weapon yet », « New: » | la langue du jeu | `kits/armes`, `studio/forge` |
| 22 | 2,5 × 2 | `build/studio make JEU` | 2 min 34 s, 2 min 44 s et 2 min 35 s pour trois jeux, sans une ligne (d'autres programmes tournaient par moments) ; le README dit une à deux minutes | une étape par ligne | `studio/forge` |
| 23 | 1 × 4 | `vitrine` d'un simulateur | « Ne tombe pas » ; `make` montre d'abord une miniature vide, titre sur les jambes | une promesse du genre ; `make` montre celles de `vitrine` d'abord | `studio/vitrine`, `studio/forge` |
| 24 C | 4 × 1 | `studio play` sur un projet Rojo reçu | `play: add a .play file` | `studio reprise parties JEU --write` | `studio/forge` |
| 25 C | 4 × 1 | `studio desk DOSSIER_ROJO` | « n'est pas un jeu : il n'a pas de fichier studio.game » | `studio import DOSSIER_ROJO games/NOM` | `studio/desk` |
| 26 | 1 × 4 | boucle sans attente, `studio play` | juste, mais 14,8 s : la même boucle jouée dans sept parties | arrêt à la première | `studio/forge` |
| 27 | 4 × 1 | `leaderstat` pour `leaderstats`, `studio check` | « ok » | la ligne, comme `play` | `studio/api`, `studio/lignes` |
| 28 | 3 × 1 | `studio import` du projet de `rojo init` | la place du sol est perdue : il monte de 10 studs | `Position` lue comme une place | `studio/rojo` |
| 29 | 10 × 0,2 | `git clone`, puis `make game-tools` | l'ancienne branche ; 2 min 43 s de silence ; `studio` presque en dernier | la bonne branche ; « 3 sur 45 » ; `studio` d'abord | propriétaire ; `tools`, `Makefile` |
| 30 | 2 × 1 | `studio pret risque JEU` | « demander à l'auteur » la licence des kits du studio | le studio écrit la licence de ses propres kits, ou le propriétaire la choisit | `kits`, `studio/pret` |

Deux défauts plus petits : l'historique de la fenêtre écrit « Changé ·  ×4 » sans nom  ; `--gestes` refuse `key é` sans dire que `key #233` marche, donc ce parcours a essayé « ecran » et « telephone » sans accent.

## 5. Ce qui est corrigé ici

Onze points, chacun avec une épreuve qui échouait avant.

| Points | Maintenant | Épreuve |
| --- | --- | --- |
| 1 | `studio aide` répond, avec ou sans phrase ; `studio` seul dit quoi faire dans ce dossier | `mcp` : `what studio aide gives…`, `studio alone follows the folder…`, qui n'évitent plus la panne |
| 4 | Ctrl A prend toute la case : le texte se colore, la touche suivante le remplace | `desk/newcomer_tests.blood` : `Ctrl A in a box…` |
| 5 | vingt premiers mots mènent à une page ; une phrase aussi ; « lag » ne trouve plus « réglages ». « téléphone », « rame », « lag » ouvrent « Lenteurs au téléphone », la page qu'un autre agent a faite depuis | `the first words that someone tries…` |
| 6 | `Erreur · DonneOr, ligne 7 : attempt to call a nil value`, plié s'il est long | `the Console says the script…` |
| 7 | `check --help` donne ses lignes ; `check` seul dit qu'il manque un mot ; `gaem` : « Peut-être : studio game » | `forge` : `each command gives its own lines…` |
| 10 | « recoltemain » dans Ctrl K ouvre le script | `the first words that someone tries…` |
| 12 | un `.luau` : la commande `studio convert` qui l'écrit en Blood, suivie mot à mot par l'épreuve ; sans entête : les trois lignes | `a script written by hand…` |
| 13 | rouge, bleu, dore… comme dans la fiche ; un mot inconnu donne la liste, en français | `a colour is written by its name` |
| 18, 25 | « Aucun objet ne s'appelle « arbre » » ; un projet Rojo nomme `studio import` | `a list that finds nothing…` |
| 24 | `reprise parties JEU --write` est nommé | `forge` : `a game without a play…` ; la phrase d'un jeu reçu, essayée à la main |

Vu en chemin, rouge avant ce travail et laissé rouge :

- `mcp`, « a command that studio has and the list does not » : plus de vingt commandes (`poids`, `compte`, `arret`, `ligne`…) n'ont pas de ligne dans `commands.blood`, donc `studio aide` ne les propose jamais.
- `desk` : 17 épreuves sur 173, les mêmes au nom près sur la base, essayées à part. Les unes disent qu'Annuler ne rend pas tout (« light and weapons… » est le point 2), les autres que `studio world` refuse la carte que fait `studio new`.
- `forge`, « every kit proves itself » dans RucheDesIles et SlimeArena : la partie du kit `donjon` échoue.
- `mcp`, « each example runs, 0 » : `studio new JEU`, puis `studio world FICHE.world JEU`, l'ordre écrit dans `COMMANDES.md`, est refusé (« maps/Arena.scene est déjà une carte »). L'accueil de la fenêtre, lui, fait bien un monde.
- `docs/epreuve` : `DIX-MINUTES` passe. « chaque lien… » échoue, sur la base aussi. `README`, `DEMARRAGE` et `PHOTO` ont dépassé 300 s pendant que leurs `make` tournaient ensemble : non prouvés ici. Une épreuve arrêtée ainsi laisse ses `studio make` en marche ; il a fallu les arrêter à la main.

`make check` et `make test` en entier n'ont pas été lancés : seulement `forge`, `desk`, trois épreuves de `mcp` et `docs/epreuve`.

## 6. Deuxième passage : sept points de plus, et le parcours rejoué

| Points | Maintenant | Épreuve |
| --- | --- | --- |
| 9 | la fenêtre dit « Monnaie.giv n'existe pas… peut-être Monnaie.give », comme le terminal ; bouton « Écrire Monnaie.give », ou Ctrl . ; Ctrl Z le rend | `desk` : `a name written wrong is said…` |
| 27 | `check` arrête `leaderstat`, `HumanoidRootpart`, `Playergui`… ; un dossier nommé `Leaderstats` et un attribut mal lu sont des pièges | `api` : `awaited_tests.blood` ; aucune alerte nouvelle sur plus de cent jeux et kits du dépôt, ni sur les jeux de `tests/game`, en Blood et en Luau |
| 26 | `while true` sans rien qui attende ni qui sorte : arrêté en 0,8 s au lieu de 14,9 ; une erreur commune est dite une fois, dans `shared` | `sim` : `a loop that nothing leaves…` ; `forge` : `a script more…` |
| 20 | `because` : le script neuf ou changé, les parties qui passent sans lui, ce qu'il y change | `forge` : `a script more…` |
| 16 | le cadre laisse le sol, les murs et les blocs du décor, et dit combien | `desk` : `a frame takes the things…` |
| 17 | « Ajouter au jeu » et « Ajouter dans cette zone » ; « ajouter un ennemi » dans Ctrl K | `desk` : `every line that is offered is taken…`, chaque ligne donnée à la vraie commande dans les six genres |
| 19 | les six départs ont les prix de `balance --write`, avec un premier achat plus tôt pour quatre d'entre eux | `desk` : `a new game of each kind starts with right prices` |

Le même parcours, même machine, mêmes gestes, l'un après l'autre : d'abord les programmes du commit `10082eff`, puis ceux-ci, la base du soir fusionnée. Un seul passage par ligne ; sous 0,3 s d'écart, ne rien conclure.

| Étape | Avant | Après |
| --- | --- | --- |
| `studio` seul | 0 s, 115 lignes en anglais | 0,2 s, quoi faire maintenant, en dix lignes |
| `studio aide "ajouter un boss"` | commande inconnue | 0,02 s, trois commandes |
| `studio check`, `play --help` | commande inconnue, fichier introuvable | l'aide de la commande |
| Prix : Ctrl A, 900 | 600900 | 900 |
| Ctrl K « ajouter une arme » | le catalogue | la page Armes |
| Ajouter un ennemi, fenêtre | impossible | 1 phrase, 2,1 s, jeu refait |
| Ajouter un boss et son arène, fenêtre | impossible | 1 phrase, 2,1 s |
| Ajouter une zone fermée, fenêtre | 4 gestes, même prix que la première | 1 phrase, 1,8 s, prix qui suit |
| Ajouter un œuf et ses pets, fenêtre | 4 gestes, seulement s'il y en a déjà un | 1 phrase, 1,8 s |
| Couleur « rouge » | refusée, à moitié en anglais | 0,7 s |
| Cadre sur la clairière | 243 objets | 85 objets, 158 du décor laissés |
| Chercher « arbre » | liste vide, muette | le dit |
| Ouvrir un script par son nom | le catalogue | 0,4 s |
| Écrire un script en Luau | refus sans remède | la commande qui le traduit |
| `leaderstat`, `check` | « ok » | arrêté, ligne et bon nom, 0,13 s |
| `Monnaie.giv`, fenêtre | « attempt to call a nil value » | le bon nom, et un bouton qui l'écrit |
| Boucle sans attente, `play` | 14,9 s, dite sept fois | 0,8 s, dite une fois |
| Script juste qui fait rater des parties | 0,5 s, sans explication | 1,0 s, avec le script et ce qu'il change |
| Jeu neuf, « Quoi faire » | 89, « tout est acheté après 5 min » | 91, « tout est acheté après 1 h 43 » |
| Créer un jeu, jouer, jouer à deux, annuler trois choses | 1 s environ | pareil |
| Un script neuf depuis la fenêtre | impossible | toujours impossible : tâche `fenetre-ajouter` |
| Installer, copie neuve, dossier personnel vide | 9 min 30 s | 7 min 38 s : le gain vient de la base, pas d'ici. Encore muet 2 à 3 minutes |

Ce qui reste à regarder : le cadre prend aussi ce qui se voit à travers une barrière transparente ; avec les prix de `balance`, un débutant achète sa première hache après 1 min 28 au lieu de 39 s, et ouvre la deuxième zone après 53 min au lieu de 5. C'est l'avis de `balance`, pas celui d'un vrai joueur. La note d'un combat neuf reste vers 75, à cause de murs que le robot croit fermés.

Épreuves après la fusion de la base : `desk` 191 sur 191, `forge` 124 sur 124, `sim` 98 sur 98 avant la fusion, `api_cli` 11 sur 11, les épreuves touchées d'`api` et de `mcp`. `make check` et `make test` en entier n'ont pas été lancés. Les épreuves de durée de `desk` (50 ms par image) échouent parfois quand la machine fait autre chose ; seules, elles passent.

Trouvé en relançant tout : une boucle qui écrit sans cesse remplissait la limite de la Console, et cachait l'erreur qui l'arrête. Corrigé, avec l'épreuve `a script that fails is said with its line…`.

## 7. Troisième passage : la première heure, et six genres de plus

### Les prix

La cible fausse était écrite en tête de `studio/balance/targets.blood` : premier achat à 2 minutes, chaque attente au plus double de la précédente, et rien sur la deuxième zone. Elle dit maintenant : premier achat avant 1 minute, deuxième lieu entre 5 et 12, tout acheté pas avant 1 h 30. Temps de jeu simulés, pas ceux de vrais joueurs.

| Départ | Premier achat, débutant / régulier | Deuxième lieu, débutant / régulier | Tout acheté, régulier |
| --- | --- | --- | --- |
| simulateur | 0:48 / 0:25 | 11:20 / 6:17 (avant : 52:38 / 29:56) | 2 h 19 |
| combat | 0:46 / 0:36 | 7:58 / 7:00 | 1 h 36 (avant : 30 min) |
| tycoon | 0:25 / 0:19 | 6:37 / 6:31, le premier bâtiment | 2 h |
| obby | 0:09 / 0:05 | aucun : les étapes s'ouvrent à pied | 1 h 42 (avant : 5 min) |
| course | 0:30 / 0:26 | 7:37 / 7:24 | 2 h 21 (avant : 1 h 01) |
| tir | 0:09 / 0:05 | aucun : une arène | 2 h 24 (avant : 6 min 36) |

Des prix seuls ne suffisent pas quand il y a deux choses à acheter : `--write` donne alors le bon début, dit que c'est trop peu, et renvoie à `--contenu soiree --write`, qui tient les trois règles. Un débutant de dix minutes par jour n'achète pas tout en trente jours dans le départ combat : il y meurt souvent.

### Le parcours, avant → après

Une action est une phrase dans Ctrl K, un clic ou une valeur tapée. Les temps vont de l'ouverture de la fenêtre à la réponse, sans la main.

| Genre | Geste | Avant | Après |
| --- | --- | --- | --- |
| tir | changer un nombre, n'importe lequel | 19,3 s | 1,4 s ; le match entier se joue après |
| tir | dégâts d'une arme | 5 actions, et savoir écrire `degats` à la main | 1 action |
| tir | ajouter une arme | Ctrl K menait aux épées | 1 action, une sorte qui manque |
| tir | difficulté des adversaires | la ligne à réécrire | 2 actions, trois boutons |
| tycoon | prix d'une machine | 5 actions | 1 action, 2,5 s |
| tycoon | nombre de parcelles | 4 actions, mot à connaître | 1 action, 2,7 s |
| tycoon | ajouter une machine | 1 action | 1 action, 2,8 s |
| obby | longueur d'une étape | 5 actions | 1 action, 1,8 s |
| obby | changer l'épreuve d'une étape | la ligne à réécrire | 3 actions, cinq boutons |
| obby | ajouter une étape | 1 action | 1 action, 1,9 s |
| course | tours d'un circuit | 5 actions | 1 action, 2,2 s |
| course | ajouter un circuit | 1 action | 1 action, 2,7 s |
| gestes | un geste prêt à jouer | 2 actions ; « saluer » et « emote » inconnus | 2 actions, 0,7 s ; les mots sont connus |
| donjon | un donjon dans le jeu | 2 actions, posé sur la carte du jeu | 2 actions, 2 s, posé à côté |
| tous | « Quoi faire » | 13 s | 0,7 à 1,5 s ; la liste se complète ensuite |
| tous | « tout est acheté après… » | un conseil | un bouton, qui ajoute une semaine de contenu |

Les cinq gênes corrigées : l'attente du match entier dans le tir, les règles introuvables dans Ctrl K, les mots de la fiche à connaître par cœur, les armes du tir, le donjon posé sur le jeu. Épreuves : `newcomer_tests`, `seek_line`, `line_more`, `atelier_tests`, `openings_tests`, `offer_tests`, `first_tests`, `judge/real_tests`.

Restent : « recul », « voiture », « chronomètre », « classement » et « tapis roulant » ne mènent nulle part dans Ctrl K ; le donjon posé à côté n'a pas de chemin depuis le départ.

Le combat neuf a maintenant 89 (73 à 75 avant). Dix murs de décor y étaient encore dits fermés à tort. Le robot de la branche `task/balance-stable` (`Run.edge`) n'en dit plus aucun sur le même jeu.
