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

**Plafond : 7 pour les chantiers Roblox et conversion, accordé par le propriétaire.** Il se change avec l'accord du propriétaire, car toutes les sessions partagent le même forfait. Ne jamais le dépasser. Ce dossier ne lance rien tout seul.

Une fusion poussée sur la branche de base arrive seule dans les fenêtres Blood Studio qui suivent cette branche.

## Message à un agent

> Lis `CLAUDE.md`, puis fais la tâche `swarm/tasks/ID.task` sur la branche `task/ID`.

## Réserver une tâche

```sh
git switch -c task/ID origin/BASE
git commit --allow-empty -m "Claim ID"
git push --force-with-lease=refs/heads/task/ID: -u origin task/ID
```

Si l'envoi est refusé, un autre agent a déjà pris la tâche : s'arrêter là. `BASE` est `claude/blood-studio-integration` jusqu'à sa fusion, puis `main`.
