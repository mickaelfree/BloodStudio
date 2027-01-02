# envoi : images, sons, modèles, passes et produits sur Roblox, une seule fois

```sh
studio envoi JEU                               # ce qui partirait : neuf, changé, déjà là, refusé, payant. Sans clé ni réseau
studio envoi JEU --tout                        # la même chose, avec chaque fichier par son nom
studio envoi JEU --neuf                        # écrit studio.envoi, à remplir
studio envoi JEU --write --cible essai --yes RÉVISION   # envoie ce qui a été montré, range les numéros dans studio.numeros
studio envoi JEU --choisir vrai                # la cible dont studio build met les numéros
studio envoi JEU --numero "passe Double Cash" 123 --cible essai    # un numéro déjà connu
studio envoi JEU --copie DOSSIER               # le jeu avec ses numéros, pour l'essayer
```

La première commande donne la dernière, toute prête. Sans `--yes`, ou si un fichier, un prix ou un mot a changé depuis, rien ne part. Après une coupure, la même commande reprend.

L'accord nomme les fichiers qui partent. Rien ne part à travers un lien : un jeu reçu de quelqu'un pourrait y cacher le chemin d'un fichier à toi. Un `.gltf` ou un `.tga` est lu, son nom ne suffit pas.

`--json` pour une machine. Sorties : 0 tout est là ; 1 arrêté ou pas sûr, relancer la même commande ; 2 quelque chose à corriger.

## Ce qu'un jeu demande

Trouvé tout seul dans ses réglages, quand la place est vide :

| Place | Fichier attendu |
| --- | --- |
| `SonsSettings.Files` | `build/sons/NOM_1.wav`, `_2`… (`studio sons`) |
| `MusiqueSettings.Tracks` | `build/sons/musique/AMBIANCE_Calm.wav`… (`studio sons musique`) ; `musique AMBIANCE` dans `studio.envoi` choisit |
| `AttaquesSettings.Images` | `build/vfx/images/NOM.png` (`studio vfx JEU images`) |
| `PixelSettings.Images` | `build/pixels/NOM.png`, `NOM-2.png`… |
| `ArmesSettings.Icons` | `build/armes/Jeu/icones-1.png`… ou `build/armes/` |
| `MouvementsSettings.Numbers`, pour `poings: Table { R15: 0, R6: 0 }` | `build/anims/poings-r15.rbxm` |
| `sounds/NOM.sound` sans `asset` | `build/media/NOM.wav` |
| `ProduitsSettings.Products` et `Passes` | une ligne de `studio.envoi`, pour le prix |
| toute ligne finie par `// envoi: badge Premier pas` (ou `image Coin`, `passe …`) | une ligne de `studio.envoi` |

**Une place marquée `// envoi: son NOM` ou `// envoi: image NOM`** cherche son fichier dans cet ordre : le chemin écrit dans `studio.envoi` ; `build/media/NOM` ; puis `sounds/` ou `images/` et leurs sous-dossiers. Sons : `.wav`, `.ogg`, `.mp3`, `.flac` ; images : `.png`, `.jpg`, `.jpeg`, `.bmp`, `.tga`. Deux fichiers du même nom au même endroit sont refusés, avec leurs deux chemins. Rien trouvé : la réponse dit où elle a cherché. Un `.m4a` ou un `.webp` est montré, avec ce que Roblox prend.

Partent seuls, même sans place :

| Fichier | Place |
| --- | --- |
| `images/NOM.png`, `.jpg` ; `sounds/NOM.wav`, `.ogg`, `.mp3` | eux-mêmes : places `image/NOM`, `son/NOM` |
| `textures/NOM-couleur.png`, `-relief`, `-normale`, `-rugosite`, `-metal` | eux-mêmes : `matiere/NOM-couleur`… |
| les modèles entiers de `models/` | une forme par pièce, `forme/MODÈLE/PIÈCE`, et ses images : voir plus bas |

Un numéro écrit à la main dans les réglages reste. Une image qui ne sert qu'à une passe, un produit, un badge ou la page ne part pas en plus.

## Les modèles entiers

`studio envoi` demande lui-même à [`studio maillage`](../maillage/README.md) les formes et les images du jeu. Roblox n'accepte pas une forme seule (`usage-assets.md:123`) ; il fait un `Model` avec des `MeshPart` d'un `.glb` (`:150`). Donc, pour chaque modèle :

1. les formes sans numéro partent dans un seul GLB, chacune une fois. Une pièce changée : un GLB d'une forme. Le GLB que `sculta` écrit n'est pas envoyé : il ferait repartir toutes les autres ;
2. ce GLB n'a ni image ni couleur de matière : les images partent seules, telles quelles, donc leur numéro est sûr et deux modèles du même thème les partagent ;
3. l'opération finie, le modèle reçu est relu (`asset-delivery-api`), puis la forme de chacune de ses pièces ;
4. chaque forme reçue est reconnue par sa taille, ses triangles, et comment sa peau et son image y sont posées ; entre deux pareilles, par sa place. Le nom et l'ordre ne servent pas. Tous les numéros sont rangés, ou aucun : `fichier u333 Mesh SHA256 NUMÉRO ok` ;
5. `studio build` met alors les vrais numéros, et les formes quittent la place.

