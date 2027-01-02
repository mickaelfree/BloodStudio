# Kit `sons`

Des sons : un son par moment d'attaque, armes, pas selon le sol, coups selon la matière, interface, pets, pièces et récolte, à leur place dans le monde, sans répétition ; et une musique en couches qui suit l'action. Les réglages sont dans `SonsSettings` ; les fonctions du module, en tête de `code/client/Sons.blood`.

## Un son à part

`Each`, dans `SonsSettings`, donne à un seul son ses propres valeurs. Les autres gardent celles de tous.

```
Each: Table {
    ambiance_mer: Table { Near: 40, Far: 400 },
    piano_do: Table { Change: 0 },
    course_moteur: Table { Longest: 0 },
}
```

| Mot | |
| --- | --- |
| `Near` | à pleine force jusqu'à cette distance, en studs |
| `Far` | plus joué au-delà |
| `Change` | un peu plus haut ou plus bas à chaque fois ; 0 pour une note, qui garde sa hauteur |
| `Longest` | secondes d'une boucle dont personne n'annonce la fin ; 0 : jusqu'à `Sons.stop`. Sans lui, `LongestLoop`, 20 secondes |

Un nom ou un mot mal écrit dans `Each` est dit dans la sortie. De même un son d'écran demandé qui n'existe pas dans `Files`, comme `interface_ouvre` : une fois, avec les noms connus. Une liste vide, elle, se tait sans rien dire.
