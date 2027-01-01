# Relecture 4c : ce qui lit la clé Roblox ou parle au réseau

Relu le 1er janvier 2027 : `formes-envoyees` avec `reglages-en-ligne`, `sans-programme` et la base ; `lien-studio` (c16670d0) et `retour-studio` (217a7d7e) à part, sur leurs branches. Vrais programmes, faux serveurs sur 127.0.0.1, fausse clé `FAUSSECLEzq81xk29vmw37pt64rd`. Rien n'a été envoyé au vrai Roblox. Rien n'est corrigé ici, sauf ce qu'il fallait pour construire (voir la fin).

« Serveur méchant » : un faux Roblox qui répond ce qu'il veut. Le vrai Roblox ne répète pas la clé, que l'on sache : les fautes 3 et 4 demandent qu'il le fasse.

## Corrigé ensuite, sur la même branche

Une épreuve par faute ; sauf mention, elle échoue sur l'ancien programme.

| Faute | Où c'est corrigé |
| --- | --- |
| 1 | pas ici : le chef s'en charge |
| 2 | `studio/forge/roblox.blood`, `stay_inside` : aucun lien sur le chemin d'un fichier du jeu, à la lecture comme à l'écriture |
| 3, 4, 6 | `compte.shown` (`studio/compte/said.blood`), seul chemin de ce que dit Roblox vers un écran ou un fichier, pour `cloud`, `stats`, `envoi` et `enligne` |
| 5 | `studio/lien` : sans la clé, 16 Kio lus au plus, aucun corps attendu, 256 inconnus dont le plus ancien cède sa place ; ils ne prennent jamais celle du plugin |
| 7 | `moment` (`cloud`) et `day_of` (`enligne`) |
| 8 | `studio` se relance sans la variable quand son mot n'en a pas besoin ; `curl` ne la reçoit plus. `bloodstudio-maillage` non plus |
| 9 | `studio/forge/doubt.blood` : ce qui part est noté avant, et rien ne repart avant d'avoir relu les versions en ligne |
| 10 | `universe_in` (`studio/cloud/account.blood`) |
| 11 | `operation` (`studio/envoi/journal.blood`) ; l'épreuve est écrite sur la fonction, pas rejouée sur l'ancien code |
| 12 | la clé de `lien` est gardée par `compte` ; la copie de `retour` : correctif donné au chef, sa branche n'étant pas fusionnée ici |
| 13 | `enligne` dit qu'il attend après 4 s, et ne réessaie plus après 90 s |

La suite décrit l'état d'avant.

## Fautes

### 1. Grave : envoyée au chef

Dans `studio envoi`. Détail et pistes dans le message.

### 2. Moyenne : envoyée au chef

Dans `studio pull`, même famille que la 1.

### 3. Moyenne : `studio enligne` montre la clé si Roblox la répète

- **Entrée A** : `GET …/InExperienceConfig` répond 403 avec, dans `message`, la clé coupée tous les 7 signes par le signe U+007F.
- **Commande** : `studio enligne JEU`
- **Sortie** : `Roblox : k FAUSSECLEzq81xk29vmw37pt64rd fin`, la clé entière.
- **Entrée B** : une réponse 200 dont `entries` a un réglage nommé comme la clé, ou une valeur qui la contient.
- **Sortie** : `En ligne, et pas dans la liste du jeu : FAUSSECLEzq81xk29vmw37pt64rd 1`. Pareil avec `--json`, dans `unknown`, et dans le `message` de `historique --json`.
- **Attendu** : `***`, comme `studio envoi`.
- **Piste** : `studio/enligne/reseau.blood:119`, `clean` masque avant d'enlever U+007F ; `envoi/reseau.blood` fait l'inverse, exprès. `studio/enligne/main.blood`, `far_of`, `history` et `state` : les noms et les valeurs ne passent pas par `clean`.

### 4. Moyenne : la clé en morceaux de 7 signes, montrée et gardée sur le disque

