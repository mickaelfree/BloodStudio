# Trois défauts que le robot ne voit pas
Base : `T=$(mktemp -d); build/studio game VergerLunaire.fiche $T/j`. Une faute par copie, puis `build/studio robot $T/j`.
1. Ressource absente : `MonnaieSettings` `Others: [Table { Name: "Etoiles" }]`, et Sabots à `Price: 5, Money: "Etoiles"` dans `BoutiqueSettings`. Rien ne donne d'Etoiles. Attendu `bloque` ou `ressource-absente` ; obtenu : rien.
2. Progression impossible : `ZonesSettings`, `Price: 180` devient `900000000000`. Attendu `bloque` (plus de 5000 heures) ; obtenu : rien, `trop_cher` vide.
3. Animaux perdus : `Pets.blood`, dans `on_ready`, avant `show(player)` : `Sauvegarde.get(player, "Pets").List = Table {}`. Attendu `achat-perdu` ; obtenu : rien.
Les parties écrites par `studio game` voient les trois (Boutique ; Histoire et Zones ; Animaux) : sans elles, rien ne reste.
Témoin : article perdu (`achat-perdu`) et mur resté fermé (`barriere-fermee`) sont trouvés sur la même base.
Fausse alerte sur la base saine : `recompense-doublee` grave, même quand la fiche dit `partage` (4 et 4 pour un gain de 8). Voir docs/epreuve/robot-accuse-a-tort.
Ce qui changerait la conclusion : trois graves, et rien sur la base.
