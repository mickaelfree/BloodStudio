# `studio note` donne 0 sur 100 à un jeu sain quand `sh` manque
Attendu : la même note qu'avec `sh`, ou un refus clair avec un code autre que 0.
Obtenu : `0 / 100`, « le jeu ne se construit pas », `"ok":true`, code 0. Le jeu se construit et se joue.
Commande (depuis le dépôt) : `env -i PATH=/nowhere build/studio note DOSSIER/Petit`
Témoin : `env -i PATH=/usr/bin:/bin build/studio note DOSSIER/Petit` donne 66 / 100 ; `env -i PATH=/nowhere build/studio play DOSSIER/Petit` répond ok.
Avec `sh` et `sleep` mais sans `env` : 42 / 100, code 0, sans rien dire non plus.
L'archive autonome est touchée : `build/studio pack make A.tar.gz`, `pack open A.tar.gz D`, puis `env -i HOME=/tmp/h PATH=/nowhere D/studio note DOSSIER/Petit` donne 0. `next` et `fix` aussi. `studio pack prove` compte pourtant `note`, `next`, `fix` parmi les commandes « seules, en Blood » : il ne regarde que le code de sortie.
Cause lue : `studio/judge/gather.blood:35` et `:40` lancent chaque outil par `sh -c "ulimit …"`.
Ce qui ferait changer la conclusion : une note égale à 66 sans `sh` dans PATH.