- **Entrée** : un message d'erreur où la clé est coupée tous les 7 signes par U+0001 ou U+007F (`cloud`, `stats`), par U+0001 ou U+200B (`envoi`).
- **Commandes** : `studio versions JEU`, `studio stats JEU`, `studio envoi JEU --write … --yes …`
- **Sortie** : `Roblox : k FAUSSEC LEzq81x k29vmw3 7pt64rd`. `studio stats` l'écrit aussi dans `build/stats.json` et `build/metrics.json`.
- **Attendu** : rien de la clé. Le seuil de 8 signes laisse passer des morceaux de 7 qui, à la suite, la donnent entière.
- **Piste** : `compte.masked` (`studio/compte/key.blood`) devrait chercher la clé sans compter les signes qui ne sont pas ceux d'une clé. `clean` de `cloud/answer.blood` et de `stats/answer.blood:227`.

### 5. Moyenne : `studio lien`, un inconnu sans la clé prend 1,1 Go et coupe le vrai plugin

- **Entrée** : 32 connexions à 127.0.0.1:34872 ; chacune envoie `POST /x`, `Host: evil.com`, `Origin: http://evil.com`, `Content-Length: 33554432`, puis 31 Mio sans finir.
- **Sortie** : mémoire de 4 696 Ko à 1 156 548 Ko en 0,6 s. Pendant ce temps, une demande juste, avec la clé, reçoit « connection reset ». Dix secondes après, tout revient ; il suffit de recommencer.
- **Qui** : tout programme ou compte de l'ordinateur. Une page web peut ouvrir de telles demandes, mais un navigateur en limite le nombre par adresse ; je ne l'ai pas essayé depuis un navigateur.
- **Attendu** : refuser dès les entêtes, avant de garder un seul octet du corps ; garder une place pour qui a la clé.
- **Piste** : `studio/lien/door.blood`, `hear` rend `.More` tant que le corps n'est pas entier, et `door` n'est demandée qu'après. `serve.blood`, `MOST_OPEN` compte les inconnus.

### 6. Moyenne : des codes de terminal venus d'un nom de réglage en ligne

- **Entrée** : un réglage en ligne nommé `ESC ]0;PIRATE BEL ESC [2J`. Un co-auteur de l'expérience peut écrire dans ces réglages ; que le vrai Roblox accepte un tel nom n'est pas vérifié.
- **Commande** : `studio enligne JEU`
- **Sortie** : les octets 1B et 07 bruts : le titre de la fenêtre change, l'écran s'efface. Ce qui est montré avant un accord peut donc être maquillé.
- **Aussi** : U+009B passe dans les messages de `cloud`, `envoi`, `enligne` et `stats` ; U+202E passe dans `cloud`.
- **Attendu** : ces signes remplacés par une espace.
- **Piste** : `say_move` et `state` de `studio/enligne/main.blood` ; les quatre `clean`, qui n'arrêtent que les signes sous 32 et U+007F.

### 7. Petite : une date qui n'est pas en ASCII arrête le programme

- **Entrée** : `createTime` (versions), `expirationTimeUtc` (`compte essaie`) ou `time` (historique) valant `日本日本日本日本`.
- **Commandes** : `studio versions JEU`, `studio compte essaie JEU`, `studio enligne JEU historique`
- **Sortie** : `blood trap: utf8_boundary in cloud:cloud.moment at cloud/answer.blood:82`, code 101 ; pour l'historique, `enligne/main.blood:267`. La clé n'est pas dans la trace.
- **Attendu** : la date ignorée, comme le promet le commentaire de `moment`.
- **Piste** : vérifier les octets avant de couper, ou `get_view`.

### 8. Petite : la variable de la clé va à tous les programmes

