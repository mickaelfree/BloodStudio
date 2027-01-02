# Le brief de la mission, mot pour mot, donne un jeu absurde
Commande : `T=$(mktemp -d); build/studio plan brief-mine.txt $T/p; cat $T/p/fiches/*`
Attendu : un jeu de mine ; zones et minerais nommés comme tels ; `sac`, `marchand`, `autour`, `recolte 1`, `rare`, `partage`, que la fiche sait dire.
Obtenu : `"ok":true`, jeu « Cree_Et_Corrige », zones « Crée, Regard, Téléphone, Action importante, Pouce », minerais « Corrige » et « Version locale à essayer ». Les consignes au studio sont prises pour des choses du jeu. « coopératif », « ventes », « filon », « grotte » sont dans `pasCompris`.
Autre idée, `brief-neuf.txt` (phare hanté) : un objet « Lendemain » ; la tâche dit « le kit nuit le fait, la fiche ne sait pas le dire », alors que `nuit`, `sac` et `marchand` sont des mots de la fiche.
Témoin : `temoin.txt`, style liste (« Un simulateur de minage, avec boutique… Zones : … ») : Galerie et Gouffre, Rocher, Cuivre, Fer, `fidele` 100.
Ce qui changerait la conclusion : des zones et minerais de mine pour `brief-mine.txt`, ou un refus clair.

## Le 2 janvier 2027

Relancé sur `task/mesure-mission` : `brief-mine.txt` donne `sac`, `marchand`, `partage`, `rare Filon`, `Pioche … autour 9` et des animaux `recolte 1`. Gestes 100, mots 92 (perdu : « révèle », la grotte se voit avant d'être ouverte). Note 88 avec le juge de `task/etat-mission-2`, 78 sans lui. « En deux ventes » n'est pas tenu exprès : la première pioche coûte 600 Or, un débutant l'a après 3 min 47 dans le calcul.

`brief-neuf.txt` : gestes 100, mots 66. « Nuit », « vend » et « rallumer » ont leurs lignes ; les ombres, la marée et le retour du lendemain sont dits perdus. Un objet s'appelle encore « Lumière au gardien ».
