# Kit `clients`

Des personnes entrent, font la queue, demandent une ou plusieurs choses avec une image et un temps. Un joueur prend, transforme, assemble et sert. Vite et bien paie plus ; trop tard, le client repart.

Cinq métiers, une seule carte : `Trade: "restaurant"`, `"hospital"`, `"garage"`, `"shop"` ou `"salon"` dans `ClientsSettings`. Objets, postes et demandes sont dans `ClientsMetiersSettings` : changer un métier, ou écrire le sien sous un nouveau nom.

| Bloc de la carte | Ce qu'il est |
| --- | --- |
| `Poste_ID` ou `Poste_3` | un poste du métier, par son Id ou son rang ; deux blocs du même nom font deux postes |
| `Comptoir` | une place où l'on sert, autant qu'on veut |
| `File_Clients` | un bloc long : la queue, qui commence du côté des comptoirs |
| `Entree_Clients` | où l'on entre et ressort |

- **Un seul bouton** : E, le bouton X de la manette, ou le doigt sur le bouton montré. Il dit ce qu'il fait ; il n'est pas là quand il ne sert à rien.
- **À plusieurs** : un objet posé n'est qu'à son joueur pendant `Mine` secondes, puis à tous, ou tout de suite s'il part. Chacun de ceux qui ont aidé est payé. Un poste amélioré l'est pour qui l'a payé, même si un autre s'en sert avant ou après lui.
- **Le serveur décide** : distance, vie, mains, temps, prix. Un client modifié ne peut que presser un bouton ou demander un niveau.
- **Gardé** : étoiles, clients servis, niveaux des postes. Pas gardé : ce qui est dans les mains et sur les postes.
- **Calme** (réglage du jeu ou de l'appareil) : personne ne saute, les gains ne montent pas.

```blood
let Clients = require(game.GetService("ServerScriptService").Clients)
Clients.on_serve({ player, wants, stars, gained => … })   // pour une quête, un album
Clients.rush(30)                                          // une heure de pointe maintenant
```

## Limites

- Les personnes vont tout droit : ne rien mettre entre l'entrée, la queue et les comptoirs. Elles ne bousculent pas les joueurs.
- Les postes se lisent au démarrage du serveur. Un poste ajouté ensuite n'est pas vu.
- Une seule boutique par serveur, pour tous les joueurs. Les demandes suivent le joueur du plus haut niveau.
- Améliorer un poste se paie toujours dans la première monnaie, même si `Money` en donne une autre.
- Essayé dans le simulateur seulement : un vrai téléphone, une vraie manette, le bouton de Roblox et la charge de huit joueurs restent à essayer.
