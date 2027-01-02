# Kit `tours`

Une défense de tours, jouable dès l'ajout : `studio add MonJeu tours`. Sur la carte :

- `Chemin_1`, `Chemin_2`… : un bloc où le chemin commence, à chaque tournant, et où il finit. La route dessinée entre eux est au jeu.
- `Socle_1`, `Socle_2`… : une place pour une tour. Dans une zone fermée du kit `zones`, elle est fermée aussi.

| | Ouvrir une place | Vague suivante | Fermer |
| --- | --- | --- | --- |
| Clavier, souris | cliquer la place ou sa tour, ou E à côté | N | X |
| Manette | X à côté | Y | B |
| Doigt | toucher la place ou sa tour | bouton | X |

- **Le serveur décide** de l'or, des places, des coups et des vies. Un ennemi n'est pas un objet : c'est une distance sur le chemin. Le serveur ne dit que ses changements (naissance, ralentissement, vie, mort) ; chaque écran calcule la même place par `ToursRegles`.
- **De près** : une demande faite à plus de `Near` + 10 studs de la place (110 au moins) est refusée. Les fonctions de `Tours` pour les scripts n'ont pas cette limite.
- **À plusieurs** : chacun son or et ses tours ; l'or d'un ennemi est partagé selon les coups. Passer l'attente demande plus de la moitié de ceux qui ont une tour. Qui part retrouve ses tours pendant `Away` secondes, puis elles sont vendues pour lui.
- **Gardé d'une visite à l'autre** : la meilleure vague, les victoires, et la monnaie de `Reward` et `WinReward`. L'or de la partie ne l'est pas.
- **Calme** : avec « moins de mouvements », pas de grande lumière ni de rebond.

Un script du jeu parle à `ServerScriptService.Tours` : ses fonctions sont en tête du fichier.

## Mesuré

- Cent ennemis, vingt-quatre tours, un joueur (`kits/tests/tours`, `studio play --count`) : serveur et écran ensemble, 13 000 instructions dans l'image du milieu, 54 000 au pire, pour une limite supposée de 200 000. Quand un deuxième joueur arrive au milieu, une image monte à 191 000, ses deux écrans et le serveur comptés ensemble.
- Vingt joueurs, 240 tours, cent ennemis : 5 300 instructions par écran dans l'image du milieu, 35 000 au pire ; sur le serveur, choisir les cibles en prend 191 000 au pire, pour un serveur qui en fait près de 190 millions par seconde.
- Réglages d'origine, joués par un faux joueur : deux tours seules perdent à la vague 5, dix archers jamais améliorés à la 8 ; un mélange amélioré gagne, seul ou à deux.

## Limites

- Un seul chemin. Les tours et les ennemis sont faits de blocs : pas encore de modèle du jeu à leur place.
- Une seule partie par serveur, pour tous ses joueurs. Qui arrive tard commence avec `Start`, sans rattrapage.
- La portée est vue de haut : la hauteur ne compte pas. Le cercle est plat, il entre dans une colline.
- Pas essayé dans Roblox : vrai téléphone, vraie manette, `StreamingEnabled`, retard du réseau.
