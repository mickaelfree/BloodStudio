# rojo

D'un projet [Rojo](https://rojo.space) à un fichier Roblox, en Blood. Rojo n'est ni appelé ni nécessaire.

```sh
bash tools/build-tools.sh rojo
build/bloodstudio-rojo examples/JumpLab jeu.rbxl
```

`PROJET` est un `.project.json`, ou le dossier qui en contient un. `SORTIE` finit par `.rbxl`, `.rbxm`, `.rbxlx` ou `.rbxmx`. La réponse est une ligne de JSON :

- code 0 : `{"ok":true,"name":…,"output":…,"place":true,"objects":9,"files":4,"notes":[…]}`. `place` est `false` quand la racine n'est pas un `DataModel` : c'est un modèle. `notes` dit tout ce qui a été laissé de côté.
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
| `.json` `.csv` `.txt` | ModuleScript, LocalizationTable, StringValue |
| `.model.json` `.rbxm` `.rbxmx` | le modèle, avec ses liens |
| `.project.json` | le projet dans le projet, avec ses propres règles |
| `.meta.json` | propriétés, attributs, `id`, et `className` d'un dossier |
| `.toml` `.yml` `.yaml` | refusés : à écrire en `.json` |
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

## Limites

- Rojo met à jour un jeu ouvert et récrit les sources ; ici, le projet est seulement lu.
- Un objet rangé dans une propriété `Content` d'un modèle est refusé.
