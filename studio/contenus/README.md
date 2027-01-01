# contenus : mes images, mes sons et mes matières, par leur nom

Un fichier posé dans le jeu s'emploie par son nom partout où Roblox veut un numéro. Il se voit tout de suite dans la fenêtre et le replay. Rien n'est envoyé.

## Où ranger quoi

```
images/epee.png                 une image : icône, affiche, bouton
sounds/porte.wav                un son ou une musique
textures/planches-couleur.png   une matière ; et -relief, -rugosite, -metal si on les a
textures/mur.graphe             une matière en nœuds : ses quatre images se font seules, à côté, dans build/
models/Arbre.scene              un modèle, comme avant
Le nom : lettres sans accent, chiffres, _ et -, une lettre d'abord.
Deux fichiers d'une même sorte n'ont pas le même nom.
NOM.licence à côté, ou LICENCE dans le dossier : sa licence, sur une ligne.
images/*.photo et sounds/*.sound restent les recettes du studio.
studio.numeros vient de studio envoi : ne pas l'écrire, le versionner.
```

## S'en servir

| Où | Écrire |
| --- | --- |
| écran `.ui` | `Image epee`, aussi `HoverImage` et `PressedImage` |
| carte `.scene`, sous une pièce | `material planches`, ou `material Wood planches` pour choisir la matière de Roblox en dessous |
| fenêtre ou commande | « Poser » dans la page Matières ; `studio change JEU set ID Material planches`, ou `"Wood planches"` |
| script | `"rbxassetid://epee"` ; `"rbxassetid://son/porte"` quand une image a le même nom |
| script, sans rien régler | chaque son est dans `SoundService`, à son nom : `game.SoundService.porte.Play()` |
| réglages des kits `sons` (`Files`) et `musique` (`Tracks`, `Places`, `Night`) | `"porte"` seul ; pareil pour les images de `attaques`, `pixel` et `armes` |
| `sounds/NOM.sound` | `asset porte` |

Dans une carte, `affiche` et `son` sont les lignes de [`studio/vivant`](../vivant/README.md) : un numéro pour l'une, `sounds/NOM.sound` pour l'autre. Elles ne lisent pas encore un nom de `images/`, ni un `.wav`.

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

**Pas encore branché dans la fenêtre** : `correctifs/desk.patch`. `bloodstudio-contenus haut-parleur` lit des lignes et parle au serveur de son de l'ordinateur (PulseAudio, ou PipeWire avec `pipewire-pulse`) dans sa langue, par sa prise : ni C, ni autre programme. Sans serveur de son, la partie continue et le nom des sons s'écrit comme avant. `studio desk JEU --gestes FICHIER --son SORTIE.wav` écrira alors ce que la fenêtre ferait entendre.

## Limites

- Essayé avec un vrai PulseAudio 16 et une sortie fictive, jamais avec PipeWire ni avec de vraies enceintes.
- Le volume ne baisse pas avec la distance. Un son mis en marche par `Playing = true` ne s'entend pas.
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
| `correctifs/` | ce qui reste à brancher : `desk` (le son ; `link.blood` a bougé depuis, à reprendre à la main), `film`, `variant`, `ways` (les trois s'appliquent tels quels) |
