# L'épreuve des jeux existants

`build/studio proof places` (ou l'ancien `bash tests/roblox/run.sh`) prouve qu'un jeu Roblox existant ne perd rien sur le chemin décrit dans `docs/ROBLOX.md`. Moins de deux minutes, sans jamais contacter Roblox. Tout échec, même un scénario impossible à lancer, donne un code différent de 0.

| Fichier | Rôle |
| --- | --- |
| `format.luau`, `lz4.luau` | Lecteur strict du format binaire, écrit sans regarder `studio/rbxl`. |
| `generate.luau` | Neuf jeux, toujours les mêmes octets, dont un de 50 000 objets. |
| `compare.luau` | Deux jeux sont-ils égaux, sauf une liste exacte de changements ? |
| `selftest.luau` | Épreuve des outils : valeurs comparées à Lune, différences volontaires. |
| `scenarios.luau` | La commande `studio` et le faux Roblox de `tests/cloud`. |
| `mutate.luau` | 500 fichiers abîmés, toujours les mêmes. |
| `resave.luau` | Le même jeu, comme si Roblox Studio l'avait ouvert et enregistré. |

`SHARE=2/4` devant `scenarios` ou `mutate` n'en joue qu'un sur quatre : `studio proof` les lance ainsi côte à côte.

Les fichiers de `rbx-test-files` sont téléchargés à une version fixe dans `build/`, puis vérifiés par empreinte.

```sh
lune run tests/roblox/compare --diff AVANT.rbxl APRES.rbxl   # liste les différences
```

## Ce que l'épreuve admet

- Le bloc `SIGN` disparaît quand le jeu change : la signature couvrait les anciens octets.
- Une propriété absente du fichier et inconnue de `studio` peut être refusée, avec le fichier et la ligne.
- Un fichier abîmé que Lune ouvre quand même peut être accepté, si ses octets sont gardés tels quels. La liste est affichée.
- Pour un objet neuf, `TopSurface`, `BottomSurface`, `CollisionGroup` et `PhysicalConfigData` ne sont pas comparés aux valeurs de Lune, trop anciennes.
