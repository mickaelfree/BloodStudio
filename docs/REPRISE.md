# Reprendre le projet dans une nouvelle session

État au 1er janvier 2027. Le propriétaire écrit en français, souvent à la voix : répondre en français simple. « Claude », « Blue » ou « Bloud » veulent souvent dire Blood.

## Ce que veut le propriétaire

Le produit est **le studio**, pas un jeu : une petite IA peu chère doit pouvoir faire de bons jeux Roblox sans coder. Tout en Blood. Les écrans et leur confort (UI/UX) comptent le plus. Ce qui manque le plus : [MANQUES.md](MANQUES.md).

## Démarrer

1. Ouvrir ce dépôt sur `claude/elegant-hopper-lkqaj4` : la version de travail, avec tout ce qui est réuni. `main` et `claude/blood-studio-integration` sont en retard d'elle ; elle y passe avec l'accord du propriétaire.
2. `bash tools/cloud-setup.sh`, puis les commandes de [CLAUDE.md](../CLAUDE.md).
3. `bash tools/integrate.sh` vérifie tout en quatre minutes environ et n'envoie que si tout passe. Avec des noms de tâches, il fusionne d'abord leurs branches.

## À régler sur un nouveau compte Claude

- Connecter GitHub à ce dépôt.
- Hôtes à autoriser pour recevoir un jeu Roblox : `apis.roblox.com`, `fts.rbxcdn.com`, `contentdelivery.roblox.com`. Pour les visites et les votes : `games.roblox.com`. Facultatifs : `setup.rbxcdn.com`, `www.youtube.com`, `i.ytimg.com`.
- Redonner la clé Roblox Open Cloud par le formulaire sécurisé, en-tête `x-api-key`, hôte `apis.roblox.com`. Jamais dans le chat ni dans le dépôt. Ne pas la donner aux agents du swarm. Sur l'ordinateur du propriétaire : page « Compte Roblox » de la fenêtre, ou `studio compte` ([studio/compte](../studio/compte/README.md)).

## Où on en est

Fait et vérifié hors de Roblox : conversion Luau ↔ Blood, un jeu entier depuis une fiche, kits, 8 styles de 11 écrans, `studio ux` et sa correction, attaques, animations, sons, modèles 3D, rendu et bouton Jouer dans la fenêtre. Depuis le 1er janvier : cinq genres, thèmes, cartes en relief, langues, réglages de confort, pixel art et matières, films, équilibre sur trente jours, faux joueur qui triche et joue à deux, serveur MCP, état et historique d’un jeu. En vrai : seule la réception d'un jeu Roblox a été essayée.

