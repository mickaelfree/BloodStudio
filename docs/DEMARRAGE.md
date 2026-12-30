# Tes premiers pas dans BloodStudio

[Retour au dépôt](../README.md) · [Vidéo de 56 secondes](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4) · [Sous-titres français](media/BloodStudio.fr.srt)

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

## Ouvrir l’éditeur de scènes Linux

[Télécharge la version Linux x86-64](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip). Extrais tout le dossier dans un emplacement permanent. Ouvre **BloodStudio.desktop** par double-clic. Si ton gestionnaire de fichiers le demande, autorise le lancement du raccourci de confiance. Vérifie aussi que le fichier build/bloodstudio est exécutable. Tu peux ensuite ajouter BloodStudio au menu des applications.

Cette préversion nécessite Python 3.10 ou plus récent, GTK 4.10 ou plus récent, PyGObject, pycairo et GtkSourceView 5 pour le code. Elle a été testée sur Arch Linux. Le moteur Blood compilé est fourni. Le compilateur Blood est inutile pour essayer l’archive. L’environnement graphique n’est pas livré avec elle.

## Construire une arche

Ouvre **Éditeur de scènes**. Dans la passerelle, sélectionne un poteau de gauche et clique sur **Ajouter**. Place le nouveau bloc entre les deux poteaux. Dans **Dimensions**, mets la valeur de Z à 9,2 et clique sur **Redimensionner**. Enregistre le journal .scene ou exporte un nouveau fichier .rbxlx. Le lecteur binaire RBXL sert uniquement à l’inspection.

## Réussir le saut

Le **Défi Jump Lab** ouvre un projet Rojo fourni. Le dernier saut monte de 11 studs. Modifie la valeur de JUMP_HEIGHT dans Jump.server.luau pour passer de 8 à 16. Enregistre avec Ctrl+S puis lance **Construire la copie** avec Ctrl+B. Rojo 7 est nécessaire pour cette étape. Le bouton **Jouer** utilise une installation séparée de Rustudio. Vérifie toujours ton jeu dans Roblox Studio avant publication.

## Comprendre les performances

Dans **Performances**, change la scène ou le nombre de processus pour comparer les délais et la RAM. La mesure concerne le comptage des objets. BloodStudio lit les classes, tandis que Rustudio crée aussi le document. Les courbes ne mesurent ni les FPS ni la vitesse de création d’un jeu entier. Pour ajouter des mesures locales de Roblox Studio, suis le [guide Windows](../tools/windows/README.md).

Si le projet t’aide, une étoile sur [GitHub](https://github.com/mickaelfree/BloodStudio) ou un rapport de bug reproductible est bienvenu.
