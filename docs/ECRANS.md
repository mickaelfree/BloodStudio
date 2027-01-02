# Écrans de jeu qui ont du style, en Blood

[Sommaire](../README.md#toutes-les-pages)

But : des menus dignes d'un grand jeu Roblox, en une commande, sans dessin à la main ni service payant. Les styles sont originaux : aucun logo, personnage, image ou nom pris ailleurs.

```
studio ui DOSSIER                      la liste des styles et des écrans
studio ui DOSSIER STYLE ECRAN          ajoute ui/ECRAN.ui et son script, dans ce style
studio ui DOSSIER --film ECRAN         images de l'ouverture, du survol, de l'appui et de la fermeture
```

Styles : `arene` (anime, néon, coins coupés, losanges), `grimoire` (fantastique, parchemin, dorures, mana), `pirate` (papier déchiré, cordes, cire), `bonbon` (simulateur, gros contours, couleurs vives), `slime` (gelée qui coule), `chantier` (tôle, bandes jaunes), `bd` (encre et trames), `temple` (pierre en gradins).

Un style se demande avec son petit nom (`boutique`) et s'écrit avec le sien (`ui/Magasin.ui`) : la réponse donne ce nom dans `screen`. Est-il facile à utiliser ? [UX](UX.md) le mesure.

Écrans : accueil, invocation de personnages, boutique, inventaire, pets, quêtes, échange entre deux joueurs, barre du jeu (vie, énergie, niveau), récompense, fin de partie, réglages.

## Ce qui fait la qualité

- Un bouton est fait de couches : ombre, bord, fond en dégradé, motif, reflet, icône, texte. Il a cinq états : repos, survol, appui, attente, refusé.
- Le texte, les prix et les nombres restent de vrais textes, jamais peints dans l'image. Ils tiennent avec des mots longs et de grands nombres.
- La rareté se lit par la forme et le mot, pas seulement par la couleur.
- Ouverture en moins de 0,35 s. Un réglage « moins d'animations » garde tout utilisable.
- Téléphone d'abord : cibles de 44 points au moins, rien sous l'encoche ni sous le pouce qui bouge, puis tablette, PC, manette.
- Le serveur décide des prix, des tirages et des gains. L'écran montre la réponse, il ne la devine pas. Les chances d'un tirage payant sont affichées.

## Images

Dessinées par du Blood (`art/`), en pièces étirables (`SliceCenter`) et en une seule page par style. Roblox ne lit que des fichiers déjà envoyés : leurs numéros sont des réglages vides, et sans eux l'écran reste beau avec `UIGradient`, `UIStroke` et `UICorner` seulement. Rien n'est envoyé sans l'accord du propriétaire.
