# Pipeline local : Rojo, Lune, miniatures, VFX et retouche

BloodStudio peut construire une copie d’agent, la contrôler hors Roblox, puis préparer icônes, miniatures 16:9 et planches VFX. Rien n’est publié.

## Outils épinglés

```sh
toolchain="$(bash tools/install-blood.sh)" || exit 1
export PATH="$toolchain:$PATH"
tools="$(bash tools/install-rojo-lune.sh "$PWD/build/tools")" || exit 1
export PATH="$tools:$PATH"
export BLOOD_TOOLCHAIN=0.0.26
make studio art
```

`make tools` installe Rojo 7.7.1 et Lune 0.11.2 dans `build/tools` après vérification SHA-256. `make test` utilise Blood 0.0.26 même si une version plus récente est le défaut de la machine.

## Copie d’agent, build et playtest local

```sh
node agents/bloodstudio.mjs fork scout
node agents/bloodstudio.mjs build --workspace scout
node agents/bloodstudio.mjs playtest --workspace scout
```

`playtest` charge le `.rbxl` avec Lune, vérifie Jump Lab (scripts, pièces, `JUMP_HEIGHT`) et n’exécute pas le jeu dans Roblox. `make pipeline` enchaîne l’installation, le build et ce contrôle.

## Retouche, miniatures et VFX

Le binaire `build/bloodstudio-art` expose la CLI. Les mêmes opérations sont disponibles via `node agents/bloodstudio.mjs` et les outils MCP optionnels.

```sh
build/bloodstudio-art craft new --size 1920x1080 --out work.craft.json
build/bloodstudio-art thumbs brief --name "Jump Lab" --kind thumbnail --genre obby --core-loop "jump to the finish"
build/bloodstudio-art thumbs generate --kind icon --name "Jump Lab" --dry-run
build/bloodstudio-art vfx gen --kind burst --color '#ffb400' --seed 1 --out burst.png
build/bloodstudio-art vfx check burst.png --mode oneshot
```

Les clés `GEMINI_API_KEY` et `OPENAI_API_KEY` sont lues dans l’environnement. `--live` est obligatoire pour un appel payant. `--dry-run` prépare les prompts sans réseau.

Hors de cette livraison : chaîne son, booléens et import ScultaBlood, Blender en ligne de commande, polices TrueType, interface graphique PhotoCraft.
