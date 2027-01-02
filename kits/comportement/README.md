# Kit `comportement`

Un personnage se conduit d'après quelques lignes, dans `code/shared/ComportementSettings.blood` :

```
garde: [
    "garder Pont 45",
    "si vie < 30 %, jusqu'au bout : fuir vers Camp puis se soigner",
    "si voit un joueur à moins de 25 : attaquer",
    "sinon : patrouiller A B C",
],
```

Dans la carte, un bloc `Conduite_garde` est la place d'un corps, un bloc `Lieu_Pont` celle du mot `Pont`. Les deux sont cachés en jeu. Sans `Lieu_Pont`, le bloc `Pont` de la carte sert.

**La règle.** De haut en bas, la première ligne possible est faite ; tout est redemandé cinq fois par seconde. Ce qui compte le plus vient donc en premier : `si un joueur à moins de 30 : suivre` au-dessus de `si vie < 30 % : fuir` empêche de fuir. `studio comportement JEU PARTIE` le dit.

Le corps, la vie, les coups et le chemin viennent du kit `ennemis` : rien n'en est refait ici.

## Les mots

Avant les conduites :

| | |
| --- | --- |
| `garder LIEU [45]` | ne compte que les joueurs à moins de 45 studs de ce lieu (40 sans nombre) ; y revient quand il n'a rien à faire |
| `corps Brute` | le genre de `EnnemisSettings` ; sans lui, un genre qui marche |
| `paisible` | ni attaqué, ni attaquant |
| `groupe Meute` | ceux qui s'entendent appeler et partagent une mémoire ; sans lui, tous ceux de la même conduite |
| `vitesse 1.2` | fois celle du corps |

Après `si` :

| | |
| --- | --- |
| `un joueur à moins de 30`, `à plus de` | le plus près, même derrière un mur |
| `voit un joueur [à moins de 30]` | devant lui, sans mur ; à moins de 6 studs, il le sent |
| `entend un joueur [à moins de 15]` | un joueur qui bouge, ou un bruit du jeu (`Comportement.noise`) |
| `vie < 30 %`, `vie > 50 %` | |
| `touché` | il y a moins de trois secondes |
| `appelé` | un autre du groupe a fait `appeler`, il y a moins de dix secondes |
| `un ami à moins de 15` | du même groupe |
| `à moins de 5 de Camp`, `à plus de 5 de Camp` | |
| `porte [Caisse]` | |
| `retient alerte`, `groupe retient alerte` | sa mémoire, celle du groupe |

`pas` devant une condition la retourne ; `et`, `ou` les joignent, `et` d'abord.

Après la condition, ou après `sinon`, séparés par des virgules :

| | |
| --- | --- |
| `repos 8` | pas de nouveau avant 8 secondes |
| `au plus 5` | s'arrête après 5 secondes ; avec `repos`, sinon il recommence aussitôt |
| `3 fois` | répète |
| `jusqu'au bout` | la condition ne sert qu'à commencer. Sans ces mots, elle doit rester vraie : `si entend un joueur : chercher` s'arrête dès que le bruit cesse |

Après `:`, joints par `puis` (l'un après l'autre) ou `et` (en même temps) :

| | |
| --- | --- |
| `suivre [6]` | s'arrête à 6 studs |
| `fuir [40]`, `fuir vers Camp` | jusqu'à 40 studs du joueur, ou jusqu'au lieu |
| `patrouiller A B C` | sans fin ; reprend où il en était |
| `flâner [15]` | un endroit au hasard, puis une pause |
| `aller Camp`, `attendre [2]`, `attendre 2 à 4`, `regarder [1]` | |
| `se cacher [3]` | derrière un mur à moins de 24 studs, et y reste 3 secondes |
| `appeler [40]` | ceux du groupe à moins de 40 studs |
| `attaquer` | le kit `ennemis` poursuit et frappe |
| `attaquer orbe` | une attaque du kit `attaques` |
| `chercher` | va où il a vu ou entendu quelqu'un pour la dernière fois |
| `prendre Caisse [Depot]`, `poser [Depot]` | porte un bloc de ce nom ; ce qui est posé à un lieu s'y range, et n'est repris qu'en nommant ce lieu |
| `travailler Forge 5` | y va et y reste 5 secondes, puis `Comportement.on_work` |
| `dire salut`, `dire "Halte !"` | une bulle ; `salut` est dans `Words`, que `studio lang` traduit |
| `se soigner [100]` | jusqu'à 100 % ; toute la vie en dix secondes |
| `retenir alerte [10]`, `oublier alerte`, `groupe retenir alerte 10` | |
| `faire ronde` | une autre conduite, à cet endroit |

