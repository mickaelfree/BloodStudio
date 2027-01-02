# Relecture de la vague 5, part a

Sur `fe79f805`, avec les vrais programmes construits de cette version, sur des jeux d'essai faits par les fiches de `tests/game`. Un seul relecteur. Une faute dite « vérifiée » a été reproduite deux fois. Aucun essai vers le vrai Roblox, aucune vraie clé. Écrit sur `task/relecture-vague-3`, la seule branche où ce relecteur peut pousser.

## Les fautes de `vague-3.md`, rejouées

| Scénario | Sur `fe79f805` |
| --- | --- |
| Commande arrêtée, travail à la main, `check`, puis `undo` | **corrigé** : refusé avec la liste, `--arret` rend, `redo` redonne ; dans la fenêtre aussi, par l'épreuve `desk` qui la mène |
| Une fiche écrite dont une partie échoue, dans la fenêtre | **corrigé** : « c'est écrit, mais le jeu a une faute », par l'épreuve `desk` |
| Fausses alertes du robot : `frappe-loin` (ArenaQuest), `barriere-fermee` (SautDesFruits, neuf et après `balance --write`) | **corrigé** : 0 grave ; les haies restent « à regarder » |
| `studio sauve`, `graphe`, `demande`, `aide` inconnus | **corrigé** |
| Une réponse de Roblox qui cite le début de la clé (`envoi`) | **corrigé** dans le code (`compte.masked`), lu, pas rejoué |
| `studio sortir` avec une variable partagée | **pas corrigé** ; attend dans `task/relecture-corrige-a` |
| `renomme`, puis refaire la fiche (article, zone) | **pas corrigé** ; même branche |
| `StoreName` changé, `sauve verifie` dit que personne ne perd rien | **pas corrigé** ; même branche |
| `regles` : `$prix` dans un message, `quitte le jeu : donner` | **pas corrigé** ; même branche |
| `piece nomme` muet, faux piège « M1 » | **pas corrigé** ; même branche |
| La clé collée dans la case du nom (fenêtre) | **pas corrigé** (`set_roblox`, lu) ; même branche |
| `balance --write` avec une ligne `sac` | **pas corrigé** ; `task/relecture-vague-4b` change ce fichier, non essayé |
| `poids` : jeu trop lourd pour être compté, boucle sans fin | **pas corrigé, corrigé ici** |
| Un script écrit pendant une commande, puis `undo` | **pas corrigé** : effacé |
| Fabrication coupée entre deux cartes | non rejoué |

## Les fautes nouvelles

