# Faire travailler une IA sur un jeu

Blood Studio ne lance aucune IA et n'en vend pas. Il donne des outils à celle que tu utilises déjà, par le protocole [MCP](https://modelcontextprotocol.io).

[Sommaire](https://github.com/mickaelfree/BloodStudio#toutes-les-pages)

## Un jeu fait avec le studio

Le serveur est un programme Blood. Il ne demande ni Node ni réseau. Après `make game-tools` :

```sh
build/studio mcp --root . --config claude
```

La réponse est le texte à mettre dans les réglages du client. Elle contient des chemins de ta machine : ne la publie pas. Pour OpenCode, mettre `opencode` à la place de `claude`. Autres clients, groupes d'outils et options : [studio/mcp](../studio/mcp/README.md).

**Première demande à essayer :**

> Montre une fiche avec `game_sheet`, fais-en un jeu dans games/Essai avec `game`, joue-le, donne sa note, puis applique la première correction proposée.

| Pour | Faire |
| --- | --- |
| une IA qui ne change rien | ajouter `--read-only` |
| une IA sur un seul jeu | ajouter `--only games/MonJeu` |
| plus d'outils dès le départ | ajouter `--groups juger,images`, ou `--groups tout` ; sans rien, l'outil `groups` les ouvre |
| plusieurs IA sur un jeu | `build/studio context games/MonJeu --zones 3`, une zone chacune |

Sans MCP, une IA qui a un terminal utilise les mêmes commandes : [VITE](VITE.md). Elle trouve la bonne par `build/studio aide "ce qu'elle veut faire"`.

## Un projet Rojo

Pour un projet `.project.json`, l'ancien serveur marche encore. Il demande [Node.js](https://nodejs.org) 22 ou plus récent et [Rojo 7](https://github.com/rojo-rbx/rojo/releases/tag/v7.7.1). `make tools` installe Rojo et Lune dans `build/tools`.

Chaque IA reçoit **sa copie** du projet, à côté de l'original. L'original ne change pas.

```sh
node agents/bloodstudio.mjs fork scout
node agents/bloodstudio.mjs list --workspace scout
node agents/bloodstudio.mjs read Jump.server.luau --workspace scout
node agents/bloodstudio.mjs edit Jump.server.luau --find "JUMP_HEIGHT = 8" --replace "JUMP_HEIGHT = 16" --workspace scout
node agents/bloodstudio.mjs build --workspace scout
node agents/bloodstudio.mjs playtest --workspace scout
node agents/bloodstudio.mjs config --workspace scout
```

- Sans rien dire, le projet est l'exemple `examples/JumpLab`. Pour un autre, ajouter `--project /chemin/projet.project.json` à **chaque** commande.
- `playtest` relit le fichier construit. Il ne joue pas le jeu.
- `config` donne le texte pour ton client, limité à cette copie. `--read-only` enlève les changements.
- Un nom de copie ne sert qu'une fois. Rien n'est réuni tout seul : compare, puis reprends toi-même ce que tu gardes.

Comparer deux copies :

```sh
node agents/bloodstudio.mjs fork builder
node agents/compare.mjs "$PWD/examples/JumpLab/JumpLab.project.json" scout builder
```

La même chose dans un navigateur : ouvrir `BloodStudio-Agents.desktop` sous Linux, `BloodStudio-Agents.cmd` sous Windows ou `BloodStudio-Agents.command` sous macOS. Windows et macOS n'ont pas été essayés. Pour ton propre projet, écris son chemin complet dans un fichier `project.txt`, à côté.

## Prudence

- Un client qui a aussi un terminal peut faire plus que ces outils ne le permettent.
- Regarde ce que ton IA envoie à son fournisseur avant de lui donner un jeu privé.
- Aucun de ces serveurs ne publie un jeu.
- Limites du serveur Rojo : 2 Mio par script, 25 000 fichiers et 256 Mio par copie. Après un arrêt brutal, effacer le dossier vide `.bloodstudio/write.lock` de la copie.
