# Arrêter `studio` laisse ses enfants travailler
Attendu : après SIGTERM ou SIGINT à `studio note`, `robot`, `fautes`, tous les enfants s'arrêtent (mission, ligne 131).
Obtenu : `studio` finit tout de suite (signal), 12 s après : note 10 enfants vivants sur 15, robot 2 sur 2 (`bloodstudio-robot`, `bloodstudio-luau`), play 0 sur 4. Les robots vivaient encore 150 s après, avec ppid 1. SIGKILL : pareil. Un Ctrl-C au clavier touche tout le groupe : pas concerné.
Serveur MCP tué (SIGKILL) ou client parti pendant `note` : les enfants continuent ; entrée fermée, le serveur vit encore 72 s plus tard.
Commande : `cp -r GROS_JEU $T/j; build/studio robot $T/j & sleep 3; kill -TERM $!; sleep 12; pgrep -af "robot $T/j"`
(GROS_JEU : `build/studio game tests/game/ArenaQuest.fiche GROS_JEU`)
Témoins : `notifications/cancelled` en MCP arrête tous les enfants en moins de 3 s ; `studio plan usine` coupé par TERM s'arrête proprement, code 3.
Restes : `/tmp/.studio-note.*`, `/tmp/.studio-audit.*`, `/tmp/.studio-fautes.*`, `/tmp/.studio-vitrine.*` ne sont jamais repris.
Ce qui ferait changer la conclusion : `pgrep` vide.
