# Kit `vehicule`

Deux morceaux : `Vehicule` bouge les pièces d'un modèle (viser, reculer, rouler) ; `VehiculeConduite` le fait conduire.

Pour qu'un modèle se conduise : le tag `Conduire`, une `PrimaryPart` (la coque, l'avant vers -Z) et une `Attachment` nommée `Place`, sur le plancher sous le conducteur. C'est tout.

| | Avancer, reculer | Tourner | Sortir |
| --- | --- | --- | --- |
| Clavier | W S, flèches | A D, flèches | saut |
| Manette | gâchettes, à moitié aussi | stick gauche, croix | B, ou saut |
| Doigt | deux pédales à droite | deux flèches à gauche | X |

Roblox nomme les touches par leur place : W A S D sont Z Q S D sur un clavier français. Au doigt, le stick et le saut de Roblox sont cachés pendant la conduite, puis rendus.

```blood
let Conduite = require(game.GetService("ServerScriptService").VehiculeConduite)
Conduite.give(model, player)      // le sien : personne d'autre ne le conduit
Conduite.ride(player, model)      // le fait monter
Conduite.leave(player)            // freine, puis le fait sortir à côté
Conduite.put(model, place, yaw)   // le pose ailleurs, à l'arrêt, avec son conducteur ; yaw au choix, en radians
Conduite.hold(model, true)        // freins serrés, comme sur une grille de départ ; false le libère
```

- **Le serveur décide.** Un joueur n'envoie que deux nombres de -1 à 1. La vitesse, les murs, les chutes et la place sont calculés par le serveur. Qui conduit voit son véhicule partir tout de suite, par la même loi (`VehiculeRoute`), puis se rapproche sans à-coup de ce que dit le serveur. Les autres le voient un dixième de seconde plus tard.
- **Sortir** : le véhicule freine, puis pose le joueur à côté, là où rien ne gêne. La vitesse de marche et le saut ne sont jamais touchés : rien à rendre, même si un autre kit les change pendant le trajet.
- **Avec `zones`** : une barrière ouverte laisse passer le véhicule de qui l'a ouverte, et arrête celui des autres ; le bouton « Aller » emmène le véhicule et son conducteur.
- **Retourné** : remis droit après `Upside` secondes. **Tombé** : il revient avec son conducteur au dernier bon sol ; deux fois en six secondes, à sa place de départ.
- **Le changer en route** : les attributs `Speed`, `Power`, `Turn`… du modèle sont relus dès qu'ils changent, par le serveur et par qui conduit. Un turbo, un moteur acheté.
- **Ne jamais descendre** : `Exit: false`, pour un jeu où tout se conduit. Le kit `garage` donne un véhicule à chaque joueur, les vend et juge une course.
- **Garé, il ne coûte rien** : les boucles ne tournent que si un véhicule bouge ou a un conducteur.
- **Avec `mouvements`** : un modèle qui a aussi les `Attachment` `Poignee` et `Marche` est monté et quitté avec le mouvement. Sans elles, on s'assoit d'un coup.
- Un char : attribut `Spot` à `true`, il tourne sur place. Le jeu garde la tourelle (`Vehicule.goal`, `Vehicule.step`) : la conduite n'écrit que la coque, les roues et le volant.

## Ce que le simulateur ne sait pas dire

- **Ce n'est pas la physique de Roblox.** La coque est ancrée et déplacée par le kit : pas de poids, pas de suspension, pas de tonneau. Elle ne pousse ni caisse, ni joueur, ni autre véhicule : elle s'arrête contre ce qui a une collision, et passe à travers les personnages.
- Les murs sont vus par des rayons, sur trois lignes et à deux hauteurs. Un poteau plus mince que l'écart entre deux lignes peut passer entre elles.
- Le simulateur n'a ni chute, ni soudure : l'essai fait suivre le personnage lui-même. Qu'un personnage soudé à une coque ancrée la suive sans trembler est à voir dans Roblox Studio.
- La douceur est mesurée avec 0,15 s de retard du réseau, sans pertes ni retard qui varie.
- Les pédales à l'écran ont été pressées une fois dans une partie ouverte ; `play` ne sait pas tenir un doigt, ni un stick ou une gâchette à moitié. Deux doigts à la fois, un vrai téléphone et une vraie manette sont à essayer.
- La caméra qui tourne suppose que celle de Roblox repart de sa dernière direction.
- Avec `StreamingEnabled`, mettre `ModelStreamingMode` à `Atomic` sur le modèle.
- Un modèle de beaucoup de pièces : n'ancrer que la coque. Roblox bouge alors le reste par les joints, et une seule place voyage par véhicule.
