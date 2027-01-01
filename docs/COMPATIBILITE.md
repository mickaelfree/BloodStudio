<!-- Fait par `build/studio compat . --write`. Ne pas modifier à la main. -->
# Ce que le studio sait lire, changer, jouer et réécrire

Cible de chaque statut : Linux sans écran, hors de Roblox. Un statut vient de tests Blood qui ont tourné, jamais d’une lecture du code. Une ligne de test « gap » passe tant que le défaut est là.

| Format | Lire | Changer | Jouer | Réécrire | Valider chez Roblox |
| --- | --- | --- | --- | --- | --- |
| Forge | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Bloquée par prérequis |
| Rojo | Partielle | Partielle | Vérifiée | Partielle | Bloquée par prérequis |
| RBXL | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Bloquée par prérequis |
| RBXLX | Partielle | Vérifiée | Vérifiée | Vérifiée | Non testée |
| RBXM | Vérifiée | Partielle | Échec reproduit | Vérifiée | Non testée |
| RBXMX | Partielle | Partielle | Échec reproduit | Vérifiée | Non testée |

Statuts de `docs/MISSION.md`, section 7. **Partielle** : des cas passent, d’autres échouent ; les deux sont nommés plus bas. **Bloquée par prérequis** : tout est prêt jusqu’à l’envoi, rien n’a été essayé chez Roblox.

## Preuves

### Forge

- **Lire** : Vérifiée. Les fichiers texte d’un jeu neuf, composés en un seul jeu.
  - passe : `forge.a game becomes one place with every file in its service`
  - passe : `forge.all source errors are reported together`
  - passe : `forge.an invalid addition is still refused on an existing game`
- **Changer** : Vérifiée. Un bloc passe de X = 6 à X = 9 ; rien d’autre ne change.
  - passe : `compat.the ore is read back at X = 6 then X = 9 and nothing else moves`
  - passe : `compat.a built game says X = 6 then X = 9 in its two files on the disk`
- **Jouer** : Vérifiée. La même partie deux fois, puis une somme fausse refusée.
  - passe : `proof.a game is made, built twice, played twice, broken and repaired without a window`
- **Réécrire** : Vérifiée. Deux constructions identiques ; le RBXLX et le RBXL disent la même chose.
  - passe : `proof.a game is made, built twice, played twice, broken and repaired without a window`
  - passe : `compat.a built game says X = 6 then X = 9 in its two files on the disk`
- **Valider chez Roblox** : Bloquée par prérequis. Le jeu est prêt et rien ne part sans clé.
  - manque : la clé et l’accord du propriétaire manquent (tâche `vrai-roblox`) ; prochaine commande : `build/studio push JEU`, un brouillon
  - passe : `compat.without a key a game is ready and nothing leaves for Roblox`

### Rojo

- **Lire** : Partielle. Par le RBXL que Rojo construit, pas par ses sources.
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
  - passe : `compat.the XML and the binary place of Rojo say the same thing`
  - écart « rojo-sources » : Les sources d’un projet Rojo ne sont ni lues ni récrites par `studio`
- **Changer** : Partielle. Un script changé dans les sources ne change que lui dans le jeu construit ; `studio` ne change pas ces sources.
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
  - écart « rojo-sources » : Les sources d’un projet Rojo ne sont ni lues ni récrites par `studio`
- **Jouer** : Vérifiée. Après `studio import` du RBXL.
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
- **Réécrire** : Partielle. Le RBXL garde ses octets ; rien ne revient dans les sources Rojo.
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
  - écart « rojo-sources » : Les sources d’un projet Rojo ne sont ni lues ni récrites par `studio`
- **Valider chez Roblox** : Bloquée par prérequis. Même chemin que le RBXL.
  - manque : la clé et l’accord du propriétaire manquent (tâche `vrai-roblox`) ; prochaine commande : `build/studio push JEU`, un brouillon
  - passe : `compat.without a key a game is ready and nothing leaves for Roblox`

### RBXL

- **Lire** : Vérifiée. Places et modèles binaires de Roblox Studio, et fichiers abîmés refusés.
  - passe : `compat.the 60 public binary files of Roblox Studio keep their bytes`
  - passe : `rbxl.every damaged byte is refused or read without a crash`
- **Changer** : Vérifiée. Une valeur : une ligne du contenu, un bloc du fichier.
  - passe : `compat.an rbxl place keeps its bytes, changes by one value and plays`
  - passe : `compat.a value the file did not have says the usual value for its class`
  - passe : `rbxl.a type from the future stops only what would break it`
  - passe : `project.edits change the other instances in file order`
- **Jouer** : Vérifiée. Le jeu importé joue, et une somme fausse est refusée.
  - passe : `compat.an rbxl place keeps its bytes, changes by one value and plays`
