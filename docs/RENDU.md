# Voir un vrai jeu Roblox comme dans Roblox Studio

Un vrai jeu est surtout fait de `MeshPart` : dans l'essai de référence, 4 817 sur 6 800 pièces. Blood Studio les dessinait comme des boîtes. La référence à égaler est [Rustudio](https://github.com/rustudio-org/rustudio) 0.11.5 (GPL-3.0, comme ce dépôt : son code peut être porté en Blood, avec la source citée dans `NOTICE.md`).

## 1. Les fichiers Roblox

`studio assets DOSSIER` lit le jeu, trouve les formes, textures et images utilisées, et télécharge celles qui manquent avec la clé de [`studio/compte`](../studio/compte/README.md) :

```
GET https://apis.roblox.com/asset-delivery-api/v1/assetId/ID     (x-api-key)  → {"location": "https://…"}
GET location                                                     sans la clé
```

- Serveurs vus pour `location` : `fts.rbxcdn.com`, `contentdelivery.roblox.com`. Seuls `*.rbxcdn.com` et `*.roblox.com` en HTTPS sont acceptés. La clé n'est envoyée qu'à `apis.roblox.com`.
- 429 et 503 : attendre et réessayer. Refus d'un fichier (« not approved for the requester », « has not been reviewed ») : le dire et continuer.
- Rangement : `$BLOODSTUDIO_ASSETS`, sinon `~/.cache/blood-studio/assets/ID`. Jamais dans le projet ni dans Git : ces fichiers appartiennent à leurs auteurs.
- Une forme absente reste une boîte. Rien n'empêche d'ouvrir ou de jouer un jeu sans clé et sans réseau.

## 2. Les formes : `studio/mesh`

```blood
pub struct Mesh {
    points: Vec<f32>,    // x y z par sommet
    normals: Vec<f32>,   // x y z par sommet
    uvs: Vec<f32>,       // u v par sommet
    colors: Vec<u32>,    // rgba par sommet, vide si tout est blanc
    faces: Vec<u32>,     // trois sommets par triangle, niveau le plus fin
    lods: Vec<Range>,    // triangles de chaque niveau de détail
    low: (f32, f32, f32), high: (f32, f32, f32), // boîte englobante
}
pub fn read_mesh(bytes: [u8]) -> Mesh fails { BadMesh }     // versions 1.00 à 7.00
pub struct Picture { width: u32, height: u32, pixels: Vec<u8> } // rgba
pub fn read_picture(bytes: [u8]) -> Picture fails { BadMesh }   // PNG, JPEG, et ce que Roblox renvoie d'autre
```

Un `MeshPart` étire la boîte de la forme (`InitialSize`) à sa taille. Un `SpecialMesh` utilise `Scale` et `Offset`. Un fichier abîmé est refusé, jamais lu hors limites.

## 3. Le dessin : `studio/render`

Un seul dessin pour l'édition, Play, les miniatures et les vidéos. Blood prépare tout (liste d'objets, tri, caméra, niveaux de détail, matières) ; un petit fichier C passe les tableaux à OpenGL (`GtkGLArea`). Sans carte graphique, le même dessin marche en logiciel.

Ordre du travail : formes et couleurs, textures, `SurfaceAppearance`, `Decal`, `SpecialMesh`, matières, lumière et brouillard de `Lighting`, ciel, ombres, transparence, puis `ParticleEmitter`, `Beam`, `Trail`.
