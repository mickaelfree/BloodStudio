# Tes premiers pas dans BloodStudio

[Retour au dépôt](../README.md) · [Vidéo de 56 secondes](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4) · [Sous-titres français](media/BloodStudio.fr.srt)

## Lancer l’application sur Linux

[Télécharge le ZIP Linux x86-64](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip), extrais tout le dossier et double-clique sur **BloodStudio.desktop**. Tu peux aussi ouvrir directement **BloodStudio** dans le dossier **build**. Si les permissions ont été perdues, autorise l’exécution dans les propriétés du fichier. Garde **bloodstudio-luau** à côté de l’éditeur.

La préversion a été testée sur Linux x86-64 avec GTK 4 et GtkSourceView 5. Consulte les [dépendances](DESKTOP.md) si la fenêtre ne s’ouvre pas. Les versions natives Windows et macOS restent à réaliser.

[Voir la capture de 18 secondes](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/editor.mp4) · [Mesures de mémoire](../results/desktop-linux.json)

![La fenêtre de BloodStudio et le pont sélectionné dans Sky Islands](media/editor.png)

1. Dans **Sky Islands**, choisis **Pont 02** dans l’explorateur. Modifie sa taille et clique sur **Appliquer les propriétés**. Tu peux aussi glisser le bloc dans la vue. Maintiens Maj pour changer sa hauteur.
2. Maintiens le bouton droit pour tourner la caméra, le bouton du milieu pour déplacer la vue et utilise la molette pour zoomer.
3. Dans **Main.luau**, change les valeurs de `Color3.fromRGB`. Clique sur **Jouer**. Le pont change de couleur dans la copie de test. Utilise ZQSD, WASD ou les flèches et la barre d’espace. Échap rétablit la scène.
4. **Enregistrer une copie** crée un nouveau fichier RBXLX. Choisis un nom disponible. Tu peux le rouvrir dans **Ouvrir**.

L’éditeur reconnaît son propre format limité à des blocs ancrés et un script serveur. Il ne sait pas encore ouvrir et modifier un jeu Roblox complet. Utilise uniquement des scripts de confiance. La séquence de jeu de la vidéo est ralentie de moitié.

## Outils complémentaires

Le raccourci **BloodStudio-Tools.desktop** ouvre les utilitaires Rojo et l’ancien éditeur GTK. Le kit Agents et Jump Lab utilisent une interface séparée.

## Essayer sans installation

[Télécharge BloodStudio.html](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio.html) et ouvre le fichier par double-clic dans un navigateur. Sur la copie de Jump Lab, change `JUMP_HEIGHT = 8` en `JUMP_HEIGHT = 16`, clique sur **Save**, puis **Export RBXLX**. Tu peux conserver le script avec **↓ Luau**. Vérifie le jeu dans Roblox Studio. Les copies restent dans ce navigateur et ne se synchronisent pas avec le kit Agents.

## Développer un jeu Roblox avec tes agents

[Télécharge le kit Agents](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Agents.zip) et extrais le ZIP. Installe [Node.js 24 ou plus récent](https://nodejs.org/fr/download) pour l’éditeur et [Rojo 7](https://github.com/rojo-rbx/rojo/releases/tag/v7.7.1) pour créer les fichiers Roblox. Les deux programmes doivent être dans ton PATH.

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
