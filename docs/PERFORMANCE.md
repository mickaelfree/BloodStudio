# Ce qui a été mesuré

Chaque chiffre dit quand, sur quoi, et ce qu'il ne prouve pas. Les données brutes sont dans [results/](../results/README.md).

[Sommaire](../README.md#toutes-les-pages)

## Faire un jeu

Le 1er janvier 2027, quatre cœurs, sans carte graphique, plusieurs travaux en même temps : des ordres de grandeur.

| Travail | Attente |
| --- | --- |
| préparer la machine, tous les programmes compris | 7 min |
| `studio game`, 69 fichiers et six parties | 0,7 s |
| `studio play`, six parties | 0,7 s |
| `studio robot`, `studio note` | 15 s |
| `studio make` : icône, miniature, sons, vidéo | 40 s, et 2 min quand la machine fait autre chose |
| `studio film --rapide`, 15 s de film | 2 min |

Ce que coûte chaque script d'un jeu : `studio play DOSSIER --count` compte des instructions, le même nombre à chaque fois. Les images par seconde de la fenêtre : [studio/desk](../studio/desk/README.md#mesures).

## Les outils d'avant, fin décembre 2026

Un seul ordinateur, un i9-9900K sous Linux, des projets inventés.

| Mesure | Résultat | Données |
| --- | --- | --- |
| ancienne fenêtre, mémoire la plus haute d'un parcours de 38 gestes | 74 Mio (PSS), 122 Mio (RSS) | [desktop-linux](../results/desktop-linux.json) |
| la même, avec rendu d'un film | 571 Mio (PSS) | [atelier-film](../results/atelier-film.json) |
| huit clients scriptés de l'ancien serveur MCP | 290 tours par seconde ; 144 avec Rustudio | [atelier-mcp](../results/atelier-mcp.json) |
| six copies modifiées et construites en même temps | 140 ms | [six-mcp-linux](../results/six-mcp-linux.json) |
| horloge de simulation, Blood contre Rust | même temps, à la dispersion près | [atelier-micro](../results/atelier-micro.json) |
| brins d'herbe rangés, Blood contre Rust | 29 % de temps en moins | [atelier-micro](../results/atelier-micro.json) |
| ancienne fenêtre et Rustudio 0.11.3, même scène | 79 % de points identiques | [desktop-visual](../results/desktop-visual.json) |

Ce que ces chiffres ne disent pas :

- Un tour de client lit, change, construit et vérifie. Aucune IA n'y pense : cela ne dit pas combien d'agents une machine supporte. BloodStudio compte les classes, Rustudio ouvre aussi le document : ce n'est pas le même travail.
- La PSS partage les pages communes entre programmes, la RSS les compte plusieurs fois. Un pic très court peut manquer.
- Deux petits noyaux ne mesurent pas un éditeur entier.
- Roblox Studio, Windows et macOS n'ont jamais été mesurés.

## Refaire

```sh à la main
make bench BENCH_ARGS="--pairs 30 --warmups 4"
python3 tools/measure_native.py --display-wrapper build/test-display --runs 3
```

Le premier demande Rust 1.99, le second [l'ancienne fenêtre construite](DESKTOP.md). Les comparaisons avec Rustudio demandent aussi Rustudio : `python3 tools/parallel_bench.py --help`, `node tools/agent_bench.mjs --help`. Sur Windows, le [kit de mesure](../tools/windows/README.md) n'a pas été essayé.
