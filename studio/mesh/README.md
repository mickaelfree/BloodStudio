# mesh : formes et images Roblox

`read_mesh` et `read_picture` : voir [`docs/RENDU.md`](../../docs/RENDU.md), partie 2.

- `faces` contient tous les niveaux de détail à la suite, le plus fin d'abord. N'en dessiner qu'un : `m.finest()`, ou les triangles `first .. first + count` d'un élément de `lods`. Il y a toujours au moins un niveau.
- `points`, `normals`, `uvs` : par sommet. `(0, 0)` est le coin haut gauche de l'image.
- `colors` : `r g b a` en mémoire, vide si tout est blanc opaque.
- `low` et `high` : boîte du niveau le plus fin.
- Une normale absente est recalculée ; un nombre infini devient 0. Un index hors limites ou un fichier coupé est refusé.
- L'animation du visage et les tangentes ne sont pas lues. Les os : `read_skinned` (versions 4.00 à 5.00) ; `write_skinned` écrit une forme sur ses os en version 4.01, quatre poids par point, découpée par 26 os. Non vérifié dans Roblox : aucun fichier de Roblox avec des os n'est ici.
- `read_packed` : une forme Draco d'un GLB. `read_meshopt` : les données serrées de `EXT_meshopt_compression` et `KHR_meshopt_compression`, filtres compris.

- `asset_id(adresse)` : numéro du fichier d'après `MeshId`, `TextureID`… `assets_folder(BLOODSTUDIO_ASSETS, HOME)` : dossier où `studio assets DOSSIER` range chaque fichier sous son numéro. Un fichier absent n'est pas une erreur : dessiner une boîte.

`sample(version, lignes, colonnes)` fabrique une forme de test dans chaque version.

## Essayer sur des fichiers

```sh
build/studio proof helper probe          # compile build/mesh-test/probe-bin
build/mesh-test/probe-bin FICHIER...         # une ligne par fichier
build/mesh-test/probe-bin --speed
```

## Comparaison avec Rustudio

`expected.txt` vient de Rustudio, sur les fichiers de `probe-bin --make DOSSIER` : nombre de sommets et de triangles, somme de la boîte, somme de toutes les valeurs du niveau le plus fin (`rustudio_core::mesh::stored`). `studio proof assets` compare. En 1.00 et 1.01, Rustudio change un peu la longueur des normales : seuls les nombres et la boîte sont comparés.

Les formes Draco de `draco_sample.blood` sont faites avec l'encodeur de draco-core 2.3.3. Un essai plus large, fait une fois et non versionné : 1073 fichiers (grilles, trous, tores, cubes ; vitesses 0 à 10 ; les deux méthodes ; avec et sans arrondi) donnent les mêmes valeurs, bit pour bit.

Draco : seule la version 2.2 est lue. L'ordre « predictive » est refusé, avec un message ; les métadonnées sont passées.

## Sources

- `crates/rustudio-core/src/mesh.rs` de [Rustudio 0.11.5](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df), GPL-3.0.
- `draco*.blood` : [draco-core 2.3.3](https://crates.io/crates/draco-core/2.3.3), Apache-2.0, traduit en Blood et réduit au format de Roblox.
- `meshopt.blood` : décodeur de référence de [meshoptimizer 1.3.0](https://github.com/zeux/meshoptimizer), Arseny Kapoulkine et Jasper St. Pierre, [MIT](LICENSE-meshoptimizer.txt).
- `skin.blood` : la place des os suit ce que `read_v4` passait déjà, et les notes publiques de la communauté sur ces fichiers.
- Images : paquet `image` de Blood, MIT.