| Gravité | Où | Quoi | État |
| --- | --- | --- | --- |
| important | `studio/journal` | `undo` rend le geste d'avant au lieu du dernier | corrigé |
| important | `studio/poids` | un jeu non compté est dit « rien de trop lourd », sortie 0 | corrigé |
| important | `studio/variant` | un son de plus de 8 Mo arrête la variante, sans dire lequel | corrigé |
| moyen | `studio/variant` | refaire : une image changée ne suit pas, une image retirée revient, sans un mot | corrigé |
| moyen | `studio/maillage` | `--fichiers` dans `models/` répond « ok », puis le jeu ne se construit plus | corrigé |
| moyen | `studio/maillage` | ses cinq épreuves sur de vrais jeux sont rouges | corrigé |
| mineur | `studio/messages` | un mot permis avec `$`, `"` ou `\` : « ok », et deux scripts qui ne se compilent pas | corrigé |
| mineur | `studio/terrain` | `--graine abc` donne la graine 0, avec « ok » | corrigé |
| mineur | `studio/ops` | premier `change` refusé quand `messages.txt` n'a jamais été généré | ouvert |
| mineur | `studio/variant` | `Or > Gemmes` avec `Gemmes > Perles` : refusé avec une raison fausse | ouvert |
| mineur | `studio/plan` | `plan palier N` n'a pas de plafond | ouvert |

Aucune faute de sécurité trouvée dans ce qui a été relu.

### `undo` rendait le geste d'avant

`studio/journal/words.blood`, `writes`. Le journal ne connaissait pas `pixel peint`, `pixel photo`, `pixel apprend`, `chemins`, `messages`, `sauve` et `envoi --neuf` : leur travail n'avait pas de ligne dans l'histoire.

```sh
build/studio change JEU --at REVISION --write move ID 1 0 0
build/studio pixel peint JEU Ours dessin 'calque main' image 'trait 1 1 5 5 -'
build/studio undo JEU      # UNDONE : l'objet revient, le trait reste
```

Pareil avec `chemins JEU fiche`, `sauve JEU`, `envoi JEU --neuf` ; après `chemins JEU`, `undo` répondait `NOT_LAST`. Maintenant le dernier geste est rendu, le précédent reste. Épreuve : « the words of a command, and its signature ».

### Un jeu non compté était dit léger

`studio/poids`. `RoyaumeMine` avec un script serveur qui crée vingt blocs libres à chaque image :

```sh
build/studio poids JEU     # « rien de trop lourd …, 6 non comptées », sortie 0
```

Avec `while true { n += 1 }`, la même phrase sans réserve. Maintenant : « rien ne dit qu'il est léger », la boucle avec son script, `"ok":false`, `sans_fin` dans le JSON, sortie 2. `studio note` et la fenêtre le disent aussi ; la note ne perd pas de point. Un budget est dépassé quand une boucle n'attend jamais. Épreuves dans `poids`, `judge` et `desk`.

### `studio variant`

`studio/variant/main.blood`.

```sh
build/studio variant JEU DEMANDE.variant NOUVEAU
cp AUTRE.png JEU/images/fond.png && rm NOUVEAU/images/parti.png
build/studio variant JEU NOUVEAU     # "written":0 : fond.png reste l'ancien, parti.png revient
```

Les images, sons et matières suivent maintenant la règle des autres fichiers : qui n'a pas bougé suit, qui a été changé ou retiré reste et est dans `kept`. Une variante faite avant cette correction garde ses images qui diffèrent, et le dit.

Avec un `.wav` d'une minute (10,5 Mo) dans `sounds/` : « file or program error: Invalid argument », rien n'est fait. Roblox en accepte 20. Épreuve des deux : « a picture of the first game follows, one of the variant stays ».

### `studio maillage`

`studio maillage JEU --fichiers JEU/models` y écrit `formes.json`. Ensuite `studio build JEU` refuse : « models/formes.json: ce genre de fichier n'est pas un modèle ». Un dossier du jeu, sauf sous `build/`, est refusé avant d'écrire. Épreuve : « the files for Roblox never go among those of the game ».

Les épreuves de `jeu_tests.blood` cherchaient « studio maillage DIR » dans l'aide, qui dit « JEU » : toutes s'arrêtaient là. Elles passent, les cinq. **Une épreuve rouge que personne n'a vue veut dire que ce paquet n'est pas lancé** ; les autres paquets n'ont pas été comptés.

### `studio messages` et `studio terrain`

`score : serveur vers joueur, mot un de haut ou "c$d"` : « rien à corriger », puis `code/client/Messages.blood` et celui du serveur ne se compilent pas. Refusé maintenant, avec sa ligne.

`studio terrain ile --graine abc` : `"ok":true,"graine":0`. Un nombre trop grand aussi. Refusé maintenant.

### Ouvertes

- (corrigé depuis, et la cause était autre : voir `vague-5b.md`) **Premier `change` refusé.** Un jeu avec un `messages.txt` écrit à la main et jamais généré : `studio change JEU --at REVISION --write …` génère lui-même les modules, puis se croit dépassé (`CONFLICT`, « the game changed since … »). La même demande passe ensuite. Rien n'est perdu. Piste : générer avant de lire la révision.
- **Deux monnaies en chaîne.** `Or > Gemmes` et `Gemmes > Perles` : « La monnaie « Perles » est écrite deux fois », ce qui est faux. Rien n'est écrit. Piste : dire que le nom est encore pris dans le premier jeu, ou passer par un nom de côté.
- **`plan palier 999999999 DOSSIER FICHE`** commence, et écrit 40 Mo en cinq secondes. Piste : un plafond, ou annoncer la place demandée.

## Ce qui a tenu

- **Sortir du jeu.** `../../evil` donné comme nom à 40 commandes, dans un jeu isolé : rien d'écrit dehors, sauf par `maillage --fichiers`, dont c'est le dossier demandé.
- **Ne pas rendre la main.** 25 commandes avec des nombres ou des dossiers démesurés : toutes refusent en moins d'une seconde, sauf `plan palier`. Un tube sans lecteur dans `images/` ne bloque aucune des 17 commandes essayées.
- **`studio/retour`** : aperçu sans écriture, puis place relue égale à la place reçue, textes sur plusieurs lignes, noms étranges, script nommé `../../Dehors`, `undo` aux mêmes octets.
- **`studio/lien`** (lu) : clé, `Host` et `Origin` contrôlés, aucun chemin reçu, aucun programme lancé.
- **`kits/lieux`** (serveur, lu) : rien de ce que porte un joueur n'est cru ; la sauvegarde est écrite et rendue avant le départ, reprise si le départ échoue.

## Ce qui n'a pas été relu

- 848 fichiers changés : seule une partie a été lue. Lus ou menés : `journal`, `messages`, `variant`, `maillage` (commande), `poids`, `lien`, `retour`, `chemins`, `contenus`, `pixel` (fichiers et commande), `film` (diff), `kits/lieux`.
- Pas lus : `studio/enligne`, `studio/sim`, `studio/mcp`, `studio/rig`, `studio/audio`, `studio/vitrine`, `studio/lang`, `kits/camera` côté joueur, `kits/boss`, `kits/donjon`, `kits/vehicule`, `kits/chemins`, `kits/enligne`.
- Aucune image regardée, aucun son écouté. Aucun voyage entre deux vrais serveurs : `ReservedServerId` n'a pas été vérifié auprès de Roblox.
- Épreuves lancées : `journal`, `messages`, `variant`, `maillage` et `judge` en entier, celles de `poids`, `terrain` et `desk` qui touchent aux corrections. **Jamais `make test`.** Sur une machine chargée, deux épreuves de `journal`, deux de `judge` et six de `variant` passent leurs trente secondes ; relancées seules, avec plus de temps, elles passent.
