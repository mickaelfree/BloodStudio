# Kit `garage`

Un véhicule par joueur, sur les circuits du kit `course`. Le plus court est une fiche : `circuit … vehicule kart` ([studio/game](../../studio/game/README.md)) pose les routes, les temps et la boutique. À la main : `build/studio add JEU garage`, puis `GarageSettings`.

| Dans la carte | Sert à |
| --- | --- |
| `Grille_ID`, l'avant vers -Z | huit places, deux par deux ; le véhicule arrive derrière, et attend le départ freins serrés |
| `Porte_ID_1`, `Porte_ID_2`… | les portes du kit `course` ; on revient à la dernière passée, tourné comme elle |
| `Route…`, `Tremplin…`, `Turbo_…` | ce qui est la route (`Road`). Ailleurs plus de `Off` secondes pendant une course : retour à la dernière porte |
| `Jeton` | une pièce (`Coins`), prise en roulant dessus, rendue après `CoinSeconds` |

```blood
let Garage = require(game.GetService("ServerScriptService").Garage)
Garage.owns(player, "Racer")        // l'a-t-il acheté ?
Garage.give(player, "Racer")        // donné, pour un cadeau ou un achat en Robux
Garage.vehicle(player)              // son modèle
Garage.back(player)                 // à sa dernière porte, ou derrière la grille
```

- **Acheté une fois, gardé** : les véhicules et le choix sont dans la sauvegarde. Un véhicule renommé dans un jeu en ligne : `Before`. Ce qu'on choisit pendant une course arrive après elle.
- **Améliorer** : `Parts` dit ce qu'un article du kit `boutique` ajoute à tous les véhicules ; de deux articles, le meilleur compte.
- **Qui triche ne gagne rien.** Un joueur n'envoie que ses deux pédales et le nom d'un véhicule. Le serveur compte une porte si le joueur est assis dans son véhicule, si ce véhicule y est venu sans saut, et si le temps depuis la porte d'avant est possible. Posé ailleurs, il ne court plus.
- Les véhicules se traversent : à huit sur une route, personne ne bloque personne.

## Ce que le simulateur ne prouve pas

`kits/tests/garage` joue une course, des tricheurs et un retour dans le simulateur, touches du clavier tenues. Le vrai Roblox reste à voir. À faire une fois dans Roblox Studio, avec un jeu fait depuis `tests/game/KartDesDunes.fiche` :

1. Ouvrir `build/KartDesDunes.rbxlx`, **Play**. Le personnage est assis dans le kart derrière la grille, et le suit **sans trembler** : il est soudé à une coque ancrée que le serveur déplace.
2. Avancer sur la grille : le kart se range et reste freiné jusqu'à « 0 ». Faire le tour : la bosse, le saut, un turbo, une épingle. Les roues touchent la route, la caméra suit.
3. Foncer dans un bord de travers, puis de face : on glisse le long, on ne reste pas collé. Sortir de la route : retour à la dernière porte, tourné dans le bon sens.
4. Finir la course en or, en argent ou en bronze, et comparer le temps avec celui de `CourseSettings` : le simulateur est à 4 % près de son calcul, Roblox n'a pas été mesuré.
5. **Test, 2 joueurs** : deux places différentes sur la grille, chacun voit l'autre avancer sans à-coups. Recommencer avec `Incoming Replication Lag` à 0,15.
6. **Émulateur d'appareil**, un téléphone : les deux pédales et les deux flèches, deux doigts à la fois ; le bouton « retour à la route » ne couvre ni le saut ni les pédales. Puis une manette : gâchettes et stick.
7. Dans la console du client, poser le personnage sur la dernière porte : `game.Players.LocalPlayer.Character:PivotTo(workspace:FindFirstChild("Porte_BoucleDesDunes_5", true).CFrame)`. La course s'arrête, rien n'est gagné.
