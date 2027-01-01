# Le rendu « gpu » est fait par le processeur et ne le dit pas
Attendu (mission, H2) : périphérique et moteur nommés, repli logiciel étiqueté.
Obtenu : sur une machine sans carte (`/dev/dri` absent, Mesa llvmpipe), `engine=gpu`. Rien ne nomme llvmpipe.
Commande : `cp -r games/CoinRush $T/j; build/studio build $T/j; build/bloodstudio-render_cli $T/j/build/CoinRush.rbxl --engine gpu --size 640x360 -o $T/a.png`
Témoin : `--engine cpu` répond `engine=cpu` et une image presque pareille. Sans libEGL, `auto` dit `engine=cpu` et `gpu` refuse : « no OpenGL here », code 1.
Le programme le sait déjà : `studio/render/stage.blood:135`, `software()`, sert seulement à dessiner plus vite.
Ce qui ferait changer la conclusion : la ligne de réponse nomme llvmpipe ou « logiciel ».
