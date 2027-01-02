# rojo

D'un projet [Rojo](https://rojo.space) à un fichier Roblox, en Blood. Rojo n'est ni appelé ni nécessaire.

```sh
bash tools/build-tools.sh rojo
build/bloodstudio-rojo examples/JumpLab jeu.rbxl
```

`PROJET` est un `.project.json`, ou le dossier qui en contient un. `SORTIE` finit par `.rbxl`, `.rbxm`, `.rbxlx` ou `.rbxmx`. La réponse est une ligne de JSON :

- code 0 : `{"ok":true,"name":…,"output":…,"place":true,"objects":9,"files":4,"notes":[…]}`. `place` est `false` quand la racine n'est pas un `DataModel` : c'est un modèle. `notes` dit tout ce qui a été laissé de côté.
- `--prendre`, que `studio import` ajoute : un projet tel qu'il sort de Git. Ce qui manque ou ne se lit pas est laissé de côté et dit dans `lacks` (`manque` dans la réponse de `studio import`), avec la commande à lancer quand le projet la donne : `wally install`, `git submodule update --init`, `git lfs pull`. Un dossier absent devient un dossier vide : Git ne garde pas les dossiers vides. Sans ce mot, rien ne change : un fichier absent arrête tout, comme Rojo.
- code 2 : `{"ok":false,"error":…,"file":…,"line":…}`. Rien n'est écrit. `line` vaut 0 quand tout le fichier est en cause.

## Ce qui est lu

| Dans le projet | |
| --- | --- |
| `name` `tree` `globIgnorePaths` `syncRules` `emitLegacyScripts` | comme Rojo 7.7 ; commentaires et dernière virgule acceptés |
| `$className` `$path` (et `{"optional": …}`) `$properties` `$attributes` `$id` | valeurs simples ou avec leur type ; service reconnu à son nom |
| `servePort` `placeId` `syncbackRules`… | acceptés, sans effet sur le fichier |
| `$ignoreUnknownInstances` | vérifié, sans effet : il ne sert qu'à la synchronisation en direct |

| Fichier | Objet |
| --- | --- |
| `.server`, `.client`, `.plugin` ou rien, puis `.luau` ou `.lua` | script ; `init.*` prend la place de son dossier |
| `.json` `.toml` `.csv` `.txt` | ModuleScript, ModuleScript, LocalizationTable, StringValue |
| `.model.json` `.rbxm` `.rbxmx` | le modèle, avec ses liens |
| `.project.json` | le projet dans le projet, avec ses propres règles |
| `.meta.json` | propriétés, attributs, `id`, et `className` d'un dossier |
| `.yml` `.yaml` | refusés : à écrire en `.json` ; avec `--prendre`, laissés de côté et dits |
| autre (`.md`…) | aucun objet, une note |

Les liens entre objets s'écrivent comme dans Rojo : `$id` sur la cible, attribut `Rojo_Target_Part0` sur l'autre.

## Ce qui est refusé, avec son fichier

Un mot inconnu, une propriété ou une valeur inconnue, un type qui n'est pas celui de la propriété, un nom écrit deux fois, un chemin hors du projet, un lien du disque, un projet qui se contient, un modèle à plusieurs racines.

## Différences avec Rojo, voulues

- Une propriété qu'aucun fichier Roblox ne garde (`Position`, `Enabled` d'un script) est laissée de côté par les deux ; ici, une note le dit.
- Un modèle sort avec son objet racine, même en `.rbxl`. Rojo n'écrit alors que ses enfants.
- Un objet qui ne dit rien d'une propriété reçoit la valeur habituelle de Roblox ; Rojo écrit parfois zéro.
- `Health` d'un `Humanoid` est écrit ; Rojo l'oublie.
- Les noms que Roblox a ajoutés depuis la table de Rojo sont connus (`references/api.txt`).

## Preuves

`cd studio && blood test rojo`. Les projets sont vérifiés sans Rojo ; s'il est dans `build/tools`, il est aussi interrogé, et chaque objet, chaque propriété et l'ordre doivent être les mêmes. S'il manque, l'épreuve écrit `IGNORÉ`. Pour comparer d'autres projets, un par dossier :

```sh
BLOODSTUDIO_ROJO_CASES=DOSSIER blood test rojo -k hand
```

## Prendre en main un jeu fait par quelqu'un d'autre : `studio reprise`

```sh
build/bloodstudio-rojo reprise JEU                       # une page ; --json pour un programme
build/bloodstudio-rojo reprise parties JEU --write       # trois premières parties ; --secondes N, 60 sinon
build/bloodstudio-rojo reprise rendre JEU PROJET --write # les scripts changés, dans les sources Rojo
```

