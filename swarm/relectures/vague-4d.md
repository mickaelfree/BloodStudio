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