- **Réécrire** : Vérifiée. Mêmes octets sans changement, inconnu gardé.
  - passe : `compat.an rbxl place keeps its bytes, changes by one value and plays`
  - passe : `compat.unknown properties and blocks stay when something else changes`
  - passe : `project.no change gives the same bytes`
  - passe : `rbxl.an unedited place keeps its bytes`
- **Valider chez Roblox** : Bloquée par prérequis. Le jeu importé est prêt et rien ne part sans clé.
  - manque : la clé et l’accord du propriétaire manquent (tâche `vrai-roblox`) ; prochaine commande : `build/studio push JEU`, un brouillon
  - passe : `compat.without a key a game is ready and nothing leaves for Roblox`

### RBXLX

- **Lire** : Partielle. Les fichiers de nos outils et de Rojo, pas ceux de Roblox Studio.
  - passe : `compat.a built game says X = 6 then X = 9 in its two files on the disk`
  - passe : `compat.the XML and the binary place of Rojo say the same thing`
  - passe : `rbxlx.nothing unknown is dropped`
  - passe : `compat.a stretched picture says the same in XML and in binary`
  - passe : `compat.infinite numbers are read in XML, and a misspelled one is not`
  - écart « meta » : Les lignes `<Meta>` de Roblox Studio sont refusées
  - écart « types » : Seize types de propriété de Roblox Studio sont refusés en XML
- **Changer** : Vérifiée. Après `studio import`, comme un RBXL ; le document de l’éditeur (blocs et un script) change sur place.
  - passe : `compat.a place and a model in XML are received as their binary twins`
  - passe : `compat.an rbxl place keeps its bytes, changes by one value and plays`
  - passe : `compat.the document of the editor keeps its bytes and changes by one value`
  - passe : `import_scene.class, gaps, orientation and Main survive a mixed Workspace round trip`
- **Jouer** : Vérifiée. Après `studio import`, il joue comme son jumeau RBXL.
  - passe : `compat.a place and a model in XML are received as their binary twins`
- **Réécrire** : Vérifiée. Mêmes octets pour le document de l’éditeur ; un fichier reçu est rendu en RBXL, même contenu.
  - passe : `compat.a place and a model in XML are received as their binary twins`
  - passe : `compat.the document of the editor keeps its bytes and changes by one value`
  - passe : `import_scene.extra properties, instance types, nested instances and rotations are rejected`
- **Valider chez Roblox** : Non testée. `studio push` n’envoie que du RBXL.

### RBXM

- **Lire** : Vérifiée. Même lecteur que le RBXL.
  - passe : `compat.the 60 public binary files of Roblox Studio keep their bytes`
  - passe : `compat.one screen gives the same objects in rbxm, rbxmx and rbxlx`
- **Changer** : Partielle. Tout ce qui est dans le modèle, pas son premier objet.
  - passe : `compat.an rbxm model keeps its bytes and changes by one value`
  - passe : `compat.a value the file did not have says the usual value for its class`
  - écart « racine » : Le premier objet d’un modèle est pris pour un service
- **Jouer** : Échec reproduit. Le modèle n’est pas posé dans le monde.
  - écart « modele-joue » : Un modèle seul n’est pas joué
- **Réécrire** : Vérifiée. Mêmes octets, inconnu gardé ; le fichier rendu s’appelle `.rbxl`.
  - passe : `compat.an rbxm model keeps its bytes and changes by one value`
  - passe : `compat.unknown properties and blocks stay when something else changes`
- **Valider chez Roblox** : Non testée. Aucun envoi de modèle n’existe ; celui d’un jeu le refuse avant la clé.
  - passe : `compat.a model is refused before the key when it is sent as a whole game`

### RBXMX

- **Lire** : Partielle. Ceux de nos écrans, pas ceux de Roblox Studio.
  - passe : `compat.one screen gives the same objects in rbxm, rbxmx and rbxlx`
  - écart « meta » : Les lignes `<Meta>` de Roblox Studio sont refusées
  - écart « types » : Seize types de propriété de Roblox Studio sont refusés en XML
- **Changer** : Partielle. Après `studio import`, comme un RBXM.
  - passe : `compat.a place and a model in XML are received as their binary twins`
  - passe : `compat.an rbxm model keeps its bytes and changes by one value`
  - écart « racine » : Le premier objet d’un modèle est pris pour un service
- **Jouer** : Échec reproduit. Le modèle n’est pas posé dans le monde.
  - écart « modele-joue » : Un modèle seul n’est pas joué
- **Réécrire** : Vérifiée. Un fichier reçu est rendu en RBXL, même contenu ; nos écrans savent écrire un RBXMX.
  - passe : `compat.a place and a model in XML are received as their binary twins`
- **Valider chez Roblox** : Non testée. Aucun envoi de modèle n’existe.

