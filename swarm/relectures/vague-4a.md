# Relecture 4a : simulateur, genre `tir`, kits `tir` `ennemis` `boss` `pets` `sauvegarde`

Relecture en cours. Base : `48bf1d00`. Chaque faute numérotée a été reproduite avec `build/studio` dans un jeu temporaire, jeté ensuite.

## Perd du travail ou un joueur

### 1. Un achat en Robux est accordé, puis perdu pour toujours, quand sa partie de sauvegarde attend un serveur plus récent

- **Entrée.** Jeu neuf avec `sauvegarde monnaie boutique pets produits`, produit 503 qui donne `Item: "Boots"`. Le joueur a déjà `Boutique {"Nouveau":1}` et `Steps {"40":"Boutique"}` : un serveur plus récent a changé cette partie, et le jeu est revenu en arrière.

  ```
  join Zed
  say Zed set 2 Boutique {"Nouveau":1}
  say Zed set 2 Steps {"40":"Boutique"}
  join Ana
  wait 4
  buy Ana 503
  wait 3
  expect-seen Ana Players/Ana @Owned_Boots 1
  leave Ana
  wait 5
  say Zed data 2 recus Receipts
  join Ana
  wait 6
  expect-seen Ana Players/Ana @Owned_Boots 1
  ```

- **Sortie.** Ana a les bottes, puis `recus: {"List":["play-1"]}`, puis au retour `@Owned_Boots = 1 (found nil)`. Roblox ne redemande pas. Sans les deux lignes `set`, la même partie passe.
- **Attendu.** `NotProcessedYet` tant que la partie qui reçoit l'achat est retenue.
- **Aussi.** Produits `Money` et `Pet` : reçu écrit, `Money` et `Pets` restés comme avant. Et un achat en monnaie du jeu : `BoutiqueBuy "Boots"` prend 40, la monnaie reste à 960 au retour, les bottes ont disparu.
- **Piste.** `kits/produits/code/server/Produits.blood:82` demande `Sauvegarde.kept(player)` sans nommer la partie ; `kept(player, "Boutique")` existe pour cela. `Boutique.buy` ne le demande pas du tout. `cleaned` (`Sauvegarde.blood`) remet ensuite l'ancienne partie par-dessus.
