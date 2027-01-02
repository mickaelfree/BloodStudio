# contenus : mes images, mes sons et mes matières, par leur nom

Un fichier posé dans le jeu s'emploie par son nom partout où Roblox veut un numéro. Il se voit et s'entend tout de suite dans la fenêtre, le replay et le film. Rien n'est envoyé.

## Où ranger quoi

```
images/epee.png                 une image : icône, affiche, bouton
sounds/porte.wav                un son ou une musique
textures/planches-couleur.png   une matière ; et -relief, -rugosite, -metal si on les a
textures/mur.graphe             une matière en nœuds : ses quatre images se font seules, à côté, dans build/
models/Arbre.scene              un modèle, comme avant
Un nom avec une espace ou un accent marche : « Mur d'été.png » s'emploie par mur_d_ete ; studio contenus JEU le dit.
Deux fichiers d'une même sorte n'ont pas le même nom.
NOM.licence à côté, ou LICENCE dans le dossier : sa licence, sur une ligne.
images/*.photo et sounds/*.sound restent les recettes du studio.
studio.numeros vient de studio envoi : ne pas l'écrire, le versionner.
```

## S'en servir

| Où | Écrire |
| --- | --- |
| écran `.ui` | `Image epee`, aussi `HoverImage` et `PressedImage` |
| carte `.scene`, sous une pièce | `affiche quai` ou `affiche quai dos` (`face dos gauche droite dessus dessous`) ; c'est un mot de [`vivant`](../vivant/README.md), comme `son` |
| carte, le sol ou un mur | `material planches`, ou `material Wood planches` pour choisir la matière de Roblox en dessous |
| fenêtre ou commande | « Poser » dans la page Matières ; `studio change JEU set ID Material planches`, ou `"Wood planches"` |
| carte, un son qui tourne | `son vagues 30` : en boucle, entendu jusqu'à 30 studs |
| carte, sur une porte | `son porte unefois` : le script l'appelle par `workspace.Carte.Porte.Son.Play()` |
| script | `"rbxassetid://epee"` ; `"rbxassetid://son/porte"` quand une image a le même nom |
| script, sans rien régler | chaque son est aussi dans `SoundService`, à son nom |
| réglages des kits `sons` (`Files`) et `musique` (`Tracks`, `Places`, `Night`) | `"porte"` seul ; pareil pour les images de `attaques`, `pixel` et `armes` |
| `sounds/NOM.sound` | `asset porte` |

Dans un jeu reçu de Roblox, la même commande écrit la `MaterialVariant` et ses images dans `changes/`, avec leur nom :

```
set MaterialService/mur ColorMap rbxassetid://matiere/mur/couleur        aussi relief, rugosite, metal
set Workspace/Mur/Affiche Texture rbxassetid://image/quai?sinon=123      123 reste tant que quai n'a pas de numéro
```

`studio build` met les numéros. Sans eux, la place pour Roblox garde la matière proche, teintée ; `studio push` dit ce qui attend (`images_attendues`) et garde ces lignes après l'envoi. Une vieille place sans `MaterialService` en reçoit un.

Un nom inconnu arrête `studio check` : le fichier, la ligne, les trois noms proches. Un fichier refusé est dit avec sa raison, et le reste du jeu se construit.

```sh
studio contenus JEU          # une ligne par chose : où elle sert, poids, origine, licence, numéro, et ce que plus rien n'emploie
studio contenus JEU --json
```

## Les numéros

- **Ici** : 18 chiffres qui commencent par 90, tirés du SHA-256 des octets. Le fichier est copié sous ce numéro dans la réserve que tous les outils lisent (`$BLOODSTUDIO_ASSETS`, sinon `~/.cache/blood-studio/assets`). `studio play` et tout ce qui passe par lui s'en servent ; `studio build` écrit à part `build/NOM.local.rbxl`, pour la fenêtre.
- **Sur Roblox** : ceux de `studio.numeros`, le seul registre, écrit par [`studio envoi`](../envoi/README.md), cherchés par les octets et le créateur de la ligne `actif`. Un numéro d'ici n'entre jamais dans la place de `studio build`.
- **Sans numéro**, la place pour Roblox reçoit un secours, et la réponse le dit : la couleur moyenne pour une image, la matière de Roblox la plus proche, teintée (celle qui est écrite devant le nom, celle que dit le graphe, sinon par les mots du nom, puis par la couleur), un son muet qui existe quand même pour que les scripts ne s'arrêtent pas.

Un jeu sans fichier à soi ne lance rien de plus et garde ses octets.

## Ce que Roblox accepte

Les lecteurs et les limites sont ceux de [`studio media`](../media/README.md), avec la page de Roblox dans chaque refus : images PNG, JPEG, BMP, TGA, moins de 8000x8000 ; sons MP3, OGG, WAV, FLAC, moins de 7 minutes, 48 kHz au plus ; moins de 20 Mo chacun.

## Entendre

`bloodstudio-contenus haut-parleur` lit des lignes et parle au serveur de son de l'ordinateur (PulseAudio, ou PipeWire avec `pipewire-pulse`) dans sa langue, par sa prise : ni C, ni autre programme. Sans serveur de son, la partie continue et le nom des sons s'écrit comme avant. `studio desk JEU --gestes FICHIER --son SORTIE.wav` écrit ce que la fenêtre ferait entendre.

## Limites

- Essayé avec un vrai PulseAudio 16 et une sortie fictive, jamais avec PipeWire ni avec de vraies enceintes.
- Le volume ne baisse pas avec la distance. Un son mis en marche par un script avec `Playing = true` ne s'entend pas ; celui d'une carte (`son vagues 30`) s'entend dans la fenêtre, pas dans le film.
- Un pas de matière fait 8 studs ; un graphe dit le sien, `studs 12`.
- Un graphe posé n'a de numéro sur Roblox qu'une fois ses quatre images dans `textures/` et envoyées : bouton « Pour l'envoi » de la page Matières, puis `studio envoi`.
- Une pièce peinte teinte sa matière, comme dans Roblox ; sans `paint`, la matière garde ses couleurs.
- `studio theme` ou une fiche refaite peut réécrire une carte : les noms y sont alors à remettre, comme tout ce que l'auteur y avait changé.
- Les modèles (`.glb`, `.obj`) sont listés seulement : `modele-entier` les fait.
- L'ancienne fenêtre ne montre pas ces fichiers.

## Dans le code

| Fichier | Rôle |
| --- | --- |
| `noms/` | paquet pur : les numéros d'ici, les noms proches, les noms changés en numéros dans les sources |
| `files.blood` | lire et juger les fichiers, une fois tant que leurs octets ne changent pas (`build/contenus.faits`) |
| `speaker.blood` | mêler les sons, les écrire ou les faire entendre |
| `main.blood` | la commande, et la table que `studio` lit |
