# Le brief de la mission, mot pour mot, donne un jeu absurde
Commande : `T=$(mktemp -d); build/studio plan brief-mine.txt $T/p; cat $T/p/fiches/*`
Attendu : un jeu de mine ; zones et minerais nommés comme tels ; `sac`, `marchand`, `autour`, `recolte 1`, `rare`, `partage`, que la fiche sait dire.
Obtenu : `"ok":true`, jeu « Cree_Et_Corrige », zones « Crée, Regard, Téléphone, Action importante, Pouce », minerais « Corrige » et « Version locale à essayer ». Les consignes au studio sont prises pour des choses du jeu. « coopératif », « ventes », « filon », « grotte » sont dans `pasCompris`.
Autre idée, `brief-neuf.txt` (phare hanté) : un objet « Lendemain » ; la tâche dit « le kit nuit le fait, la fiche ne sait pas le dire », alors que `nuit`, `sac` et `marchand` sont des mots de la fiche.
Témoin : `temoin.txt`, style liste (« Un simulateur de minage, avec boutique… Zones : … ») : Galerie et Gouffre, Rocher, Cuivre, Fer, `fidele` 100.
Ce qui changerait la conclusion : des zones et minerais de mine pour `brief-mine.txt`, ou un refus clair.
