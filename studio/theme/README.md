# Un mot, un style

```sh
build/studio theme games/MonJeu            # la liste des mots, et celui du jeu
build/studio theme games/MonJeu pirate     # tout le jeu change : carte, lumière, écrans, effets, sons, images
build/studio map games/MonJeu              # la carte seule, dans le style du jeu ou le thème de sa fiche
```

| Mot | Carte | Autour |
| --- | --- | --- |
| `mine` | galeries de roche qui tournent, rails | montagne, volcan au bout |
| `foret` | clairières rondes, sentier | prairie, arbre géant |
| `bonbon` | gâteaux ronds, glaçage | mer rose, château |
| `espace` | plateformes à huit côtés, rambardes de lumière | vide, rochers, fusée |
| `pirate` | îles de sable, pontons, cordes | mer, récifs, navire |
| `arene` | pistes larges, néons | gradins, trophée |
| `grimoire` | salles, tapis, murs de livres | tours, livre ouvert |

## Ce qui est garanti

- Un fichier changé ou effacé par le propriétaire n'est jamais écrit ; il est dans `kept`. Une carte est un tout : un seul fichier de `maps/` changé, et toute la carte reste.
- Après l'écriture, le programme marche dans la carte relue depuis son texte, et joue les parties. `map.zones` donne, pour chaque zone, les objets, ceux qu'on touche à pied, l'arrivée, et si la barrière tient. `falls` compte les trous.
- 1800 blocs au plus. Une fiche pleine a moins de décor.
- Même fiche, même mot, mêmes octets.
- Un jeu sans fiche garde sa carte, ses images et ses sons ; les écrans de ses kits, la lumière et les effets changent.
- Si la fiche a changé, lancer d'abord `studio game`.

`studio.theme` garde le mot. La lumière se règle dans `code/shared/AmbianceSettings.blood`.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `styles.blood` | les valeurs de chaque mot |
| `style.blood` | ce qu'un style contient |
| `shapes.blood` | le décor, boîte par boîte |
| `ground.blood` `build.blood` `map.blood` | le sol, ce qui est posé dessus, la carte entière |
| `reach.blood` | la marche dans la carte, qui ne sait pas comment elle est faite |
| `screens.blood` `light.blood` | les écrans des kits ; la lumière et les effets |
| `dress.blood` `main.blood` | tous les fichiers d'un jeu ; la commande |

Ajouter un mot : une fonction dans `styles.blood`, son décor dans `shapes.blood`, son nom dans `run_tests.blood`.

## Essais

`make game-tools`, `bash tools/build-tools.sh theme`, puis `cd studio && blood test theme`. Les essais lancent les programmes de `build/` : les reconstruire après un changement.

## Limites

- Essayé dans le simulateur et le dessin de Blood Studio, pas encore dans Roblox.
- La marche ne saute pas sur les objets : avec des bottes qui sautent très haut, un joueur peut passer une barrière. Le serveur refuse alors ses récoltes.
- Les sons restent muets tant que leurs fichiers ne sont pas envoyés à Roblox.
