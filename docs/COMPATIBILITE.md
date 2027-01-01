<!-- Fait par `build/studio compat . --write`. Ne pas modifier à la main. -->
# Ce que le studio sait lire, changer, jouer et réécrire

Cible de chaque statut : Linux sans écran, hors de Roblox. Un statut vient de tests Blood qui ont tourné, jamais d’une lecture du code. Une ligne de test « gap » passe tant que le défaut est là.

| Format | Lire | Changer | Jouer | Réécrire | Valider chez Roblox |
| --- | --- | --- | --- | --- | --- |
| Forge | Partielle | Vérifiée | Partielle | Partielle | Bloquée par prérequis |
| Rojo | Partielle | Partielle | Vérifiée | Partielle | Bloquée par prérequis |
| RBXL | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Bloquée par prérequis |
| RBXLX | Partielle | Partielle | Échec reproduit | Partielle | Non testée |
| RBXM | Vérifiée | Partielle | Échec reproduit | Vérifiée | Non testée |
| RBXMX | Partielle | Échec reproduit | Échec reproduit | Échec reproduit | Non testée |

Statuts de `docs/MISSION.md`, section 7. **Partielle** : des cas passent, d’autres échouent ; les deux sont nommés plus bas. **Bloquée par prérequis** : tout est prêt jusqu’à l’envoi, rien n’a été essayé chez Roblox.

## Preuves

### Forge

- **Lire** : Partielle. Les fichiers texte d’un jeu neuf, composés en un seul jeu.
  - passe : `forge.a game becomes one place with every file in its service`
  - passe : `forge.all source errors are reported together`
  - passe : `forge.an invalid addition is still refused on an existing game`
  - écart « rect-jeu » : Un jeu avec une image étirée passe `check`, puis `build` et `play` le refusent
- **Changer** : Vérifiée. Un bloc passe de X = 6 à X = 9 ; rien d’autre ne change.
  - passe : `compat.the ore is read back at X = 6 then X = 9 and nothing else moves`
  - passe : `compat.a built game says X = 6 then X = 9 in its two files on the disk`
- **Jouer** : Partielle. La même partie deux fois, puis une somme fausse refusée.
  - passe : `proof.a game is made, built twice, played twice, broken and repaired without a window`
  - écart « rect-jeu » : Un jeu avec une image étirée passe `check`, puis `build` et `play` le refusent
- **Réécrire** : Partielle. Deux constructions identiques ; le RBXLX et le RBXL disent la même chose.
  - passe : `proof.a game is made, built twice, played twice, broken and repaired without a window`
  - passe : `compat.a built game says X = 6 then X = 9 in its two files on the disk`
  - écart « rect-jeu » : Un jeu avec une image étirée passe `check`, puis `build` et `play` le refusent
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
  - écart « entete » : La première ligne de tout fichier XML de Roblox Studio est refusée
  - écart « meta » : Les lignes `<Meta>` de Roblox Studio sont refusées
  - écart « types » : Dix-sept types de propriété de Roblox Studio sont refusés en XML
  - écart « infini » : Les nombres infinis sont refusés en XML
  - écart « rect » : Le lecteur XML refuse `Rect2D`
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
- **Changer** : Partielle. Seulement le document de l’éditeur (blocs et un script).
  - passe : `compat.the document of the editor keeps its bytes and changes by one value`
  - passe : `import_scene.class, gaps, orientation and Main survive a mixed Workspace round trip`
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
- **Jouer** : Échec reproduit. Aucune commande ne le reçoit ; son jumeau RBXL joue.
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
- **Réécrire** : Partielle. Mêmes octets pour le document de l’éditeur seulement ; sinon le contenu passe en RBXL.
  - passe : `compat.the document of the editor keeps its bytes and changes by one value`
  - passe : `import_scene.extra properties, instance types, nested instances and rotations are rejected`
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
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
- **Valider chez Roblox** : Non testée. Aucun envoi de modèle n’existe ; celui d’un jeu l’accepte à tort.
  - écart « modele-envoye » : Un modèle importé peut être envoyé à la place d’un jeu entier

### RBXMX

- **Lire** : Partielle. Ceux de nos écrans, pas ceux de Roblox Studio.
  - passe : `compat.one screen gives the same objects in rbxm, rbxmx and rbxlx`
  - écart « entete » : La première ligne de tout fichier XML de Roblox Studio est refusée
  - écart « meta » : Les lignes `<Meta>` de Roblox Studio sont refusées
  - écart « types » : Dix-sept types de propriété de Roblox Studio sont refusés en XML
  - écart « infini » : Les nombres infinis sont refusés en XML
  - écart « rect » : Le lecteur XML refuse `Rect2D`
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
- **Changer** : Échec reproduit. Aucune commande ne le reçoit.
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
- **Jouer** : Échec reproduit. Aucune commande ne le reçoit.
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
- **Réécrire** : Échec reproduit. Nos écrans savent en écrire un ; aucun fichier reçu n’est rendu.
  - écart « import-xml » : Aucune commande ne reçoit un fichier XML
- **Valider chez Roblox** : Non testée. Aucun envoi de modèle n’existe.

## Écarts reproduits

Rien n’est corrigé ici. Les corrections essayées sont dans `studio/compat/corrections.patch`, à appliquer depuis la racine par `git apply --directory=studio studio/compat/corrections.patch`. Le test de l’écart échoue alors : le retourner en test de conformité.

