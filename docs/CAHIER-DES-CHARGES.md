# Ce qui reste à intégrer

Version de travail pour les agents. Une étape finit quand son résultat se montre. Chaque ligne devient une tâche dans `swarm/tasks/` au moment de la lancer.

## 1. Écrans

- Styles `bonbon`, `grimoire`, `pirate` ; écrans courants : accueil, inventaire, pets, quêtes, réglages, récompense, échange, fin de partie. Le même contenu change de style en une commande.
- `studio ux` : six appareils en moins d'une minute sur un gros jeu. `--fix` : images avant et après.
- Manette, textes deux fois plus longs, son et mouvement sur chaque bouton.

## 2. Vrai Roblox

- Brouillon envoyé dans un jeu de test vide, puis reçu identique. Demande l'accord du propriétaire.
- Images, sons, modèles et animations envoyés ; chaque numéro reçu va dans le bon réglage.
- Les mêmes parties passent hors ligne et dans Roblox. Images par seconde et mémoire notées sur un téléphone.

## 3. Boucles de jeu

- Un fichier décrit la boucle à 10 secondes, 10 minutes et un jour ; l'outil en tire kits, réglages et parties.
- Kits : ennemis, vagues, boss, butin ; niveaux, améliorations, rebirth, zones ; quêtes, succès, collection ; échange, équipes ; tutoriel ; événements. Le serveur décide, et une partie essaie de tricher.
- `studio balance` : 30 jours d'économie simulés pour trois profils de joueurs, en moins d'une minute.

## 4. Métriques

- Kit `mesures` avec `AnalyticsService` : `LogOnboardingFunnelStepEvent`, `LogFunnelStepEvent`, `LogEconomyEvent`, `LogCustomEvent`. Limites : 10 parcours, 10 monnaies, 100 noms d'événements, 3 champs.
- `studio stats` : `POST /analytics-query-api/v1/universes/{id}/metrics` (bêta, droit `universe.analytics:read`, 30 demandes par minute). Chiffres : `ForwardD1Retention`, `ForwardD7Retention`, `ForwardD30Retention`, `AverageSessionLengthMinutes`, `DailyActiveUsers`, `PayingUsersCVR`, `AverageRevenuePerUser`, `ClientFpsP10`, `ClientMemoryUsageP90`, `ClientCrashRate15m`.
- Avant et après chaque version ; un chiffre faible devient une tâche proposée, jamais lancée sans accord.

Sources : [lecture](https://create.roblox.com/docs/cloud/guides/analytics), [envoi](https://create.roblox.com/docs/production/analytics/event-types), [tests A/B](https://create.roblox.com/docs/production/experiments).

## 5. Vidéos

Contrat : [`FILMS.md`](FILMS.md). Aussi : quatre miniatures à comparer, vues à la taille du téléphone.

## 6. Usine

- `studio plan` : une page d'idée devient des tâches sans conflit de dossiers.
- Rôles prêts : boucles, écrans, 3D, effets, sons, vidéo, testeur. Carnet du jeu : décisions et idées refusées.
- Modèles de jeu : simulateur, combat, tycoon, obby, course.

Les étapes 3, 4 et 5 ne touchent pas les mêmes dossiers et peuvent avancer ensemble.
