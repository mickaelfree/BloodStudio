# garde : chaque envoi Git vérifié tout seul

```sh
studio garde JEU                       # ce qui vérifie ce jeu aujourd'hui, ici et sur GitHub
studio garde JEU --write               # ici : un crochet Git, avant chaque git push
studio garde JEU --write --archive https://… --somme SHA256    # sur GitHub : un fichier Actions
studio garde JEU envoi [AVANT [APRES]] # à la main : une version, et ce qu'elle change
```

La réponse tient sur un téléphone : des lignes courtes, pas de tableau.

```
✓ Filon : tout est juste
  Version 2b5d73b, comparée à 1a659f3
  Prix et articles
    Boutique, Pioche, Price : 50 → 80
  Objets des cartes
    Decor_Wagon : 2 → 3
  Parties
    3 justes sur 3
  Note
    86 sur 100, comme avant
```

Sortie : 0 juste ; 2 à corriger, ou rien n'a pu être vérifié. Une note ou un coût qui bouge est dit, et n'arrête rien. Une partie retirée ou changée est dite : c'est aussi comme cela qu'une faute se cache. Un jeu sans partie « se construit, mais aucune partie ne le joue ». Ce qui n'a pas répondu est sous « Pas mesuré ».

Jamais de publication : la page donne seulement la commande, pour une personne.

## Ici : le crochet

- `.git/hooks/pre-push` joue la version envoyée, pas le dossier où l'on travaille : `check`, `play`, et ce qui change. Sans la note ni le coût, trop longs pour un envoi.
- Une étiquette (`git tag`) est vérifiée comme la version où elle mène.
- Une faute retient l'envoi. `git push --no-verify` envoie quand même ; effacer le fichier l'enlève.
- `studio share`, le bouton Git du bureau et `studio git share` n'obéissent à aucun crochet, celui d'un dépôt pouvant venir de n'importe qui : ils lisent celui-ci, et font eux-mêmes la même vérification (`studio garde JEU crochet`).
- Les réponses des parties restent dans `.git/studio-garde` : seul ce qui a changé est rejoué ([`veille`](../project/veille/README.md)).
- Un dépôt de plusieurs jeux a un crochet et une ligne par jeu. Un crochet écrit par quelqu'un d'autre, ou complété à la main, n'est jamais remplacé, ni `core.hooksPath` changé : la ligne à ajouter est donnée. De même pour le fichier de GitHub.

## Sur GitHub : le fichier

`.github/workflows/studio-JEU.yml`, une quarantaine de lignes : prendre le jeu, prendre l'archive du studio, vérifier. La page est dans le résumé de l'exécution.

- L'archive vient de `studio pack make`, qui donne sa somme (`sha256`). À une personne de la mettre en ligne, à une adresse `https://` qui ne change pas. Si la somme n'est pas la bonne, rien n'est ouvert.
- Lecture seule, aucun secret, l'action `checkout` par son numéro de version entier, `pull_request` et jamais `pull_request_target`. Rien de ce que choisit quelqu'un d'autre n'est écrit dans une commande.
- Une seule exécution à la fois par branche.
- Chaque exécution prend des minutes GitHub Actions : sur un dépôt privé, elles sont comptées.

## Un envoi d'une copie étrangère

- `build/` n'est jamais pris dans Git : il garde les réponses des parties, et de fausses réponses feraient passer une partie fausse.
- Un lien symbolique est refusé, jamais suivi.
- Les mots du jeu sont écrits comme du texte : ni lien, ni image, ni ordre pour le terminal.
- Les commandes du studio ne reçoivent aucune clé de l'environnement.

## Comment la version d'avant est choisie

Celle que Git ou GitHub donne. Pour une branche neuve, une version effacée en ligne ou une demande de fusion : en remontant par le premier parent, la première déjà en ligne sous un autre nom.

## Limites

- Temps, 4 cœurs : un petit jeu, 0,1 à 0,3 s par envoi ici, et 6 s sur la machine nue, de l'archive à la page. Un grand jeu (`DernierPhare`), 0,6 s ici quand ses parties n'ont pas changé, environ 25 s quand elles sont toutes à rejouer, et huit minutes avec les deux notes sur une machine chargée.
- Tué au milieu, `envoi` sans `--garde` laisse un dossier `.studio-garde…` dans le dossier provisoire du système.
- Jamais joué par GitHub lui-même : le fichier est joué ligne par ligne ici, `checkout` refait avec `git`.
- Une copie étrangère peut changer le fichier de vérification dans sa propre demande : relire `.github/` avant de fusionner. GitHub ne lui donne ni secret ni droit d'écrire.
- Ce que lit [`git`](../git/README.md) en Blood : un dépôt partiel, `reftable` ou avec des sous-modules est refusé. Avec LFS, les fichiers gardés ailleurs ne sont que leur adresse, et le jeu ne se construit pas.
- Un autre outil qui envoie sans lancer les crochets de Git n'est pas vérifié ici.
- Un prix écrit dans un script, hors des réglages, n'est vu que comme un script changé.

## Épreuves

`cd studio && blood test --timeout 120 garde`, après `make game-tools`. `sends_tests` : de vrais `git push` et `studio share`, bons et mauvais. `bare_tests` : le fichier de GitHub sur une machine où le dépôt, Blood, les dossiers personnels et le réseau sont cachés ; une autre archive ; de fausses réponses, d'abord vérifiées capables de tromper `studio play` ; un lien vers un secret. Il écrit `SKIPPED` si le système refuse un monde à part (`unshare`) : ce n'est pas une réussite.
