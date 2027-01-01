# compat

Ce que le studio sait lire, changer, jouer et réécrire, format par format. La page `docs/COMPATIBILITE.md` est faite par `build/studio compat . --write`, à partir de tests qui ont tourné : ne pas la modifier à la main.

- `matrix.blood` : quel test prouve quoi, et les écarts connus. Un écart a un test nommé « gap » qui passe tant que le défaut est là ; une fois corrigé, le retourner.
- `corpus_tests.blood` : les fichiers publics de Roblox Studio. Sans eux, ces tests disent `NOT RUN` : ce n'est pas une réussite.
- Les autres tests n'emploient que des fichiers inventés.

## Le corpus

Dépôt public `rojo-rbx/rbx-test-files`, révision `ed5377b14aa6e178ed5da8cae152d7db9bf37960` : 60 fichiers binaires et 61 fichiers XML. 59 dossiers ont les deux, écrits par Roblox Studio : un témoin indépendant pour chaque type.

```sh
bash tests/roblox/run.sh build/studio   # télécharge, compare à l'empreinte connue, puis essaie
```

Les fichiers vont dans `build/`, que Git ignore. Ce sont des données : lues, jamais exécutées, jamais versionnées. Seuls des comptes entrent dans le dépôt.

Pour les laisser hors du dossier du dépôt, les extraire ailleurs et monter ce dossier à leur place (`mount --bind AILLEURS build/rbx-test-files-…`).

## Ce qui a la même forme, ce qui a le même sens

| Reçu | Rendu | |
| --- | --- | --- |
| RBXL, RBXM | binaire | mêmes octets ; après un changement, seuls les blocs touchés |
| RBXLX, RBXMX | XML, par `rbxlx.open` et `project.build` | mêmes octets ; après un changement, seules les lignes touchées |
| RBXLX, RBXMX | RBXL, par `studio build` | même sens, autre forme |
| RBXL, RBXM | XML, par `rbxlx.write` | même sens, autre forme |

Ce qui change de forme entre XML et binaire : `NetAssetRef` devient `SharedString`, `BinaryString`, `ProtectedString` et une adresse `<url>` deviennent `string`, et `Font` ou `IgnoreGuiInset` seuls deviennent `FontFace` et `ScreenInsets`.

Ce qui ne passe pas d'une forme à l'autre est refusé avec sa raison : un type XML inconnu n'a pas de place dans un RBXL, et le numéro d'un relief déjà envoyé chez Roblox n'en a pas en XML.
