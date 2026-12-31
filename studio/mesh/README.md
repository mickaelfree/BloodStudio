# mesh : formes et images Roblox

`read_mesh` et `read_picture` : voir [`docs/RENDU.md`](../../docs/RENDU.md), partie 2.

- `faces` contient tous les niveaux de détail à la suite, le plus fin d'abord. N'en dessiner qu'un : `m.finest()`, ou les triangles `first .. first + count` d'un élément de `lods`. Il y a toujours au moins un niveau.
- `points`, `normals`, `uvs` : par sommet. `(0, 0)` est le coin haut gauche de l'image.
- `colors` : `r g b a` en mémoire, vide si tout est blanc opaque.
- `low` et `high` : boîte du niveau le plus fin.
- Une normale absente est recalculée ; un nombre infini devient 0. Un index hors limites ou un fichier coupé est refusé.
- Les os, l'animation du visage et les tangentes ne sont pas lus.

`sample(version, lignes, colonnes)` fabrique une forme de test dans chaque version.

## Essayer sur des fichiers

```sh
bash tests/studio_assets.sh --probe          # compile build/mesh-test/probe-bin
build/mesh-test/probe-bin FICHIER...         # une ligne par fichier
build/mesh-test/probe-bin --speed
```

Source : `crates/rustudio-core/src/mesh.rs` de [Rustudio 0.11.5](https://github.com/rustudio-org/rustudio/tree/a00f0eb849499ad604bdab700d1cd259e004e2df), GPL-3.0.
