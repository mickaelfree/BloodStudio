<div align="center">
  <img src="docs/media/wordmark.svg" width="475" alt="BloodStudio">
  <p><strong>Un texte de quinze lignes devient un jeu Roblox : fait, joué, filmé.</strong></p>
  <img src="docs/guide/jeu.png" width="820" alt="Le jeu ouvert dans Blood Studio : un personnage devant des rochers, son argent, son but et la boutique à l'écran.">
</div>

Blood Studio fabrique des jeux Roblox avec des outils écrits en [Blood](https://github.com/anomalyco/blood). Un jeu est un dossier de texte. Rien ne part chez Roblox tant que tu ne le demandes pas.

## Ton premier jeu

Sous Ubuntu 24.04 ou un Linux proche, avec `git`, ouvre un terminal et copie ces lignes dans l'ordre. Sous Windows, le même studio tourne dans l'Ubuntu de Windows ; sur un Mac, dans une petite machine Linux : **[un parcours par système](docs/INSTALLER.md)**.

**1. Préparer.** Une seule fois, environ dix minutes, surtout de l'attente.

```sh une fois
git clone https://github.com/mickaelfree/BloodStudio.git
cd BloodStudio
bash tools/cloud-setup.sh
export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"
make game-tools
```

Plus tard, `git pull` puis `make game-tools` mettent cette copie à jour. Une commande s'arrête ? `build/studio doctor` dit ce qui manque à ta machine, et la ligne à copier.

**2. Faire le jeu.** Une seconde. `RoyaumeMine.fiche` est le texte qui le décrit.

```sh
build/studio game tests/game/RoyaumeMine.fiche games/MonJeu
```

La réponse commence par `"ok":true`. Le jeu est dans `games/MonJeu`.

**3. Jouer.** Une fenêtre s'ouvre : clique sur **Jouer**. Z Q S D pour marcher, Espace pour sauter. Va tout près d'un rocher et clique dessus pour le frapper. Échap arrête.

```sh fenêtre
build/studio desk games/MonJeu
```

**4. Changer.** Ouvre `games/MonJeu/studio.fiche` avec un éditeur de texte. Change `objet Rocher gain 5` en `objet Rocher gain 50`, enregistre, puis refais le jeu :

```sh
build/studio game games/MonJeu
```

Tout le style d'un coup :

```sh
build/studio theme games/MonJeu pirate
```

**5. Montrer.** Une à deux minutes. L'icône, la miniature, les sons et une vidéo arrivent sur une page.

```sh
build/studio make games/MonJeu
```

Ouvre `games/MonJeu/build/RoyaumeMine.html` dans ton navigateur. Pour jouer dans Roblox Studio, ouvre `games/MonJeu/build/RoyaumeMine.rbxlx`.

**Ensuite, demande au studio.** Dis ce que tu veux faire, avec tes mots : il donne trois commandes à copier. `build/studio` tout seul dit quoi faire maintenant.

```sh
build/studio aide "faire pleuvoir la nuit"
```

La suite, de ta propre idée au jeu prêt : **[le guide en dix étapes](docs/DEMARRAGE.md)**.

## Toutes les pages

| Je veux… | Page |
| --- | --- |
| un premier jeu, tout de suite | [DIX-MINUTES](docs/DIX-MINUTES.md) |
| faire un jeu depuis mon idée | [DEMARRAGE](docs/DEMARRAGE.md) |
| essayer le studio en dix minutes | [DIX-MINUTES](docs/DIX-MINUTES.md) |
| trouver une commande | `build/studio aide "ce que je veux"`, ou [COMMANDES](docs/COMMANDES.md) |
| connaître chaque mot d'une fiche | [La fiche](studio/game/README.md) |
| utiliser la fenêtre, souris et clavier | [La fenêtre](studio/desk/README.md) |
| changer un jeu Roblox qui existe déjà | [ROBLOX](docs/ROBLOX.md), [CONVERSION](docs/CONVERSION.md) de ses scripts |
| travailler avec une IA | [AGENTS](docs/AGENTS.md), [VITE](docs/VITE.md) pour qu'elle lise et écrive peu |
| de beaux écrans, faciles à utiliser | [ECRANS](docs/ECRANS.md), [UX](docs/UX.md) |
| des modèles 3D, des corps animés | [MODELES](docs/MODELES.md), [RIG](docs/RIG.md), [ANIMATIONS](docs/ANIMATIONS.md) |
| des attaques et leurs effets | [ATTAQUES](docs/ATTAQUES.md) |
| des icônes, des miniatures, une bande-annonce | [PHOTO](docs/PHOTO.md), [FILMS](docs/FILMS.md) |
| ajouter un outil au studio | [PLUGINS](docs/PLUGINS.md) |
| fabriquer, contrôler ou donner un kit | [KITS](docs/KITS.md) |
| l'installer sous Linux, Windows ou Mac, le mettre à jour | [INSTALLER](docs/INSTALLER.md) |
| comprendre comment c'est fait | [ARCHITECTURE](docs/ARCHITECTURE.md), [PLAY](docs/PLAY.md), [RENDU](docs/RENDU.md) |
| savoir ce qui marche, et ce qui a été mesuré | [COMPATIBILITE](docs/COMPATIBILITE.md), [PERFORMANCE](docs/PERFORMANCE.md) |
| savoir ce qui vient d'ailleurs | [PORTING](docs/PORTING.md), [UPSTREAM](docs/UPSTREAM.md), [NOTICE](NOTICE.md) |
| la fenêtre d'avant, et son téléchargement | [DESKTOP](docs/DESKTOP.md) |
| savoir ce qui manque, et le faire chercher | [MANQUES](docs/MANQUES.md), [PROMPT-RECHERCHE](docs/PROMPT-RECHERCHE.md) |
| continuer le projet | [REPRISE](docs/REPRISE.md), [ETAT-MISSION](docs/ETAT-MISSION.md), [CAHIER-DES-CHARGES](docs/CAHIER-DES-CHARGES.md), [le swarm](swarm/README.md) |

## À savoir

- Essayé sous Linux x86-64, et arm64 par émulation. Jamais sur un vrai Windows ni un vrai Mac : [ce qui est essayé](docs/INSTALLER.md).
- Aucun jeu n'a encore été envoyé sur le vrai Roblox depuis Blood Studio : seulement sur un faux, pour les essais.
- Blood est un langage jeune et ce studio aussi : garde une copie de ton travail.

Licence [GPL-3.0](LICENSE). Projet indépendant, sans lien avec Roblox.
