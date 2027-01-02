# Ce qui reste à intégrer

> **Page ancienne**, gardée pour ses mesures et ses sources. Presque tout ce qu'elle demande est fait : quêtes, rebirth, styles, genres, `plan usine`, chiffres des jeux. Ce qui manque aujourd'hui est dans [MANQUES](MANQUES.md), et le travail dans `swarm/tasks/`.

Le produit est le studio. Une petite IA, rapide et peu chère, doit faire de bons jeux : **elle choisit, le studio fabrique et vérifie.**

## La mesure

Essai du 1er janvier 2027 : un petit modèle et la demande d'un simulateur de minage. 95 000 tokens, 15 appels, 70 lignes de code écrites, 7 parties réussies. Mais carte vide, sons muets, modèle 3D jamais posé, 1 défaut UX grave et 28 moyens.

Le refaire à chaque version avec cinq demandes. Objectif : moins de 20 000 tokens, aucun code écrit, note de 80 sur 100.

## Ordre

1. **Fiche et kits** : `studio game FICHE`, récolte et zones sont faits. Restent quêtes et rebirth.
2. **Juge** : `studio robot` joue seul, `studio note` juge, `studio next` donne la prochaine commande, `studio fix` corrige ce qui est sûr.
3. **Beauté** : `studio theme`, `studio map`, `studio find` et les écrans courants.
4. **Équilibre et genres** : `studio balance`, combat, tycoon, obby.
5. **Vrai Roblox et métriques.**
6. **Vidéos et usine.**

Vu pendant l'essai, encore à faire : un jeu muet ou un modèle inutilisé n'est pas signalé.

Chaque étape a sa tâche dans `swarm/tasks/`. Le détail par domaine suit ; l'ordre ci-dessus commande.

## Écrans

- Styles `bonbon`, `grimoire`, `pirate` ; écrans courants : accueil, inventaire, pets, quêtes, réglages, récompense, échange, fin de partie. Le même contenu change de style en une commande.
- `studio ux` : six appareils en moins d'une minute sur un gros jeu. `--fix` : images avant et après.
- Manette, textes deux fois plus longs, son et mouvement sur chaque bouton.

## Vrai Roblox

- Brouillon envoyé dans un jeu de test vide, puis reçu identique. Demande l'accord du propriétaire.
- Images, sons, modèles et animations envoyés ; chaque numéro reçu va dans le bon réglage.
- Les mêmes parties passent hors ligne et dans Roblox. Images par seconde et mémoire notées sur un téléphone.

## Boucles de jeu

- Un fichier décrit la boucle à 10 secondes, 10 minutes et un jour ; l'outil en tire kits, réglages et parties.
- Kits : ennemis, vagues, boss, butin ; niveaux, améliorations, rebirth, zones ; quêtes, succès, collection ; échange, équipes ; tutoriel ; événements. Le serveur décide, et une partie essaie de tricher.
- `studio balance` : 30 jours d'économie simulés pour trois profils de joueurs, en moins d'une minute.

## Métriques

- Kit `mesures` avec `AnalyticsService` : `LogOnboardingFunnelStepEvent`, `LogFunnelStepEvent`, `LogEconomyEvent`, `LogCustomEvent`. Limites : 10 parcours, 10 monnaies, 100 noms d'événements, 3 champs.
- `studio stats` : `POST /analytics-query-api/v1/universes/{id}/metrics` (bêta, droit `universe.analytics:read`, 30 demandes par minute). Chiffres : `ForwardD1Retention`, `ForwardD7Retention`, `ForwardD30Retention`, `AverageSessionLengthMinutes`, `DailyActiveUsers`, `PayingUsersCVR`, `AverageRevenuePerUser`, `ClientFpsP10`, `ClientMemoryUsageP90`, `ClientCrashRate15m`.
- Avant et après chaque version ; un chiffre faible devient une tâche proposée, jamais lancée sans accord.

Sources : [lecture](https://create.roblox.com/docs/cloud/guides/analytics), [envoi](https://create.roblox.com/docs/production/analytics/event-types), [tests A/B](https://create.roblox.com/docs/production/experiments).

## Vidéos

Contrat : [`FILMS.md`](FILMS.md). Aussi : quatre miniatures à comparer, vues à la taille du téléphone.

## Usine

- `studio plan` : une page d'idée devient des tâches sans conflit de dossiers.
- Rôles prêts : boucles, écrans, 3D, effets, sons, vidéo, testeur. Carnet du jeu : décisions et idées refusées.
- Modèles de jeu : simulateur, combat, tycoon, obby, course.
