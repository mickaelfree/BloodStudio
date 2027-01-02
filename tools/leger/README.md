# Léger

Le studio, pesé et gardé léger.

```sh
cd tools/leger && blood run --release -- mesure     # poids, code en double, départ, mémoire de chaque programme
cd tools/leger && blood run --release -- garde      # refuse plus d'un dixième de recul
cd tools/leger && blood run --release -- page       # refait CHIFFRES.md et garde ces chiffres
```

Les chiffres sont dans [`CHIFFRES.md`](CHIFFRES.md).

## Un fichier, plusieurs noms

`bash tools/build-tools.sh`, sans nom, fait de la plupart des outils un seul programme, `build/leger/ensemble`. Chaque `build/bloodstudio-NOM` est un autre nom de ce fichier (un lien dur) : il regarde le nom du fichier lancé, et fait ce travail. Un fichier mis de côté (`vrai-bloodstudio-robot`, `bloodstudio-robot.ancien`, `robot`) marche encore ; sous un nom sans rapport, il le dit et s'arrête. Commandes, réponses et fichiers produits ne changent pas.

Blood 0.0.29 ne laisse pas un programme appeler le `main` d'un autre. `construire` copie donc `studio/` dans `build/leger/studio` et y change une seule chose : `pub fn main` devient une fonction. Les sources du dépôt ne bougent pas, et chaque outil se construit encore seul : `bash tools/build-tools.sh robot`, plus court après un changement. Le nom redevient alors un fichier à part, jusqu'à la construction suivante sans nom.

Un nouvel outil : une ligne de plus dans `together+=(` de `tools/build-tools.sh`. Son `main` doit commencer par `needs { … }` ou par `provide { … }` ; sinon `construire` le dit, et les programmes se font un par un, comme avant.

Le fichier commun n'a ni épreuves ni paquets de `test_deps`. `blood check` laisse pourtant une épreuve de `main.blood` se servir de `proof`. `construire` cherche donc d'abord ces usages hors des fichiers `*_tests.blood`, les dit avec leur fichier et leur ligne, et s'arrête ; `blood test` ici fait le même contrôle. Il lit le texte, pas les types : dans un fichier où une variable porte aussi le nom du paquet, il ne dit rien.

Restent à part :

- `studio`, la porte : tout le monde l'attend, et il demande plus au compilateur ;
- `compte`, `envoi` et `https` : ils lisent la clé Roblox ou l'envoient. Chacun garde son fichier, court à relire. `stats` et `studio` lisent aussi la clé, par `compte.key()` : `stats` est dans le fichier commun depuis le début ;
- `vm`, qui a son profil ; `audio` et `vfx`, qui calculent des secondes entières et demandent plus au compilateur ; `clip`, qui perdait 30 % de sa vitesse avec les autres, et `desk`, 3 à 5 % ;
- `pack` et `proof`, qui se recopient ailleurs.

## Rien n'a changé

`leger pareil BUILD BUILD [MOT|2/3]` lance les mêmes commandes avec deux constructions, dans un dossier de même nom, et compare réponse, message, code de sortie et chaque fichier. Seuls les temps que les programmes disent d'eux-mêmes sont oubliés.

## Limites

- Le code en double se compte par empreinte, adresses effacées : c'est un minimum.
- Un disque sans liens durs garde des copies : `cp -r build` aussi. Tout marche, le poids revient.
- Le départ gardé est un rapport avec le départ de `leger` : il supporte une autre machine, pas une machine très occupée.
- La mémoire au départ bouge d'environ 10 % pour le même programme : Linux compte aussi les pages du fichier qu'il avait déjà lues. Le chiffre gardé est pris du côté haut.
- Le temps de construction n'est pas gardé : il dépend trop de la machine.

## Windows et macOS

Essayé avec un petit programme, depuis Linux, le 1er janvier 2027. Blood 0.0.29 compile pour Windows, macOS et Linux ARM (`--target`), mais l'assemblage final s'arrête : il lui faut `kernel32.lib` de Windows, l'assembleur et les bibliothèques d'Apple, ou `Scrt1.o` de Linux ARM. Il faut donc une machine de ce système, ou ces fichiers.

Il resterait ensuite à changer, dans les outils : `/proc/self/exe` pour se retrouver, lu par la plupart ; la fenêtre, qui parle à X11 ; `execve` et le monde vide de `studio/pack`. Rien de cela n'est commencé ici.

## Ce qui vient encore du système

[`DEHORS.md`](DEHORS.md) : chaque endroit qui lance `env`, `sh`, `cp` ou un autre, et ce qui le remplace.