Deux pièces que rien ne distinguerait, pareilles et à la même place, partent dans deux modèles. Si Roblox rend autre chose que ce qui est parti (une pièce en moins, tournée, décalée, ou deux qui se confondent), la réponse le dit, rien n'est rangé et rien ne repart ; `--numero forme/MODÈLE/PIÈCE NUMÉRO` donne le numéro à la main.

Ce qui est parti est noté dans `build/envoi/formes` jusqu'à sa relecture : après une coupure, ou si le modèle n'est pas encore lisible, la même commande reprend, même quand une pièce a changé entre-temps.

Refusé d'avance : plus de 20 000 triangles dans une pièce (`art/modeling/specifications.md:29`), une forme avec des os.

## studio.envoi, écrit par l'auteur

```
cible essai univers 777 place 888 utilisateur 333
cible vrai univers 778 place 999 groupe 666
passe 199 Double Cash | Double tes gains | images/double.png
produit 49 500 Cash
badge Premier pas | Finis le tutoriel
icone build/vitrine/Icone.png
miniature build/vitrine/Miniature1.png | ce qu'on y voit
image Coin images/coin.png
```

Aussi `son`, `modele`, `animation` : un nom, puis un chemin dans le jeu. Changer le nom d'une passe en crée une autre. L'icône de la page est remplacée ; les miniatures mises à la main restent, après les nôtres.

## studio.numeros, écrit par l'outil, à versionner

Un fait par ligne, trié, sans date : Git réunit deux machines. Un fichier a pour clé la somme SHA-256 de ses octets et son créateur : deux cibles du même créateur le partagent, deux créateurs ont chacun le leur. Passes, produits et badges sont par univers. `studio build` y lit les numéros de la ligne `actif` (`numeros/`, sans droits).

Il est à la racine du jeu. `studio game JEU` ne l'écrit pas, et des sources recopiées par-dessus non plus : les numéros tiennent au contenu des fichiers, pas à leur dossier (`kept` dans `programme_tests`). Seul l'effacer les perd ; `--write` les retrouve alors dans la liste de Roblox.

## Jamais deux fois

Roblox ne donne aucun moyen de redemander la même création de fichier. Donc :

1. avant chaque envoi, une ligne dans `build/envoi/journal.txt` ; elle part quand le numéro est rangé, ou quand Roblox a dit non ;
2. le nom de chaque fichier porte sa marque, douze lettres de sa somme ;
3. avant d'envoyer, la liste des fichiers du créateur est lue : une marque déjà là donne son numéro. Passes, produits et badges sont retrouvés par leur nom exact ;
4. une réponse perdue et rien dans la liste : « pas sûr ». L'envoi ne repart qu'après dix minutes, si la liste ne le montre toujours pas.

**Limites.** Si la liste de Roblox a plus de dix minutes de retard, un fichier dont la réponse s'est perdue partirait deux fois. Deux machines qui envoient le même fichier au même instant aussi. Si `build/` est perdu après l'envoi d'un modèle, avant sa relecture, et qu'une de ses pièces change, ses autres formes repartent. `--sans-liste` se passe de la liste : ce qu'une autre machine a envoyé sans partager `studio.numeros` repart.

## Argent

Rien n'est payé sans `--robux N`, le plus à dépenser pendant cet appel : les badges au-delà de cinq par jour. Les fichiers partent avec `expectedPrice: 0` : Roblox doit refuser un envoi devenu payant.

## La clé

Trouvée par [`compte`](../compte/README.md) : `ROBLOX_API_KEY`, sinon celle gardée sur cet ordinateur. Donnée à `curl` (ou à `STUDIO_HTTPS`) par un tuyau.

| Permission | Pour |
| --- | --- |
| `asset:read`, `asset:write` | fichiers, icône, miniatures |
| `marketplace.item:read` | la liste des fichiers déjà là |
| `legacy-asset:manage` | relire un modèle envoyé et ses formes ; sans elle le modèle part, et ses numéros attendent |
| `game-pass:read`, `game-pass:write` | passes |
| `developer-product:read`, `developer-product:write` | produits |
| `badge:read`, `legacy-universe.badge:manage-and-spend-robux`, `legacy-universe.badge:write` | badges |

## D'où viennent les règles

