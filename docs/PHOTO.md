# Blood Photo pour Roblox

Cette version Linux se lance avec **BloodPhoto.desktop** dans le dossier compilé ou avec **Plugins → Blood Photo** dans BloodStudio. Le téléchargement stable de main précède cette branche.

## Préparer une miniature en quelques clics

1. Cadre ta scène en mode édition. Ouvre Blood Photo pour la capturer sans grille, axes, contour de sélection ni panneaux. Tu peux aussi choisir **Importer un PNG…** pour une image que tu as le droit d’utiliser.
2. Choisis **Miniature** (1 920 × 1 080) ou **Icône** (512 × 512). Ajuste le zoom et déplace le cadrage. L’image remplit le format sans déformation. Une partie peut être coupée.
3. Essaie **Éclat**, **Impact** ou **Nuit**. Règle la lumière, le contraste, la saturation, le vignettage, les rayons et la lueur. Le titre reste facultatif. Pour un titre lisible, garde quelques mots et dégage le bas de l’image.
4. Dans cette branche de développement, clique sur **Fixer A** quand l’aperçu est prêt. Modifie le cadrage, le format, le titre ou les effets de B. **Voir A** et **Voir B** alternent les deux versions. Chaque version conserve ses propres réglages. Depuis B, **Remplacer A** remplace les réglages de A par ceux de B.
5. Attends que l’aperçu soit prêt avant de cliquer sur **Exporter le PNG…**. Donne un nom différent à chaque export. **Réinitialiser** recentre le cadre et retire le titre de la version affichée.

Les deux variantes partagent la même source. Un nouvel import ou une capture validée efface la comparaison. Les fichiers exportés restent intacts. Le contrôle des variantes a été testé avec des commandes simulées. La validation graphique de cette modification reste à faire sous Linux.

Chaque réglage repart du PNG original en mémoire. Un rendu qui échoue désactive l’export. Un import incorrect conserve la dernière source valide. La fermeture du panneau oublie les réglages. L’export est local, sans achat, publication ni modification du jeu. La capture conserve la précision du rendu à l’écran. Agrandir la sortie ne crée pas de nouveaux détails 3D.

Avant de créer le fichier, le bureau et la commande agent relisent les octets temporaires et les comparent au PNG produit. Si la taille ou le contenu diffère, aucun nouveau PNG final n’est créé.

## Faire travailler plusieurs agents

1. Dans **MCP**, sélectionne un projet Rojo ou **Jump Lab**. Crée une copie par agent avec **Create isolated copy**. Avec le moteur photo installé, le panneau indique le dossier `build/photos` de la nouvelle copie. Note son emplacement.
2. Par défaut, l’agent reçoit seulement le résultat textuel. Pour une vérification visuelle, coche **Allow the MCP client to receive small Blood Photo previews** avant **Copy MCP JSON**. Reconnecte le client avec la nouvelle configuration. Un client distant peut transmettre ces pixels à son fournisseur. Ne place dans ce dossier que des images destinées à cet agent.
3. Depuis Blood Photo, exporte une capture sans texte sous le nom `frame.png` dans le dossier indiqué. Tu peux aussi y placer directement une image locale. La copie des scripts ne récupère aucune image par défaut.
4. Demande à l’agent de créer deux variantes, de garder le sujet entier et de vérifier la lisibilité du titre en petit. Le client doit prendre en charge les réponses MCP de type image. Vérifie les fichiers avant toute diffusion.

### Exemple MCP stdio

Dans une session limitée à une copie, voici les paramètres de `tools/call` avec aperçu autorisé.

```json
{
  "name": "render_photo",
  "arguments": {
    "source": "frame", "output": "impact-01", "format": "thumbnail",
    "title": "SKY ISLANDS", "zoom": 135, "x": 50, "y": 60,
    "brightness": 1, "contrast": 30, "saturation": 18,
    "vignette": 42, "rays": 38, "glow": 26, "preview": true
  }
}
```

Sans cette autorisation, retire le champ `preview`. Une session sans copie imposée exige aussi `workspace` et ne propose jamais l’aperçu. Le serveur renvoie le chemin relatif, la taille, les dimensions et le SHA-256 du PNG. Avec les deux autorisations, il joint une réduction du fichier final en 384 × 216 ou 256 × 256. Aucun aperçu supplémentaire n’est écrit dans la copie. Le serveur ne donne pas accès à l’écran ni au reste du disque.

### Exemple CLI

Depuis la racine compilée, crée la copie une seule fois, puis place `frame.png` dans `build/photos` sous la racine retournée. Pour une ancienne copie, crée le sous-dossier s’il manque.

```sh
node agents/bloodstudio.mjs fork scout --project examples/JumpLab
node agents/bloodstudio.mjs photo frame cover --project examples/JumpLab --workspace scout \
  --format thumbnail --title "GO!" --zoom 125 --contrast 32 --glow 20
node agents/bloodstudio.mjs photo frame badge --project examples/JumpLab --workspace scout --format icon
node agents/bloodstudio.mjs config --project examples/JumpLab --workspace scout --photo-preview
```

Chaque nom d’image comporte de 1 à 48 caractères ASCII, commence par une lettre ou un chiffre et accepte ensuite aussi `-` et `_`. Les noms réservés, chemins, extensions, liens et écrasements sont refusés. Les paramètres numériques sont entiers.

| Paramètres | Valeurs admises | Défaut |
| --- | --- | --- |
| format | thumbnail ou icon | thumbnail |
| zoom | 100 à 300 % | 100 |
| x, y | 0 à 100 % de la marge recadrable | 50 |
| brightness, contrast, saturation | −100 à 100 | 0 |
| vignette, rays, glow | 0 à 100 | 0 |
| title | une ligne de 80 octets UTF-8 maximum | vide |

### Compilation et limites

Suis le [guide Linux](DESKTOP.md#build-and-verify). Ajoute les en-têtes libpng, zlib, Pango et Cairo. `make desktop` construit aussi le moteur. `make photo` le reconstruit seul. Les commandes MCP exigent Node.js 24+ et le moteur local. Les modes portable, lecture seule et validation externe masquent la commande. Le serveur ne publie rien sur Roblox.

Le [moteur Blood](../studio/photo) fait le recadrage, le rééchantillonnage et les effets fixes. L’adaptateur C utilise libpng et Pango/Cairo pour décoder, tracer le titre et encoder. La police et les glyphes dépendent du système. PNG statique uniquement, 16 Mio, 16 384 pixels par côté et 16 777 216 pixels au total au maximum. Les métadonnées sont retirées et les zones transparentes sont composées sur un fond bleu nuit. Cette version ne gère ni calques indépendants ni détourage ni VFX animés. Bloodshot reste l’outil vidéo.

```sh
python3 tests/test_photo.py
python3 tests/test_photo_variants.py
node --test tests/photo.test.mjs
```

Les [mesures Linux](ATELIER.md) distinguent essais de l’éditeur, charge MCP scriptée et microbenchmarks.
