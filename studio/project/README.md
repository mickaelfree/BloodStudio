# project

Un jeu Roblox existant sous forme de dossier. Le format commun est dans `docs/ROBLOX.md` ; ici, les détails que ce document laisse ouverts.

| Fichier | Rôle |
| --- | --- |
| `names.blood` | Nom d'objet vers nom de fichier sûr, et retour. |
| `tree.blood` | Quel fichier va avec quel objet. |
| `edits.blood` | Lecture des `.edit`. |
| `apply.blood` | Application de `src/**` puis de `changes/*.edit`. |
| `defaults.blood` | Valeurs d'un objet neuf, par classe. Générées par `defaults.luau` avec la base de Lune (rbx-dom, licence MIT). |
| `merge.blood` | Fusion à trois quand le jeu change en ligne. |
| `project.blood` | Les fonctions publiques. |

## Noms de fichiers

Un nom reste lisible tant qu'il est sûr sous Linux, macOS et Windows. Sinon l'octet gênant est écrit `%XX` :

- `/ [ ] % \ : * ? " < > |` et les octets de contrôle ;
- un point ou une espace au début ou à la fin, donc `..` et `.git` aussi ;
- la première lettre d'un nom réservé par Windows : `CON` devient `%43ON` ;
- le point de `Main.server`, `Main.client` ou `Main.luau`, qui ferait croire à un autre fichier ;
- la première lettre d'un nom qui ne diffère d'un voisin que par la casse : `Door` et `%64oor`.

Un nom vide s'écrit `%`. Un nom de plus de 100 octets est coupé et finit par `~` et une empreinte. Un script dont le chemin dépasse 200 octets va dans `src/~long/`.

Un nouveau fichier doit porter le nom que le projet lui donnerait ; sinon `build` donne le bon nom. Ainsi, relire le jeu envoyé redonne les mêmes fichiers.

## Scripts

- Supprimer un script supprime aussi ce qu'il contient. S'il reste un fichier dans son dossier, c'est une erreur, pas une perte silencieuse.
- Renommer ou déplacer un fichier supprime l'ancien script et en crée un nouveau : ses propriétés et ses enfants qui ne sont pas des scripts disparaissent. Utiliser `rename` ou `move` dans un `.edit` pour les garder.
- Un dossier absent devient un `Folder`. À la racine, seul un service connu est créé.
- Les fichiers cachés comme `.gitkeep` sont ignorés. Tout autre fichier dans `src` est une erreur.

## `.edit`

- `src` est appliqué d'abord, puis les lignes, dans l'ordre. Un chemin désigne le jeu tel qu'il est à cette ligne : si `Door` est supprimé, `Door[2]` devient `Door`.
- Entre guillemets, `\"` et `\\` donnent un guillemet et une barre inverse. Dans un nouveau nom, `/ [ ] %` s'écrivent `%2F %5B %5D %25`.
- La valeur d'un `set` est tout le reste de la ligne, sans les espaces autour. Les guillemets y sont du texte, sauf pour un `Ref`.
- `Color`, `Size`, `Shape` et `Health` trouvent la propriété rangée sous un autre nom dans le fichier (`Color3uint8`, `size`, `shape`, `Health_XML`).
- Le code d'un script se change dans `src`, jamais dans un `.edit`. Un service ne peut être ni supprimé, ni déplacé, ni renommé.

`build` donne toutes les erreurs : `path` est le fichier, `message` commence par `line N:` pour un `.edit`. S'il y a une erreur, `data` est vide. `changes` a une ligne par propriété (`Workspace/Door Size`), objet ajouté (`Workspace/Lamp added Part`), déplacé (`… moved`) ou supprimé (`… removed Part`). Il compare le début et la fin : une valeur remise comme avant n'y figure pas.

`add` donne à l'objet les valeurs d'un objet neuf dans Roblox, pour chaque propriété que le fichier range pour sa classe. Une classe ou une propriété plus récente que la table garde le choix de `rbxl`.

## `update`

Un conflit est un chemin (`src/…`) ou une ligne (`changes/a.edit:12: raison`). Sont aussi des conflits :

- un script ou un dossier supprimé ici, qui a reçu quelque chose en ligne ;
- un `remove` dont la cible a changé en ligne, un `set` dont la valeur a changé en ligne vers autre chose que la valeur voulue ;
- un changement qui viserait peut-être un autre jumeau. Entre objets de même nom et de même classe, `UniqueId` décide ; sans lui, leur nombre ne doit pas avoir changé.

Une valeur que `rbxl` ne sait pas lire (`?`) ne peut pas être comparée : un changement en ligne de cette seule valeur n'est pas vu avant un `remove`.

S'il y a un conflit, ne rien écrire, ni les fichiers ni la nouvelle base : `update` se relance ensuite sans perte. Après un envoi réussi, la nouvelle base contient déjà les `.edit` : les retirer et refaire `src` avec `unpack`, sinon chaque `add` serait appliqué deux fois.
