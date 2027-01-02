# compte : la clé Roblox, à un seul endroit

```sh
studio compte cle                       # lit la clé sur l'entrée, sans l'afficher, et la garde
studio compte essaie games/NOM          # ce qu'elle peut faire, et ce qui manque pour chaque travail
studio compte oublie                    # l'efface de cet ordinateur
studio compte jeux NOM_ROBLOX           # les expériences publiques de ce compte
studio compte jeux groupe NUMÉRO        # celles d'un groupe
studio compte lier games/NOM PLACE      # montre le lien ; --write l'écrit dans studio.game
studio compte games/NOM                 # où en sont la clé, le compte et le lien, sans rien demander
```

La même chose dans la fenêtre : page **Compte Roblox**, depuis l'accueil ou « Plus » ([`studio/desk`](../desk/README.md)). Le serveur MCP n'a que l'état (`roblox_account`) et la liste des expériences (`roblox_games`).

Chaque réponse est une ligne de JSON. Code 1 : Roblox ou le réseau a dit non. Code 2 : la demande est à corriger.

## Où est la clé

Ce paquet est le seul à la chercher. `cloud`, `stats`, `envoi`, `desk` et `studio assets` passent par `compte.key()`, avec la même règle partout : signes ASCII visibles, sans espace, 8 192 au plus.

1. la variable `ROBLOX_API_KEY`, si elle n'est pas vide ;
2. sinon le fichier `$XDG_CONFIG_HOME/blood-studio/roblox.key`, ou `~/.config/blood-studio/roblox.key`.

**Ce fichier est du texte simple**, comme ceux de `gh` ou `aws` quand ils n'ont pas de trousseau. Ce qui le protège, ce sont les droits de ton compte sur l'ordinateur : tout programme lancé par toi peut le lire, et une sauvegarde du dossier personnel l'emporte. Pour ne rien écrire : « Seulement cette fois » dans la fenêtre, ou la variable.

- Dossier en 0700, fichier en 0600, écrit à côté puis renommé.
- Refusé, avec la raison, si le chemin est un lien, appartient à un autre compte, s'ouvre à d'autres, ou est dans un dépôt Git. Un dépôt « nu » de fichiers personnels (`git --git-dir=… --work-tree=~`) ne se voit pas d'ici : c'est à toi de ne pas y ajouter ce fichier.
- Linux et macOS. Ailleurs, garder est refusé ; la variable marche.
- `roblox.compte`, à côté, garde le nom et le numéro publics du dernier compte regardé.

La clé ne va jamais dans un argument, un journal, un message, une réponse, une image, `studio.game` ou le dépôt. `studio compte cle MA_CLE` est refusé, sans la répéter. Une réponse de Roblox qui la contiendrait passe par `compte.shown`, le seul chemin vers un écran ou un fichier : la clé y est cachée, même en morceaux de quatre signes, coupée par des signes invisibles, en petites lettres ou en majuscules ; les codes de terminal et les marques de sens sont enlevés.

## Qui n'a pas le droit de s'en servir

La clé **gardée** ne sert jamais :

- quand `STUDIO_ROBLOX_URL` est là, même vide : un faux serveur n'a pas à recevoir la vraie clé ;
- quand `STUDIO_SANS_CLE` a une valeur : `studio plan usine`, le serveur MCP et `studio proof` la donnent à tout ce qu'ils lancent ; les deux premiers lui retirent aussi `ROBLOX_API_KEY` ;
- dans un essai : `blood test` marque chaque essai et ce qu'il lance (`BLOOD_TEST_DONE`, `BLOOD_DEV_TEST_HOST`), même sans passer par `make test`. Un essai de ce paquet le revérifie, au cas où Blood changerait ces noms.

Dans ces deux derniers cas, garder et oublier sont refusés aussi.

## Ce que la clé peut faire

`essaie` ne fait que des lectures : `POST apis.roblox.com/api-keys/v1/introspect`, décrit dans `cloud/auth/api-keys.md` de [Roblox/creator-docs](https://github.com/Roblox/creator-docs), puis des pages publiques, sans la clé.

| Travail | Droits |
| --- | --- |
| Envoyer un brouillon | `asset:read`, `universe-places:write` |
| Publier pour les joueurs | `asset:read`, `universe:publish` ; impossible pour une clé de groupe |
| Recevoir un jeu | `asset:read`, `legacy-asset:manage` |
| Envoyer images et sons | `asset:read`, `asset:write` |
| Lire les chiffres | `universe.analytics:read` |
| Changer un prix en ligne | `universe:read`, `universe:write` |

`form`, dans l'état, est l'adresse de la page de Roblox qui fait une clé avec ces cases déjà cochées. Passes, produits et badges demandent d'autres droits : [`studio/envoi`](../envoi/README.md).

## Essais

`blood test compte compte_cli`, depuis `studio/`, avec les programmes de `build/` : maison temporaire, faux Roblox, et un faux `curl` qui note ce qu'il reçoit pour la route sans faux serveur. L'essai cherche la clé dans chaque sortie et chaque fichier.

**Jamais essayé avec le vrai Roblox ni une vraie clé.** À confirmer : la réponse réelle d'`introspect`, et que l'adresse préparée coche bien chaque case.