[Roblox/creator-docs](https://github.com/Roblox/creator-docs) à `5ed90bf4`, sous `content/en-us` ; chaque refus donne sa page et sa ligne.

| Sujet | Où |
| --- | --- |
| taille, formats, durées | `cloud/guides/usage-assets.md:20-182` |
| créer, attendre la fin | `cloud/guides/usage-assets.md:215-364` |
| icône, miniatures | `cloud/guides/experience-icons-and-thumbnails.md:79-151` |
| fichiers, opérations | `reference/cloud/openapi.json:7560`, `:8882` |
| relire un fichier | `reference/cloud/openapi.json:7016` |
| liste des fichiers | `reference/cloud/openapi.json:70198` |
| passes, produits | `reference/cloud/game-passes-http-service/v1.json`, `reference/cloud/developer-products-api/v1.json` |
| badges | `reference/cloud/openapi.json:33917`, `:92411`, `:93410` |

La durée d'un son est mesurée dans le fichier, pas lue dans ses étiquettes : `.wav`, `.mp3`, `.ogg` (Vorbis, Opus), `.flac`. Ce qui ne se mesure pas est dit, sans être refusé. « 20 Mo » est compté 20 000 000 octets : la page ne dit pas lequel.

La documentation se contredit sur les sons par mois : 10 ou 100 (`usage-assets.md:77-78`), 100 ou 2 000 (`audio/assets.md:39`). Les deux sont dits.

## Pas prouvé : à voir au premier essai réel

Tout est prouvé contre le faux Roblox de `faux/`, écrit d'après ces pages. Aucun envoi réel n'a été fait. À vérifier :

- `get-assets` accepte une clé, montre aussi un fichier en cours d'examen ou refusé, et en combien de temps ;
- le filtre de texte de Roblox laisse la marque dans les noms ;
- `expectedPrice: 0` est bien lu comme « gratuit seulement » ;
- une place qu'on vient de créer peut vendre, et `paymentSourceType` vaut 1 pour une personne, 2 pour un groupe ;
- un `.rbxm` fait par `studio anim` est accepté (la documentation prévient que non, peut-être).

Pour les modèles, la documentation dit seulement « un `Model` avec un ou plusieurs `MeshPart` ». Le faux Roblox suppose le reste (`faux/modele.blood`). Un seul essai le tranche : un modèle de trois pièces différentes dans un jeu vide, `studio envoi`, puis lire la réponse.

| Supposé | Si c'est faux | Ce que l'essai montre |
| --- | --- | --- |
| une forme du GLB donne un `MeshPart`, avec `MeshId` | refus : « 3 formes envoyées, 1 rendues » | le nombre de pièces |
| la forme n'est ni tournée, ni coupée autrement, ni allégée | refus : « aucune pièce rendue n'est… » avec les tailles et triangles reçus | les deux listes côte à côte |
| une autre unité change tout le modèle d'un même facteur | accepté : la taille du `MeshPart` du jeu commande | taille de la pièce dans Studio |
| le milieu de la forme reste au milieu de sa boîte | refus : « décalée » | la réponse |
| l'image se pose pareil sans matière dans le GLB | refus, ou pièce mal peinte | ouvrir la place dans Studio |
| la clé relit un modèle juste envoyé, même en examen, en moins de 15 s | « ne se relit pas encore » : relancer | la réponse, et le temps |
| le fichier de forme reçu est d'une version de 1.00 à 7.00 | reconnu à la taille et à la place seules | `bloodstudio-maillage`, ou la sonde de `studio/mesh` |
| une forme faite avec un modèle sert dans tout jeu du même créateur | pièce invisible en jeu | jouer la place envoyée en brouillon |
| la couleur des sommets revient | pièce blanche là où elle était teinte ; rien ne le vérifie | ouvrir la place dans Studio |

## Face à Asphalt et Mantle

Lus pour l'idée, rien de copié : Asphalt `8ef1a114` (MIT), Mantle `6103e6bc` (MIT).

| Ce qu'ils font | Utile ici | Chez nous | Preuve |
| --- | --- | --- | --- |
| fichiers envoyés une fois, registre versionné | oui | oui | `programme_tests` : `whole`, `elsewhere` |
| reprendre après une coupure sans double | oui | oui | `killed`, `troubles` |
| numéros dans le code | oui | dans les réglages, au moment de `build` | `numeros_tests` |
| personne ou groupe ; contenu déjà envoyé | oui | oui | `targets`, `changes` |
| montrer avant d'envoyer | oui | oui, avec les refus de Roblox | `regles_tests` |
| passes, produits, badges, icône, miniatures | oui | oui | `whole`, `changes`, `money` |
| plusieurs environnements | oui | `cible` | `targets` |
| importer l'état d'un jeu déjà en ligne | oui | par le nom (passes, produits, badges) ou `--numero` | `elsewhere` |
| envoyer la place | oui | `studio push` | `studio/cloud` |
| bords des images transparentes (alpha bleed), SVG | oui | **manque** : à faire dans les outils d'images | |
| vidéos | peu : payantes | **manque** | |
| image d'un badge changée après coup | un peu | **manque** : à la main | |
| réglages du jeu, liens sociaux | oui | **manque** | |
| envoyer dans Studio sans Roblox | non : `studio play` et `desk` n'en ont pas besoin | | |
| état gardé sur S3 | non : Git suffit | | |
| détruire un environnement | non : trop risqué pour ce que ça rend | | |
| cookie du navigateur | non : jamais | | |
