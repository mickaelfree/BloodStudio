# stats --compare dit « version inconnue » quand les relevés nomment un appareil
Attendu : deux versions qui ont chacune leur relevé et leur ligne dans studio.versions sont comparées, ou la réponse dit « relevés par appareil : ajouter --device telephone ».
Obtenu : `compare_trouble` = « version 12 ou 13 inconnue : écrire NUMERO JOUR dans studio.versions, ou donner un relevé pour chacune ». Les deux y sont déjà. Code de sortie 0.
Commande (racine du dépôt, $T dossier vide) :
  cp -r CE_DOSSIER/jeux $T/j; build/studio stats --all $T/j --compare 12,13
Témoin sain : la même avec `--device telephone` donne le tableau (80 puis 83,3 %...).
Cause probable : steps_noted (studio/stats/compare.blood) exige n.device == v.device ; vide sans --device.
Ce qui changerait la conclusion : un message qui parle de l'appareil, ou la somme des appareils.
