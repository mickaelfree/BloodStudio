# Kit `dialogue`

Le serveur mène la conversation : conditions, prix, cadeaux, ce qui est retenu. L'écran reçoit les répliques à montrer et ne répond que deux choses : « lu », ou le numéro d'un choix proposé. Écrire un dialogue : [`studio dialogue`](../../studio/dialogue/README.md).

- **Un bloc** `Parler_NOM`, ou un marchand `Heros_NOM`, porte le bouton « Talk » : touche, doigt ou manette.
- **`Style`** : `"bandeau"` en bas, ou `"bulle"` au-dessus de qui parle.
- **Passer** va au prochain choix. **Relire** montre les dernières répliques. Les choix ont 1, 2, 3…
- **Partir au milieu** garde la place, même en changeant de serveur : la même réplique revient, rien n'est donné deux fois.
- **À l'abri** : ni blessé, ni poursuivi, `Shelter` secondes au plus. Le même temps doit passer avant un autre abri.

```blood
let Dialogue = require(game.GetService("ServerScriptService").Dialogue)
Dialogue.start(player, "Mia")
Dialogue.on("porte", { player, name => open_the_door(player) })
Dialogue.on_end({ player, name, why => … })
```

## Limites

- Les kits `monnaie`, `quetes`, `cinematique`, `heros` et `ennemis` servent s'ils sont là.
- L'abri arrête les ennemis du kit `ennemis`, et les dégâts que `ForceField` arrête. Un script qui change `Health` lui-même blesse encore.
- Le texte peut se lire d'avance dans un client modifié : il est chez tous les joueurs, pour les langues. Ni les conditions, ni les gains n'y sont.