## Écarts reproduits

Chaque écart a un test qui passe tant que la faute est là. Une fois la faute corrigée, ce test échoue : le retourner en test de conformité.

### meta · Les lignes `<Meta>` de Roblox Studio sont refusées

- État : reproduit, test `compat.gap: the Meta lines of Roblox Studio are refused`
- Plus petit fichier : studio/compat/cases/meta.rbxlx
- Vu : `line 2: unknown element <Meta>`. 55 des 61 fichiers XML publics s’arrêtent là, les 6 autres sur « types » : `compat.gap: none of the 61 public XML files of Roblox Studio is read`.
- Correction proposée, pas encore essayée : lire `<Meta name=…>` à la racine et le garder dans le bloc `META` du RBXL. Sans cette place, l’ignorer perdrait `ExplicitAutoJoints` : le refus actuel est plus sûr.

### types · Seize types de propriété de Roblox Studio sont refusés en XML

- État : reproduit, test `compat.gap: sixteen property types of Roblox Studio are refused in XML`
- Plus petit fichier : `UNREAD` dans studio/compat/xml_tests.blood, une ligne par type
- Vu : `unknown property type <BinaryString>`, et de même pour `SharedString`, `NetAssetRef`, `AssetContentMap`, `UniqueId`, `SecurityCapabilities`, `double`, `int64`, `NumberRange`, `Faces`, `Axes`, `Vector3int16`, `PhysicalProperties`, `Ray`, `OptionalCoordinateFrame` et `Font`.
- Correction proposée, pas encore essayée : dans `convert` de `studio/rbxlx/read.blood`, commencer par les types que `rbxl` sait déjà écrire (`int64`, `float64`, `NumberRange`, `Faces`, `Axes`, `Vector3int16`, `PhysicalProperties`, `Ray`, `OptionalCFrame`, `Font`), puis `BinaryString` en base64. `SharedString`, `UniqueId` et `SecurityCapabilities` demandent d’abord une écriture dans `rbxl`.

### racine · Le premier objet d’un modèle est pris pour un service

- État : reproduit, test `compat.gap: the top object of a model is taken for a service`
- Plus petit fichier : `a_model` dans studio/compat/binary_tests.blood
- Vu : `a service keeps its name`, `a service cannot be removed`
- Correction proposée, pas encore essayée : dans `studio/project/apply.blood`, refuser selon la classe (un vrai service) et non parce que l’objet n’a pas de parent.

### modele-joue · Un modèle seul n’est pas joué

- État : reproduit, test `compat.gap: a model alone is not played`
- Plus petit fichier : `a_model` dans studio/compat/binary_tests.blood
- Vu : `parts` vaut 0 et son script ne parle pas
- Correction proposée, pas encore essayée : dans `existing_session` de `studio/forge/media.blood`, si aucun premier objet n’est un service, les poser dans `Workspace` pour la partie seulement.

### rojo-sources · Les sources d’un projet Rojo ne sont ni lues ni récrites par `studio`

- État : reproduit, test `compat.gap: no command of studio reads the sources of a Rojo project`
- Plus petit fichier : `rojo_project` dans studio/compat/rojo_tests.blood
- Vu : `studio import` du `default.project.json` répond `not a binary Roblox file`
- Correction proposée, pas encore essayée : aucune pour l’instant : `rojo build` puis `studio import` suffit. Dire cette suite de commandes dans le message de refus.

## Anciens bancs

Des témoins dans d’autres langages, lancés par la même commande. La matrice n’en dépend pas.

| Commande | Ce qu’elle regarde | Résultat |
| --- | --- | --- |
| `bash tests/roblox/run.sh build/studio` | neuf jeux générés, 60 fichiers de Roblox Studio, 500 fichiers abîmés, lecteur indépendant | passe |
| `bash studio/rbxlx/verify.sh build/studio` | RBXLX comparé au RBXL par Lune, pour tous les jeux de `games/` | passe |
| `bash tests/studio_roblox.sh` | recevoir, changer, envoyer et conflits, contre un faux Roblox local | passe |
| `bash tests/studio_convert.sh` | scripts en Blood et retour, mêmes octets | passe |
| `node --test tests/workspace.test.mjs tests/portable.test.mjs` | copies de travail Rojo des agents (MCP) | passe |

## Ce qui n’est pas mesuré ici

- Rien n’a été ouvert dans Roblox Studio ni chez Roblox.
- La fenêtre, ses clics et son annulation : `make smoke-editor`.
- La fidélité du simulateur à la réplication, aux délais et à la physique de Roblox.
- Une valeur que `rbxl` montre par `?` est gardée, mais ne se change pas.

## Refaire

```sh
make game-tools
bash tests/roblox/run.sh build/studio   # apporte aussi les fichiers publics
build/studio compat . --write
```
