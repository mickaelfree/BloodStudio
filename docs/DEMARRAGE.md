# Tes premiers pas dans BloodStudio

[Retour au dépôt](../README.md) · [Vidéo de 56 secondes](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4) · [Sous-titres français](media/BloodStudio.fr.srt)

## Essayer les nouveaux outils de la branche source

Le ZIP stable ne contient pas encore ces changements. Après [compilation de la branche](FUSION.md), ouvre **BloodStudio.desktop** dans son dossier et choisis **Plugins**.

1. Dans **Sculta**, sélectionne **quai.sculta**, puis **Générer** et **Ajouter à la scène**. Tu peux déplacer chaque bloc et annuler l’insertion complète en une opération.
2. Dans **Blood → Luau**, garde la fonction de dégâts proposée, clique sur **Traduire**, relis le résultat puis choisis **Appliquer à Main**. Ajoute `print(damage(120, 45))` à la fin de **Main.luau** et appuie sur **F5**. La sortie doit afficher `75`. Appuie sur **Échap** pour revenir à l’édition.
3. Enregistre une nouvelle copie RBXLX. La source Blood reste dans un commentaire du script. N’y mets aucun secret. Si tu modifies directement le bloc Luau généré, l’éditeur refuse de l’écraser.
4. **Bloodshot** propose un nouveau fichier MP4 si le moteur vidéo est installé. **Film source** exporte une scène Bloodshot sans ce moteur.
5. Pour une miniature ou une icône, ouvre **Plugins → Blood Photo**. Essaie **Impact**, ajoute un titre puis **Exporter le PNG…**. [Le guide photo](PHOTO.md) explique aussi comment donner un aperçu à un agent sans lui ouvrir le projet original.

En mode édition, **Avatar → Settings** ou **Accessory** ouvre l’essayage. **F7** active deux personnages sur un clavier. Le premier utilise ZQSD ou WASD et Espace, le second les flèches et Entrée. **Maj + F5** arrête le test. Ce mode local ne vérifie aucune réplication réseau.

### Tester une bordée de canons

Sur une nouvelle scène, sélectionne **Plugins → Blood → Luau → Exemple naval**. À gauche, trois fonctions calculent les dégâts d’un boulet, le total des impacts et les points de coque restants. Clique sur **Traduire** puis sur **Appliquer à Main**. À la fin de Main, ajoute cette ligne et appuie sur **F5**.

```luau
print(hull_after_volley(400, 120, 45, 3))
```

Trois impacts de puissance 120 sur un blindage de 45 enlèvent 225 points à une coque de 400. La sortie affiche **175**. L’exemple remplace le bloc généré précédent si tu l’appliques. Adapte les appels écrits à la main pour qu’ils utilisent les nouveaux noms. **Copie…** conserve ton brouillon dans un nouveau fichier `.blood`. **Ouvrir…** recharge le fichier avant une nouvelle traduction. Tu peux aussi annuler un changement de brouillon avec Ctrl+Z.

La traduction couvre une à huit fonctions entières `i32` avec des calculs, des conditions et des appels aux fonctions déjà définies. Les appels Roblox restent en Luau. Les formes courbes de Sculta sont approximées en blocs dans la scène. L’export GLB conserve le maillage.

## Écrire un jeu Roblox existant en Blood

Reçois d’abord le jeu avec **File → Pull from Roblox…**, ou ouvre son fichier `studio.game` avec **File → Open from File** (Ctrl+O). L’onglet **Script** s’affiche. Le menu **Script** compte les scripts en Blood et en Luau.

1. **Script → Convertir tout le jeu en Blood**. La fenêtre reste utilisable pendant la conversion. Le jeu ne change pas : seuls les fichiers de `src/` changent de langage. Si des scripts restent en Luau, leur liste s’ouvre avec la raison. Clique sur une ligne pour ouvrir le script au bon endroit.
2. Dans Explorer, chaque script dit **Blood** ou **Luau** après sa classe. Tape `blood` ou `luau` dans la recherche pour ne voir que ceux-là. Choisis un script puis **Modifier le code**.
3. Enregistre avec **Ctrl+S**. Si une ligne n’est pas correcte, elle est soulignée et la raison s’affiche au-dessus. Le fichier garde alors sa version précédente et ton texte reste à l’écran.
4. Pour revenir, choisis **Convertir tout le jeu en Luau**. Un script que tu n’as pas modifié retrouve son texte d’origine, octet pour octet.

