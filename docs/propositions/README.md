# Un `CLAUDE.md` plus court : proposition

**Rien n'est appliqué.** `CLAUDE.md` est au propriétaire. Le texte proposé est [CLAUDE-court.md](CLAUDE-court.md) ; l'accepter, c'est le copier à la place.

Chaque session lit `CLAUDE.md` en entier, même pour changer un prix : 4 919 tokens sur les 7 000 d'un jeu. Le texte court en coûte 1 644.

| Brief | Tokens, `CLAUDE.md` d'aujourd'hui | Tokens, proposition | Note, avec l'un ou l'autre |
| --- | --- | --- | --- |
| simulateur | 6 897 | 3 614 | 89 |
| combat | 6 856 | 3 573 | 89 |
| tycoon | 7 078 | 3 795 | 87 |
| obby | 6 993 | 3 710 | 83 |
| course | 6 721 | 3 438 | 89 |

`build/studio plan banc`, 2 janvier 2027, 1 token pour 2 octets, avec le robot et l'équilibrage de `task/balance-stable`. Le banc refait les mêmes pas avec les deux textes : il compte ce qui est lu. **Il ne dit pas qu'une session neuve travaille aussi bien avec le texte court** ; cela se mesure avec de vraies sessions, et n'a pas été fait.

## Une erreur du texte d'aujourd'hui

`CLAUDE.md` dit que le jeu doit ouvrir les blocs `Porte_Mine`. Les outils écrivent `Wall_Mine` (`studio/world/bars.blood`, `studio/world/README.md`). La proposition dit `Wall_NOM`.

## Ce qui reste

Mot pour mot : toute la partie « Règles », « Préparer la machine », l'architecture, `swarm` et `REPRISE`. En plus court, chaque consigne qui est une règle :

- `context` avant de lire, `find` avant de fabriquer, `add` avant d'écrire une fonction courante, changer seulement les réglages d'un kit ;
- une zone par agent, `--by` à chaque écriture ;
- `play` après chaque changement d'un jeu, `make smoke` souvent, `make check`, `make test` avant de rendre, `node --test` après `agents/` ;
- un rapport vide du robot ne prouve rien, deux barèmes ne se comparent pas ;
- les blocs d'une barrière à ouvrir, les prix d'une variante.

Ajouté : `plan jeu`, `plan change`, `aide`, qui mènent au reste.

## Ce qui part, et où on le retrouve

« Demande » : ce qu'on écrit après `build/studio aide`. Chacune a été lancée, et la commande est dans ses trois réponses. « Détail » : le guide qui a le reste de la ligne, vérifié aussi.

| Ligne de `CLAUDE.md` | Demande | Commande rendue | Détail |
| --- | --- | --- | --- |
| Nouveau jeu : fiche, genres, exemples | « une fiche de jeu à remplir » | `game` | `tests/game/*.fiche` |
| Retouches gardées dans la carte | « ce que j'ai changé à la main dans la carte » | `retouches` | `studio/retouches/README.md` |
| `carte ville` | « une vraie ville » | `game`, qui montre la ligne | la fiche |
| Changer le style | « changer tout le style » | `theme` | |
| La carte seule | « refaire la carte seule » | `map` | |
| Trois jeux de la même idée | « hésiter entre plusieurs jeux » | `ways` | |
| Prendre une seule pièce | « prendre une pièce d'un autre jeu » | `variant prendre`, `ways take` | |
| Un autre jeu, même progression | « un autre jeu sur la même progression » | `variant` | `studio/balance/README.md` pour les prix |
| Beaucoup de jeux | « beaucoup de jeux d'un coup » | `plan usine` | `studio/plan/README.md` |
| Carte avec du relief, les onze formes | « une carte avec du relief » | `world` | `studio/world/README.md` |
| `barriere`, `joueur saut 14 course 30` | « fermer un lieu avec une barrière » | `world` | `studio/world/README.md` |
| Trois plans | « choisir entre trois plans de carte » | `world … --plans` | |
| `state` | « l'état du jeu et de ses objets » | `state`, en troisième | `studio/ops/README.md` |
| `query` | « chercher un objet du jeu » | `query` | `studio/ops/README.md` |
| `undo`, `redo`, `undo --by` | « annuler un changement » | `undo`, `redo` | `studio/ops/README.md` |
| `find --libre` | | | `studio/find/README.md` |
| Matières, `--sol`, `aquarelle-*` | « une matière pour un sol » | `texture` | `studio/texture/README.md` |
| Pixel art | « du pixel art » | `pixel` | |
| Personnages, `perso dessin` | « habiller un personnage » | `perso` | `studio/perso/README.md` |
| Grand effet | « un grand effet reporté dans Roblox » | `effets` | `studio/effets/README.md` |
| Un geste | « faire saluer un personnage » | `anim --neuf` | |
| `anim coach` | « relire une animation » | `anim coach` | |
| Kit corrigé depuis | « un kit a été corrigé » | `add --update` | |
| Plugins | « ajouter un outil au studio » | `plugin add` | `docs/PLUGINS.md` |
| La fenêtre, F7, `--gestes` | « voir et jouer le jeu à la main » | `desk` | `studio/desk/README.md` |
| Où en est un jeu, risques | « ce qui reste avant de publier » | `pret` | |
| Projet Rojo | « un projet rojo devient un jeu » | `import`, `reprise` | |
| Bande-annonce, `--vertical` | « une bande-annonce » | `film` | `studio/film/README.md` |
| Serveur MCP, `--groups` | « piloter le studio depuis une autre ia » | `mcp` | `studio/mcp/README.md` |
| Une partie en une image | « une partie en une image » | `mcp planche` | |
| Robot : `--preuves`, `trop_cher`, promesses | | reste nommé | `studio/robot/README.md` |
| « Deux défauts sur trois » manqués | | | `docs/MANQUES.md` |
| Fautes plantées | « planter des fautes » | `fautes` | `studio/fautes/README.md` |
| Revoir une partie, `--at`, `--change`, `--reduce` | « revoir une partie » | `replay` | `studio/replay/README.md` |
| `next`, `fix`, `--visite`, `anciens` | « corriger tout seul ce qui est sûr » | `fix` | `studio/judge/README.md` |
| Noms de Roblox | « les noms que roblox ne connaît pas » | `api check` | |
| Trente jours, `--compare` | « trente jours prix » | `balance` | `studio/balance/README.md` |
| `plan verifie` | « la tâche est-elle finie » | `plan verifie` | `studio/plan/README.md` |
| `plan mots` | | | `studio/plan/README.md` |
| Coût en instructions | « quelle fonction coûte » | `play --count` | |
| Où les joueurs s'arrêtent, `--try` | « où les joueurs s'arrêtent » | `stats` | `studio/stats/README.md` |
| `proof faults`, `h0`, `audit` | | `proof --all` reste nommé | `studio/proof/README.md` |
| `make games/NOM` | « fabriquer images sons vidéos et page » | `make` | |

**Le risque** : une possibilité qu'on ne connaît pas ne se demande pas. Un agent qui ignore que `fautes` ou `ways` existent n'ira peut-être pas les chercher. Les chapitres de `studio aide` les listent, mais il faut les ouvrir.
