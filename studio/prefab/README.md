# Pièces : faites une fois, posées cent fois, changées partout

Une maison est écrite une fois dans `pieces/Maison.piece`. Une carte la pose cent fois. Trois poses ont une porte rouge. Changer le toit dans la pièce change les cent maisons ; les portes rouges restent.

```
# pieces/Maison.piece
reglage porte marron
reglage gain 5
etiquette Maison
avec code/server/Portes.blood
bloc Sol 0 0.25 0 12 0.5 10
  matiere WoodPlanks
piece Porte Entree 0 0.5 -4.75 couleurporte=$porte
groupe Toit 0 8.5 0
  bloc Pente 0 1.5 0 13 3 10
    forme wedge
```

```
# maps/Village.pieces
depart Arrivee 0 0.5 -24 8 1 8
piece Maison M1 -30 0 10
piece Maison M2 -10 0 10 porte=rouge
piece Maison M3 10 0 10 1 gain=20
  change Toit/Pente couleur orange
  enleve Sol
```

Une carte s'écrit comme une pièce. Le décalage dit ce qui est dans quoi. `studio build` en fait des Model et des objets simples, sans PackageLink. Dix exemples, qui se jouent : `exemples/`.

## Les mots

| Ligne | Sens |
| --- | --- |
| `reglage NOM VALEUR` | un réglage ; sa première valeur donne son type : nombre, couleur, oui ou non, trois nombres, texte |
| `bloc`, `depart`, `siege NOM X Y Z L H P` | un Part, un SpawnLocation, un Seat ; fixe si rien n'est dit |
| `objet CLASSE NOM` | toute classe de Roblox ; ses propriétés dessous : `Range 12`, `Part0 @Porte` (un lien), `Face Front` |
| `groupe NOM X Y Z [ANGLE]` | des objets qui bougent ensemble |
| `piece PIECE NOM X Y Z [ANGLE] [reglage=valeur]` | une pièce dans une pièce, ou une pose dans une carte |
| `modele MODELE NOM X Y Z [ANGLE]` | `models/MODELE.scene` |
| `etiquette MOT…` | CollectionService : le script trouve toutes les poses |
| `avec CHEMIN` | un script, un son, un écran dont la pièce a besoin |
| `reserve` | aussi dans `ReplicatedStorage/Pieces`, pour qu'un script la copie pendant le jeu |
| `herite PIECE` | une variante : tout vient de PIECE, sauf ce qui suit |
| `etait ANCIEN` | l'ancien nom ; ce qui en parlait le trouve encore |

`ANGLE` : des quarts de tour (1 à 3), ou trois angles en degrés. Sous un objet, décalé : `couleur`, `matiere`, `transparence`, `forme`, `angle`, `taille`, `fixe`, `solide`, `echelle`, `si`, `@attribut`, ou le nom Roblox de la propriété.

- Ce qui bouge, éclaire ou sonne : `tourne Z 5`, `lampe chaude`, `enseigne dos "Forge"`, voir [`studio/vivant`](../vivant/README.md).
- `$porte` lit un réglage. `$large/2+1` calcule ; avec des espaces, `$(large / 2 + 1)`. Mêmes signes, même ordre et mêmes fonctions que dans un `.sculta` (`**`, `//`, `%`, `min`, `max`, `sqrt`…). Le `$` distingue un réglage d'un texte ou d'une couleur. `$$` au début d'un mot écrit `$`.
- Chaque mot existe en anglais, pour le même résultat : `setting block spawn seat object group model extends with tag was change remove if`, `color material transparency shape size anchored solid scale`, `red`, `yes`, `no`. Un outil écrit dans la langue du fichier.
- `si $lampe` garde l'objet quand c'est oui ; `si $style riche` quand c'est égal.
- Les réglages d'une pose deviennent des attributs de son Model : `porte:GetAttribute("gain")`.
- Sous une pose, ou après `herite` : `change Toit/Pente couleur bleu`, `enleve Sol`, `bloc Toit/Drapeau 0 4 0 1 1 1`. Le chemin traverse les pièces. La pose gagne sur la variante, qui gagne sur la pièce.

## Ce qui est perdu se dit

Si la pièce n'a plus de `Toit`, la ligne `change Toit …` d'une carte est **perdue** : `studio check` donne le fichier et la ligne, et le jeu ne se construit pas. Rien n'est oublié en silence. `studio change` et `studio piece` refusent un changement qui en perdrait un ailleurs.

Un script, une partie ou une règle trouve un objet par son nom. Quand une commande lui en donne un autre, l'enlève ou le range dans une pièce, `notes` donne chaque ligne qui le cite encore, et où il est maintenant. Rien n'y est changé : le même nom peut dire un autre objet.

Pour s'en sortir : `studio piece nomme` au lieu d'effacer et refaire, `etait ANCIEN` à la main, ou `studio piece perdus JEU --write`, qui met ces lignes en commentaire.

## Changer

Une pose, un objet d'une pièce : `studio query`, `change`, `undo`, comme tout le reste, à plusieurs aussi.

```sh
build/studio change JEU --at R --write set ID porte rouge
build/studio change JEU --at R --write set ID Toit/Pente.Color bleu
build/studio change JEU --at R --write set ID Sol enleve
build/studio change JEU --at R --write add Village Maison M9 0 0 40
```

Le reste :

