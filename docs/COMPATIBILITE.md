<!-- Fait par `build/studio compat . --write`. Ne pas modifier à la main. -->
# Ce que le studio sait lire, changer, jouer et réécrire

Cible de chaque statut : Linux sans écran, hors de Roblox. Un statut vient de tests Blood qui ont tourné, jamais d’une lecture du code. Une ligne de test « gap » passe tant que le défaut est là.

| Format | Lire | Changer | Jouer | Réécrire | Valider chez Roblox |
| --- | --- | --- | --- | --- | --- |
| Forge | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Bloquée par prérequis |
| Rojo | Vérifiée | Partielle | Vérifiée | Partielle | Bloquée par prérequis |
| RBXL | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Bloquée par prérequis |
| RBXLX | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Non testée |
| RBXM | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Non testée |
| RBXMX | Vérifiée | Vérifiée | Vérifiée | Vérifiée | Non testée |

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

- **Lire** : Vérifiée. Par ses sources, sans Rojo, ou par le RBXL que Rojo construit.
  - passe : `compat.studio import reads the sources of a Rojo project without Rojo`
  - passe : `rojo.a project that just came from Git is taken, and what it lacks is said`
  - passe : `rojo.a TOML file is read as its page says`
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
  - passe : `compat.the XML and the binary place of Rojo say the same thing`
- **Changer** : Partielle. Un script changé dans le jeu revient seul dans les sources, avec `studio reprise rendre` ; un objet changé y est seulement dit.
  - passe : `compat.a line changed in a received game goes back to one line of its Rojo project`
  - passe : `compat.two changes of one script stop the way back, and what cannot go back is said`
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
  - écart « rojo-sources » : Un objet changé dans le jeu ne revient pas dans le projet Rojo
- **Jouer** : Vérifiée. Après `studio import` ; ce que 54 projets publics emploient le plus et qui manquait (`tests/projets`) est joué.
  - passe : `sim.the six faces of a part are kept, and a new part has those of Roblox`
  - passe : `sim.a part of the screen of Roblox that a script hides is hidden, for this player alone`
  - passe : `sim.the settings that a player chose are read by a script of this player`
  - passe : `sim.a module is asked for by its path, as Roblox reads it`
  - passe : `sim.the options of a data store are made, and change nothing that they should not`
  - passe : `sim.an action is pressed by its keys, kept while one of them is down, and given to the highest context`
  - passe : `compat.an old map stands, falls where it is broken, and its two weapons work`
  - passe : `compat.a game that is drawn point by point is played and seen`
  - passe : `sim.a test speaks in the log, and an actor hears its messages`
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
- **Réécrire** : Partielle. Le RBXL garde ses octets ; les scripts reviennent dans les sources Rojo, pas les objets.
  - passe : `compat.a line changed in a received game goes back to one line of its Rojo project`
  - passe : `compat.a place made by Rojo keeps its bytes, plays and follows one script`
  - écart « rojo-sources » : Un objet changé dans le jeu ne revient pas dans le projet Rojo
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

- **Lire** : Vérifiée. Nos fichiers, ceux de Rojo et ceux de Roblox Studio : 61 lus sur 61, dont 60 deviennent un RBXL ; le dernier a un type inventé, que seul son XML garde.
  - passe : `compat.60 of the 61 public XML files become binary, and the last one says why not`
  - passe : `compat.the XML files of Roblox Studio say the same as their binary twins`
  - passe : `compat.the Meta lines of Roblox Studio are read and reach the binary file`
  - passe : `compat.every property type of Roblox Studio is read in XML, and comes back`
  - passe : `compat.a built game says X = 6 then X = 9 in its two files on the disk`
  - passe : `compat.the XML and the binary place of Rojo say the same thing`
  - passe : `rbxlx.a file that says it is XML, as other tools write, is read and given back whole`
  - passe : `rbxlx.nothing unknown is dropped`
  - passe : `rbxlx.a cut or damaged file never crashes, and what is read is written again`
  - passe : `compat.a stretched picture says the same in XML and in binary`
  - passe : `compat.infinite numbers are read in XML, and a misspelled one is not`
- **Changer** : Vérifiée. Après `studio import`, comme un RBXL ; le document de l’éditeur (blocs et un script) change sur place.
  - passe : `compat.a place and a model in XML are received as their binary twins`
  - passe : `compat.an rbxl place keeps its bytes, changes by one value and plays`
  - passe : `compat.the document of the editor keeps its bytes and changes by one value`
  - passe : `import_scene.class, gaps, orientation and Main survive a mixed Workspace round trip`
- **Jouer** : Vérifiée. Après `studio import`, il joue comme son jumeau RBXL.
  - passe : `compat.a place and a model in XML are received as their binary twins`
