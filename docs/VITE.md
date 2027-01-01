# Faire avancer un agent beaucoup plus vite

[Sommaire](../README.md#toutes-les-pages)

Mesure sur une vraie session : 63 % du temps d'un agent sert à réfléchir et écrire, 37 % aux outils. Accélérer les outils seuls plafonne à 1,6×. Le gain vient de ce que l'agent **n'a pas à lire** et **n'a pas à écrire**.

## `studio game FICHE DOSSIER`

Un jeu entier depuis un texte de 40 lignes, sans écrire de code. `studio game` seul montre la fiche à remplir.

```
studio game MineRush.fiche games/MineRush
```

La fiche choisit monnaies, zones, objets, boutique, pets et cadeaux. Le studio assemble les kits, remplit leurs réglages, dessine la carte et les modèles, écrit les parties de test avec les sommes attendues, construit et joue tout. Une fiche fausse donne la ligne, le mot attendu et un exemple.

Pour changer le jeu : modifier `games/MineRush/studio.fiche`, puis `studio game games/MineRush`. Un fichier changé ou supprimé à la main n'est plus jamais touché ; la réponse le cite dans `kept`. `studio.made` retient ce que la commande a écrit.

Jeu en ligne : garder les noms (monnaie, zone, article, pet) et l'ordre des monnaies, sinon les joueurs perdent ce qu'ils ont. `studio game` les cite dans `lost`.

## `studio context DOSSIER MOT…`

Répond, sur un jeu neuf ou existant, avec le peu de choses utiles à une tâche : un nom de script, un chemin, un objet du jeu, ou des mots (`boutique prix`).

```
studio context MonJeu Shop
studio context MonJeu --who Coins      qui lit et qui écrit cette valeur, cet événement ou cet objet
studio context MonJeu --map            le jeu en une page : zones, scripts principaux, liens
studio context MonJeu --zones 6        6 groupes de scripts qui se touchent le moins, un par agent
studio context MonJeu --note "essai: une phrase" FICHIER:REGLAGE @AUTRE_NOTE   garder le pourquoi (règle, décision, essai, style)
studio context MonJeu --notes          les notes du jeu
```

Texte court, le plus utile d'abord, jamais plus de 8000 caractères sans `--all` : pour chaque script, son chemin, son rôle, ses fonctions avec leur ligne, ce qu'il demande (`require`), les RemoteEvent et valeurs partagés, qui l'utilise. Les liens viennent de l'arbre de `studio/convert`, pas d'une recherche de texte. Ce qui n'est pas sûr (`require` calculé) est dit. Les copies identiques comptent une fois.

Les réponses donnent d'abord les notes qui les expliquent. `À RELIRE` : la cible a changé ; `--relue NOTE` si la note tient toujours, sinon effacer son fichier de `notes/`. Ni clé ni donnée personnelle.

## `studio add DOSSIER [KIT]`

Copie un morceau de jeu complet, écrit en Blood exact, dans un jeu neuf ou existant. Sans KIT : la liste. Chaque kit de `kits/NOM/` :

```
anims/ images/     mouvements et images, pour quelques kits
kit.txt            une phrase, les kits nécessaires, les réglages importants
code/              serveur, client, module ; en Blood exact (`//! luau`)
ui/                écrans
play/              une partie qui prouve que le kit marche
```

L'agent change seulement `code/shared/NOMSettings.blood`. Règles :

- Le serveur décide de tout. Il vérifie le type, les limites et le rythme de chaque demande d'un client.
- Les sauvegardes utilisent `UpdateAsync`, réessaient, gardent un verrou de session et sauvent à la fermeture. Un chargement raté n'écrase jamais une sauvegarde.
- Un achat Robux passe par `ProcessReceipt`, une seule fois par reçu. Les numéros de produits sont des réglages vides, jamais inventés.
- Un kit ne remplace aucun fichier existant et ne touche pas au code du jeu. Un nom déjà pris est une erreur claire. Ajouter deux fois ne change rien.
- Aucun modèle, image, son ou texte pris ailleurs.