`studio reprise …` fait la même chose une fois `a-brancher.patch` appliqué. `JEU` est un jeu importé ; pour la page seule, aussi un `.rbxl`, `.rbxlx`, `.rbxm`, `.rbxmx` ou un projet Rojo.

**La page** dit ce que le jeu contient, ce qui démarre tout seul, ce que fait un joueur et quelle ligne répond, les messages entre joueur et serveur, la sauvegarde, puis les dix plus gros risques, chacun avec sa ligne et quoi faire. Elle lit l'arbre de chaque script, sans le jouer. Un nom est suivi dans un script (`local shop = game.ReplicatedStorage.Shop`), une fonction jusque dans un module ; ce qui n'est pas sûr n'accuse personne. Une page sans risque ne prouve pas un jeu sain : `studio robot` le joue.

**Les parties** viennent d'essais, sur une copie : chaque objet touché, cliqué, chaque bouton et chaque touche que les scripts écoutent est essayé dans le simulateur ; l'action qui donne le plus est gardée, cinq fois de suite. Si aucune ne montre rien seule (trois portes, puis l'arrivée), toutes les autres passent d'abord, puis ce qui ne sert pas est enlevé. Une valeur attendue a été vue avec deux tirages différents. Une partie dit ce que le jeu fait aujourd'hui, pas ce qu'il devrait faire. `faults` donne les erreurs de scripts rencontrées. Un fichier `play/` déjà là n'est jamais remplacé.

**Le temps.** Une seule partie essaie toutes les actions à la suite, puis les trois meilleures sont jouées à part ; rien n'est joué deux fois. L'avancement se lit pendant le travail, et avec `--write` chaque partie est écrite dès qu'elle est prête. Quand le temps est fini, `cut` est vrai et `next` donne la commande pour aller plus loin : ce qui est trouvé dépend alors de la vitesse de l'ordinateur. `load_seconds` dit combien dure une partie de ce jeu, `actions` ce qui a été essayé, `left` ce qui ne l'a pas été.

L'arrivée est jouée la première, avec le moins possible : elle est écrite même quand une seule partie prend tout le temps. Un jeu lourd est regardé après une seconde, pas dix. `studio play` s'arrête à trente secondes de calcul : un jeu qui les dépasse dès l'arrivée n'a pas de partie, et `why` le dit.

**Une partie proposée passe.** Elle est jouée deux fois, la deuxième un autre jour : une heure, une date ou un compte à rebours ne restent pas. Une partie qui rate n'est pas écrite. Sans argent, texte ni valeur, elle vérifie que le joueur est là. Plusieurs espaces de suite à l'écran comptent pour un seul.

**Les erreurs du jeu.** Les parties disent le jeu tel qu'il est. Les erreurs qu'il avait déjà vont dans `play/erreurs.txt` : `studio play` passe avec celles-là (`known`), rate avec toute autre, et dit dans `gone` celles que personne ne voit plus. Un jeu qui a trop d'erreurs pour les écrire toutes (« and N more errors ») rate toujours. `studio note` les compte toujours. Le numéro de ligne n'est pas comparé.

**Le retour** compare trois textes : celui de l'import, celui du jeu, celui du projet aujourd'hui. Seules les lignes changées sont écrites, avec les fins de ligne du fichier ; le reste garde ses octets. Un script neuf va dans le dossier de ses voisins. Un script changé des deux côtés arrête tout (code 2, rien n'est écrit). `left` dit ce qui ne revient pas : un objet changé par `changes/`, un module fait d'un `.json`, un script supprimé, les ajouts en Blood.

| Fichier | Rôle |
| --- | --- |
| `known.blood` | lire un jeu, un fichier Roblox ou un projet : ses objets et l'arbre de chaque script |
| `sense.blood` | ce que les scripts écoutent, envoient, sauvent ; quel objet un nom désigne |
| `risks.blood`, `sheet.blood` | les risques ; la page |
| `firsts.blood` | les parties essayées |
| `back.blood` | le retour dans les sources Rojo |

Limites des trois : un combat ou un saut n'est pas trouvé (le joueur ne s'approche pas d'un ennemi) ; un objet fabriqué par un script n'est pas touché ; un nom donné par un calcul n'est pas suivi.

`a-brancher.patch` : ce qui manque hors de ce dossier. Il s'applique à la racine du dépôt avec `git apply` et se supprime ensuite.

## Limites

- Rojo met à jour un jeu ouvert et récrit les sources ; ici, seuls les scripts reviennent, par `reprise rendre`.
- Un objet rangé dans une propriété `Content` d'un modèle est refusé.
