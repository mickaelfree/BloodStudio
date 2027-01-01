# De l'idée au jeu prêt, en dix étapes

Sans rien savoir coder. Chaque étape a une commande, une chose à regarder et ce qui peut rater. Les durées ont été mesurées sur quatre cœurs, sans carte graphique.

[Retour au sommaire](../README.md)

## 1. Préparer la machine

Une seule fois, environ dix minutes : 10 min 41 s mesurées pour `make game-tools` dans un dossier neuf, sans aucun cache, sur quatre cœurs (1er janvier 2027). `studio` est prêt après une minute, et fait puis joue un jeu après 1 min 40 s. Il faut Ubuntu 24.04 ou un Linux proche.

```sh une fois
git clone https://github.com/mickaelfree/BloodStudio.git
cd BloodStudio
bash tools/cloud-setup.sh
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
make game-tools
```

**Regarde :** `build/studio` dit quoi faire. Pressé ? [Dix minutes](DIX-MINUTES.md) suffisent pour un premier jeu.

**Ce qui peut rater :**
- `blood: command not found` : la ligne `export` est à refaire dans chaque nouveau terminal.
- `no space left on device` : il faut environ 3 Go libres, dont 1,9 Go pour le cache de Blood (`~/.cache/blood`).

**Où va ce temps :** 1 min 40 s pour `studio` et ce qui joue un jeu, 3 min pour les trente-huit programmes réunis en un seul, 5 min pour les autres, construits un par un. Ce qui le réduirait, par ordre de gain : réunir aussi ceux-là dans le même fichier (`together` dans `tools/build-tools.sh`), garder le cache de Blood d'une machine à l'autre (4 min au lieu de 10 min 41 s, mesuré), ou télécharger une archive déjà construite (`studio pack`).

## 2. Écrire l'idée

Une idée tient en une phrase : *on casse des rochers, on s'achète une meilleure pioche, on ouvre la grotte*. Choisis le genre : `simulateur`, `combat`, `tycoon`, `obby` ou `course`. Puis écris la fiche, un fichier texte `games/MaMine.fiche` :

```fiche games/MaMine.fiche
nom MaMine
genre simulateur
theme mine
langue francais
monnaie Or depart 50
zone Carrière
  objet Rocher gain 5 coups 3 nombre 10
  objet Cuivre gain 12 coups 5 nombre 6
zone Grotte prix 500
  objet Rubis gain 30 coups 8 nombre 5
article Pioche en fer prix 150 force 2
article Bottes rapides prix 80 vitesse 24
oeuf Œuf de pierre prix 100
  pet Taupe chance 70 bonus 10
  pet Dragon chance 30 bonus 50
cadeau 25 50 100
```

Tous les mots permis, pour chaque genre :

```sh
build/studio game
```

**Regarde :** une fiche toute faite de chaque genre, dans `tests/game/`.

**Ce qui peut rater :** des mots d'un autre genre. Un `ennemi` va dans un `combat`, une `machine` dans un `tycoon`. L'étape 3 le dit, avec la ligne et un exemple juste.

## 3. Faire le jeu

Une seconde : carte, modèles, écrans, scripts et parties d'essai.

```sh
build/studio game games/MaMine.fiche games/MaMine
build/studio desk games/MaMine --image games/MaMine/build/fenetre.png
```

**Regarde :** `games/MaMine/build/fenetre.png`, ta carte vue d'en haut.

![La fenêtre du studio : la liste des objets à gauche, la carte au milieu, les réglages à droite](guide/fenetre.png)

**Ce qui peut rater :** la réponse dit `"ok":false`. Chaque erreur donne sa ligne et la ligne juste à recopier.

## 4. Jouer toi-même

```sh fenêtre
build/studio desk games/MaMine
```

Clique sur **Jouer**. Z Q S D ou W A S D pour marcher, Espace pour sauter, un clic pour frapper ce qui est tout près ou pour acheter, F7 pour jouer à deux, Échap pour arrêter.

**Regarde :** sais-tu quoi faire dans les trente premières secondes ?

![Le jeu en marche : le joueur, son argent, son but, la boutique](guide/jeu.png)

**Ce qui peut rater :** la fenêtre ne s'ouvre pas sans écran, par exemple sur un serveur. L'image de l'étape 3 marche partout.

## 5. Changer

Ajoute ces deux lignes à la fin de `games/MaMine/studio.fiche` :

```ajout games/MaMine/studio.fiche
zone Volcan prix 2000
  objet Diamant gain 120 coups 12 nombre 4
```

Puis refais le jeu. Pour changer tout le style, donne un thème : `mine`, `foret`, `bonbon`, `espace`, `pirate`, `arene` ou `grimoire`.

```sh
build/studio game games/MaMine
build/studio theme games/MaMine pirate
build/studio desk games/MaMine --image games/MaMine/build/fenetre.png
```

**Regarde :** la nouvelle image. Le thème change la carte, la lumière, les écrans et les sons ensemble.

**Ce qui peut rater :** changer l'ancienne fiche, `games/MaMine.fiche`. Après l'étape 3, la vraie est dans le dossier du jeu. Un fichier que tu as changé à la main n'est plus jamais refait ; la réponse le cite dans `kept`.

