# Kit `attaques`

Les douze attaques et les fiches : [`docs/ATTAQUES.md`](../../docs/ATTAQUES.md).

## Les murs

Une attaque ne touche pas à travers un mur, même d'un demi-stud. Une ligne ou un cône part de l'attaquant ; une boule, une colonne ou une explosion part du point qu'elle atteint. Le milieu ou le haut du corps visible de là suffit : un muret ne protège pas quelqu'un de debout. Un corps n'en protège pas un autre, et un bloc que l'on traverse (`CanCollide` faux) non plus.

Lancée plus loin que le bout d'un mur, une boule touche qui est derrière : c'est voulu.

Preuve : `kits/tests/ennemis/play/Thin.play`. Coût : [kit `ennemis`](../ennemis/README.md#ce-que-coûte-un-combat).
