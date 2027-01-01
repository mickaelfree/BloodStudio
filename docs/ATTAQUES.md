# Attaques : effets et sons, en Blood

But : une commande, et un jeu Roblox a une belle attaque qui se voit, s'entend et se règle. Tout est original et fabriqué par du Blood : aucune image, aucun son, aucun nom ni personnage d'un dessin animé ou d'un autre jeu.

```
studio add MonJeu attaques      ajoute les attaques
studio vfx DOSSIER NOM          images du film de l'attaque, une ligne par moment
```

## Les six attaques

| Nom | Idée |
| --- | --- |
| `vague` | un rayon d'énergie bleu, tenu, qui pousse sa cible |
| `fleche` | une flèche de feu, traînée puis impact |
| `souffle` | un souffle de flammes en cône |
| `lame` | un coup d'épée : la courbe d'abord, le feu sur son bord ensuite |
| `explosion` | une grande explosion qui change le décor autour d'elle |
| `orbe` | deux énergies qui s'enroulent et deviennent une boule violette |

## Une attaque est une suite de moments

`charge`, `calme`, `depart`, `trajet`, `contact`, `pression`, `eclat`, `apres`. Chaque moment a une durée dans les réglages. Effets, sons, secousse de caméra et dégâts partent de ces mêmes moments : rien n'a son propre chronomètre. Le module du client appelle `moment(attaque, nom, position)`, et le son s'y branche.

## Ce qui fait la qualité

- Une ou deux grandes formes, puis peu de petites. Des tailles très différentes. Pas de confettis.
- Chaque image d'une flamme a un autre contour : une image animée où chaque point a son heure d'extinction, jamais une image fixe qui glisse ou pâlit.
- Blanc dans pâle, pâle dans couleur : les tons viennent d'une même chaleur. Le blanc reste sous un quart de la forme.
- La force agit sur le lieu : lumière sur le sol et les corps, poussière, pierres, air.
- Trois éclairs au plus par seconde. Un réglage `doux` enlève éclairs et secousse.
- Le serveur décide qui est touché et le rythme des attaques. Le client dessine. Tout est rendu à la fin, même si l'attaque est coupée ou si le joueur part.

## Images et sons sur Roblox

Un vrai jeu ne lit que des fichiers déjà envoyés sur Roblox. Les numéros sont des réglages vides, jamais inventés ; sans eux, l'attaque marche avec les images fournies par Roblox (`rbxasset://textures/particles/`) et sans son, et l'aperçu de Blood Studio montre les fichiers du disque. Rien n'est envoyé sans l'accord du propriétaire.