- **Entrée** : `ROBLOX_API_KEY` posée, puis `studio play`, `studio build` ou `studio note`.
- **Sortie** : lue dans `/proc/PID/environ` de `sculta-blood`, `bloodstudio-vm`, `bloodstudio-ux`, `bloodstudio-judge`, `bloodstudio-ops`, et de `curl`, qui la reçoit déjà par son tuyau.
- **Attendu** : seulement les programmes qui parlent à Roblox. La clé gardée dans un fichier n'a pas ce défaut ; `studio plugin`, le serveur MCP et `plan usine` non plus.
- **Piste** : `hand_over` dans `studio/forge/main.blood`, et les `spawn_io` des trois `exchange`.

### 9. Petite : après une réponse perdue, `studio push` peut envoyer deux fois

- **Entrée** : `push JEU --yes R` ; le serveur répond 500 ; la même commande est relancée alors que la liste des versions montre encore l'ancienne.
- **Sortie** : deux `PATCH` du même contenu. Si la liste montre la nouvelle version, le second est bien refusé.
- **Attendu** : se souvenir de l'envoi douteux, comme `studio envoi` avec son journal. Contenu et place sont les mêmes les deux fois : une version de trop, pas une perte.
- **Piste** : `push` dans `studio/forge/roblox.blood`.

### 10. Petite : `studio compte lier --write` écrit un numéro qu'il refuse ensuite

- **Entrée** : `universeId` valant 18446744073709551615.
- **Sortie** : `"written":true` ; la commande suivante dit `studio.game : 18446744073709551615 n'est pas un numéro de Roblox`.
- **Piste** : `universe_of` dans `studio/cloud/account.blood` ne demande pas `valid_id` ; ni `link` dans `studio/compte/cli/main.blood`.

### 11. Petite : `studio envoi` suit une adresse écrite dans le journal du jeu

- **Entrée** : un jeu reçu avec `build/envoi/journal.txt` : `1⇥../../../cloud/v2/users/1?x=⇥u333 Audio abcdef0123456789`.
- **Sortie** : après l'accord, `GET /cloud/v2/users/1?x=` avec la clé. Toujours chez Roblox, toujours une lecture.
- **Attendu** : la forme `operations/…` vérifiée à la lecture, comme elle l'est à l'écriture.
- **Piste** : `journal_of` dans `studio/envoi/journal.blood`.

### 12. Petite : fichiers ouverts aux autres comptes, un instant ou plus

- `studio lien` crée sa clé en 0644, puis la ferme en 0600 (vu par `strace`), et accepte un dossier `blood-studio` en 0755. Le commentaire dit « closed before its first byte » : c'est vrai du contenu, mais qui a ouvert le fichier entre les deux le lira. Piste : `own_key`, créer en 0600.
- `studio retour` copie tout le jeu dans `/tmp/studio-retour-PID`, nom devinable, droits ordinaires. Un lien posé d'avance à ce nom est retiré sans être suivi. Piste : `run` dans `studio/retour/cli/main.blood`.

### 13. Petite : un serveur qui goutte tient `studio enligne` en silence

- **Entrée** : un octet par seconde. **Sortie** : rien après 100 s, où je l'ai arrêté. Le code donne quatre essais de 60 s par question, donc environ quatre minutes ; je n'ai pas attendu la fin.
- **Piste** : une limite pour toute la commande, comme `PATIENCE` dans `studio/envoi/reseau.blood`.

## Ce qui a tenu

**La clé**
- Jamais dans les arguments d'un programme du studio, ni dans les dossiers d'essai, le faux dossier personnel ou le dossier temporaire, hors les fautes 3 et 4.
- `compte cle` : dossier 0700, fichier 0600, refus d'un fichier en 0644, refus de la clé dans la commande. La clé gardée n'est pas donnée à un faux serveur, ni effacée avec `STUDIO_SANS_CLE`.
- Fenêtre : la clé tapée est en points sur l'image, absente des réponses, et reste en mémoire seule avant l'accord.
- MCP : neuf appels, clé absente des réponses ; `push` ne fait que montrer ; `../`, liens vers un jeu et mots en `--` refusés.
- `studio plugin` : l'outil ajouté n'a pas la clé.