Un bloc de lignes se met plus à droite, sous un `si … :` ou un `sinon :`. Sous `au hasard :`, un nombre devant chaque ligne est sa part :

```
"sinon :",
"    au hasard :",
"        3 : flâner 12 puis attendre 1 à 3",
"        1 : attendre 2",
```

Une faute est dite avec sa ligne, et la conduite entière est refusée. Un mot à soi : `Comportement.condition` et `Comportement.action`, en tête de `code/server/Comportement.blood`.

## Savoir pourquoi

```
studio comportement JEU                    les lignes, et leurs fautes
studio comportement JEU PARTIE             ce que chaque corps a fait, et les lignes qui n'ont servi à personne
studio comportement JEU PARTIE --at 12.5   la ligne en cours, et pourquoi pas celles d'avant, avec une image
```

Dans un script : `Comportement.why(corps)`. Rien de cela ne coûte tant qu'on ne le demande pas.

## Ce que cela coûte

Tout ce que fait le serveur dans son image la plus lourde, en instructions, naissance des corps comprise (un par image). Une image dure un trentième de seconde.

| Cinquante corps à la fois | image la plus lourde | image du milieu |
| --- | --- | --- |
| terrain ouvert : patrouiller, suivre, fuir | 5 400 | 3 100 |
| les mêmes, un mur de 30 studs en travers | 8 200 | 4 600 |
| les mêmes, avec une recherche par lieu (voir Limites) | 6 600 | 4 000 |
| `loup` : tous attaquent le même joueur | 7 500, dont 6 000 du kit `ennemis` | 3 200 |
| cinquante ennemis sans conduite | 3 800 | 1 200 |

Les rayons ne sont pas comptés, comme dans `kits/ennemis/README.md`. Lire les conduites au démarrage : 2 000 chacune.

Au-delà d'une vingtaine de corps, chacun décide et avance moins souvent : à cinquante, deux décisions et trois pas par seconde environ, au lieu de cinq et dix.

## Les kits qui décident déjà

Aucun ne gagne à passer par ici ; chacun garde sa façon.

| Kit | Ce que dirait une conduite | Mesuré |
| --- | --- | --- |
| `ennemis` | une ligne, `si un joueur à moins de 30 : attaquer` | cinquante corps : image la plus lourde de 3 800 à 5 200, toute la partie de 880 000 à 1 330 000. Pour un ennemi simple, son genre suffit |
| `boss` | marcher, prévenir, frapper, se reposer | pas mesuré : ses phases et ses coups sont déjà des lignes de réglages ; le reste (vie par joueur, zone au sol, parts de chacun) n'est pas une décision |
| `clients` | entrer, attendre, demander, partir | sa boucle entière coûte 200 à 270 par image ; un corps qui marche en coûte à lui seul autant |

## Limites

- Derrière un mur, chaque corps qui patrouille fait sa propre recherche de chemin : `Ennemis.walk` ne prend pas encore le nom du lieu. Le kit le donne déjà en quatrième valeur ; deux lignes de `Ennemis.blood` suffisent.
- L'orbe ou la flèche d'un corps blesse aussi les autres ennemis : `attaques` ne connaît pas de camp pour eux.
- Un genre donné par `Kinds` garde `Sight` et `Leash` de `EnnemisSettings` : `attaquer` ne voit pas plus loin.
- Un corps qui n'approche plus de son but pendant huit secondes renonce, et la ligne suivante a sa chance.
- Deux blocs du même nom : le premier trouvé est le lieu.
- Mesuré par le simulateur, jamais dans Roblox Studio ni sur un vrai téléphone.
