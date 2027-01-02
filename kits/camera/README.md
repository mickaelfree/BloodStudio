# Kit `camera`

Des vues décrites dans `CameraSettings.Views`, d'après l'idée de Phantom Camera et de Cinemachine. Aucun code n'en vient.

1. Poser un bloc plat `Vue_Cote` sur la carte : le joueur est vu de côté tant qu'il est au-dessus. Le bloc ne se voit pas dans le jeu.
2. `fixed` demande un bloc `Oeil_NOM` ; `rail`, des blocs `Rail_NOM_1`, `Rail_NOM_2`…
3. Un bloc déjà sur la carte sert aussi de zone : `Where: ["Arene"]`. Une vue pour tout le jeu : `Always: "Cote"`.

| `Kind` | La caméra |
| --- | --- |
| `shoulder` | derrière l'épaule ; le joueur la tourne |
| `first` | dans les yeux ; `LeftAlt` rend la souris |
| `top`, `side` | au-dessus, de côté ; `Turn` choisit la direction |
| `rail` | glisse le long d'une ligne |
| `fixed` | ne bouge pas, suit du regard |
| `group` | recule pour garder tout le monde dans l'image, même sur un téléphone tenu droit |

```blood
let Camera = require(script.Parent.CameraVues)          // chez le joueur
Camera.on("Cote")
Camera.off("Cote")
Camera.shake(0.5)                                       // en degrés ; plusieurs coups font une seule secousse
player.SetAttribute("Vue", "Cote")                      // depuis le serveur ; "" pour finir
```

L'attribut `CameraVue` du joueur dit, chez lui, la vue montrée.

## Un seul propriétaire

La caméra reste en mode `Custom`. À chaque image, le kit rend celle de Roblox (priorité 198), Roblox la tourne avec la souris, le doigt ou le stick (200), puis le kit dessine sa vue par-dessus (201). Si son script s'arrête, l'image suivante est celle de Roblox, et le joueur regarde là où il regardait.

- Rendue aussi : à la mort, devant une fenêtre (`OpenPanel`), quand on regarde un autre joueur.
- Une caméra `Scriptable` (kit `cinematique`) n'est pas touchée ; la vue revient après la scène.
- Un kit qui mène lui-même la caméra écrit l'attribut `CameraPrise` du joueur, puis le retire. `tir` est déjà reconnu, par `TirIn` (`Leaders`).
- `attaques` et `ressenti` passent par `Camera.shake` quand ce kit est là.

« Moins de mouvements » : plus de secousse, plus d'avance, et les passages deviennent des coupes.

## Limites

- Personne ne tient de souris dans une partie. Une doublure tourne la caméra (`kits/tests/camera/code/client/Roblox.blood`), écrite d'après ce que fait le `PlayerModule`. À essayer une fois dans Roblox Studio : souris tenue en première personne, doigt, stick.
- `Vue_1` et `Vue_2` sont au kit `cinematique` : ne pas nommer une vue par un nombre.
- Un mur passe avant la douceur : la caméra se rapproche d'un coup, et s'éloigne doucement. Les vues `side`, `rail`, `fixed` et `group` ne regardent pas les murs.
- Pendant un passage, l'image peut traverser un mur.
- Avec `StreamingEnabled`, un `Oeil_` ou un `Rail_` trop loin du joueur peut manquer : la vue est alors laissée de côté, avec un avis dans la console, et essayée de nouveau quand le joueur revient sur le bloc.
- Coût, compté dans le simulateur : rien à chaque image sans vue, environ 1 300 instructions avec une, sur les 200 000 admises.
