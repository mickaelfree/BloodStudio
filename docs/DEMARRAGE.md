# Tes premiers pas dans BloodStudio

[Retour au dépôt](../README.md) · [Vidéo de 26 secondes](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/docs/media/BloodStudio.mp4) · [Sous-titres français](media/BloodStudio.fr.srt)

## Ouvrir l’éditeur

[Télécharge la version Linux x86-64](https://raw.githubusercontent.com/mickaelfree/BloodStudio/main/downloads/BloodStudio-Linux-x86_64.zip). Extrais tout le dossier dans un emplacement permanent. Ouvre **BloodStudio.desktop** par double-clic. Si ton gestionnaire de fichiers le demande, autorise le lancement du raccourci de confiance. Vérifie aussi que le fichier build/bloodstudio est exécutable. Tu peux ensuite ajouter BloodStudio au menu des applications.

Cette préversion nécessite Python 3.10 ou plus récent, GTK 4.10 ou plus récent, PyGObject, pycairo et GtkSourceView 5 pour le code. Elle a été testée sur Arch Linux. Le moteur Blood compilé est fourni. Le compilateur Blood est inutile pour essayer l’archive. L’environnement graphique n’est pas livré avec elle.

## Construire une arche

Ouvre **Éditeur de scènes**. Dans la passerelle, sélectionne un poteau de gauche et clique sur **Ajouter**. Place le nouveau bloc entre les deux poteaux. Dans **Dimensions**, mets la valeur de Z à 9,2 et clique sur **Redimensionner**. Enregistre le journal .scene ou exporte un nouveau fichier .rbxlx. Le lecteur binaire RBXL sert uniquement à l’inspection.

## Réussir le saut

Le **Défi Jump Lab** ouvre un projet Rojo fourni. Le dernier saut monte de 11 studs. Modifie la valeur de JUMP_HEIGHT dans Jump.server.luau pour passer de 8 à 16. Enregistre avec Ctrl+S puis lance **Construire la copie** avec Ctrl+B. Rojo 7 est nécessaire pour cette étape. Le bouton **Jouer** utilise une installation séparée de Rustudio. Vérifie toujours ton jeu dans Roblox Studio avant publication.

## Comprendre les performances

Dans **Performances**, change la scène ou le nombre de processus pour comparer les délais et la RAM. La mesure concerne le comptage des objets. BloodStudio lit les classes, tandis que Rustudio crée aussi le document. Les courbes ne mesurent ni les FPS ni la vitesse de création d’un jeu entier. Pour ajouter des mesures locales de Roblox Studio, suis le [guide Windows](../tools/windows/README.md).

Si le projet t’aide, une étoile sur [GitHub](https://github.com/mickaelfree/BloodStudio) ou un rapport de bug reproductible est bienvenu.
