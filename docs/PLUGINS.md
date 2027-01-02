# Ajouter un outil au studio

[Sommaire](../README.md#toutes-les-pages)

Pour un morceau de jeu (règles, écran, sauvegarde), faire un kit : [KITS.md](KITS.md). Un outil, lui, change les cartes.

Un outil ajouté est un dossier de texte, rangé dans le jeu : `games/NOM/outils/OUTIL/`. Il contient `studio.outil`, qui dit ce qu'il est et ce qu'il a le droit de faire, et son programme en Blood. Le studio ne change pas.

## S'en servir

```sh
build/studio plugin add games/Mine vegetation            # montre l'outil et ses droits
build/studio plugin add games/Mine vegetation --write    # l'ajoute (ou un dossier à la place du nom)
build/studio plugin list games/Mine                      # outils, droits, paramètres
build/studio plugin run games/Mine vegetation 'zone=0 -40 100 80' modeles=Rocher densite=1.5 graine=7
```

`run` montre ce qui changerait et n'écrit rien. Sa réponse donne dans `next` la commande qui l'écrit, avec `--at RÉVISION --write`. `build/studio undo games/Mine` annule tout en une fois. `--plan` ajoute la liste entière des changements.

`build/studio plugin remove games/Mine vegetation --write` enlève l'outil. Ce qu'il a posé est fait d'objets ordinaires : la scène, la place et l'historique ne changent pas.

Chaque réponse est une ligne de JSON avec `ok`, `finding`, et `error` pour un refus. Code 0 : fait ; 2 : refusé.

## Écrire un outil

`studio.outil` :

```
outil vegetation
version 1
api 1
titre Semer de la végétation
texte Pose des modèles du jeu au hasard sur une zone.
droit lire
droit ajouter
param zone zone! : Milieu X Z, puis largeur et profondeur, en studs
param densite nombre 0.1 50 = 2 : Plantes pour un carré de 10 studs sur 10
```

`param NOM SORTE : ce que c'est`. `!` : demandé. `= VALEUR` : sans rien, cette valeur.

| Sorte | Valeur |
| --- | --- |
| `nombre MIN MAX`, `entier MIN MAX` | un nombre entre les deux |
| `texte`, `oui`, `choix A\|B\|C` | un texte ; oui ou non ; un des choix |
| `zone` | `X Z LARGEUR PROFONDEUR` |
| `modeles` | des modèles du jeu, séparés par des virgules |
| `carte` | un fichier de `maps/`, comme `maps/Foret.place` |

| Droit | Ce qu'il permet, dans les cartes seulement |
| --- | --- |
| `lire` | recevoir leurs objets ; sans lui, la liste est vide |
| `ajouter` | poser un modèle ou un bloc, copier un objet |
| `deplacer` | déplacer |
| `changer` | nom, taille, couleur, sens |
| `supprimer` | supprimer |

Il n'y a pas de droit pour un fichier, le réseau, une clé ou un autre programme : le demander est un refus.

Le programme, `vegetation.blood`, a une fonction. Il reçoit une demande et rend un plan ; c'est le studio qui change le jeu.

```blood
namespace vegetation

pub fn run(ask: tool.Ask) -> tool.Plan {
    let (zone, plan, dice) = (ask.area("zone"), tool.Plan.new(), tool.Dice.new(1))
    plan.place("maps/Foret.place", "Arbre", dice.between(zone.left, zone.right), 0.0, zone.near, 0)
    plan
}
```

`ask` donne `text`, `number`, `count`, `flag`, `list`, `area`, `model`, et `things`, `models`, `maps`. Un objet penché ou qui n'est pas un bloc a `slanted()` vrai : `w h d` n'est alors que la boîte autour, et `top_at(x, z)` donne sa hauteur à cet endroit. `plan` a `place`, `block`, `again`, `move_by`, `put`, `rename`, `set`, `delete`, `note` ; `tool.Plan.no("raison")` refuse. `tool.Dice` donne un hasard toujours pareil pour la même graine. Tout est dans `API_TEXT`, `studio/plugin/sealed.blood`. Exemple complet : `studio/plugin/exemples/vegetation`.

Règles : `studio.outil`, des `.blood` et des `.md`, sans sous-dossier ; 64 fichiers et 512 Kio au plus ; le nom est en petites lettres, c'est aussi le `namespace` ; 2000 changements au plus. L'outil est lancé deux fois et doit répondre pareil : ce qui est montré est ce qui sera écrit.

## Versions

`version` est celle de l'outil : elle ne recule pas (`OLDER_VERSION`), et le même numéro ne cache pas un autre contenu (`SAME_VERSION`). `api` est celle du studio pour laquelle il est écrit : trop vieille, `TOOL_TOO_OLD` ; trop récente, `STUDIO_TOO_OLD`.

## Ce qui enferme un outil

C'est du code étranger. Deux murs, l'un derrière l'autre :

1. **Le compilateur.** Le studio écrit lui-même les `package.blood`, avec `caps: []`, et appelle l'outil depuis une fonction sans `needs`. Un fichier, le réseau, une variable, un programme, du C ou un accès brut à la mémoire : refus `NOT_ALLOWED`, avant d'être ajouté.
2. **Le noyau.** Avant d'appeler l'outil, son programme ferme le système pour lui-même (`seccomp`) : il ne reste que la mémoire, la fin, et écrire sur ce qui est déjà ouvert. 1 Gio de mémoire, 10 s, aucune variable d'environnement. Si le noyau ne sait pas fermer, l'outil n'est pas lancé (`NO_WALL`).

Puis chaque changement demandé est relu : le droit, la carte, le modèle et l'objet doivent être de ce jeu. Un seul mauvais, et rien n'est fait. Le programme construit est gardé hors du jeu, dans `~/.cache/bloodstudio/outils`, sous le nom de l'empreinte de ses sources.

## Brancher ailleurs

`plugin list` est le registre : une fenêtre ou un serveur y trouve le titre, les droits et chaque paramètre avec sa sorte, ses limites et sa valeur toute faite. Lancer, c'est `plugin run JEU NOM --set NOM=VALEUR…`.

## Limites

- Un jeu reçu de Roblox (`base/Place.rbxl`) est refusé : seuls les jeux faits avec le studio marchent.
- Un outil ne touche que les cartes : ni code, ni écrans, ni modèles. Il ne crée pas de fichier : pour semer, il faut déjà un `.place`.
- La taille d'un modèle `.sculta` n'est pas connue : quatre studs sont gardés, et l'outil le dit.
- Il faut le compilateur `blood` sur la machine, pour construire l'outil la première fois (une seconde environ).
- Le compilateur lit le code de l'outil hors du deuxième mur : 60 s au plus, sans limite de mémoire.
- Linux seulement. Le filtre a les numéros de x86-64 et d'arm64 ; seul x86-64 a été essayé.

## Preuves

`cd studio && blood test plugin`, après `make game-tools` :

- `wall_tests.blood` : neuf outils qui veulent sortir, refusés par le compilateur. Puis cinq essais (lire, lister, écrire, réseau, programme) avec un compilateur qui laisse tout passer : chacun réussit sans le deuxième mur et échoue avec. Puis treize outils sans fin, gourmands, menteurs ou hors de leurs droits : le jeu ne change pas.
- `game_tests.blood` : la végétation sur un jeu entier, aperçu, écriture, une annulation, et le même jeu, octet pour octet, une fois l'outil enlevé. Puis les versions, les droits, les liens et les noms refusés.
