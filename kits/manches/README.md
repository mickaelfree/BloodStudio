# Kit `manches`

Un salon, un vote, un départ commun, une règle, un podium, et l'on recommence. Seul ou à plusieurs. Le serveur décide de tout : un joueur n'envoie que le numéro de son vote.

Dans la carte :

| Bloc | Rôle |
| --- | --- |
| `Salon` | le sol du salon ; qui s'y tient vote et joue la manche suivante |
| `Podium_1` à `Podium_3` | sur ce sol, les places des trois premiers (au choix) |
| `Manche_ID` | le sol d'une carte ; `ID` est dans `Maps` |
| `Depart_ID_1`, `Depart_ID_2`… | les places de départ (au choix) ; sinon un cercle sur le sol |
| `Cachette_ID_1`… | où l'étoile peut être cachée (au choix), invisibles en jeu |

| Règle | On est éliminé | On gagne | Seul |
| --- | --- | --- | --- |
| `Survive` | par un rocher, annoncé par un rond rouge | en tenant jusqu'au bout | pareil |
| `Hidden` | jamais | en trouvant le joueur caché, ou en restant caché | une étoile à trouver |
| `Last` | en tombant : chaque dalle touchée s'en va | en restant le dernier | tenir jusqu'au bout |
| `Lava` | sous la lave | en restant le dernier, ou au-dessus à la fin | pareil |
| `Potato` | quand elle éclate dans ses mains | en restant le dernier | la porter au rond vert, de plus en plus vite |

`Lava` a besoin d'une carte où l'on grimpe, `Last` d'un sol plat sans rien au-dessus : le dire dans `Rules` de la carte. La carte d'exemple a les deux.

Une règle à soi, dans un script du serveur, puis une ligne de même `Id` dans `Rules` :

```blood
let Manches = require(game.GetService("ServerScriptService").Manches)
Manches.add_rule("Race", Table {
    turn: { round, passed =>
        for (player, _) in round.here {
            let root = round.root(player)
            if root && root.Position.Z < -200 { return round.win([player]) }
        }
    },
})
```

Les autres fonctions d'une règle sont en tête de `ManchesRegles`.

- **Un départ ne bloque rien.** Le caché part : une étoile prend sa place. Le porteur part : la patate va à un autre. Il ne reste personne : le salon reprend.
- **Éliminé** : retour au salon, avec « Watch » pour suivre ceux qui jouent.
- **Triche** : aller plus vite que la course ramène en arrière ; sortir de la carte ou rester en l'air élimine.
- **Manette** : croix gauche, haut, droite pour les trois cartes du vote et pour changer de joueur suivi. Le stick continue de faire marcher.
- **Calme** : avec `MoinsAnimations` ou le réglage de l'appareil, le mot du milieu et la patate ne bougent plus. Rien ne clignote.

## Limites

- Un tricheur sait où est le caché : Roblox donne la place de tous les personnages à chacun.
- Un téléporteur du jeu (bouton du kit `zones`…) est défait pendant une manche.
- Avec `StreamingEnabled`, une carte loin du salon peut manquer à qui regarde.
- Le simulateur n'a ni chute ni croix de manette : tomber d'une dalle et la croix sont à essayer dans Roblox Studio.