**Le réseau**
- Redirection 302 et 307 : pas suivie, rien reçu à l'autre adresse, avec curl et, pour la 302, avec le client en Blood.
- Certificat inconnu, d'un autre nom ou d'un autre usage, TLS 1.0/1.1 : refusés par les deux clients, sans que la clé parte. Un certificat sans `subjectAltName` est accepté par curl, qui lit le nom commun, et refusé par le client en Blood.
- Sept adresses de téléchargement pièges refusées. Le fichier est demandé sans la clé.
- Taille annoncée énorme ou fausse, morceaux énormes, statut de 9 chiffres, 2 000 réponses 100 de suite, JSON profond de 200 000, gzip de 300 Mio, 429 sans fin (5 demandes), pages sans fin (400) : une erreur claire ou un arrêt.

**Les accords**
- `push` : l'accord d'un brouillon ne publie pas ; une autre place, un autre numéro ou une version en ligne changée l'annulent.
- `enligne` : l'accord de `publie` ne vaut ni pour `--doux` ni pour `jette` ; une réponse coupée, puis la même commande : une seule publication.
- `envoi` : huit séries de 14 arrêts brutaux (`kill -9`) à un moment au hasard. Aucun double dans sept. Dans la huitième, une passe en double : la liste du faux Roblox retardait plus que l'attente, réglée à 1 s pour l'essai au lieu de 600. Au-delà de dix minutes de retard du vrai Roblox, le double est donc possible.

**Les jeux reçus**
- 18 noms pièges (`../`, `/etc/…`, `.git`, `$(…)`, retour à la ligne, `CON`, vide, 400 signes) par `import`, `pull`, `build`, `check` : tous récrits, rien hors du dossier, rien d'exécuté.
- `studio retour` avec un nom piège : une ligne de texte entre guillemets, rien d'autre.

**`studio lien`**
- 127.0.0.1 seulement. Sans la clé, avec un autre `Host`, un autre `Origin` ou `null` : 404. Une page de `http://localhost` sans port passe ce contrôle, mais il lui faut la clé.
- Sans `--retour`, écrire est refusé. Avec : noms avec guillemets, retours à la ligne, `--by`, `$(…)`, NaN, mauvaise session : refusés ou écrits comme du texte ; le jeu se construit toujours.

## Pas relu

- Le vrai Roblox, le vrai plugin Rojo, un vrai navigateur devant `studio lien`, macOS et Windows.
- L'ancien code C qui lit la clé : `studio/native/publish.c`, `roblox.c`, `live.h`, `full_view.h`.
- La connexion à un compte dans la fenêtre (`studio/desk/account.blood`), sauf une lecture rapide ; coller et copier la clé au clavier ou par X11.
- `studio assets`, `studio stats --all`, `--compare` et `--essai`, `studio rollback` : lus en partie, pas attaqués.
- Un certificat périmé : mon montage n'a pas su le faire. Un mandataire (proxy) méchant.
- Les formes reçues de Roblox par `envoi` (`maillage.recues`), le codage binaire de `rbxl` devant un fichier cassé.
- Deux machines qui envoient le même jeu en même temps.
- `/tmp` a été cherché une seule fois, à la fin ; après chaque commande, seulement les dossiers de l'essai.

## Pour construire

Réunies, les branches ne compilaient pas : `cloud.assets`, `cloud.latest` et `rollback` demandent maintenant `std.sys.Clock` (`sans-programme`), que leurs appels de `formes-envoyees` et de la base n'avaient pas. Ajouté dans `envoi/formes.blood`, `forge/accord.blood`, `forge/roblox.blood`. `TOOLS` de `forge/main.blood` : 73 lignes. Après cela, les épreuves de `enligne` (3) et de `https` (7) passent ; les autres n'ont pas été relancées.
