# Ce qui manque le plus, par gain de temps

Le 1er janvier 2027. Le rang est un jugement, pas une mesure : il suppose un jeu complet fait par une ou deux personnes et une IA, puis mis en ligne. La colonne « Vu » dit ce qui a été compté ou joué ici. Sources, révisions et licences : `candidats.blood`, et `projets.blood` pour Rojo.

## Encore à ouvrir

| Manque | D'après | Vu chez nous | Dossiers | Tâche |
| --- | --- | --- | --- | --- |
| **Un changement arrive dans Roblox Studio déjà ouvert** | Rojo (`rojo serve`) | rien dans le code ne sert un jeu : il faut refaire la place et la rouvrir | `studio/lien/` | `taches/lien-studio.task`, à placer entre 1 et 2 |

Et deux défauts dont la correction est prête (`correctifs/attente-et-find.patch`) : l'attente finale d'une partie (`studio/sim/sim.blood`) et `table.find` au dernier entier (`studio/vm/lib_table.blood`).

## Ouvertes aujourd'hui depuis cette liste

| | Manque | D'après | Vu chez nous | Dossiers | Tâche |
| --- | --- | --- | --- | --- | --- |
| 1 | **Dire une règle au lieu d'un script** : « quand un joueur touche Lave, dégâts 20 » | GDevelop, Blockly | `studio regles` : « unknown command » ; la fiche couvre ses genres, tout le reste demande un script | `studio/regles/` | `regles` |
| 2 | **Images, sons, passes et produits envoyés, leurs numéros rangés seuls** | Asphalt, Mantle | `studio/cloud` n'envoie que la place ; `sons` et `musique` sont muets tant que leurs numéros sont vides | `studio/envoi/` | `envoi` |
| 3 | **Une console dans le jeu** : argent, zone, heure, boss, sans rejouer vingt minutes | Cmdr, Iris, Tweakpane | aucun kit ; `direct` annonce et écarte, c'est tout | `kits/console/` `kits/tests/console/` | `console` |
| 4 | **Des dialogues écrits comme une pièce de théâtre**, avec choix, conditions et impasses trouvées | Yarn Spinner, ink, Dialogue Manager | aucun kit, le mot n'est nulle part dans `kits/` | `studio/dialogue/` `kits/dialogue/` `kits/tests/dialogue/` | `dialogues` |
| 5 | **Le comportement d'un personnage en dix lignes**, et pourquoi il ne bouge pas | LimboAI, Beehave | le serveur d'`ennemis` a 909 lignes, celui de `boss` 602, celui de `clients` 616 : trois façons différentes | `studio/comportement/` `kits/comportement/` `kits/tests/comportement/` | `comportements` |
| 6 | **Les messages décrits une fois**, contrôlés et serrés tout seuls | Zap, Blink | 34 fichiers des kits reçoivent des messages, avec 243 contrôles de type écrits à la main côté serveur ; aucun `buffer` | `studio/messages/` | `messages` |
| 7 | **Changer un prix en ligne sans republier**, et essayer deux valeurs | GrowthBook ; `ConfigService` de Roblox | joué : « the service "ConfigService" is not in the simulator » | `studio/enligne/` `kits/enligne/` `kits/tests/enligne/` | `reglages-en-ligne` |
| 8 | **Une caméra qu'on décrit** : suivre, cadrer deux joueurs, rail, zone | Phantom Camera | 16 fichiers de kits écrivent dans la caméra, aucun ne la partage | `kits/camera/` `kits/tests/camera/` | `camera` |
| 9 | **Un jeu en plusieurs lieux** : salon, partie réservée, retour avec son groupe | Nevermore, `TeleportService` | joué : `ReserveServer` et `TeleportOptions` absents du simulateur ; aucun kit | `kits/lieux/` `kits/tests/lieux/` | `lieux` |
| 10 | **Un jeu vérifié à chaque envoi Git** | place-ci-cd-demo, Mantle | rien n'écrit le fichier d'un dépôt de jeu | `studio/garde/` | `verifie-seul` |

Un point à savoir : 2 et 7 se font et se prouvent contre un faux Roblox, comme `tests/cloud`. La clé du propriétaire ne sert qu'au tout premier vrai envoi, qui reste à `vrai-roblox`.

## Déjà dans `swarm/tasks/`, dans l'ordre où je les finirais

| | Gain | Tâche | D'après |
| --- | --- | --- | --- |
| 1 | la réponse en moins d'une seconde, à chaque enregistrement | `boucle-eclair` | watchexec |
| 2 | compléter, aller voir, renommer | `aide-code` | luau-lsp, blud |
| 3 | s'arrêter et remonter à la cause | `atelier-debug` | Tracy, Rerun |
| 4 | une pièce posée cent fois, changée une fois | `pieces-vivantes` | Godot |
| 5 | changer un grand jeu sans casser | `changer-tout` | difftastic |
| 6 | trouver la commande, comprendre l'erreur | `aide-unique`, `erreurs-claires` | |
| 7 | un jeu déjà commencé marche ici | `reprise-jeu` | Rojo, darklua |
| 8 | dessiner écrans, mondes, effets, gestes, modèles | `editeur-*` | Penpot, TrenchBroom, Effekseer, Theatre.js, Blockbench |
| 9 | ce qui sort de Blender entre ici | `fbx-blender` | cgltf, ozz-animation |
| 10 | villes et donjons au carreau | `tuiles` | LDtk, Tiled, WaveFunctionCollapse |
| 11 | recevoir un kit d'un autre dépôt | `kit-createur` | Wally, pesde |
| 12 | dix agents sans se gêner | `agents-ensemble` | jj, Yjs |
| 13 | animations enchaînées, chemins calculés | `graphe-anim`, `chemins`, `ennemis-chemin` | ozz-animation, Recast |
