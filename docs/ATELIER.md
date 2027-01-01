# Blood Photo et éditeur Linux · mesures du 30 décembre 2026

Les tests ont utilisé des projets synthétiques sur Linux x86-64. Les [instructions de lancement](PHOTO.md) et les [contrôles visuels](VISUAL.md) sont indépendants des mesures de performance. Windows, macOS et Roblox Studio restent à mesurer.

## Trois agents et neuf rendus par MCP

Trois agents ont chacun reçu une copie isolée et la même image de Sky Islands, extraite à 1,6 seconde de la vidéo de test Bloodshot. Chaque agent a créé trois versions avec `render_photo`, examiné les réductions et retenu la troisième après correction du cadrage. Les deux miniatures mesurent 1 920 × 1 080 et l’icône 512 × 512. Les neuf empreintes SHA-256 ont été vérifiées. La reproduction des trois versions retenues par la CLI a donné les mêmes octets que MCP.

Deux appels MCP se sont chevauchés au maximum dans cette série. Les [neuf mesures](../results/atelier-photo.json) couvrent le lancement de Node, la connexion stdio, le calcul, la réduction et la réponse. Les intervalles entre commandes incluent des décisions des agents. Ces mesures ne déterminent ni la capacité maximale ni la mémoire des modèles. Les recettes sont publiques, les captures restent locales. [Reproduire le montage de 17 secondes](../film/desktop/README.md#blood-photo).

## Mémoire du bureau

Trois démarrages à froid du processus par parcours, avec un dossier utilisateur temporaire neuf et une surface Wayland de test. Chaque valeur est la médiane des trois pics observés sur l’arbre de processus Linux. Le rendu MP4 utilise le moteur Bloodshot installé séparément. Le parcours de l’éditeur comprend plusieurs outils, le pic ne peut pas être attribué à Photo seul.

| Parcours et données brutes | PSS, Mio | RSS, Mio |
| --- | ---: | ---: |
| [Lecture des attaches binaires](../results/atelier-links.json) | 54,1 | 112,2 |
| [Édition, photo, Jouer, essayage et duo](../results/atelier-editor.json) | 103,6 | 178,1 |
| [Fusion sans encodage vidéo](../results/atelier-fusion.json) | 79,6 | 149,8 |
| [Fusion avec rendu et encodage MP4](../results/atelier-film.json) | 571,0 | 735,0 |

La PSS répartit les pages partagées. La RSS les compte dans chaque processus. Les lectures de smaps_rollup visent 5 ms entre échantillons, avec un décalage entre processus. Des pics courts peuvent manquer. Le serveur graphique, le pilote du test, les services externes et la mémoire GPU sont exclus. Les durées incluent les pauses du scénario. Aucun seuil minimum de RAM ni rapport de vitesse global ne peut en être déduit.

## Modifications validées par clients MCP scriptés

Sur le même projet Jump Lab, chaque client lit un script, alterne le saut entre 8 et 16, puis lance la construction Rojo et la vérification. Les deux variantes ont donné les mêmes comptes pour les sept classes explicites, soit neuf instances. BloodStudio utilise `--classes`. Rustudio utilise `--stats`, ouvre le document et expose aussi des classes implicites. Les chemins de validation ont des coûts différents. Les chiffres caractérisent ces deux parcours avec Node 26.15.1 et Rojo 7.7.1. Ils excluent l’IA, Photo et Jouer.

| Clients | BloodStudio, cycles/s | Rustudio, cycles/s | Pic RSS BloodStudio, Mio | Pic RSS Rustudio, Mio |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 56,4 | 28,7 | 106,4 | 123,4 |
| 2 | 104,1 | 53,6 | 193,5 | 227,7 |
| 4 | 138,3 | 73,4 | 363,6 | 433,5 |
| 8 | 289,9 | 144,1 | 714,6 | 851,4 |
| 16 | 352,5 | 163,1 | 1 378,3 | 1 545,5 |

Le graphique trace BloodStudio puis Rustudio, en cycles validés par seconde.

```mermaid
xychart-beta
    title "Débit MCP sur Jump Lab"
    x-axis "Clients scriptés" [1, 2, 4, 8, 16]
    y-axis "Cycles par seconde" 0 --> 380
    line [56.4, 104.1, 138.3, 289.9, 352.5]
    line [28.7, 53.6, 73.4, 144.1, 163.1]
```

[Rapport complet](../results/atelier-mcp.json) · 320 cycles par ligne et par outil, 3 200 réussites. Les serveurs restent ouverts entre les cycles. Les vagues sont synchronisées. La somme des RSS des serveurs et de leurs enfants observés exclut le pilote et peut compter des pages plusieurs fois. À 16 clients, la médiane d’un cycle est de 36,4 ms pour BloodStudio et 83,2 ms pour Rustudio. Une série par configuration ne permet pas de prédire une limite de concurrence.

## Deux microbenchmarks après contrôle de parité

Même processeur i9-9900K, même cœur logique, mêmes entrées et mêmes sorties vérifiées. Rust utilise le niveau 3 et la cible native. Blood 0.0.26 utilise le profil release optimisé au niveau 3. Trois paires de chauffe précèdent vingt paires alternées. Les durées médianes de processus incluent le démarrage et le contrôle de sortie.

| Noyau | Itérations | Rust, ms | Blood, ms |
| --- | ---: | ---: | ---: |
| fixed_sim | 10 000 000 | 153,95 | 152,79 |
| grass_pack | 4 194 304 | 134,74 | 95,84 |

Sur fixed_sim, l’écart est inférieur à la dispersion des mesures. Sur grass_pack, la durée médiane est inférieure de 28,9 % en Blood sur cette série. [Échantillons et paramètres](../results/atelier-micro.json). Aucune de ces valeurs ne mesure un éditeur complet.

## Reproduire sur Linux

Utiliser le [guide de compilation](DESKTOP.md#build-and-verify) et le [parcours Fusion](FUSION.md) avec le moteur vidéo facultatif pour la quatrième mesure. Vérifier les deux variantes de Jump Lab avec Rojo avant le test. La variable RUSTUDIO_API_DUMP doit désigner le fichier de référence local.

```sh
python3 tools/measure_native.py --display-wrapper build/test-display --runs 3
python3 tools/measure_native.py --display-wrapper build/test-display --runs 3 --links
python3 tools/measure_native.py --display-wrapper build/test-display --runs 3 --fusion
BLOODSHOT_TRACE=cpu python3 tools/measure_native.py --display-wrapper build/test-display --runs 3 --fusion --render
node tools/agent_bench.mjs --engine ./build/bloodstudio --rustudio "$(command -v rustudio)" --workers 1,2,4,8,16 --cycles 320 --output build/repeat-mcp.json
cd tools/mesure && taskset -c 3 blood run --release -- --rust-release --pairs 20 --warmups 3 --output ../../build/repeat-micro.json
```
