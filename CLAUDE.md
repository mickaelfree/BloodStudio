# Blood Studio

Outils en Blood pour créer des jeux Roblox. Architecture : `docs/ARCHITECTURE.md`. Travail à plusieurs : `swarm/README.md`. Nouvelle session : lire `docs/REPRISE.md` et travailler depuis `claude/blood-studio-integration`.

## Préparer la machine

```sh
bash tools/cloud-setup.sh      # une fois : paquets, Blood, Rojo, Lune
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
make game-tools
```

## Aller vite sur un jeu

- Nouveau jeu : `build/studio game` montre la fiche, un texte de 40 lignes ; `build/studio game FICHE games/NOM` en fait le jeu entier, joué. Pour le changer : modifier `games/NOM/studio.fiche`, puis `build/studio game games/NOM`. Genres : `simulateur`, `combat`, `tycoon`, `obby`, `course` ; exemples dans `tests/game/*.fiche`.
- Ce qu'on change à la main dans une carte (objet déplacé, retiré, ajouté, repeint) tient quand la fiche ou le style change ; `build/studio retouches games/NOM` le liste, dit ce qui attend et pourquoi, `rend N` le rend au studio. Une vraie ville depuis la fiche : une ligne `carte ville`. Voir `studio/retouches/README.md`.
- Changer tout le style d'un jeu : `build/studio theme games/NOM pirate` (sans mot : la liste). La carte seule : `build/studio map games/NOM`.
- Hésiter entre plusieurs jeux : `build/studio ways FICHE DOSSIER` en fait trois, côte à côte. Prendre une seule pièce : `build/studio ways take JEU`, puis `take JEU PIÈCE AUTRE_JEU`.
- Un autre jeu sur la même progression : `build/studio variant` montre la fiche ; `build/studio variant games/NOM FICHE games/NOUVEAU`. Une seule pièce : `build/studio variant prendre games/NOM PIECE games/AUTRE`.
- Beaucoup de jeux d'un coup : `build/studio plan IDEE DOSSIER` coupe une page d'idées en fiches et en tâches, sans rien lancer ; `build/studio plan usine DOSSIER FICHE…` les fabrique et reprend après une coupure.
- Une carte avec du relief : `build/studio world` montre la fiche ; `build/studio world FICHE.world games/NOM` l'écrit, prouvée à pied. Pour la changer : `games/NOM/monde.world`, puis `build/studio world games/NOM`.
- Fermer un lieu : `barriere Mine` et `joueur saut 14 course 30` dans la fiche ; la réponse dit qui passe porte fermée. Le jeu doit ouvrir les blocs `Porte_Mine`. Formes : `ile archipel plaine vallee volantes canyon ville foret grotte banquise cour`. Choisir avant de faire : `build/studio world FICHE.world --plans plans.rbxl` montre trois plans de la même idée.
- Savoir et changer sans lire les fichiers : `build/studio state games/NOM`, `query`, puis `change … --at REVISION --write`, `undo`, `redo`.
- Avant de lire un jeu : `build/studio context JEU MOT…` (ou `--who NOM`, `--map`). Lire ensuite seulement les lignes données. `~` marque un lien à vérifier.
- Avant de fabriquer un modèle, un son, un écran, une animation, une matière, un dessin en pixels, un thème ou une carte : `build/studio find MOT…`, puis `--add JEU`. `--libre` ne montre que ce qui a une licence écrite ; `--licences JEU` dit ce que le jeu a pris sans licence.
- Pour une matière (sol, mur, tissu…) : `build/studio texture --list`, puis `build/studio texture NOM DOSSIER`. Pour du pixel art : `build/studio pixel recettes`. Un sol sans répétition visible : `build/studio texture --sol DOSSIER NOM…`. Une famille peinte : `aquarelle-*`, vue dans une pièce par `--piece DOSSIER aquarelle`.
- Habiller des personnages : `build/studio perso kits/heros` liste tenues et créatures, `perso kits/heros NOM` les dessine, `perso dessin IMAGE` propose une fiche ; voir `studio/perso/README.md`. Un grand effet reporté dans Roblox : `studio/effets/README.md`.
- Un geste : deux lignes (`geste saluer`, `nom bonjour`) dans une fiche, puis `build/studio anim games/NOM --neuf FICHE`. `build/studio anim coach …/NOM.anim` relit chaque pose et dit quoi changer.
- Avant d'écrire une fonction courante : `build/studio add JEU` donne les morceaux prêts (sauvegarde, monnaie, boutique, pets, cadeau du jour, achats). Changer seulement leurs réglages.
- Un kit a été corrigé depuis : `build/studio add JEU --update` montre, `--write` écrit ; les réglages changés restent. Jeu fait par une fiche : `build/studio game JEU`.
- Ajouter un outil au studio sans le toucher : `build/studio plugin add JEU vegetation --write`, puis `plugin run JEU vegetation 'zone=X Z L P' modeles=NOM`. En écrire un : `docs/PLUGINS.md`.
- Voir, changer et jouer un jeu à la main, seul ou à deux (F7), avec ses scripts : `build/studio desk games/NOM`, ou `build/studio desk PLACE.rbxl`. Sans écran : `build/bloodstudio-desk games/NOM --gestes GESTES.txt --image fenetre.png`, voir `studio/desk/README.md`.
- Plusieurs agents sur un jeu : `build/studio context JEU --zones N`, une zone chacun. Chacun écrit avec `--by NOM` : deux changements qui ne touchent pas la même chose passent à la même révision, et `undo --by NOM` ne rend que le sien.
- Où en est un jeu, et quoi faire maintenant : `build/studio pret games/NOM`. Avant de publier : `build/studio pret risque games/NOM`.
- Un projet Rojo devient un jeu, sans Rojo : `build/studio import DOSSIER_ROJO games/NOM`.
- Une bande-annonce : `build/studio film games/NOM --modele combat` (ou `simulateur`, `course`) écrit le plan avec les moments les plus vifs, puis `build/studio film games/NOM Bande --rapide` ; `--vertical` pour le téléphone.
- Piloter le studio depuis une autre IA : `build/studio mcp --root .`, pour les clients MCP de 2025 et de 2026 ; `--groups juger,images` ne charge que ces outils, voir `studio/mcp/README.md`. Une partie en une image, douze moments : `build/studio mcp planche games/NOM PARTIE`.

