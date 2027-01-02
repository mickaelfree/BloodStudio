# Kit `vehicule`

Trois morceaux : `Vehicule` bouge les pièces d'un modèle (viser, reculer, rouler) ; `VehiculeConduite` le fait conduire, et voler ; `VehiculeTir` fait tirer ses tourelles.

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
Conduite.put(model, place)        // le pose ailleurs, à l'arrêt, avec son conducteur
```

- **Le serveur décide.** Un joueur n'envoie que deux nombres de -1 à 1. La vitesse, les murs, les chutes et la place sont calculés par le serveur. Qui conduit voit son véhicule partir tout de suite, par la même loi (`VehiculeRoute`), puis se rapproche sans à-coup de ce que dit le serveur. Les autres le voient un dixième de seconde plus tard.
- **Sortir** : le véhicule freine, puis pose le joueur à côté, là où rien ne gêne. La vitesse de marche et le saut ne sont jamais touchés : rien à rendre, même si un autre kit les change pendant le trajet.
- **Avec `zones`** : une barrière ouverte laisse passer le véhicule de qui l'a ouverte, et arrête celui des autres ; le bouton « Aller » emmène le véhicule et son conducteur.
- **Retourné** : remis droit après `Upside` secondes. **Tombé** : il revient avec son conducteur au dernier bon sol ; deux fois en six secondes, à sa place de départ.
- **Garé, il ne coûte rien** : les boucles ne tournent que si un véhicule bouge ou a un conducteur.
- **Avec `mouvements`** : un modèle qui a aussi les `Attachment` `Poignee` et `Marche` est monté et quitté avec le mouvement. Sans elles, on s'assoit d'un coup.
- **Il vole** : attribut `Fly` du modèle, la vitesse à laquelle il quitte le sol (`Drive.Fly` pour tous). En l'air, avancer monte, ne rien toucher tient la hauteur, reculer descend ; il se pose en descendant sur un sol. `Lift` : studs par seconde en montée ; `Ceiling` : au plus haut, depuis le sol quitté ; `Away` : plus loin, il est ramené. Tout ce qu'il touche en l'air est un mur.
- **Un char** : attribut `Spot` à `true` (ou 1), il tourne sur place. Une pièce `Tourelle1` avec les attributs `Arc` et `Cap` et une `Attachment` `Bouche1` : elle suit ce que le conducteur regarde, et tire au clic, à R1, ou au bouton à l'écran. Le serveur décide qui est touché ; avec le kit `ennemis`, il passe par lui. Réglages dans `Gun` : `Reload`, `Range`, `Radius`, `Damage` ; un attribut du même nom sur le modèle le change pour lui seul. Les modèles de `studio familles vehicules` ont tout cela.

## Ce qu'un jeu ajoute, sans changer ce kit

Dans un script du jeu (`code/server/`), après `let Conduite = …` comme plus haut. La règle commune est dans [kits/README.md](../README.md#brancher-un-kit-sans-le-modifier).

| Pour… | Écrire |
| --- | --- |
| un permis, un ticket, une équipe | `Conduite.add_rule({ player, model => return if player.GetAttribute("Licence") { true } else { "You need a licence" } })`. Demandé à l'entrée, puis deux fois par seconde : qui n'a plus le droit freine et sort |
| un son de moteur, un phare, un compteur | `Conduite.on_enter({ player, model => … })` ; l'attribut `Pace` du modèle est sa vitesse, lisible aussi chez les joueurs |
| payer à la distance, une quête « roule 1000 » | `Conduite.on_exit({ player, model, studs => … })` |
| des dégâts contre un mur | `Conduite.on_crash({ player, model, speed => if speed > 30 { … } })` |
| une pénalité de chute | `Conduite.on_rescue({ player, model => … })` |
| un turbo, une pente glissante | `Conduite.boost(model, 1.8, 2)` : 1,8 fois plus vite, deux secondes |
| un moteur amélioré | `model.SetAttribute("Speed", 80)`, tout de suite, même en route ; de même `Power`, `Brake`, `Turn`… |
| une panne d'essence | `model.SetAttribute("Speed", 0)` et `Back` à 0 : il roule sur son élan, puis s'arrête |
| un autre mot pour monter | l'attribut `Enter` du modèle, avant qu'il entre dans la carte |
| d'autres pédales au doigt | `Screen: false`, puis `VehiculeTouches.press("Ahead", "my button", 1)` dans un script du joueur |

**Avec `course`, ou un autre kit** : deux attributs du joueur, et rien d'autre. `Boost`, écrit par qui accélère (un bloc `Turbo_` de `course`), multiplie la vitesse du véhicule qu'il conduit, et disparaît à la fin. `DriveSpeed`, écrit ici, est la vitesse que son véhicule peut atteindre ; les portes de `course` s'en servent pour savoir qui triche. Sans véhicule, il n'existe pas.

`Conduite.allow = …` marche encore, mais n'a qu'une place : le deuxième script effacerait le premier.

Ce qui manque : des passagers. Un seul joueur par véhicule.

## Ce que le simulateur ne sait pas dire

- **Un avion** ne penche que pour l'œil : pas de portance, pas de décrochage. Le vol est joué dans le simulateur, jamais encore dans le vrai Roblox ni au doigt.
- **Ce n'est pas la physique de Roblox.** La coque est ancrée et déplacée par le kit : pas de poids, pas de suspension, pas de tonneau. Elle ne pousse ni caisse, ni joueur, ni autre véhicule : elle s'arrête contre ce qui a une collision, et passe à travers les personnages.
- Les murs sont vus par des rayons, sur trois lignes et à deux hauteurs. Un poteau plus mince que l'écart entre deux lignes peut passer entre elles.
- Le simulateur n'a ni chute, ni soudure : l'essai fait suivre le personnage lui-même. Qu'un personnage soudé à une coque ancrée la suive sans trembler est à voir dans Roblox Studio.
- La douceur est mesurée avec 0,15 s de retard du réseau, sans pertes ni retard qui varie.
- Les pédales à l'écran ont été pressées une fois dans une partie ouverte ; `play` ne sait pas tenir un doigt, ni un stick ou une gâchette à moitié. Deux doigts à la fois, un vrai téléphone et une vraie manette sont à essayer.
- La caméra qui tourne suppose que celle de Roblox repart de sa dernière direction.
- Avec `StreamingEnabled`, mettre `ModelStreamingMode` à `Atomic` sur le modèle.
- Un modèle de beaucoup de pièces : n'ancrer que la coque. Roblox bouge alors le reste par les joints, et une seule place voyage par véhicule.
