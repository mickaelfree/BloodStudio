# noeuds : des boîtes et des fils, sur un texte

Un petit moteur sans écran, sans fichier et sans matière : du texte entre, du texte sort. Chaque boîte est une ligne, `nom = sorte entrées… mot=valeur…`, qui lit celles du dessus ; la dernière ligne nomme ce qui sort. Une langue (`Tongue`) dit les sortes de boîtes, leurs prises et leurs réglages : `studio/texture/nodes.blood` en donne une pour les `.graphe`.

```blood
let t = nodes_tongue()
let g = noeuds.read(text, t)                       // boîtes, fils, places ; g.text() rend les mêmes octets
let d = noeuds.edit(g, "relier grain.masque mur.b", t)?   // d.graph.text(), d.note
```

## Les gestes

| Geste | Ce qu'il change dans le texte |
| --- | --- |
| `ajouter SORTE [FICHIER] [NOM] [X Y]` | une ligne de plus, juste avant la fin |
| `retirer NOM…` | ses lignes ; qui la lisait lit ce qu'elle lisait |
| `relier NOM[.SORTIE] NOM.PRISE`, `relier 0.5 NOM.PRISE` | un mot ; une boîte écrite plus bas remonte, avec ce qu'elle lit |
| `couper NOM.PRISE` | un mot |
| `regler NOM MOT VALEUR`, `regler $REGLAGE VALEUR` | un mot ; `-` l'enlève ; `fichier` change ce que lit une photo, une image ou une matière |
| `renommer NOM NOUVEAU`, `dupliquer NOM…` | partout où ce nom est lu ; une ligne par copie |
| `deplacer DX DY NOM…`, `placer NOM X Y` | `# place NOM X Y`, une ligne par boîte |
| `fixer` | écrit la place de toutes les boîtes, sans en bouger une |
| `ranger [NOM…]` | enlève ces lignes ; avec des noms, range ces boîtes là où elles sont |
| `grouper NOM… : TITRE`, `degrouper TITRE` | `# groupe NOM… : TITRE` |
| `noter X Y : TEXTE`, `note N : TEXTE`, `note N X Y` | `# note X Y : TEXTE` |

- Tout le reste du texte, remarques et ordre compris, garde ses octets.
- Sans ligne `# place`, tout est rangé à l'ouverture, toujours pareil. Le premier déplacement écrit la place de toutes les boîtes, une fois ; ensuite, une boîte déplacée change une ligne.
- Un dessin tiré au sort dépend du rang de sa ligne. Quand un geste change ce rang, le moteur écrit le tirage (`graine=`) : l'image ne change pas.
- Un fil refusé dit pourquoi : mauvaise sorte de prise, boucle, sortie inconnue.

## Ranger

`arrange(boîtes, fils)` ne connaît que des tailles et des numéros : il sert à tout dessin de boîtes, boucles comprises. Chaque boîte va dans une colonne à gauche de celles qui la lisent ; les longs fils ont leur passage dans les colonnes qu'ils traversent ; l'ordre de chaque colonne est celui qui croise le moins de fils. Un graphe qui peut se dessiner à plat l'est, sans croisement ; les prises ont un ordre fixe, donc beaucoup ne le peuvent pas : 194 croisements en tout sur les cinquante graphes du dépôt, 14 au pire, et pas un de moins avec vingt fois plus d'essais.
