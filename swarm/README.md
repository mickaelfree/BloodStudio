# Le swarm

Chaque agent est une session Claude Code cloud avec sa propre machine. La file de travail est dans ce dossier : un fichier par tâche, pour éviter les conflits.

## Une tâche

```
title: ce qui doit être obtenu
needs: tâches à terminer avant (facultatif)
paths: fichiers ou dossiers/ réservés
check: commande qui prouve que c'est fini
---
détails
```

`tasks/` contient ce qui reste à faire, `done/` ce qui est fusionné.

## Le chef

Une seule session joue ce rôle. À chaque passage :

1. Mettre à jour la branche de base et lister les branches `task/*` distantes : ce sont les tâches actives.
2. Fusionner celles qui sont prêtes, une par une. Relancer leur `check` et `make smoke`. Déplacer leur fichier vers `done/`, pousser, puis supprimer la branche distante fusionnée.
3. Demander la suite : `build/studio swarm . PLAFOND tache-a,tache-b`.
4. Ouvrir une session par tâche de `launch`, avec le message ci-dessous. Archiver les sessions dont le travail est fusionné.

Les tâches qui attendent la fusion comptent dans le plafond : si la fusion ralentit, les lancements ralentissent aussi. Le chef s'arrête quand `launch` est vide et qu'aucune tâche n'est active.

**Plafond : 14, accordé par le propriétaire le 1er janvier 2027** (les « sept » de `docs/MISSION.md` datent d’avant). Il se change avec l'accord du propriétaire, car toutes les sessions partagent le même forfait. Ne jamais le dépasser. Ce dossier ne lance rien tout seul.

Une fusion poussée sur la branche de base arrive seule dans les fenêtres Blood Studio qui suivent cette branche.

## Message à un agent

> Lis `CLAUDE.md`, puis fais la tâche `swarm/tasks/ID.task` sur la branche `task/ID`.

## Règles d'un agent

- Il ne touche qu'à ses `paths`. Une commande nouvelle a déjà sa place : un programme `build/bloodstudio-NOM`, fait par `bash tools/build-tools.sh NOM`, que `studio` appelle tout seul. S'il faut changer un fichier partagé (`studio/forge`, `studio/workspace.blood`, `kits/README.md`, `Makefile`, `tools/integrate.sh`), il l'écrit dans son message de fin, avec le texte exact ; le chef le fait.
- Tout est en Blood, les tests aussi : aucun nouveau fichier shell, Python, JavaScript, C ou Luau écrit à la main. Une épreuve qui lance de vrais programmes est un test Blood qui se sert du paquet `proof` (`studio/proof/run.blood`, exemple `recipe_tests.blood`). Un outil étranger peut servir de témoin, jamais être nécessaire.
- La mission du propriétaire est dans `docs/MISSION.md` : lire les sections citées par la tâche. Ne pas réécrire ce qui marche ; montrer d'abord l'écart. Une limite se prouve avec le plus petit programme qui la montre.
- Il n'ouvre ni sous-agent ni session : le plafond est compté par le chef.
- Avant de rendre, il fusionne la dernière base dans sa branche, relance son `check` et relit son travail comme s'il voulait le casser.
- Son message de fin dit : ce qui marche, avec la preuve ; ce qui n'est pas prouvé ; ce que le chef doit brancher ; temps, tokens et appels s'il les connaît.

## Réserver une tâche

```sh
git switch -c task/ID origin/BASE
git commit --allow-empty -m "Claim ID"
git push --force-with-lease=refs/heads/task/ID: -u origin task/ID
```

Si l'envoi est refusé, un autre agent a déjà pris la tâche : s'arrêter là. `BASE` est `claude/blood-studio-integration` jusqu'à sa fusion, puis `main`.