| `studio piece …` | Effet |
| --- | --- |
| `liste JEU` | les pièces, leurs poses, ce qui ne va pas |
| `montre JEU Village/M3` | ce qui est changé sur place, et ce que dit la pièce |
| `rend JEU Village/M3 [Toit]` | la pose suit de nouveau sa pièce |
| `remonte JEU Village/M3 [Toit]` | la pièce prend le changement : toutes les poses le suivent |
| `defait JEU Village/M3` | la pose devient des objets simples, écrits dans la carte |
| `fait JEU NOM Village Mur Toit` | une pièce depuis des objets déjà posés ; la carte reste la même |
| `nomme JEU PIECE [OBJET] NOUVEAU` | un autre nom, sans rien perdre de ce qui a été changé |
| `perdus JEU` | les lignes perdues deviennent des commentaires |
| `prend JEU PIECE AUTRE` | la pièce va dans un autre jeu, avec pièces, modèles, scripts et modules |
| `copies JEU` ou `copies PLACE.rbxl --dans JEU` | les modèles presque pareils deviennent une pièce et ses poses |

Sans `--write`, rien n'est écrit. La réponse dit toujours combien de poses changent d'aspect et combien restent (`poses`), et les lignes qui bougent. Chaque écriture passe par `studio change` : `--at`, `--by`, un seul `undo`.

`copies` ne propose une famille que si la pièce et ses poses redonnent chaque modèle : mêmes objets, mêmes propriétés, à moins de 0,03 stud. Ce qui n'a pas d'écriture en texte est laissé, avec sa raison.

## Mesures

Dix mille poses de cinq pièces (24 001 blocs), 4 cœurs :

| | Temps | Mémoire |
| --- | --- | --- |
| `build`, `check` | 0,5 s | 96 Mo |
| `state` | 0,5 s | 96 Mo |
| `query` | 0,02 s | 15 Mo |
| ouvrir la fenêtre | 1,9 s | 293 Mo |
| `copies` sur la place faite | 3,5 s | 62 Mo |

Deux poses qui disent la même chose partagent la même forme ; seule leur place est comptée. Une pièce fait 1 000 000 d'objets au plus, un fichier 1 Mio.

## Comparé à Godot et Unity

Lu : `scene/resources/packed_scene.cpp` de Godot (MIT), révision `b729a56c`. Les idées sont reprises, aucun code n'est copié. Unity : ses pages publiques, de mémoire.

| L'original sait | Utile à Roblox | Chez nous | Preuve |
| --- | --- | --- | --- |
| Une scène dans une scène, à toute profondeur | oui | `piece` | `prefab_tests` : pose tournée, agrandie, imbriquée |
| Scène héritée, variante de prefab | oui | `herite` | `a variant says only what changes` |
| Changer l'intérieur d'une instance (« enfants modifiables ») | oui | `change CHEMIN` | même test, et `exemples/play` |
| Variables exportées d'une scène | oui | `reglage`, aussi en attributs | `objects of any class` |
| Retrouver un nœud renommé par son numéro | oui | `etait`, écrit et lisible | `another name loses nothing` |
| Un nœud disparu : un avertissement, seulement en version de mise au point (ligne 383) | oui | refusé, avec la ligne ; `perdus` | `what no longer finds its target` |
| Rendre une propriété, tout rendre | oui | `rend` | `work_tests`, `cli/run_tests` |
| Appliquer au prefab (Unity) | oui | `remonte`, avec le nombre de poses touchées | `cli/run_tests` |
| Enregistrer la branche comme scène | oui | `fait` | carte identique avant et après |
| Rendre local, déballer | oui | `defait` | `a pose leaves its piece` |
| Groupes | oui | `etiquette` | `exemples/play/Portes.play` |
| Chemins vers un nœud | oui | `@Porte/Poignee` | `objects of any class` |
| Créer depuis un script | oui | `reserve` | une partie où un script copie un coffre, `cli/run_tests` |
| Trouver les copies d'un jeu déjà fait | oui ; Godot et Unity ne le font pas | `copies` | place relue objet par objet |
| Signaux reliés dans la scène | non : Roblox relie par script | étiquette et un seul script | |
| Ressource partagée ou propre à l'instance | non : Roblox partage déjà images et sons par numéro | | |
| Chargement différé d'une instance | non : Roblox a son propre streaming | | |
| Animation dans la scène | par `studio anim` | | |

## Ce qui manque

- Dans la fenêtre, une pose montre ses changements et on peut les modifier ; il n'y a pas encore de boutons « rendre » et « remonter », ni la liste des réglages qu'elle n'a pas changés.
- `studio context` ne lit pas les pièces. `studio note` croit posé nulle part un modèle employé seulement dans une pièce.
- Les écrans et les sons accompagnent une pièce par `avec` ; ils ne changent pas d'une pose à l'autre.
- `copies` part d'une place Roblox, pas des cartes `.scene`. Le pivot d'un groupe à l'intérieur d'une copie est remis à l'origine de la pièce.
- Dans un jeu où tout est en Blood pur (sans `//! luau`), le simulateur ne connaît ni attributs ni étiquettes des poses.
- Chaque Model dit son pivot (`WorldPivotData`) : la place de la pose. Le simulateur ne le lit pas encore ; il prend le milieu des blocs pour `GetPivot` et `PivotTo`.
- Rien n'a été ouvert dans Roblox Studio.
