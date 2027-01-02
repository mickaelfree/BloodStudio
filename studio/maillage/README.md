# maillage : un modèle reste un modèle dans le jeu

Une épée de Blender, un `.sculta`, un arbre de `studio objets` : posé quarante fois, c'est quarante `MeshPart` lisses et peints, pas neuf mille blocs.

```sh
cp Pirate.glb games/NOM/models/               # puis « Pirate 10 0 5 » dans un .place, et studio build
studio objets FICHE.objets --jeu games/NOM    # ce que font les deux outils, prêt à poser
studio armes FICHE.armes --jeu games/NOM
studio maillage games/NOM                     # pièces, triangles, objets, mémoire d'image, et pourquoi un fichier n'est pas pris
```

## La règle

| Dans `models/` | Dans le jeu |
| --- | --- |
| `NOM.glb` | entier dès qu'une ligne de `.place` le nomme |
| `NOM.rbxm`, `NOM.rbxmx` | entier, toujours |
| `NOM.sculta` | en blocs, comme avant ; entier avec `# entier` en tête |
| `NOM.scene` | des blocs : c'est une carte de blocs |

La ligne `modeles entiers` de `studio.game` (`studio maillage JEU --entiers oui`) rend entiers tous les `.sculta`, et prend les `.glb` que rien ne pose, pour un script. `# en blocs` en tête d'un `.sculta` garde alors ses blocs. Un jeu déjà fait n'a ni cette ligne ni `# entier` : il garde ses octets. Un `.sculta` demandé entier mais que le programme ne sait pas faire reste en blocs, et la réponse dit pourquoi (`blocks`).

Un `.glb` qu'un `.sculta` importe est une partie de lui, pas un modèle. Changer sa taille : un `.sculta` de trois lignes, `# entier`, `# scale 3`, `import("Pirate.glb")`.

## Ce qui entre dans la place

- Un `Model` par pose et un dans `ReplicatedStorage/Models`, pour les scripts. Chaque pièce est un `MeshPart` avec sa `SurfaceAppearance`, ses boîtes de collision invisibles et ses liens, comme les écrit [studio/model](../model/README.md).
- Chaque forme et image, une seule fois, dans `ServerStorage/Formes`, sous `SHA256.mesh` ou `SHA256.png` ; les pièces la nomment `rbxasset://blood/SHA256.mesh`. Deux modèles du même thème partagent leur image.
- De loin : les niveaux plus légers sont dans le `.mesh`. `studio armes` n'en fait pas.
- 1 unité d'un GLB = 1 stud, Y en haut. L'origine du fichier va au point de la ligne. Un `.rbxm` de Roblox Studio, qui garde sa place d'autrefois, est remis les pieds au point.
- `build/entiers/` garde chaque modèle déjà fait : une seconde construction ne refait que ce qui a changé. `~/.cache/blood-studio/entiers` les garde pour les autres jeux du même ordinateur (400 Mo au plus, les plus vieux partent ; `STUDIO_GARDE=0` s'en passe). Plusieurs modèles neufs se sculptent ensemble, un par cœur, et l'avancement est dit.

## Les numéros de Roblox

Un seul registre : `studio.numeros`, écrit par `studio envoi`. Un contenu qui y a un numéro pour le jeu actif reçoit `rbxassetid://…` et quitte la place ; son fichier est mis dans le dossier de `studio assets`, pour que le studio le montre encore.

Tant qu'un numéro manque, **Roblox ne montre pas la forme**. `studio envoi JEU` l'envoie et range son numéro, pour tous les genres de modèles : voir [envoi](../envoi/README.md), « Les modèles entiers ». Prouvé contre un faux Roblox seulement.

`studio maillage JEU --fichiers DOSSIER` écrit toutes les formes et images sous leur empreinte, `formes.json` (quelle pièce se sert de quoi, et où), et le GLB de chaque `.sculta` ou `.glb`, pour un autre logiciel. `studio envoi` le fait lui-même, dans `build/maillage`. `--content DOSSIER` met les formes et images dans le dossier `content` d'un Roblox Studio installé, où `rbxasset://blood/…` les cherche, sans rien envoyer : non essayé.

`studio model JEU NOM --place` refait la liste `build/models/NOM.json` : un numéro qu'on y a écrit à la main revient tant que son contenu est le même, sinon il est dit perdu.

## Mesuré

Quarante poses ; cœur de 4 processeurs, place construite puis dessinée par le studio.

| | Blocs et pièces | Dessinées | Triangles | Construire | La partie |
| --- | --- | --- | --- | --- | --- |
| épée, avant | 8 682 | 6 930 | 83 160 | 0,2 s | `Error.Size` |
| épée, entière | 202 | 42 | 64 904 | 2,3 s la première fois, puis 0,05 s | jouée |
| arbre, avant | 1 682 | 1 682 | 20 184 | 0,04 s | jouée |
| arbre, entier | 1 082 | 42 | 17 624 | 0,07 s | jouée |
| maison, avant | 3 802 | 3 802 | 45 624 | 0,06 s | jouée |
| maison, entière | 3 202 | 42 | 43 544 | 0,1 s | jouée |

La note du même jeu, vingt épées en blocs puis quarante entières : 62, puis 67 sur 100.

Ce qui reste nombreux dans l'arbre et la maison : leurs boîtes de collision, pour qu'on entre et qu'on monte. La place pèse plus lourd (0,6 à 0,8 Mo) tant que les formes n'ont pas de numéro.

## Limites

- Rien n'a été ouvert dans le vrai Roblox : ni `--content`, ni la `SurfaceAppearance`, ni ce que Studio fait de `BinaryStringValue`.
- Une union sans numéro est refusée : sa forme ne s'écrit pas dans la place XML. L'exporter en `MeshPart`.
- Squelettes, mouvements et formes cibles d'un GLB restent dehors. Un corps ou un `.fbx` : `bloodstudio-rig corps FICHIER DOSSIER` (studio/rig) écrit un `.rbxm` avec ses os, à mettre dans `models/`. Le FBX témoin est entré ainsi, ses quatre pièces et sa peau vues ; qu'il bouge dans un jeu n'a pas été essayé.
- Une maison en GLB reçoit les boîtes que `sculta` devine : rien ne prouve qu'on y entre. Celle de `studio objets --jeu` a les siennes.
- Les images de `studio make` (icône, bande-annonce en blocs) montrent les boîtes du modèle ; `vitrine`, `film`, `replay`, `desk` montrent le modèle.
- Un `.rbxm` peut apporter des scripts : la réponse les nomme (`scripts`), elle ne les enlève pas.

## Dans le code

`entier.blood` lit un modèle, garde ses formes une fois et le pèse ; `poser.blood` en fait un texte à trous, puis le pose ; aucun droit sur la machine. `formes.blood` écrit le GLB qui part et reconnaît les pièces qui reviennent. `cli/` cherche les fichiers, appelle `sculta-blood make` et `bloodstudio-model place`, et répond. `jeu_tests.blood` lance les vrais programmes.
