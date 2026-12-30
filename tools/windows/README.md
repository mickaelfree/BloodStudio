# Mesurer un essai sous Windows

Double-clique sur **Mesurer.cmd** depuis un dossier local extrait. Le lanceur compile les deux fichiers C# avec le compilateur .NET Framework du PC. Il ne demande ni privilèges, ni changement de politique, ni connexion réseau. Si ce compilateur manque, le lanceur s’arrête. Le programme et les essais restent dans `%LOCALAPPDATA%\BloodStudio`. Le bouton **Ouvrir le dossier du CSV** donne accès à `trials.csv`.

## Protocole

1. Choisis l’éditeur, le scénario et la mesure. Dans le Gestionnaire des tâches, vérifie le nom du processus dans **Détails**. Entre-le sans `.exe`. Ferme les autres sessions du même éditeur.
2. En **Ouverture**, démarre juste avant d’ouvrir le fichier local et marque **Éditeur prêt** lorsque tu peux sélectionner un bloc. Utilise toujours le même état de départ, application déjà ouverte ou fermée. Distingue les deux cas dans le scénario, par exemple `bridge-chaud` et `bridge-froid`.
3. En **Play**, clique juste avant de lancer le test solo, puis dès que le personnage répond. Dans Roblox Studio, utilise le mode **Test** et F5. En **Tour IA**, lance le chrono juste avant d’envoyer la demande. Termine une fois le changement vérifié. Le **Cycle complet** enchaîne les trois étapes et inclut les transitions dans le total.
4. Le dernier clic ajoute une ligne. **Annuler** abandonne l’essai. Ferme le CSV dans Excel si l’écriture est bloquée. Alterne les éditeurs sur plusieurs répétitions, avec le même fichier, le même test et la même demande. Compare uniquement les opérations équivalentes. BloodStudio n’offre pas encore de mode Play et sa version Windows n’a pas été validée.

## Lire les résultats

Le CSV contient 11 colonnes séparées par une virgule. Les durées en millisecondes incluent le temps de réaction et les changements de fenêtre. La mémoire est relevée environ toutes les 500 ms. Le programme garde le nombre maximal de processus et la somme maximale de leurs mémoires physiques résidentes en Mio. Ces deux maxima peuvent survenir à des instants distincts. Les pages partagées peuvent être comptées plusieurs fois et les pointes très brèves peuvent passer inaperçues.

`samples` compte les relevés réussis. Une mémoire ou une durée non mesurée reste vide. Le programme ne capture ni nom de projet, ni commande, ni contenu de demande. Utilise un identifiant de scénario anonyme. Aucun éditeur ou agent IA n’est piloté par cet outil.

Roblox documente [Windows et macOS](https://create.roblox.com/docs/studio/setup) pour Studio. Linux ne figure pas parmi les systèmes pris en charge. Les [modes de test](https://create.roblox.com/docs/studio/testing-modes) et le [MicroProfiler](https://create.roblox.com/docs/performance-optimization/microprofiler/use-microprofiler) permettent de compléter les chronométrages manuels par des mesures internes.

Références Microsoft pour [le compilateur](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/compiler-options/), [le chronomètre](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.stopwatch.elapsedmilliseconds) et [la mémoire résidente](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.process.workingset64).
