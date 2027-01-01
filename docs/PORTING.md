# Ce qui vient d'ailleurs, et où ça en est

[Sommaire](../README.md#toutes-les-pages)

| Projet | Ce que le studio en a repris | Où |
| --- | --- | --- |
| [Rustudio](https://github.com/rustudio-org/rustudio) 0.11.5, GPL-3.0 | la scène et son historique, la caméra, les fichiers Roblox, la connexion, l'envoi, une partie du rendu | `studio/scene/`, `studio/rbxl/`, `studio/rbxlx/`, `studio/cloud/`, `studio/render/`, `studio/desk/` |
| Sculta 0.4.7 | ce qui sert à un jeu ; le reste vise l'industrie | `sculta/` |
| [Bloodshot](https://github.com/anomalyco/bloodshot), MIT | le montage des films, au choix | `studio/film/bloodshot/` |
| [Luau](https://github.com/luau-lang/luau), MIT | la machine officielle, comme témoin ; `studio/vm/` la remplace en Blood | `tools/fetch-luau.sh` |

Les auteurs et les changements : [NOTICE](../NOTICE.md). Les 925 fichiers Rust de Rustudio : [UPSTREAM](UPSTREAM.md). Les autres projets lus, et ce qu'on en garde : `references/`.

## Rustudio, partie par partie

| Partie | État |
| --- | --- |
| lire, changer et réécrire une place | fait, avec ses preuves : [COMPATIBILITE](COMPATIBILITE.md) |
| la fenêtre, jouer, deux joueurs, les scripts | fait : [le tableau geste par geste](../studio/desk/README.md#ancienne-et-nouvelle-fenêtre) |
| formes, matières, lumière | en partie : [RENDU](RENDU.md) |
| services de Roblox en jeu | en partie, sans vraie physique : [studio/sim](../studio/sim/README.md) |
| connexion et envoi | fait, essayé seulement sur un faux Roblox |
| travail à plusieurs en direct | remplacé par Git et par `studio change` |
| Windows, macOS, web, téléphone | rien |

Ce qui n'est pas encore en Blood est dans [REPRISE](REPRISE.md) ; `build/studio proof audit` refait ce relevé.

## L'ancien journal

Jusqu'au 1er janvier 2027, cette page était le journal du portage de décembre 2026, essai par essai. Il reste dans Git :

```sh à la main
git show 3f8b8d9:docs/PORTING.md
```

Pour comparer une copie de Rustudio à l'inventaire : `python3 tools/verify_upstream.py /chemin/rustudio`.
