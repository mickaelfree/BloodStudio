# Veille : une ligne changée, la réponse tout de suite

```sh
build/studio veille games/Mine              # ou : studio watch games/Mine
build/studio veille games/Mine --json       # une ligne de JSON par événement
build/studio veille games/Mine --une-fois   # un seul tour ; sortie 0 si tout est juste, 2 sinon
```

À chaque enregistrement, d'abord ce qui est cassé, puis les parties touchées, puis le reste :

```
code/server/Boutique.blood
   53 ms  ✗ code/server/Boutique.blood:48  « } » ne ferme pas « [ » de la ligne 47
   53 ms  ✗ 1 à corriger : 0 parties, 0 rejouées, 0 inchangées

code/server/Boutique.blood
   79 ms  ✓ le jeu se construit
  108 ms  ✓ tout est juste : 12 parties, 0 rejouées, 12 inchangées
```

Un nouvel enregistrement arrête le tour en cours. `veille` s'arrête avec le programme qui l'a lancée.

Avec `--json`, un événement a `ms` (depuis l'enregistrement), `event`, `path`, `line`, `text`. Les événements : `change`, `broken` (à corriger), `trap` (surprend, n'arrête rien), `builds`, `right` et `wrong` (une partie), `end` avec `plays`, `kept`, `played`, `broken`.

## Ce qui est gardé

Une partie est un programme Luau entier, et le même programme donne toujours la même réponse. `studio play`, `make` et `game` gardent donc la réponse de chaque partie dans `build/garde`, sous l'empreinte de tout ce qui l'a faite : moteur, machine Luau, scripts, blocs, écrans, partie, règles. Jamais une date.

En plus, chaque fonction des scripts dit quand on y entre. Une partie n'est pas rejouée si seul a changé l'intérieur de fonctions où elle n'est pas entrée, ou un commentaire.

Une ligne ajoutée ou retirée déplace les suivantes. Le simulateur note s'il a donné un numéro de ligne pendant la partie, à un script ou dans une sortie : une erreur, même attrapée, `debug.traceback`, `debug.info`, une attente sans fin. S'il n'en a donné aucun, la réponse reste ; sinon la partie est rejouée. Un jeu qui peut appeler `coroutine.resume` ou `coroutine.close` est toujours rejoué dans ce cas, car la machine y donne l'erreur sans passer par le simulateur.

- Les quatre dernières réponses restent : annuler un changement rend la réponse d'avant, sans rejouer.
- Une partie arrêtée avant sa fin n'est pas gardée. Un fichier abîmé n'est pas cru.
- Un modèle Sculta est gardé aussi, sous l’empreinte de son texte, des `.glb` et `.obj` de `models/` et des programmes qui le font.
- `rm -r JEU/build/garde` ne change que le temps. `STUDIO_GARDE=0` rejoue tout et ne garde rien.
- `studio play JEU NOM…` joue ces parties seulement.

Le code : [`../kept.blood`](../kept.blood) décide, sans disque ; `studio/forge/garde.blood` lit, écrit et joue.

## Les mesures

`tools/mesure/boucle.txt` garde les temps de trois jeux. Refuser un recul de 20 % :

```sh
cd tools/mesure && blood run --release -- boucle --garde
```