## 6. Régler les prix

Le studio joue trente jours à la place de trois joueurs : débutant, régulier, très fort.

```sh
build/studio balance games/MaMine
build/studio balance games/MaMine --write
build/studio game games/MaMine
```

**Regarde :** « Ce qui ne va pas ». Avec cette fiche, tout est acheté en moins de cinq minutes. Les prix proposés font durer environ une heure.

**Ce qui peut rater :** monter seulement les prix. Pour durer plusieurs jours, il faut d'autres zones, articles et œufs.

## 7. Chercher les défauts

Un faux joueur essaie tout, puis triche. Dix secondes à une minute.

```sh
build/studio robot games/MaMine
build/studio ux games/MaMine --images games/MaMine/build/ux
```

**Regarde :** `games/MaMine/build/ux/index.html`, chaque écran sur téléphone, tablette et ordinateur.

**Ce qui peut rater :** croire qu'un rapport vide veut dire un jeu sans défaut. Le robot en manque encore beaucoup, et il ne sait pas si c'est amusant. Fais jouer quelqu'un.

## 8. Lire la note

```sh
build/studio note games/MaMine
```

**Regarde :** la note sur 100, et chaque point perdu avec la commande qui le rend. Ce jeu a environ 92.

**Ce qui peut rater :** le jeu est muet, et c'est normal ici. Roblox ne joue que des sons déjà envoyés chez lui : leurs numéros restent vides jusque-là.

## 9. Préparer l'icône, la miniature et la vidéo

Une à deux minutes, puis six secondes pour écrire une bande-annonce.

```sh
build/studio make games/MaMine
build/studio film games/MaMine --modele simulateur
build/studio film games/MaMine Bande --still 4.5
```

**Regarde :** `games/MaMine/build/MaMine.html`, puis `games/MaMine/build/films/Bande-4.5s.png`. Le film entier se fait avec `build/studio film games/MaMine Bande` ; il demande plusieurs minutes.

![La miniature faite par le studio : la carte vue d'en haut, le nom du jeu en grand](guide/miniature.png)

**Ce qui peut rater :** refaire la vidéo à chaque petit changement. Garde cette étape pour la fin.

## 10. Mettre en ligne sans risque

Ouvre d'abord `games/MaMine/build/MaMine.rbxlx` dans Roblox Studio et joue avec **Test**. Le vrai Roblox a toujours le dernier mot.

Regarde ce que le jeu a pris dans le studio sans licence écrite, et demande à leurs auteurs avant de publier :

```sh
build/studio find --licences games/MaMine
```

Ensuite, envoie un **brouillon** dans un jeu de test **vide** : l'envoi remplace tout ce qu'il contient.

1. Sur le site de Roblox, crée un jeu vide. Son numéro est après `/places/` dans l'adresse de la page.
2. Ajoute `place NUMÉRO` dans `games/MaMine/studio.game`.
3. Crée une [clé Open Cloud](https://create.roblox.com/docs/cloud/guides/usage-place-publishing) pour ce jeu seulement, avec le droit `universe-places:write`.
4. Envoie :

Dans la fenêtre, tout cela est sur une page : **Compte Roblox**, depuis l'accueil ou « Plus ». Elle copie l'adresse où faire la clé avec les bonnes cases cochées, la garde, l'essaie et lie le jeu. Au terminal, `build/studio compte cle` la demande sans l'afficher, une fois pour toutes ; ou, pour ce terminal seulement :

```sh en ligne
export ROBLOX_API_KEY=…
build/studio push games/MaMine
```

La réponse montre ce qui partirait, et rien n'est parti. Elle donne la commande qui l'envoie : la même, avec `--yes` et un mot de douze signes. Relance celle-là.

**Regarde :** la version reçue, dans le tableau de bord de Roblox. Personne d'autre ne la voit. `build/studio push games/MaMine --live NUMÉRO` montre ce que les joueurs recevraient, et la commande qui la leur donne.

**Ce qui peut rater :**
- Montrer sa clé. Jamais dans un message, un fichier ni une capture d'écran.
- Cet envoi n'a été essayé que sur un faux Roblox. Garde une copie de ton jeu.
- Une fois en ligne, ne change plus les noms des monnaies, zones, articles et animaux : les joueurs perdraient ce qu'ils ont. Ajoute plutôt du nouveau.

## Et après

| Pour | Commande |
| --- | --- |
| n'importe quoi, dit avec tes mots | `build/studio aide "ce que je veux faire"` |
| voir trois directions pour la même idée | `build/studio ways games/MaMine.fiche games/Trois` |
| une carte avec du relief | `build/studio world`, puis [le guide des mondes](../studio/world/README.md) |
| d'autres morceaux : quêtes, échanges, équipes | `build/studio add games/MaMine`, puis [les kits](../kits/README.md) |
| des écrans d'un autre style | `build/studio ui games/MaMine`, puis [ECRANS](ECRANS.md) |
| faire travailler une IA | [AGENTS](AGENTS.md) |
| demander la prochaine chose à faire | `build/studio next games/MaMine` |
