# L'ancienne fenêtre

La fenêtre du studio est maintenant `build/studio desk` : [son mode d'emploi](../studio/desk/README.md). Elle fait tout ce que faisait celle-ci, sauf comparer deux copies côte à côte ; pour cela, `studio ways diff` ou [AGENTS](AGENTS.md).

[Sommaire](../README.md#toutes-les-pages)

L'ancienne, en GTK, reste le temps de finir le remplacement. Ne commence pas un jeu avec elle.

## L'ouvrir

- **Télécharger** : [l'archive Linux x86-64](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip) contient une version plus vieille que ce dépôt. L'extraire en entier, puis ouvrir `BloodStudio.desktop`. [Sommes de contrôle](../downloads/SHA256SUMS).
- **Construire** : `bash tools/cloud-setup.sh`, puis :

```sh à la main
make desktop
build/BloodStudio games/CoinRush/studio.game
```

Elle demande GTK 4.12, GtkSourceView 5, libcurl 7.85, Jansson 2.10 et libsoup 3.2, ou plus récent.

![L'ancienne fenêtre et le pont choisi dans Sky Islands](media/editor.png)

## Ce qu'elle sait encore

| Pour | Faire |
| --- | --- |
| ouvrir un jeu, une place `.rbxl` de 8 Mio au plus, ou une scène du studio | **File → Open from File** |
| choisir, déplacer, agrandir, tourner | 1, 2, 3, et Ctrl 4 |
| cadrer | F |
| jouer, à deux, arrêter | F5, F7, Échap |
| convertir un script en Blood, en Luau | Ctrl Maj B, Ctrl Maj L |
| chercher dans tous les scripts | Ctrl Maj F |
| recevoir, envoyer un jeu | **File → Pull from Roblox…**, **File → Publish** |
| Sculta, Blood → Luau, film, photo, copies d'agents | onglet **Plugins** |

Les mêmes prudences que partout : un envoi **remplace** tout le contenu de la place, une clé ne se montre jamais, un script ne se lance que si tu lui fais confiance. L'envoi et la connexion au compte n'ont été essayés que sur de fausses réponses.

## La vérifier

```sh à la main
cc -std=c17 -O2 tests/wayland_test.c -o build/test-display
python3 tools/check_desktop.py --display-wrapper build/test-display
make test-fusion PYTHON=/usr/bin/python3
BLOODSTUDIO_TEST_DISPLAY="$PWD/build/test-display" python3 -m unittest discover -s tests -p 'test_account_*.py'
BLOODSTUDIO_TEST_DISPLAY="$PWD/build/test-display" python3 tests/test_publish.py
make smoke-editor
```

`tests/test_account_*.py` demande que le port 53682 soit libre. `BloodStudio-Tools.desktop` ouvre des outils Python plus anciens encore, pour un projet Rojo.
