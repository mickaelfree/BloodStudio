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
3. Demander la suite : `build/studio swarm . 100 tache-a,tache-b`.
4. Ouvrir une session par tâche de `launch`, avec le message ci-dessous. Archiver les sessions dont le travail est fusionné.

Une tâche qui attend sa fusion garde ses fichiers et bloque celles qui ont besoin d'elle : fusionner passe avant tout le reste. Le chef s'arrête quand `launch` est vide et qu'aucune tâche n'est active.

**Pas de plafond tant que les tâches peuvent avancer en parallèle**, accordé par le propriétaire le 1er janvier 2027 (les « sept » de `docs/MISSION.md` datent d’avant) : tout ce que `launch` donne avec un CAP de 100 part. Deux limites restent, que `studio swarm` vérifie : aucun fichier partagé entre deux tâches actives, aucune tâche avant celles dont elle a besoin. Ce dossier ne lance rien tout seul.

Une fusion poussée sur la branche de base arrive seule dans les fenêtres Blood Studio qui suivent cette branche.

## Message à un agent

> Lis `CLAUDE.md`, puis fais la tâche `swarm/tasks/ID.task` sur la branche `task/ID`.

## Règles d'un agent

- Il travaille dans ses `paths`. Une commande nouvelle a déjà sa place : un programme `build/bloodstudio-NOM`, fait par `bash tools/build-tools.sh NOM`, que `studio` appelle tout seul. Il pousse lui-même le mot de son paquet neuf dans `studio/workspace.blood` et sa ligne dans `tools/build-tools.sh` : un outil par ligne dans `apart+=( … )`. Un paquet que d'autres lisent garde son programme dans `NOM/cli` (paquet `NOM_cli`), trouvé tout seul.
- Un branchement dans un dossier partagé (`studio/forge`, `studio/desk`, `studio/mcp`, `studio/proof`, `kits/README.md`…), ou tenu par un autre, se fait à la fin : il prévient celui qui le tient, fusionne la dernière base, puis le pose lui-même sur sa branche, un petit commit à part par dossier, et rejoue les épreuves de ce dossier. Aucun fichier `.patch` ne reste. Le chef n'a plus qu'à fusionner. Jamais `CLAUDE.md` : la ligne proposée va dans le message de fin.
- Dans un grand paquet où plusieurs écrivent (`studio/desk`), ses fonctions, types et aides d'épreuve commencent par le mot de sa page : deux pages qui nomment la même chose ne se fusionnent pas.
- Tout est en Blood, les tests aussi : aucun nouveau fichier shell, Python, JavaScript, C ou Luau écrit à la main. Une épreuve qui lance de vrais programmes est un test Blood qui se sert du paquet `proof` (`studio/proof/run.blood`, exemple `recipe_tests.blood`). Un outil étranger peut servir de témoin, jamais être nécessaire.
- La mission du propriétaire est dans `docs/MISSION.md` : lire les sections citées par la tâche. Ne pas réécrire ce qui marche ; montrer d'abord l'écart. Une limite se prouve avec le plus petit programme qui la montre.
- Machine : `bash tools/cloud-setup.sh`, puis `export PATH="$HOME/.blood-studio/bin:$PWD/build/tools:$PATH"` et `make game-tools`. Lancer les suites indépendantes en même temps, sans surcharger les cœurs.
- Il ne pousse que sur sa branche `task/ID`, souvent, à chaque étape qui marche. Pas de pull request, rien dans `main`, rien sur la branche du chef.
- Commencer par la première tranche utile, la prouver, la pousser, puis élargir. Une image ou une vidéo se regarde avant d'être rendue.
- Rien n'est publié ni envoyé sur Roblox. Le dépôt est public : aucune clé, aucune donnée personnelle, aucun jeu reçu de Roblox, aucun nom de modèle d'IA dans un fichier ou un commit.
- Un test ignoré n'est pas un test réussi : il le dit.
- Il n'ouvre ni sous-agent ni session : le chef s'en charge.
- Vague en cours : beaucoup de tâches partent en même temps. Pousser une première tranche prouvée dans l'heure, avertir le chef d'un défaut grave ailleurs sans le corriger, et finir court plutôt que large : ce qui reste devient une tâche.
- Avant de rendre, il fusionne la dernière base dans sa branche, relance son `check` et relit son travail comme s'il voulait le casser.
- Son message de fin dit : ce qui marche, avec la preuve ; ce qui n'est pas prouvé ; ce que le chef doit brancher ; temps, tokens et appels s'il les connaît.

## Réserver une tâche

```sh
git switch -c task/ID origin/BASE
git commit --allow-empty -m "Claim ID"
git push --force-with-lease=refs/heads/task/ID: -u origin task/ID
```

Si l'envoi est refusé, un autre agent a déjà pris la tâche : s'arrêter là. `BASE` est `claude/blood-studio-integration` jusqu'à sa fusion, puis `main`.
