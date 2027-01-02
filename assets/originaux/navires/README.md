# Navires et port

Treize navires et leur décor, faits pour ce projet sans copier un jeu ni un bateau qui existe. GPL-3.0-only, écrit en tête de chaque fichier. Chaque `.sculta` est le modèle et sa recette.

```sh
build/studio find modele navire                       les voir
build/studio find modele naviredestroyer --add JEU    en mettre un dans un jeu
build/studio model JEU NavireDestroyer                quatre vues, dans build/models
```

Puis une ligne `NavireDestroyer 0 0 0` dans un `.place` : l'eau est à Y = 0.

Le studio, ses films et ses parties les montrent tels quels. **Dans Roblox, leurs formes ne se voient qu'après `studio envoi`** : voir [maillage](../../../studio/maillage/README.md).

| Navire | Longueur | Tourelles | Pièces | Triangles | Niveau léger | `…Loin` |
| --- | --- | --- | --- | --- | --- | --- |
| `NavireBarque` | 12 | 1 | 4 | 954 | 234 |  |
| `NavireVoilier` | 20 | 1 | 5 | 1 320 | 498 |  |
| `NavireChalutier` | 28 | 1 | 5 | 2 104 | 572 |  |
| `NavireVedette` | 34 | 2 | 6 | 2 024 | 560 |  |
| `NavirePatrouilleur` | 44 | 2 | 6 | 1 678 | 558 |  |
| `NavireCorvette` | 54 | 2 | 6 | 1 842 | 514 |  |
| `NavireFregate` | 66 | 3 | 7 | 2 302 | 634 | 268 en 3 |
| `NavireDestroyer` | 78 | 4 | 8 | 3 232 | 854 | 444 en 3 |
| `NavireCroiseur` | 94 | 5 | 9 | 3 316 | 890 | 452 en 3 |
| `NavireCuirasse` | 110 | 10 | 14 | 4 676 | 1 260 | 568 en 3 |
| `NavirePirate` | 48 | 5 | 9 | 4 170 | 1 092 |  |
| `NavireSousMarin` | 60 | 1 | 5 | 1 176 | 334 |  |
| `NavireAmiral` | 110 | 10 | 14 | 5 284 | 1 408 | 580 en 3 |

Le niveau léger est dans la forme elle-même. `NavireCuirasseLoin` et les autres sont des modèles à part, en trois pièces et sans collision, pour l'horizon.

| Décor | Pièces | Triangles |
| --- | --- | --- |
| `MerBouee` | 2 | 578 |
| `MerCaisse` | 2 | 1 104 |
| `MerEpave` | 1 | 970 |
| `MerMine` | 1 | 2 022 |
| `MerIceberg` | 1 | 324 |
| `MerRecif` | 1 | 964 |
| `MerRocher` | 1 | 548 |
| `PortChantier` | 3 | 1 294 |
| `PortFort` | 4 | 1 476 |
| `PortGrue` | 4 | 1 112 |
| `PortPhare` | 2 | 1 560 |
| `PortQuai` | 1 | 2 560 |

`PortQuai` fait 40 studs et se met bout à bout ; on y marche à Y = 4. `PortGrue` se pose sur un sol ou un quai. Le canon de `PortFort` suit le contrat des navires.

## Ce qu'un script peut attendre

| Nom | Ce que c'est |
| --- | --- |
| `Coque` | la `PrimaryPart`. L'avant regarde -Z, le pivot est sur l'eau, au milieu : `PivotTo` pose le navire à flot |
| `Tourelle1`… | une pièce du modèle, tenue à la coque par le `Motor6D` de même nom. `Cap` : sa direction au repos, 0 l'avant, 90 tribord, 180 l'arrière. `Arc` : tout son débattement, la moitié de chaque côté du `Cap` |
| `Bouche1`… | Attachments de chaque tourelle, au bout du tube, tournées vers la cible |
| `Place` | Attachment de la coque : les pieds du capitaine |
| `Sillage1`, `Sillage2` | à l'arrière, sur l'eau |
| `Fumee1`… | aux cheminées ; ni la barque, ni le voilier, ni le sous-marin n'en ont |
| `Flamme1`… | où la coque brûle |
| `Choc1`… | des boîtes invisibles : elles seules arrêtent un corps. On marche de l'avant à l'arrière à partir du patrouilleur, sauf sur le sous-marin, non essayé |

## Les couleurs d'un camp

Dans le texte : `Camp1` la coque, `Camp2` les hauts et les tourelles, `Camp3` la marque. Pendant le jeu, sans autre image : chaque pièce qui se repeint a l'attribut `Camp`.

```blood
for piece in ship.GetChildren() {
    let camp = piece.GetAttribute("Camp")
    if camp { piece.Peinture.Color = colors[camp] }
}
```

## Budget d'un téléphone

[`flotte.budget`](flotte.budget) : vingt navires, dont cinq lointains, et tout le port. Mesuré par `studio poids` : 55 368 triangles dans la vue la plus chargée, au niveau le plus fin, pour 60 000 permis. Les images de toute la famille, chargées ensemble : 46 Mo de mémoire. Aucun vrai téléphone n'a été essayé.

## Épreuve

`cd studio && blood test navires -k ship` : le contrat de chaque navire, la marche sur le pont, les couleurs, les mêmes octets deux fois, le budget, et un script qui met un navire à l'eau dans le simulateur. Il faut les programmes de `build/`.