### rect-jeu · Un jeu avec une image étirée passe `check`, puis `build` et `play` le refusent

- État : reproduit, test `compat.gap: a game with a stretched picture passes check, not build nor play`
- Plus petit fichier : studio/compat/cases/rect2d.ui
- Vu : `<min> has unexpected content`. Après ce refus, `build/NOM.rbxlx` est neuf et `build/NOM.rbxl` est l’ancien.
- Correction proposée, essayée sur une copie : celle de « rect » ; et dans `write_place` de `studio/forge/main.blood`, appeler `rbxlx.parse(…)?.save()` avant d’écrire le premier fichier. À ajouter, pas essayé : `check` doit faire la même lecture.

### rect · Le lecteur XML refuse `Rect2D`

- État : reproduit, test `compat.gap: a stretched picture is refused by the XML reader`
- Plus petit fichier : studio/compat/cases/rect2d.rbxmx
- Vu : `line 2: <min> has unexpected content`. Le RBXL garde la même valeur sans perte.
- Correction proposée, essayée sur une copie : dans `studio/rbxlx/read.blood`, lire un second niveau pour `<min>` et `<max>` (chacun `X` puis `Y`), puis rendre le type `Rect` et le texte `minX minY maxX maxY`.

### entete · La première ligne de tout fichier XML de Roblox Studio est refusée

- État : reproduit, test `compat.gap: the first line of every XML file of Roblox Studio is refused`
- Plus petit fichier : studio/compat/cases/studio-header.rbxmx
- Vu : `line 1: <roblox> has an unknown attribute`. Les 61 fichiers XML publics s’arrêtent là : `compat.gap: none of the 61 public XML files of Roblox Studio is read`.
- Correction proposée, essayée sur une copie : dans `read` de `studio/rbxlx/read.blood`, accepter sur `<roblox>` seulement les trois attributs fixes `xmlns:xmime`, `xmlns:xsi` et `xsi:noNamespaceSchemaLocation`, en plus de `version`.

### meta · Les lignes `<Meta>` de Roblox Studio sont refusées

- État : reproduit, test `compat.gap: the Meta lines of Roblox Studio are refused`
- Plus petit fichier : studio/compat/cases/meta.rbxlx
- Vu : `line 2: unknown element <Meta>`
- Correction proposée, pas encore essayée : lire `<Meta name=…>` à la racine et le garder dans le bloc `META` du RBXL. Sans cette place, l’ignorer perdrait `ExplicitAutoJoints` : le refus actuel est plus sûr.

### types · Dix-sept types de propriété de Roblox Studio sont refusés en XML

- État : reproduit, test `compat.gap: seventeen property types of Roblox Studio are refused in XML`
- Plus petit fichier : `UNREAD` dans studio/compat/xml_tests.blood, une ligne par type
- Vu : `unknown property type <BinaryString>`, et de même pour `SharedString`, `NetAssetRef`, `AssetContentMap`, `UniqueId`, `SecurityCapabilities`, `double`, `int64`, `NumberRange`, `Faces`, `Axes`, `Vector3int16`, `PhysicalProperties`, `Rect2D`, `Ray`, `OptionalCoordinateFrame` et `Font`.
- Correction proposée, pas encore essayée : dans `convert` de `studio/rbxlx/read.blood`, commencer par les types que `rbxl` sait déjà écrire (`int64`, `float64`, `NumberRange`, `Faces`, `Axes`, `Vector3int16`, `PhysicalProperties`, `Rect`, `Ray`, `OptionalCFrame`, `Font`), puis `BinaryString` en base64. `SharedString`, `UniqueId` et `SecurityCapabilities` demandent d’abord une écriture dans `rbxl`.

### infini · Les nombres infinis sont refusés en XML

- État : reproduit, test `compat.gap: infinite numbers are refused in XML`
- Plus petit fichier : écrit dans studio/compat/xml_tests.blood
- Vu : `P is not a valid float` pour `INF`, `-INF` et `NAN`
- Correction proposée, essayée sur une copie : dans `f32_text` de `studio/rbxlx/read.blood`, traduire `INF`, `-INF` et `NAN` en `inf`, `-inf` et `nan`, que `rbxl` écrit déjà.

### import-xml · Aucune commande ne reçoit un fichier XML

- État : reproduit, test `compat.gap: no command receives an XML file`
- Plus petit fichier : le RBXLX de tout jeu neuf
- Vu : `studio import` répond `not a binary Roblox file`, sans laisser de dossier
- Correction proposée, essayée sur une copie : dans `import_file` de `studio/forge/roblox.blood`, si le fichier commence par `<roblox` sans `!`, passer par `rbxlx.parse(…)?.save()?`. Utile pour les fichiers de Roblox Studio seulement après « entete », « meta » et « types ».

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

### modele-envoye · Un modèle importé peut être envoyé à la place d’un jeu entier

- État : reproduit, test `compat.gap: only the missing key stops a model sent as a whole game`
- Plus petit fichier : `a_model` dans studio/compat/binary_tests.blood
- Vu : `studio push` va jusqu’à demander la clé. Avec une clé, il enverrait le modèle comme jeu : non essayé.
- Correction proposée, essayée sur une copie : dans `push` de `studio/forge/roblox.blood`, refuser avant le réseau un fichier sans objet `Workspace` à la racine.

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
