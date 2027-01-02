# Relecture de la vague 5, part b

Suite de `vague-5a.md`, sur `72b63e49`, avec les vrais programmes. Cherché d'abord : une commande qui dit « ok » ou « rien à signaler » alors qu'elle n'a pas regardé. Chaque faute corrigée a été vue avec le vrai programme, puis par une épreuve, sauf ce qui est dit autrement. Aucune faute de sécurité trouvée.

## Les commandes qui jugent, sur des jeux qu'elles ne peuvent pas juger

`vide` : un dossier sans rien. `carte` : un jeu neuf sans script. `reçu` : une place reçue de Roblox, sans script, puis avec un script qui ne se lit pas. `cassé` : un script Blood illisible. `sans partie` : pas de `play/`. `muet` : chaque kit s'arrête au démarrage par une erreur.

**Gras** : la réponse était fausse, et est corrigée. « dit » : la commande refuse ou nomme le défaut.

| Commande | vide | carte | reçu | cassé | sans partie | muet |
| --- | --- | --- | --- | --- | --- | --- |
| `check` | dit | ok, 0 script | **ok malgré un script illisible** | dit | ok, rien n'est joué | ok, rien n'est joué |
| `play` | dit | dit | dit | dit | dit | dit |
| `note` | dit | 4 / 100 | 4 / 100 | 0 / 100 | points retirés | 40 / 100 |
| `robot` | refuse, **sans dire pourquoi** | 1 grave | 1 grave | **sans dire pourquoi** | joue | 9 graves |
| `ux` | refuse, **sans dire pourquoi** | 0 écran, le dit | 0 écran, le dit | **sans dire pourquoi** | joue | 2 à regarder |
| `fautes` | dit | dit | dit | dit | dit | dit |
| `balance` | dit | dit | dit | calcule depuis la fiche | pareil | pareil |
| `poids` | dit | rien de lourd, **« dans 1 partie »** | pareil | dit | **« dans 1 partie »**, il n'y en a pas | **« rien de trop lourd »** |
| `api check` | **« ok »** | 0 nom | dit le script | dit | ok | ok |
| `pret` | dit | **noms « fait »** | **« 0 scripts »** pour 48 | dit | dit | **sons « fait »**, pas mesurés |
| `pret risque` | dit | rien trouvé | dit le script | à revoir, nomme le script, sortie 0 | dit | licence |
| `pret niveaux` | dit | mesuré | mesuré | dit | mesuré | mesuré |
| `regles` | dit | pas de règles | pareil | pareil | pareil | pareil |
| `plan verifie` | dit | dit | dit | dit | dit | non essayé |
| `sauve verifie` | dit | dit | dit | **« ok »** sans exemple | **« ok »** sans exemple | **« ok »** |

`compat` juge le studio, pas un jeu : hors du tableau.

Une épreuve garde les deux premières sortes, pour quinze demandes à la fois : `pret`, « no command that judges says that all is well of a game it did not see ».

## Les fautes

| Gravité | Où | Quoi | État |
| --- | --- | --- | --- |
| important | `studio/pret` | un outil qui n'a pas répondu donne une étape « fait » | corrigé |
| important | `studio/forge` | `check` dit « ok » d'un jeu reçu dont un script ne se lit pas | corrigé |
| important | `studio/poids` | un jeu dont les scripts s'arrêtent par une erreur est dit léger | corrigé |
| moyen | `studio/sauve` | `verifie` sans aucun exemple : `"ok":true`, sortie 0 | corrigé |
| moyen | `studio/rig` | `rig corps X JEU/models` : ensuite `check`, `build` et `undo` refusent le jeu | corrigé |
| moyen | `studio/lang` | `lang JEU_REÇU --ux` : « No such file or directory » | corrigé |
| moyen | `studio/api` | `api check` d'un dossier vide : `"ok":true` | corrigé |
| moyen | `studio/ux`, `studio/robot` | un jeu qui ne se construit pas : « studio play n'a rien donné », sans la raison | corrigé |
| mineur | `studio/ops` | le premier `change` est refusé | corrigé |
| mineur | `studio/variant` | deux choses ne pouvaient pas échanger leurs noms | corrigé |
| mineur | `studio/plan` | `plan palier` sans plafond ; au-delà de 9 999 les fiches s'écrasaient (lu) | corrigé |
| mineur | `studio/sim` | `open Ana NOM_FAUX` n'ouvre rien, sans un mot | dit, pas refusé |
| mineur | `studio/robot` | une épreuve rouge : sa limite avait changé, pas elle | corrigé |
| mineur | `studio/sim` | `expect-missing NOM_FAUX` est toujours vrai | ouvert |