- **Réécrire** : Vérifiée. `studio build` rend un fichier reçu en XML avec les mêmes octets, sauf les lignes demandées, et son jumeau RBXL à côté.
  - passe : `compat.the command gives an XML file back in XML, with what nobody knows`
  - passe : `compat.the 61 public XML files of Roblox Studio keep their bytes and change by one value`
  - passe : `compat.59 of the 60 public binary files are written in XML and read again`
  - passe : `compat.an unknown type stays in its XML file while the rest changes, and a binary file says it has no room`
  - passe : `project.an XML file is a project too, and only what changed moves in its text`
  - passe : `compat.a place and a model in XML are received as their binary twins`
  - passe : `compat.the document of the editor keeps its bytes and changes by one value`
  - passe : `import_scene.extra properties, instance types, nested instances and rotations are rejected`
- **Valider chez Roblox** : Non testée. `studio push` n’envoie que du RBXL.

### RBXM

- **Lire** : Vérifiée. Même lecteur que le RBXL.
  - passe : `compat.the 60 public binary files of Roblox Studio keep their bytes`
  - passe : `compat.one screen gives the same objects in rbxm, rbxmx and rbxlx`
- **Changer** : Vérifiée. Tout le modèle, son premier objet compris.
  - passe : `compat.the first object of a model is renamed and removed, a service is not`
  - passe : `project.the first object of a model changes like any other, a service does not`
  - passe : `compat.an rbxm model keeps its bytes and changes by one value`
  - passe : `compat.a value the file did not have says the usual value for its class`
- **Jouer** : Vérifiée. Posé dans une place vide, pour la partie seulement.
  - passe : `compat.a model alone is played in an empty place`
- **Réécrire** : Vérifiée. Mêmes octets, inconnu gardé ; le fichier rendu s’appelle `.rbxl`.
  - passe : `compat.an rbxm model keeps its bytes and changes by one value`
  - passe : `compat.unknown properties and blocks stay when something else changes`
- **Valider chez Roblox** : Non testée. Aucun envoi de modèle n’existe ; celui d’un jeu le refuse avant la clé.
  - passe : `compat.a model is refused before the key when it is sent as a whole game`

### RBXMX

- **Lire** : Vérifiée. Ceux de nos écrans et ceux de Roblox Studio, comme un RBXLX.
  - passe : `compat.60 of the 61 public XML files become binary, and the last one says why not`
  - passe : `compat.the XML files of Roblox Studio say the same as their binary twins`
  - passe : `compat.every property type of Roblox Studio is read in XML, and comes back`
  - passe : `compat.one screen gives the same objects in rbxm, rbxmx and rbxlx`
- **Changer** : Vérifiée. Après `studio import`, comme un RBXM.
  - passe : `compat.the first object of a model is renamed and removed, a service is not`
  - passe : `compat.a place and a model in XML are received as their binary twins`
  - passe : `compat.an rbxm model keeps its bytes and changes by one value`
- **Jouer** : Vérifiée. Posé dans une place vide, pour la partie seulement.
  - passe : `compat.a model alone is played in an empty place`
- **Réécrire** : Vérifiée. Comme un RBXLX ; nos écrans savent aussi écrire un RBXMX.
  - passe : `compat.the 61 public XML files of Roblox Studio keep their bytes and change by one value`
  - passe : `compat.a place and a model in XML are received as their binary twins`
- **Valider chez Roblox** : Non testée. Aucun envoi de modèle n’existe.

## Écarts reproduits

Chaque écart a un test qui passe tant que la faute est là. Une fois la faute corrigée, ce test échoue : le retourner en test de conformité.

### rojo-sources · Un objet changé dans le jeu ne revient pas dans le projet Rojo

- État : reproduit, test `compat.gap: an object changed in the game is only said, not written in the Rojo project`
- Plus petit fichier : `rojo_project` dans studio/compat/rojo_tests.blood
- Vu : un `changes/*.edit` du jeu, rendu par `studio reprise rendre`, est donné dans `left` avec sa ligne ; le `.project.json` ne change pas
- Correction proposée : récrire la seule valeur dans le `.project.json` ou le `.model.json` qui a fait l’objet ; en attendant, la changer là à la main.

## Anciens bancs

Des témoins dans d’autres langages, lancés par la même commande. La matrice n’en dépend pas.

| Commande | Ce qu’elle regarde | Résultat |
| --- | --- | --- |
| `build/studio proof places --strict` | neuf jeux générés, 60 fichiers de Roblox Studio, 500 fichiers abîmés, lecteur indépendant | passe |
| `build/studio proof graft --strict` | RBXLX comparé au RBXL par Lune, pour tous les jeux de `games/` | passe |
| `build/studio proof roblox --strict` | recevoir, changer, envoyer et conflits, contre un faux Roblox local | échoue (code 2) |
| `build/studio proof convert --strict` | scripts en Blood et retour, mêmes octets | passe |
| `node --test tests/workspace.test.mjs tests/portable.test.mjs` | copies de travail Rojo des agents (MCP) | passe |

## Ce qui n’est pas mesuré ici

- Rien n’a été ouvert dans Roblox Studio ni chez Roblox.
- La fenêtre, ses clics et son annulation : `make smoke-editor`.
- La fidélité du simulateur à la réplication, aux délais et à la physique de Roblox.
- Une valeur que `rbxl` montre par `?` est gardée, mais ne se change pas.

## Refaire

```sh
make game-tools
build/studio proof places --strict
build/studio compat . --write
```
