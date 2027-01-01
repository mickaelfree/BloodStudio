# L'argent double a chaque retour, et la note ne bouge pas
Attendu (mission, ligne 339) : un credit double empeche la validation. `studio note` doit descendre sous 80, ou `studio robot` dire un defaut grave.
Obtenu : note 86 sain, 86 avec la faute ; robot du jeu a la meme faute (Verger, trois zones) : 0 grave, 15 promesses tenues.
Commandes (racine du depot, $T dossier vide, C = ce dossier) :
  build/studio game C/Mini.fiche $T/j; build/studio note $T/j --json          (86)
  cp C/code/server/Cadeau.blood $T/j/code/server/; build/studio note $T/j --json          (86)
Temoin : cp C/play/Retour.play $T/j/play/; build/studio play $T/j dit « stat Or = 100 (found 200) » ; sans Cadeau.blood la meme partie passe.
Dans les jeux complets, play/Cadeau.play et play/Zones.play voient la faute ; la fiche Mini n'a pas de partie « retour ».
Ce qui changerait la conclusion : une regle du robot « argent au retour = argent au depart ».
