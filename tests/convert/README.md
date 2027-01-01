# Banc des convertisseurs

`build/studio proof bench` (`STUDIO_BENCH_COUNT=NOMBRE` ; ou l'ancien `bash tests/convert/run.sh [NOMBRE]`) éprouve `studio/convert` sur le contrat `docs/CONVERSION.md`. Tout est inventé : aucun script d'un vrai jeu n'entre ici.

- `corpus/` : des exemples dans le style de vrais jeux. Un module est chargé par `require` d'un autre exemple.
- `extraits.txt` : un petit programme par ligne, une forme de la grammaire à la fois.
- `hand/` : du Blood exact écrit à la main. `X.luau` dit ce qu'il veut dire ; `X.txt` donne la ligne et un mot du refus.
- `refused/` : des fichiers Luau à refuser, avec la ligne attendue.
- `bench/` : le programme Blood qui appelle les convertisseurs, invente des programmes, les abîme et change des arbres. Même numéro, même programme.
- `judge/` : les scripts Lune qui décident.

Pour chaque programme, Luau → Luau et Luau → Blood → Luau doivent donner :

1. le même bytecode avec le compilateur officiel, aux numéros de ligne près, donc aussi pour le code qui ne s'exécute jamais ;
2. les mêmes mots, types compris, et les mêmes commentaires ;
3. la même exécution dans un petit faux Roblox qui note appels, propriétés, textes et erreurs.

Un fichier abîmé doit être refusé à une vraie ligne, ou garder son sens ; jamais planter. Un arbre changé exprès doit être vu par `difference` dès que le bytecode change.

Chaque sorte de défaut est donnée une fois, avec le plus petit programme qui la montre. `$(build/studio proof helper convbench) programs 12 13` réécrit le programme 12 et chaque étape. « pas encore écrit » n'est pas une réussite.
