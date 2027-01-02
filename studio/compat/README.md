# compat

Ce que le studio sait lire, changer, jouer et réécrire, format par format. La page `docs/COMPATIBILITE.md` est faite par `build/studio compat . --write`, à partir de tests qui ont tourné : ne pas la modifier à la main.

- `matrix.blood` : quel test prouve quoi, et les écarts connus. Un écart a un test nommé « gap » qui passe tant que le défaut est là ; une fois corrigé, le retourner.
- `corpus_tests.blood` : les fichiers publics de Roblox Studio. Sans eux, ces tests disent `NOT RUN` : ce n'est pas une réussite.
- Les autres tests n'emploient que des fichiers inventés.

## Six jeux comme en font les autres

`trial_*.blood` contient six jeux inventés, un par habitude : tout dans un seul script (`Ilots`), un cadre de services (`Ferme`), 266 modules (`Bastion`), Rojo avec Wally et des projets dans le projet (`Rallye`), des écrans faits de scripts (`Animalerie`), du vieux code (`VieuxMoulin`). Quelques fautes y sont exprès.

```sh
build/studio compat essais DOSSIER            # leurs sources Rojo, pour regarder
build/studio compat essais DOSSIER --outils   # les reçoit, essaie chaque outil, rend le tableau
```

Avec `studio/rojo/a-brancher.patch` appliqué, le 1er janvier 2027 :

| Outil | Ilots | Ferme | Bastion | Rallye | Animalerie | VieuxMoulin |
| --- | --- | --- | --- | --- | --- | --- |
| `import` | oui | oui | oui | oui | oui | oui |
| `reprise` | oui | oui | oui | oui | oui | oui |
| `parties` | oui | oui | oui | oui | oui | oui |
| `check` | oui | oui | oui | oui | oui | oui |
| `play` | oui | oui | oui | oui | oui | oui |
| `context` | oui | oui | oui | oui | oui | oui |
| `replay` | oui | oui | oui | oui | oui | oui |
| `ux` | oui | oui | oui | oui | oui | oui |
| `lang` | oui | oui | oui | oui | oui | oui |
| `robot` | oui | oui | oui | oui | oui | oui |
| `note` | oui | oui | oui | oui | oui | oui |
| `balance` | refuse (1) | refuse (1) | refuse (1) | refuse (1) | refuse (1) | refuse (1) |
| `desk` | oui | oui | oui | oui | oui | oui |
| `rendre` | oui | oui | oui | oui | oui | oui |
| `theme` | moitié (2) | moitié (2) | moitié (2) | moitié (2) | moitié (2) | moitié (2) |
| `add` | oui | oui | oui | oui | oui | oui |

1. JEU n'a pas de studio.fiche : seul un jeu fait par « studio game » se simule
2. la lumière et les écrans des kits changent, la carte reçue non

Sans le correctif, ces cases changent :

| Jeu, outil | Sans | Ligne |
| --- | --- | --- |
| `Bastion` : play, parties, add, robot | moitié | `ReplicatedStorage/Bastion/Util/Types: Module code did not return exactly one value` : un module qui finit par `return nil` est bon chez Roblox, le simulateur le refusait |
| `Bastion` : replay | refuse | la même erreur coupe la partie : « cette partie dure 2.5 s » |
| `Bastion` : lang, context | moitié | `src/ReplicatedStorage/Bastion/Util/Formulas.luau:5` non lu : `@native`, `const` |
| `VieuxMoulin` : robot | moitié | `src/ServerScriptService/Main.server.luau:31: playerFromCharacter is not a member of Players` : un vieux nom que Roblox connaît encore |
| tous : desk | oui | mais le même dossier revenait plusieurs fois dans la liste des objets |

`oui` veut dire que l'outil a répondu sans erreur, pas que sa réponse est juste. `add` compte quand les parties du jeu passent encore avec le kit `monnaie`.

## Le corpus

Dépôt public `rojo-rbx/rbx-test-files`, révision `ed5377b14aa6e178ed5da8cae152d7db9bf37960` : 60 fichiers binaires et 61 fichiers XML. 59 dossiers ont les deux, écrits par Roblox Studio : un témoin indépendant pour chaque type.

```sh
build/studio proof places   # télécharge, compare à l'empreinte connue, puis essaie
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