Réuni ensuite, sur la version de travail : la page « Compte Roblox » (clé, expériences, envoyer, recevoir, versions, chiffres) ; `studio ligne` (la ligne qui a fait une chose), `studio arret` (s'arrêter dans une partie et regarder) ; `studio script`, qui donne toutes les fautes en une réponse ; régler en jouant ; annuler tout ce qu'un outil écrit ; dialogues, comportements, grilles de tuiles, squelettes, blocs fusionnés en maillages, retouches de modèles ; animateur ; FBX de Blender ; `studio renomme` ; `studio poids` pour les téléphones ; un seul programme de 26 Mo pour 38 outils. Ce qui n'est pas encore branché attend dans des `correctifs/` : chacun a son auteur.

Réuni le soir du 1er janvier : rien ne part sur Roblox sans montrer d'abord ce qui partirait et ce qui serait perdu en ligne (`push`, `push --live`, `rollback`, `share`, `envoi`) ; `studio lien`, un plugin qui tient Roblox Studio et le dossier ensemble ; `studio retour`, ce qui a changé en ligne ; `studio enligne`, des réglages changés sans nouvelle version ; du relief sculpté (`studio terrain`) et des chemins pour les ennemis ; des parties à plusieurs lieux ; un tir complet ; un squelette entier par l'atelier de modèles ; les gestes de Sculta qui manquaient ; les anciennes sauvegardes lues par une nouvelle version du jeu ; tout s'annule, même un fichier fait par un autre outil ; `studio aide "ce que je veux"` et `studio` seul. Un jeu reçu ne peut plus lire ni écrire hors de son dossier.

Réuni dans la nuit du 1er au 2 janvier : un vrai sol lisse, posé, creusé et peint (`studio terrain`) ; des matières faites par des nœuds, en lignes ou à la souris (`studio texture graphe`) ; les vidéos H.264 et HEVC lues sans FFmpeg (`studio media`, `studio clip`) ; `studio make` qui ne refait que ce qui a changé ; un boss, un donjon, un événement ou un autre lieu en une ligne de fiche ; un jeu vérifié tout seul à chaque envoi Git (`studio garde`) ; n'importe quel kit dans n'importe quel jeu, et leurs messages décrits une fois ; une partie revue telle que le joueur la voit ; les portes et les murs compris par les chemins des ennemis ; des prix calculés pareil sur une machine chargée. Un fichier de gestes de la fenêtre (`--note`) ne contient plus les touches tapées : en supprimer les anciens s'ils ont servi pendant qu'on tapait une clé. Une commande qui n'a pas besoin de la clé Roblox se relance sans elle, ou s'arrête.

La mission complète du propriétaire est dans [MISSION.md](MISSION.md) : tout en Blood, sans écran, piloté par une IA. Chaque lot est découpé en tâches dans `swarm/tasks/` ; `build/studio swarm . 100 TACHES,ACTIVES` dit ce qui peut partir. `swarm/done/` contient ce qui est fusionné.

`studio new`, `build`, `check`, `play` et `make` (images, sons et vidéo comprises) ne lancent plus aucun programme extérieur : `studio proof case studio/proof/cases/make-sans-ffmpeg.txt` le montre avec un `PATH` vide. Ce qui n'est pas encore en Blood :

| Aujourd'hui | Sert à | Suite |
| --- | --- | --- |
| VM Luau en C++ (`bloodstudio-luau`) | jouer plus vite, et témoin | `bloodstudio-vm`, en Blood, prend sa place partout quand elle n'est pas construite, sauf dans l'ancienne fenêtre ; `studio desk` la prend toujours en premier |
| curl | recevoir et envoyer un jeu | `STUDIO_HTTPS=build/bloodstudio-https` prend le client en Blood ; ses auteurs le disent jeune et non audité : au propriétaire de choisir |
| git | `studio sync` et `studio share` | `STUDIO_GIT=blood`, ou git absent, prend `bloodstudio-git` ; au propriétaire de choisir le défaut |
| Node (`agents/`) | ancien serveur ; 35 de ses 40 outils sont prouvés en Blood (`studio/mcp/README.md`) | à retirer après `rojo-blood` |
| GTK, pango, cairo et une couche C (`studio/native`) | l'ancienne fenêtre | `studio desk` fait tout ce que celle-ci faisait : [le tableau geste par geste](../studio/desk/README.md#ancienne-et-nouvelle-fenêtre) |
| shell et Python (`tests/`, `tools/`) | construction et témoins | `studio proof` a repris la recette, les kits et les jeux ; le reste suit |

`build/studio proof audit` refait ce relevé en lançant chaque commande. Tant que cette table n'est pas vide, le statut est « migration partielle ».

`vrai-roblox` se fait avec le propriétaire, sa clé et son oui. Jamais par un agent du swarm.

Outils venus d'ailleurs : Sculta (3D) est porté pour ce qui sert à un jeu, le reste vise l'industrie. Rustudio est repris en partie. Bloodshot (vidéo) est déjà en Blood : passer à la dernière version et le brancher. Détail : [UPSTREAM.md](UPSTREAM.md).

Vidéos envoyées par le propriétaire ; il veut le même résultat, ou mieux. YouTube refuse la lecture aux machines : seuls les titres, les vignettes et trois images de chacune ont été vus, et rien n'en est gardé ici.

| Sujet | Ce que les images montrent | Tâche |
| --- | --- | --- |
| [attaques](https://youtu.be/3wlUvGJna6E) | décor éteint et une seule couleur vive, éclats de pierre à facettes, orbe à coque noire déchirée, gros plan avant le coup | `attaques-mieux` |
| [sons](https://youtu.be/bQbF7-7r-ns) | armes, explosion, magie, étape par étape ; un son donné sert d'exemple à imiter | `sons-riches` |
| [invocation](https://youtu.be/H3BVzXLjwPw) | un croquis au crayon devient un écran fini ; cartes, puis révélation en plein écran | `ecrans-beaux` |
| [boutique](https://youtu.be/uFrN-IBMdaI) | la forme du cadre raconte le jeu, une famille d'icônes par jeu | `ecrans-beaux` |
| [animations](https://youtu.be/ELTRgqyuwe4) | un squelette complet d'abord, puis le corps à blocs | `corps-vivant` |
| [cartes](https://youtu.be/XfoDWyIJSjY) | trois plans, une planche d'éléments, l'assemblage ; un repère géant ; une seule palette | `monde-vivant` |
| [modèles](https://youtu.be/Q7XLUqsApeQ) | formes trapues, larges biseaux, un seul accent ; mesurer le dessin avant de modeler | `catalogue-libre` |
| [personnages](https://youtu.be/DEuUyQ3rCmY) | vêtements modelés un par un, cheveux en grosses mèches, armure | `heros` |
| [un mouvement, tous les corps](https://youtu.be/Q3OczJ2nV-A) | le même geste sur trois corps ; un contrôleur relit chaque pose (pieds dans le sol, geste sans élan) | `corps-vivant` |
| [arène aquarelle](https://youtu.be/uwIY2SN4zoI) | cour à arcades, matières peintes, sable rosé et bleu-vert, explosion dessinée, jeu de tir | `monde-vivant`, `matieres-riches`, `kit-tir` |
| [famille de modèles](https://youtu.be/BexQk5nifms) | une scène dessinée fixe la palette, chaque modèle en sort ; le visage est une image qui cligne | `heros` |
| [armes en série](https://youtu.be/FA_d0M3-Onw) | des images de face deviennent des centaines d'armes 3D rangées par familles | `armurerie` |
| [poses triées](https://youtu.be/k4PxHIhvAz8) | gauche et droite en deux couleurs, la moitié des poses barrées (copies, mauvais bras), pas de coude sur six blocs : l'épaule se décale | `corps-vivant` |
| [guide complet](https://youtu.be/1ooI4ouMFbs) | des étapes de l'idée à la publication, règles ouvertes au bon moment, publier sans risque, niveaux graphiques | `jeu-pret`, `docs-justes`, `memoire-jeu` |
| [effets reportés](https://youtu.be/PCqbjtha_6o) | un effet de grand moteur refait dans Roblox, comparé côte à côte, couche par couche | `effets-importes`, `attaques-mieux` |
| [effets spéciaux](https://youtu.be/8SPHFJUQk1s) | rayon à cœur mince et filaments, explosion en couches (sol fendu, tige, champignon de suie), tornade de rubans | `attaques-mieux`, `effets-importes` |
| [notes reliées](https://youtu.be/Uf1xrMPnOZ0) | la mémoire du projet, avec une expérience qui compare | `memoire-jeu` |

La liste de 36 vidéos reçue le 1er janvier est jugée à part : ce qui manque, classé et rejoué, dans [MANQUES.md](MANQUES.md) ; la recherche suivante dans [PROMPT-RECHERCHE.md](PROMPT-RECHERCHE.md).

Défauts connus :

- L'archive à copier se fait par `studio pack make` ([INSTALLER.md](INSTALLER.md)) ; `tools/package_linux.py` reste pour la fenêtre.
- Un jeu reçu en XML est rendu en XML. Avec des ajouts Blood (`code/`, `maps/`…), il n'est rendu qu'en RBXL. Ce qui est encore refusé : [COMPATIBILITE.md](COMPATIBILITE.md).
- Relecture du 1er janvier : soixante défauts confirmés dans les kits, la fiche, le robot et la note, et les outils. Corrigés, chacun avec son essai ; ce qui reste est écrit dans les « Limites » de chaque README.
- Le robot, mesuré le 1er janvier sur des jeux qu'il n'a jamais vus, après `robot-curieux` : les deux examens (`tests/pieges`, `tests/pieges-deux`) donnent 11 défauts trouvés sur 35 (9 avant) et 11 jeux sains sur 50 accusés à tort (12 avant) ; quatre lots écrits par d'autres agents, 9 sur 40 (8 avant) et 15 sur 64 (31 avant). Il connaît ses exemples, pas le métier : un rapport vide ne veut pas dire un jeu sain. Ajouter des règles une par une rapporte peu ; la suite est que le jeu écrive ses promesses (`promesses`). Qui corrige ne lit pas les réponses. Détail : `studio/robot/README.md`.
- Essai des petits modèles, 1er janvier : sept jeux à 90 ou 91 sur 100, moins de 10 000 tokens chacun, aucun code. Une idée imprévue garde pourtant la mine et ses rochers sous d'autres noms, et la note ne le voit pas (`swarm/essais/README.md`, tâche `idee-comprise`).
- `studio proof h0` fait des liens durs des programmes de `build/` : ne pas lancer `node --test` en même temps, l'atelier photo refuse un fichier à plusieurs liens.
- La fusion automatique attend le déblocage de la facturation GitHub.

## Limites à respecter

- Ne rien publier ni envoyer sur Roblox sans un oui clair du propriétaire ; d'abord un jeu de test vide.
- Ne pas écrire dans `main` ni ouvrir de pull request sans son accord.
- Ce dépôt est public : aucun jeu reçu de Roblox, aucune clé, aucune donnée personnelle.
- Autant d'agents que de tâches qui peuvent avancer en parallèle (`swarm/README.md`).
