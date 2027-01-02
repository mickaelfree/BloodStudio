# Fabriquer, contrôler et donner un kit

[Sommaire](../README.md#toutes-les-pages) · [La liste des kits](../kits/README.md) · [Les outils ajoutés](PLUGINS.md)

Un kit est un morceau de jeu prêt : `studio add MonJeu KIT`. Chaque réponse est une ligne de JSON ; sortie 0 : bon, 2 : à corriger ou refusé.

```sh
build/studio kit                                       # la liste des commandes
build/studio kit neuf > peche.fiche                    # une fiche à copier et à changer
build/studio kit neuf peche.fiche mes-kits/peche           # le kit entier, contrôlé et joué
build/studio kit neuf mes-kits/peche                       # refait après un changement de mes-kits/peche/kit.fiche
build/studio kit essai mes-kits/peche menu zones           # dans un jeu neuf avec d'autres, joué puis jeté ; --tous
build/studio kit verifie kits                          # ce qui ne va pas, dans un kit ou dans tous
build/studio kit extraire games/Mine Cloche mes-kits/cloche
build/studio kit publier mes-kits/peche ../kit-peche --licence MIT
build/studio kit recevoir https://exemple.org/kit-peche --write
```

## La fiche

`studio kit neuf` en montre une complète, avec chaque mot expliqué. En bref :

| Mot | Ce qu'il dit |
| --- | --- |
| `kit`, `texte`, `titre`, `couleur`, `touche`, `ordre`, `besoin` | le nom, la phrase, la fenêtre, sa place dans le menu, les autres kits qu'il faut |
| `reglage NOM VALEUR PETIT..GRAND : …` | un nombre que le jeu peut changer |
| `garde NOM VALEUR`, `garde NOM par liste` | un nombre sauvé pour chaque joueur, ou un par ligne |
| `commun NOM VALEUR` | un nombre pour tout le serveur, pas sauvé |
| `montre "…%s" \| "…%s" = CALCUL` | une ligne de la fenêtre, en anglais puis en français ; quatre au plus |
| `ligne ID "nom" \| "nom" CHAMP NOMBRE…`, `detail` | la liste de la fenêtre |
| `action NOM "bouton" \| "bouton"` | ce qu'un joueur peut faire ; `ligne` à la fin : le bouton de chaque ligne ; sans texte : pas de bouton |
| `bloc NOM action` | toucher ce bloc de la carte fait l'action |
| `chaque RÉGLAGE action` | l'action se fait toute seule |
| `trou NOM = VALEUR : …` | un calcul à écrire à la main ; sans `= VALEUR`, quelque chose à faire, lancé par `fait NOM` |

Dans une action, d'abord ce qu'elle demande (`attente`, `exige … "sinon"`, `paie`), puis ce qu'elle fait (`mets`, `gagne`, `gagne … tous`, `fait`, `dit`, et `si QUESTION : …`). L'outil refuse l'ordre inverse : rien n'est payé ou donné à moitié. Une attente est sauvée avec le joueur : partir et revenir ne la raccourcit pas.

Ce qui sort : le serveur, la fenêtre et son script, les réglages, `kit.txt`, les textes en deux langues, un exemple de carte à une place libre, la page, et deux parties. Téléphone, manette, menu et langues compris.

- **Les parties ne copient pas le programme.** L'outil calcule à part, depuis la fiche, ce que le joueur doit voir ; un programme qui fait autre chose échoue.
- **Les trous.** Le kit marche avant qu'ils soient remplis. `trous` les nomme avec leur ligne ; retirer `HOLE` quand c'est fait. Des lignes `> code` sous `trou` mettent ce programme dans la fiche.
- **Refaire.** Un fichier changé à la main reste (`gardes`) ; les autres suivent la fiche.
- **Ce que la fiche ne sait pas dire :** plusieurs fenêtres, un dessin ou un effet, un ennemi, un échange entre deux joueurs, des manches. Partir d'une fiche, puis écrire à la main.

## Ce que `verifie` regarde

Une `faute` est à corriger ; `a_voir` demande un avis. Pour garder exprès : `// admis CODE : pourquoi`, au-dessus de la ligne.

| Code | Ce qui ne va pas |
| --- | --- |
| `message.sans-controle`, `message.sans-limite` | ce que le client envoie est cru, ou sans limite de vitesse |
| `contact.de-loin` | un contact que le client peut inventer de loin |
| `depart.garde`, `depart.retour` | un joueur parti reste dans une table |
| `depart.sauvegarde` | la sauvegarde prise avant une attente, écrite après : perdue si le joueur part |
| `sauvegarde.absente`, `.nom`, `.objet` | vide et pas regardée, partie que personne n'ajoute, valeur qui ne se sauve pas |
| `liste.vivante` | une liste coupée pendant qu'on la parcourt : un joueur est sauté |
| `monnaie.sans-reponse`, `coup.sans-auteur` | un paiement peut-être refusé, un coup qui ne paie personne |
| `nombre.limite`, `nombre.long` | au-dessus de 2^53, ou trop long pour le bouton |
| `image.cout`, `fil.sans-fin` | un travail lourd à chaque image, une boucle qui survit au joueur |
| `reglage.mort`, `.absent`, `.fiche` | que rien ne lit, qui n'existe pas, mal nommé dans `kit.txt` |
| `texte.sans-traduction`, `texte.colle` | pas de français, ou un morceau de phrase |
| `touche.partagee`, `bouton.partage` | la même touche ou la même place qu'un autre kit |
| `page.touche`, `besoin.cache`, `besoin.inconnu`, `carte.meme-place`, `manette.perdue`, `partie.absente` | la page dit autre chose, un kit manque dans `needs`, deux cartes d'exemple l'une sur l'autre, rien de choisi à la manette, aucune partie |

Il lit, il ne joue pas. Il ne voit pas deux textes superposés (`studio ux`), ni une règle de jeu fausse : un boss qu'on tue de trop loin, une vie qui ne redescend pas. Une liste vide ne prouve rien.

## Extraire

`extraire JEU` nomme les morceaux du jeu ; avec un nom, montre ; avec un dossier, écrit et essaie. Le jeu ne change pas. Les nombres et textes écrits en haut d'un script deviennent des réglages. `liens` et la page du kit disent ce qui le tient encore au jeu : script partagé, script qui l'appelle, objet ou attribut fait ailleurs, bloc de la carte, réglage d'un kit que le jeu a changé. Si `essai` échoue, c'est qu'un de ces liens manque.

## Donner et recevoir

`publier` refuse un kit qui a une faute ou pas de licence, et fait un dossier avec `kit.publie` : version, licence, somme de chaque fichier, et ce que le kit fait. Rien n'est envoyé : ce dossier se donne tel quel ou se met dans un dépôt Git.

`recevoir` prend un dossier, ou une adresse `https://` ; `#sous/dossier` après l'adresse. Il montre d'abord ; `--write` copie dans `kits/`, ou dans `--vers DOSSIER`.

- **Rien du kit n'est lancé** : ses fichiers sont lus et copiés. De Git : une seule version, sans sous-module, lien ni programme du dépôt.
- **Droits** : `sauver`, `argent`, `reseau`, `achats`, `voyage`, `serveurs`, `exclure`, `services`, `identifiants`. L'outil les relit dans le code ; un kit qui fait plus que ce qu'il dit est refusé (`UNDECLARED`). Une version qui en demande de nouveaux attend `--droits NOM`.
- **Refusés** : code qu'on ne peut pas lire (`loadstring`, `require(numéro)`, `InsertService`), fichier hors de la liste ou changé, lien, autre chose que les textes et modèles du studio, version qui recule, kit changé ici depuis.
- Les sommes disent que le dossier est entier, pas qui l'a fait : elles ne sont pas signées. Les droits aident à relire ; ils n'enferment pas un kit, qui a dans le jeu les pouvoirs de tout script.
- Une adresse a besoin du programme `git` ; un dossier, non.

## Preuves

`cd studio && blood test kit`, après `make game-tools` et `bash tools/build-tools.sh kit` : chaque faute dans le plus petit script qui l'a, puis corrigée ; tous les kits du studio, sans fausse faute sûre ; une fiche refaite, un kit qui ment à sa fiche, un système sorti d'un jeu, un kit donné par dossier et par Git, et huit façons de cacher quelque chose.

| Kit d'essai | Écrit à la main | Lignes du kit | Seul, puis avec les 51 autres |
| --- | --- | --- | --- |
| Pêche : fenêtre, liste, bloc, sauvegarde | 35 lignes | 688 | passe, 53 parties |
| Cagnotte : tout le serveur ensemble | 33 lignes | 480 | passe, 53 parties |
| Fontaine : la carte seule, sans fenêtre | 19 lignes | 288 | passe, 52 parties |

Faire, contrôler et jouer un de ces kits prend moins d'une seconde. Pour comparer, à la main : `quotidien` a 381 lignes, `collection` 904, parties comprises ; `codes` en a 1551, faites en 23 minutes d'après ses commits. Ces kits font d'autres choses : c'est un ordre de grandeur.

54 fautes plantées une par une dans les vrais kits : 33 vues, 22 avant que les règles soient resserrées sur ce même essai. Les limites de vitesse, les paiements et les départs retirés sont tous vus (24 sur 24). Parmi les 21 autres, plusieurs ne changent rien au jeu, comme un mot dont on se sert seulement pour chercher dans une table ; elles n'ont pas toutes été relues.