### `pret` cochait ce qu'il n'avait pas vu

`studio/pret/steps.blood`. Ajouter `nimporte quoi` à la fin de `studio.fiche` d'un jeu fait par une fiche, puis `studio pret JEU` : « 9 fait Les prix : sans objet : ce jeu n'a pas de fiche à simuler ». `balance` avait refusé la fiche. Toute panne de `balance` donnait cette phrase. Pareil pour les écrans, le décor et les sons quand `note` ne répond pas ou ne mesure pas. Maintenant : « À FAIRE », avec la raison de l'outil, ou « à revoir : pas mesuré ».

### `check` et un jeu reçu

Un fichier `src/…/A.server.luau` qui contient `local x = (1 +` : `studio check` répondait `"ok":true,"issues":[]`. Il le dit maintenant dans `traps`, avec les valeurs fausses que `api check` connaît. `ok` reste vrai : un script reçu peut employer ce que cette lecture ne sait pas encore, et la place se construit comme elle est venue.

### Le premier `change`

Pas ce que disait `vague-5a.md` : `studio state` lance `check`, qui écrit `Messages.blood`, et répondait la révision d'avant. Le jeu est relu après.

### Deux monnaies en chaîne

`Or > Gemmes` avec `Gemmes > Perles` reste refusé, pour la vraie raison : ce que les joueurs ont sous « Gemmes » serait lu comme la première monnaie. Entre objets, l'échange marche.

### Ouverte

`expect-missing Rochr1` et `expect-unseen Ana Workspace/Nimporte` passent sur un nom mal écrit, et une partie qui n'a que cette ligne est verte. `always stat` refuse déjà ce cas (« nobody had Zork »). Refuser ici casserait les parties qui vérifient qu'une chose n'arrive jamais. Piste : le dire dans la réponse, « jamais vu dans cette partie ».

## Ce qui a tenu

- **Les parties.** 47 parties écrites faux exprès : un nom, un joueur, une touche, un produit ou un message inconnus sont refusés ou rouges, sauf les deux cas ci-dessus.
- **`studio/mcp`.** 139 outils ; `check`, `play`, `api_check`, `ux`, `balance` et `lang` sur sept dossiers ; neuf lectures ou écritures hors du jeu (lien, `..`, chemin entier, fichier caché, `.git/hooks`) : toutes refusées.
- **`studio/enligne`**, sans réseau : bornes à l'envers, valeur du fichier hors des bornes, nom déjà pris, texte au lieu d'un nombre, `nan` : refusés avec la raison ; `undo` rend le fichier.
- **`studio/rig`** : un GLB coupé, vide ou qui est une image est refusé avec ce qu'il est.
- **`studio/vitrine`** : sans partie ou sans jeu, refuse et dit pourquoi.

## Ce qui n'a pas été relu

- Lus : `mcp` (accueil et fichiers), `enligne` (jeu et commande), `pret`, `kits/lieux` et `kits/vehicule` côté serveur. Lus en partie : `sim`, `lang`, `rig`, `vitrine`, `kits/donjon` (la première moitié), `kits/camera`.
- **Pas lus** : `studio/audio`, `kits/boss`, et le côté joueur des cinq kits. `studio/rig` et `studio/vitrine` ont été menés plus que lus.
- Aucune image regardée, aucun son écouté, rien essayé dans Roblox.
- Lancé : `blood check`, `blood lint` sans avertissement neuf, `proof smoke --strict` (22 réussies, 0 ignorée). Paquets entiers : `poids`, `pret`, `api`, `sauve`, `ux`, `robot`, `forge`. Des épreuves dépassent leurs trente secondes sur une machine chargée ; relancées seules, elles passent. Kits dont une partie emploie `open`, dans un jeu neuf : 48 cas. Le reste de `proof kits` n'a pas été lancé, ni `make test`.
