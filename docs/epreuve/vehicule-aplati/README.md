# Un véhicule articulé perd ses roues dans le jeu

Attendu : quatre roues à leur place, qui tournent, ou un refus clair.
Obtenu : `issues []`, 10 Part ancrées, 0 MeshPart, 0 Motor6D, 0 HingeConstraint, et UNE roue au milieu sous la caisse.

    build/studio new $T/j; cp ICI/Chariot.sculta $T/j/models/; cp ICI/Engins.place $T/j/maps/
    build/studio build $T/j
    build/bloodstudio-render_cli $T/j/build/j.rbxl --camera 9,7,29,35,-25 -o $T/v.png

Témoin : `build/sculta-blood make ICI/Chariot.sculta -o $T/a; build/bloodstudio-model place $T/a Chariot -o $T/a.rbxl; build/bloodstudio-model read $T/a.rbxl Workspace/Chariot` : 4 roues, 4 joints.
Conclusion changée si : `studio build` pose le .rbxm du modèle, ou place chaque `at=` d'une charnière.