## Vérifier

- `build/studio play games/NOM` : joue les parties de `play/` sans Roblox, en quelques millisecondes. Après chaque changement d'un jeu.
- `build/studio robot games/NOM` : un faux joueur essaie tout le jeu, puis triche, et dit les défauts. Trouve ce qu'une partie écrite ne voit pas. `--preuves DOSSIER` donne la partie la plus courte qui le montre. Il finit courses et obbys, combat les ennemis ; `trop_cher` dit ce qu'on n'achète pas sans argent offert. Il lit aussi ce que le jeu promet, et joue à deux. Sur un jeu neuf il manque encore deux défauts sur trois : un rapport vide ne prouve rien.
- `build/studio fautes games/NOM` : plante 120 fautes, une par copie, et dit lesquelles les parties voient, avec la partie à écrire quand il en trouve une. `--sans-parties` compte en 16 s.
- `build/studio replay games/NOM PARTIE` : revoir une partie. `--at 12.5` l'état et l'image, `--who Mia`, `--object Rock3` leur histoire et ce qui l'a changée, `--change FICHIER:CLÉ=VALEUR` ou `--with DOSSIER` ce qui diffère entre deux versions, `--reduce` la plus courte partie qui échoue pareil.
- `build/studio note games/NOM` : une note sur 100 et chaque point perdu ; `next` donne la prochaine action, `fix --write` corrige ce qui est sûr. Il voit aussi les fautes que Roblox ne dit pas (`Color3.new(200, …)`, `wait`, noms déconseillés). `--visite` raconte ce qu'un nouveau joueur a vu. Barème 2 : deux barèmes ne se comparent pas, l'ancienne note est dans `anciens`.
- `build/studio api check games/NOM` : les noms que Roblox ne connaît pas, les valeurs du mauvais type, les appels faits du mauvais côté (serveur ou joueur), avec la ligne et ce qu'il faut écrire, sans jouer ; `studio check` le fait aussi. `api show Part.Size` donne la signature, un exemple et le piège.
- `build/studio balance games/NOM` : trente jours pour trois joueurs, ce qui ne va pas et des prix ; `--write` les écrit dans la fiche, `--compare` rejoue la visite dans le vrai jeu. Cinq genres et variantes ; `--minutes N` compare plus longtemps. Une variante garde les prix du premier jeu : `--write` y est refusé.
- `build/studio plan verifie games/NOM --plan DOSSIER` : la tâche est-elle finie, et est-ce le jeu demandé ? `fidele` dit les mots de l'idée gardés et perdus, `apport` ce que l'agent a changé. `build/studio plan mots IDEE FICHE` : les mots seuls, sans faire le jeu.
- `build/studio play games/NOM --count` : quelle fonction coûte, en instructions, le même nombre à chaque fois.
- `build/studio stats --all games` : où les joueurs s'arrêtent, jeu par jeu, et quoi essayer ; `--try games/NOM achat` l'essaie sur une copie.
- `build/studio proof --all` : les épreuves qui lancent les vrais programmes ; `proof faults` remet chaque faute, `proof h0` sans réseau ni écran, `proof audit` dit ce qui n'est pas en Blood.
- `build/studio make games/NOM` : jeu, images, sons, vidéos, métriques et page `build/NOM.html`.
- `make smoke` : jeux complets, de Blood à la place relue. À lancer souvent.
- `make smoke-editor` : un jeu ouvert dans la fenêtre reçoit et publie des changements.
- `make check` : types, lint et tests Blood.
- `make test` : tout, y compris les tests Python. Avant de rendre une tâche.
- `node --test tests/*.test.mjs` après un changement dans `agents/`.

## Règles

- Le nouveau code est en Blood 0.0.29. Tests compris : une épreuve qui lance les vrais programmes est un test Blood avec le paquet `proof`. Seule exception : le Luau généré. L'ancien code C, Python, JavaScript et shell reste en place tant que son remplaçant n'est pas prouvé (`docs/MISSION.md`, `docs/REPRISE.md`).
- Ne modifier que les `paths` de sa tâche. S'il faut plus, le dire au chef.
- Même source, même résultat, octet pour octet. Pas de date ni de hasard dans une sortie.
- Un jeu est du texte dans `games/NOM`. Ne pas versionner `build/`.
- Le Luau généré ne se modifie pas à la main.
- Ne jamais publier sur Roblox, ni écrire une clé dans le dépôt.
- Un test ignoré n'est pas un test réussi : le signaler.
- `blood guide` et `blood guide std` décrivent le langage. Blood est récent : vérifier plutôt que deviner.
