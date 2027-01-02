# Décor vivant

Un mot sous un bloc le fait bouger, éclairer, brûler ou sonner. Les mêmes mots dans une carte (`.scene`), un modèle et une [pièce](../prefab/README.md). Un seul lecteur : ce paquet.

```
add Foyer -8 1 2 2 1 2
feu petit
add Porte -20 3 4.5 4 5 0.6
ouvre 90 quand bouton "Entrer" reste 4
add Moyeu 0 18 5 1.6 1.6 2.4
tourne Z 5
add Aile 0 23 5 0.5 10 0.4
suit Moyeu
```

Ce qui bouge est joué par le kit `decors` : `build/studio add JEU decors`. Sans lui, `studio check` le dit. Un port entier, soixante-dix lignes : `exemples/Port`. Douze décors prêts : `kits/decors/vivants`.

## Ce qui bouge

Un seul mouvement par objet ; le dernier écrit gagne.

| Mot | Sens |
| --- | --- |
| `tourne Y 12` | 12 tours par minute autour de X, Y ou Z ; un nombre négatif va dans l'autre sens |
| `tourne Y 30 en 0.5 pause 1` | 30 degrés en une demi-seconde, puis une seconde d'attente : un rouage, une trotteuse |
| `balance 8 3` | 8 degrés de chaque côté, aller et retour en 3 secondes ; `X`, `haut` : autour de son bord du haut |
| `va 0 10 0 en 4` | 10 studs plus haut en 4 secondes, une pause, puis retour ; il porte qui est dessus. `boucle` : repart du début, `disparait` : sans qu'on voie le retour |
| `flotte 0.5` | monte et descend d'un demi-stud, comme sur l'eau |
| `ouvre -90 gauche` | s'ouvre autour d'un bord : `gauche droite haut bas devant derriere`. Un couvercle (`derriere`) se lève avec un nombre positif |
| `suit Moyeu` | bouge avec son voisin `Moyeu` ; `droit` : sans pencher, comme une nacelle |

En plus : `decale 0.5` (secondes d'avance), `sec` (sans adoucir), `pousse` (repousse le joueur touché).

Quand : `quand proche 12`, `quand touche`, `quand bouton "Ouvrir"`, `quand zone Mine` (kit `zones`), `quand script`. `reste 5` : se referme cinq secondes après. Dans une pièce, le mouvement d'un `groupe` tourne autour de sa place.

## Ce qui habille

| Mot | Objets Roblox |
| --- | --- |
| `lampe chaude 16 0.8` | `PointLight` : ton (`chaude froide douce`, ou une couleur), portée, force ; `ombre` |
| `feu petit` | `Fire` et une lumière qui tremble ; `petit moyen grand`, une couleur |
| `fumee`, `etincelles` | `Smoke`, `Sparkles` |
| `cascade 12` | deux `ParticleEmitter` : l'eau qui tombe de 12 studs, l'embrun à son pied |
| `son Vagues 40` | `Sound` en boucle, entendu jusqu'à 40 studs ; le numéro vient de `sounds/Vagues.sound`, ou du fichier `sounds/Vagues.wav` ; `unefois` : se tait jusqu'à ce qu'un script appelle `Bloc.Son.Play()` |
| `enseigne dos "Forge" or` | `SurfaceGui` et son texte ; `face dos gauche droite dessus dessous` ; lu par `studio lang` |
| `affiche quai face` | `Decal`, avec le fichier `images/quai.png` ([contenus](../contenus/README.md)), ou le numéro d'une image déjà sur Roblox |
| `echelle`, `traversable` | le bloc devient un `TrussPart` ; on passe au travers |
| `sans lampe` | enlève ce mot d'un objet d'une pièce |

Chaque mot existe en anglais : `spin swing glide float open follow lamp fire sparks smoke waterfall sound sign poster ladder passable without`. Une ligne fausse donne une ligne juste : `light 12 1` répond « Écrire par exemple : lampe chaude ».

## Comment c'est joué

- Le mouvement est un attribut `Vivant` sur l'objet. Chaque joueur calcule la place à l'heure du serveur : même heure, même place, sans message, même pour qui arrive en retard.
- Ouvrir est décidé par le serveur seul. Il mesure lui-même qui est proche. À la fin du mouvement il met aussi les vrais blocs à leur place.
- Un joueur peut ouvrir une porte sur son propre écran ; s'il la traverse, le serveur le remet devant. Cela vaut pour `quand bouton`, `script` et `zone`.
- Au loin, un objet bouge une image sur quatre, puis dort : `Moves` dans `DecorsSettings`. Ce qui attend ne coûte rien. 24 lampes allumées au plus par joueur, les plus proches : `Lamps.Near`.
- « Moins de mouvements » (kit `reglages`, ou Roblox) arrête les décors que l'on traverse. Ce qui porte ou qui s'ouvre continue.
- Un script du jeu : `require(ServerScriptService.Mecanismes).open(objet, true)`. Pour arrêter le temps de tout le décor : `DecorArret` et `DecorPerdu` sur Workspace, voir `Vivant.hour`.

## Mesures

Cinquante roues près du joueur, cent cinquante au loin : 40 600 instructions par image, sur les 200 000 que `studio play --count` permet. Une place de Roblox n'a pas été essayée.

Le décor de `games/HorlogeFolle`, refait avec ces mots dans une copie : `Rouages` et `Mecanisme` passent de 413 à 260 lignes, et plus aucune ne calcule une place à chaque image ; restent le cadran, les annonces et les douze coups. Ses douze parties passent. Une image coûte 8 800 instructions au lieu de 6 800. Les coucous sortent plus longtemps qu'avant : `va` n'a pas d'aller et de retour de durées différentes.

## Limites

- Le serveur ne déplace pas ce qui ne s'arrête jamais. Un ennemi dirigé par le serveur ne monte pas sur un plateau qui va et vient.
- Plus de 60 studs en un cinquième de seconde passe pour un déplacement voulu par le jeu : la garde des portes ne le voit pas.
- `groupe` et `piece` prennent les mouvements ; `lampe`, `feu` et les autres vont sous un bloc.
- Un jeu sans `//! luau` du tout n'a pas de kit, donc pas de mouvement.
- Dans l'image d'un instant (`studio replay --at`), une enseigne est écrite trop petit et étirée. Roblox règle la taille lui-même.

GPL-3.0-only.