| Commande | Raccourci |
| --- | --- |
| Rechercher dans tous les scripts | Ctrl+Maj+F |
| Convertir le script ouvert ou choisi en Blood | Ctrl+Maj+B |
| Convertir le script ouvert ou choisi en Luau | Ctrl+Maj+L |
| Enregistrer le script | Ctrl+S |
| Revenir à la vue 3D | Échap |
| Annuler la dernière modification, dans la vue 3D | Ctrl+Z |

La recherche ignore les majuscules et montre 300 lignes au plus. Après une conversion, Ctrl+Z ne revient plus aux modifications faites avant elle. L’écriture Blood des scripts est décrite dans [CONVERSION.md](CONVERSION.md).

## Tester ton avatar dans Roblox Studio

Cette fonction est sur la branche source. Elle reste à valider dans les deux éditeurs.

1. Crée une scène vide et sélectionne **Baseplate**. Dans **Home → Character**, choisis **Départ du joueur** pour placer un point d’apparition.
2. Sélectionne à nouveau **Baseplate**. Dans **Window → Insert Object**, choisis **Seat** et place le siège à côté du départ, par exemple à X = 6, Y = 0,5 et Z = 0.
3. Pour ajouter un personnage non joueur, choisis **Avatar → Character → PNJ R15**. Le script **Main** doit être vide. Tu peux annuler cette insertion avec Ctrl+Z dans le script.
4. Enregistre une nouvelle copie RBXLX et ouvre-la dans **Roblox Studio**. Lance **Test (F5)** pour vérifier ton avatar, le siège et le guide. Garde le fichier d’origine pour continuer à le modifier dans BloodStudio.

**Jouer** dans BloodStudio montre une silhouette articulée hors ligne. Les avatars de compte, les animations Roblox, les interactions avec le siège et le multijoueur nécessitent le moteur Roblox. Sculta sert à créer la géométrie des décors.

## Lancer l’application sur Linux

[Télécharge le ZIP Linux x86-64](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip), extrais tout le dossier et double-clique sur **BloodStudio.desktop**. Tu peux aussi ouvrir directement **BloodStudio** dans le dossier **build**. Si les permissions ont été perdues, autorise l’exécution dans les propriétés du fichier. Garde **bloodstudio-luau** à côté de l’éditeur.

Pour retrouver **BloodStudio** dans ton lanceur d’applications Linux, place d’abord le dossier extrait à son emplacement définitif. Dans l’éditeur, clique sur **File → Add to App Launcher…**, vérifie les chemins et confirme avec **Add Shortcut**. Le raccourci pointe vers ce dossier. Si une entrée existe déjà, elle reste intacte.

La préversion a été testée sur Linux x86-64 avec GTK 4 et GtkSourceView 5. L’éditeur actuel nécessite aussi libcurl 7.85+, Jansson 2.10+ et libsoup-3.0 ≥ 3.2, même pour travailler hors ligne. Consulte les [dépendances](DESKTOP.md) si la fenêtre ne s’ouvre pas. Les versions natives Windows et macOS restent à réaliser.

[Voir la capture de 24 secondes](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/editor.mp4) · [Mesures de mémoire](../results/desktop-linux.json)

![La fenêtre de BloodStudio et le pont sélectionné dans Sky Islands](media/editor.png)

1. Dans **Sky Islands**, déplie **Workspace** dans **Explorer** et choisis **Pont 02**. Modifie sa taille et valide avec Entrée dans **Properties**. Tu peux aussi glisser le bloc dans la vue. Maintiens Maj pour changer sa hauteur.
2. Maintiens le bouton droit pour tourner la caméra, le bouton du milieu pour déplacer la vue et utilise la molette pour zoomer.
3. Ouvre **Home → Script**. Dans **Main.luau**, change les valeurs de `Color3.fromRGB`. Appuie sur F5. Le pont change de couleur dans la copie de test. Utilise ZQSD, WASD ou les flèches et la barre d’espace. Échap rétablit la scène.
4. **File → Save to File As** crée un nouveau fichier RBXLX. Choisis un nom disponible. Tu peux le rouvrir dans **File → Open from File**.

