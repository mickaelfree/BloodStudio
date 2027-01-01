# Le joueur nait dans une boite fermee : la visite traverse les murs
Attendu (mission, ligne 339) : un depart bloque empeche la validation ; sujet « debut » a 0, defaut nomme « depart ferme ».
Obtenu : sujet « debut » 12 sur 12, toutes les parties passent. Mini : 86 devient 74 (robot : `bloque`, « plus rien a gagner »). Verger (trois zones) : 86 devient 80, donc toujours « reussi ».
Le robot dit seulement « paye 300 Pommes pour un oeuf, et Mur_A reste ferme » : mauvaise cause.
Commandes (racine du depot, $T dossier vide, C = ce dossier) :
  build/studio game C/Mini.fiche $T/j; cp C/maps/Murs.scene $T/j/maps/; build/studio play $T/j; build/studio note $T/j --json; build/studio note $T/j --visite
Cas a 80 : la fiche C/Verger.fiche a la place de C/Mini.fiche.
Temoin : sans Murs.scene, 86 pour les deux.
Cause probable : la visite (studio/judge/visit.blood) va en ligne droite, sans collision.
Ce qui changerait la conclusion : une sortie que le joueur peut franchir (les murs font 16 studs, le toit est pose dessus).
