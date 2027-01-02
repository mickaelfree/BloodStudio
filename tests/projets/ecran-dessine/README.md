# Écran dessiné

Petit projet Rojo inventé : un jeu qui se dessine point par point dans une `EditableImage` de 496 × 279, à chaque image, sur l'écran du joueur et sur un mur du décor. Il emploie `WritePixelsBuffer`, `ReadPixelsBuffer`, `DrawRectangle`, `DrawCircle`, `DrawLine`, `DrawImage`, `ImageLabel.ImageContent` et `EncodingService`. Aucun objet ne vient d'un vrai jeu. `studio/compat/drawn_tests.blood` l'importe, le joue et regarde l'image.