L’éditeur reconnaît son propre format limité à des blocs ancrés et un script serveur. Pour un jeu Roblox complet, voir [Écrire un jeu Roblox existant en Blood](#écrire-un-jeu-roblox-existant-en-blood). Utilise uniquement des scripts de confiance. La séquence de jeu de la vidéo est ralentie de moitié.

Pour tourner un bloc, utilise **Rotate** puis glisse horizontalement de 60 pixels par quart de tour. Ctrl+R effectue un quart de tour directement. Échap annule le geste. Ctrl+X, Ctrl+C et Ctrl+V fonctionnent sur un bloc à la fois. Le presse-papiers de blocs reste dans l’application. Le menu **Window → Reset Layout** rétablit les panneaux.

## Cadrer une sélection dans la version source

Ces commandes sont en cours de validation sur la branche de développement. Le téléchargement Linux reste inchangé.

1. Ouvre un fichier `.rbxl` ou `.rbxm` compatible. Sélectionne une pièce ou un dossier dans **Explorer**. Maj permet de sélectionner plusieurs lignes.
2. Appuie sur **F** ou clique sur **Focus** dans **Properties**. Le cadrage inclut les pièces prises en charge des sous-dossiers repliés. Dans le champ de recherche, F reste une lettre.
3. Maintiens le bouton droit et déplace la souris pour tourner autour du point visé. Utilise **Reset view** pour retrouver la vue de départ. Le fichier reste en lecture seule.
4. Appuie sur Échap pour revenir au document précédent. Dans la scène modifiable, **F** cadre le bloc sélectionné en tenant compte de sa taille.

## Te connecter à Roblox depuis le navigateur

![Menu de connexion de BloodStudio](media/account.png)

La connexion est facultative. Elle sert à afficher ton profil et **ne donne aucun droit de publication**. [File → Publish](#envoyer-une-version-sur-roblox) demande toujours une clé Open Cloud séparée et une confirmation. Seuls les [tests hors ligne](DESKTOP.md#offline-sign-in-tests) ont été réalisés, sans compte réel.

1. Clique sur **Sign in** à droite du ruban ou ouvre **File → Account**. La première fois, choisis **Configure…** puis **[Open Creator Dashboard](https://create.roblox.com/dashboard/credentials?activeTab=OAuthTab)**.
2. [Enregistre une application OAuth](https://create.roblox.com/docs/cloud/auth/oauth2-registration) de type client public avec PKCE. Active uniquement les permissions `openid` et `profile`. Pour le test local, indique exactement `http://localhost:53682/oauth/callback` comme URL de redirection.
3. Dans BloodStudio, saisis uniquement le **Client ID public** de l’application, composé de chiffres. Ne colle jamais de secret, de clé API ni de mot de passe dans ce champ. Clique sur **Save & sign in**.
4. Dans le navigateur du même ordinateur, choisis ton compte sur Roblox et vérifie les permissions avant de les accepter. Reviens dans **File → Account** pour voir ton nom d’affichage, ton `@username` et ton identifiant Roblox.

Quand le Client ID est enregistré, clique sur **Sign in → Sign in with your browser**. Le retour depuis le navigateur expire après trois minutes. **Cancel** arrête la tentative.

Le profil reste en mémoire pendant 15 minutes au maximum. **Sign out** l’efface de BloodStudio et laisse ta session ouverte dans le navigateur. Pour la connexion, l’éditeur enregistre uniquement le Client ID public dans `$XDG_CONFIG_HOME/BloodStudio/roblox-client-id` (par défaut `~/.config/BloodStudio/roblox-client-id`).

## Développer avec un agent

1. Clique sur **MCP** en haut de la fenêtre. Sélectionne **Jump Lab** ou le fichier `.project.json` de ton projet Rojo.
2. Donne un nom unique à la copie et clique sur **Create isolated copy**. Les scripts d’origine restent intacts. Le registre local du projet reçoit la référence de la copie créée à côté de l’original.
3. Utilise **Copy MCP JSON** pour configurer ton client IA. Le JSON contient des chemins locaux à garder privés. Le client démarre le serveur stdio. La fenêtre ne lance aucun modèle.
4. Après les changements de l’agent, clique sur **Build copy (.rbxl)** puis **Inspect build**. Ce parcours nécessite Node.js 24 ou plus et Rojo 7. La scène 3D de la fenêtre principale reste indépendante de cette copie.

## Examiner un fichier binaire

Dans **File → Open from File** (Ctrl+O), choisis un fichier `.rbxl` ou `.rbxm` compatible de 8 Mio maximum. Dans cette branche en cours de validation, la vue principale affiche le fichier en lecture seule avec son arborescence à droite, par pages de 100 objets. Recherche un nom, une classe ou un identifiant. Dans la version source en cours de validation, sélectionne un objet dans l’arborescence ou clique sur sa boîte dans l’aperçu pour afficher ses propriétés et son parent. Utilise les flèches pour parcourir les lignes. Appuie sur **F** pour cadrer la sélection. Le bouton droit tourne autour de la cible et la molette ajuste la distance. Glisse avec le bouton du milieu pour déplacer la caméra et passer en mode libre. La molette suit alors le pointeur et le bouton droit tourne sur place. Maintiens **Maj** pour avancer par petits pas. La scène modifiable démarre en mode libre et accepte les mêmes gestes. Dans l’aperçu binaire, **Reset view** rétablit le cadrage. Les scripts sont consultables en lecture seule.

Si un grand sol ou un océan rend le reste de la scène minuscule, l’éditeur cadre les objets plus près. **Fit all** affiche l’ensemble et **Fit content** revient aux objets. Les deux vues conservent le même fichier et les mêmes lignes dans Explorer.

L’aperçu représente les pièces par des boîtes orientées. Il ignore le terrain et les pièces sans taille ou transformation exploitable. Au-delà de 4 096 boîtes, seuls l’arborescence et les détails restent disponibles.

Sélectionne un **Model**, **Actor** ou **Tool** dans Explorer. La section **Model pivot** indique son origine et ses axes dans la scène quand les données le permettent. Si une pièce principale est reconnue, clique sur **Go to PrimaryPart** pour la retrouver. Le filtre se vide si nécessaire. **Go to parent** remonte ensuite au parent immédiat de cette pièce. **PivotOffset** exprime le décalage local de son pivot.

Sur la branche de développement, sélectionne une contrainte comme **RopeConstraint** dans un fichier binaire en lecture seule. **A0** et **A1** ouvrent les attaches dans Explorer et révèlent les lignes masquées. **Frame ends** cadre les points connus sans changer la sélection. Un trait droit indique la liaison entre les deux points. Il ne simule ni la tension ni la courbure de la corde. Une attache peut rester accessible dans Explorer même si sa position 3D est inconnue.

Dans cette version source, sélectionne **Attachment** ou **Bone** dans Explorer et appuie sur **F** pour cadrer son origine. Les axes X, Y et Z sont en rouge, vert et bleu. Les propriétés distinguent le repère local, le repère dans la scène et la transformation éventuelle de l’os. Si le repère est indéterminé, le message « World frame unavailable » apparaît. L’inspection reste en lecture seule.

Utilise Maj+clic ou Maj+↑ et Maj+↓ pour sélectionner une plage de lignes visibles. Les propriétés correspondent au dernier objet ciblé. Les couleurs Color3uint8 sont reprises sur les boîtes. **Save exact copy…** écrit les octets d’origine sous un nom libre de même extension.

**Close binary**, Échap ou Ctrl+W rétablit le document précédent. L’inspecteur ne lance aucun script. **File → Publish** et Jouer restent désactivés pendant l’inspection. Dans l’inspecteur, **Publish .rbxl…** utilise la copie exacte du fichier binaire à l’ouverture. Ce bouton est réservé aux fichiers .rbxl avec une seule racine Workspace, une hiérarchie reconnue et une fin de fichier complète. Les scripts inclus ne sont pas vérifiés. Les modèles .rbxm ne sont pas publiables.

## Envoyer une version sur Roblox

**Utilise une Place de test et conserve une sauvegarde.** L’envoi remplace le contenu entier de la Place dans la nouvelle version. Tout ce qui manque dans la scène BloodStudio sera absent de cette version. Le dialogue ne vérifie ni le nom ni le propriétaire de la destination.

1. Dans le Creator Dashboard, ouvre la Place cible et relève le nombre situé juste après `/places/` dans son URL. Ne confonds pas le **Place ID** avec le numéro de l’expérience.
2. Crée une [clé Open Cloud](https://create.roblox.com/docs/cloud/guides/usage-place-publishing) sur ton compte utilisateur, limitée à cette expérience. Choisis la permission `universe-places:write` pour enregistrer un brouillon ou `universe:publish` pour une mise en ligne.
3. En mode édition, ouvre **File → Publish** (Alt+P) pour la scène éditable ou **Publish .rbxl…** depuis l’inspecteur pour un fichier complet. Vérifie le nom de la source. Renseigne le Place ID et la clé dans le champ masqué. Le choix par défaut crée une version non publiée sur Roblox. Coche l’option destinée aux joueurs uniquement si tu souhaites mettre le contenu en ligne.
4. Vérifie la destination et le mode, puis ressaisis l’identifiant. Tu peux annuler sans envoi avant le dernier clic. La clé reste en mémoire pendant l’opération et le suivi. L’application ne l’enregistre ni dans un fichier ni dans les journaux.
5. Vérifie la version dans le Creator Dashboard. Interrompre le suivi n’annule pas une version déjà reçue par Roblox. Si le résultat est incertain, contrôle la destination avant toute nouvelle tentative.

Cette fonction a été [testée hors ligne](DESKTOP.md#offline-publication-tests) avec des réponses simulées. Aucun envoi réel n’a été validé. Elle cible une Place existante et ne crée pas de nouvelle expérience.

## Outils complémentaires

Le raccourci **BloodStudio-Tools.desktop** ouvre les utilitaires Rojo et l’ancien éditeur GTK. Le kit Agents et Jump Lab utilisent une interface séparée.

## Essayer sans installation

[Télécharge BloodStudio.html](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio.html) et ouvre le fichier par double-clic dans un navigateur. Sur la copie de Jump Lab, change `JUMP_HEIGHT = 8` en `JUMP_HEIGHT = 16`, clique sur **Save**, puis **Export RBXLX**. Tu peux conserver le script avec **↓ Luau**. Vérifie le jeu dans Roblox Studio. Les copies restent dans ce navigateur et ne se synchronisent pas avec le kit Agents.

## Développer un jeu Roblox avec tes agents

[Télécharge le kit Agents](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Agents.zip) et extrais le ZIP. Installe [Node.js 24 ou plus récent](https://nodejs.org/fr/download) pour l’éditeur et [Rojo 7](https://github.com/rojo-rbx/rojo/releases/tag/v7.7.1) pour créer les fichiers Roblox. Les deux programmes doivent être dans ton PATH. Depuis les sources, `make tools` installe Rojo 7.7.1 et Lune 0.11.2. Voir [PIPELINE.md](PIPELINE.md).

| Système | Fichier à ouvrir par double-clic | État |
| --- | --- | --- |
| Linux | `BloodStudio-Agents.desktop` | CLI, MCP et construction vérifiés sous Linux x86-64 |
| Windows | `BloodStudio-Agents.cmd` | À valider sur Windows |
| macOS | `BloodStudio-Agents.command` | À valider sur Mac |

Laisse la fenêtre de lancement ouverte. Le navigateur sert d’éditeur local. Les fonctions de l’interface et le traitement des requêtes ont été testés en mémoire. L’ouverture complète dans un navigateur reste à valider.

1. Clique sur **New agent copy**, saisis `jump` et sélectionne cette copie.
2. Ouvre **CLI & MCP → Copy JSON**. Ajoute la configuration à ton client IA compatible MCP. La copie ne lance aucun modèle.
3. Envoie-lui la consigne ci-dessous. Regarde **Activity**, vérifie le changement et ouvre le fichier `build/BloodStudio.rbxl` de la copie dans Roblox Studio.
4. Pour travailler à trois, crée aussi `hud` pour la taille du texte et `finish` pour le flash. Donne à chaque client la configuration de sa copie. Relis et rassemble toi-même les modifications à conserver dans le projet principal.

> Lis les scripts avec list_scripts et read_script. Dans ta copie, augmente le saut de 8 à 16 studs avec edit_script. Relis le fichier, lance build_place et donne-moi le chemin du fichier et le nombre d’instances vérifiées.

Pour ouvrir ton propre jeu sans terminal, crée un fichier texte `project.txt` à côté des lanceurs. Colle le chemin absolu de ton fichier Rojo `.project.json` sur une ligne sans guillemets. Ferme et relance le kit. Efface la ligne pour revenir à Jump Lab. Choisis des projets de confiance et vérifie ce que ton client envoie au fournisseur IA.

[Guide MCP et commandes](AGENTS.md) · [Mesures de RAM et de débit](../results/AGENTS.md) · [Sources du film et musique](../film)

## Réussir le saut

Dans **BloodStudio-Tools.desktop**, le **Défi Jump Lab** ouvre un projet Rojo fourni. Le dernier saut monte de 11 studs. Modifie la valeur de JUMP_HEIGHT dans Jump.server.luau pour passer de 8 à 16. Enregistre avec Ctrl+S puis lance **Construire la copie** avec Ctrl+B. Rojo 7 est nécessaire pour cette étape. Le bouton **Jouer** utilise une installation séparée de Rustudio. Vérifie toujours ton jeu dans Roblox Studio avant publication.

## Comprendre les performances

Dans **Performances**, change la scène ou le nombre de processus pour comparer les délais et la RAM. La mesure concerne le comptage des objets. BloodStudio lit les classes, tandis que Rustudio crée aussi le document. Les courbes ne mesurent ni les FPS ni la vitesse de création d’un jeu entier. Pour ajouter des mesures locales de Roblox Studio, suis le [guide Windows](../tools/windows/README.md).

Si le projet t’aide, une étoile sur [GitHub](https://github.com/mickaelfree/BloodStudio) ou un rapport de bug reproductible est bienvenu.
