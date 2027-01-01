# enligne : changer un prix en ligne, sans republier le jeu

```sh
studio add games/NOM enligne
studio enligne games/NOM ajoute prix_bottes 'BoutiqueSettings.Items[Boots].Price' 10 200   # une fois, puis publier le jeu
studio enligne games/NOM                            # le fichier, Roblox et le brouillon, côte à côte
studio enligne games/NOM change prix_bottes 50      # montre ; la réponse donne la commande du oui
studio enligne games/NOM publie                     # montre ; --doux : en 15 minutes
studio enligne games/NOM rend                       # montre ; défait la dernière publication, ou toutes celles après une VERSION
studio enligne games/NOM jette | retire NOM | historique
```

**Rien ne part sans `--yes RÉVISION`**, le mot de ce qui vient d'être montré. Si une valeur, le brouillon ou la version a changé depuis, rien ne part. `change` n'écrit qu'un brouillon, que les joueurs ne voient pas ; `publie` et `rend` changent le jeu des joueurs. `--json` pour une machine. Sorties : 0 fait ou montré ; 1 Roblox ou le réseau ; 2 à corriger.

Une valeur hors des bornes, d'un autre type ou à virgule là où il faut un entier est refusée ici, et une seconde fois par le jeu.

## Deux valeurs

Dans `EnligneSettings` : `Tests: [Table { Id: "bottes", Key: "prix_bottes", Share: 50 }]`, à publier une fois. Puis :

```sh
studio enligne combien 5 20                         # 5 % le font ; voir un changement d'un cinquième : combien de joueurs
studio enligne games/NOM essai bottes 30            # puis publie : la moitié des joueurs a 30
studio enligne games/NOM resultat bottes            # B gagne, A gagne, pareil, on ne sait pas, partage faussé, pas reçu
studio enligne games/NOM essai bottes fin           # puis publie
studio enligne juge 2000 400 2030 610 12            # le même calcul, avec des nombres à soi
```

- **Qui reçoit quoi** : le numéro du joueur et le nom de l'essai. La même moitié chaque jour et sur chaque serveur, sans rien garder. Un autre essai fait d'autres moitiés.
- **Qui est compté** : chaque joueur qui vient pendant l'essai, une fois. Le but, c'est un script qui le dit : `Boutique.on_get({ player, item => if item.Id == "Boots" { Enligne.done(player, "bottes") } })`.
- **Quand conclure** : après sept jours entiers et cent joueurs de chaque côté. On peut regarder tous les jours : l'intervalle est fait pour cela (Waudby-Smith et autres, arXiv 2103.06476, aussi chez GrowthBook). Le prix : à peu près deux fois plus de joueurs qu'un calcul qu'on ne regarde qu'une fois.
- Une vente de plus n'est pas un gain de plus : un prix plus bas vend presque toujours davantage. Compter aussi ce qui est gagné.
- La valeur d'un essai en cours ne se change pas : ce serait mélanger deux essais.

Ce n'est pas l'outil Experiments de Roblox, qui se règle sur son site et n'a pas d'adresse publique pour un programme.

## Dans le jeu

Le kit est `kits/enligne`. Sans réponse de Roblox, ou avec une valeur absurde, la valeur du fichier reste ; après une panne, la dernière connue. Un prix plus haut est à l'écran dix secondes (`Grace`) avant d'être payé ; un prix plus bas vaut tout de suite. Essayer sans Roblox : `config prix_bottes 50` dans une partie, `config prix_bottes -`, `config off`, `config on`.

## La clé

Trouvée par [`compte`](../compte/README.md), donnée par un tuyau. `universe:read` pour voir, `universe:write` pour changer ; `studio compte essaie JEU` dit si elle les a. Le jeu doit être lié (`studio compte lier`).

## Preuves

`bash tools/build-tools.sh enligne stats`, puis `cd studio && blood test enligne verdict stats`. Le vrai programme et le vrai curl, puis le client HTTPS en Blood, devant un faux Roblox (`faux/`) : toute la vie d'un prix, réponse perdue, demande perdue, brouillon changé par un autre entre deux pas, clé refusée ou sans droit. La clé est cherchée dans chaque réponse et chaque fichier du jeu. Trois fois mille essais sans effet, regardés chaque soir pendant trente jours : moins de 5 % de fausses victoires, quand l'intervalle habituel en donne plus de 10 %. Le kit : `studio proof kits/new\ try\ enligne`.

**Jamais essayé avec le vrai Roblox.** Adresses lues le 1er janvier 2027 dans github.com/Roblox/creator-docs (`cloud/guides/configs.md`, `reference/cloud/openapi.json`, notées BETA). À confirmer :

- le nom du champ qui protège le brouillon : `draftHash` dans la référence, suivi ici, `previousDraftHash` dans le guide. S'il était ignoré, un changement fait par un autre au même instant ne serait vu qu'à la relecture ;
- `rend` recalcule les valeurs d'avant au lieu d'appeler `restore`, dont les deux pages ne disent pas la même chose ;
- le temps avant qu'une publication se lise : au-delà d'un instant, la réponse dit d'attendre une minute ;
- les conditions par pays ou par langue ne sont ni montrées ni changées.
