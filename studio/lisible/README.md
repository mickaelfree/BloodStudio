# Lisible

Les commandes du studio répondent en JSON, pour les programmes et les IA. Devant un terminal, `studio` passe cette réponse ici et montre un texte.

| Qui lit | Ce qui sort |
| --- | --- |
| un terminal | le texte |
| un tuyau, un fichier, un programme | le JSON, octet pour octet celui d'avant |
| `--json`, n'importe où | le JSON |
| `--entier`, en dernier mot | dans un terminal, tout le texte, même plus long qu'un écran |
| `--texte`, en dernier mot | le texte, même dans un tuyau (`studio vfx` garde son propre `--texte`) |

`--en` ou `--fr`, à la fin, choisit la langue du texte ; français sans rien dire. Le JSON n'est jamais traduit.

Une commande qui répond déjà par un texte (`pret`, `robot`, `balance`, `ux`…) garde ses mots. Dans un terminal, si elle passe un écran, l'essentiel reste, chaque partie mise de côté tient sur une ligne avec son nombre de lignes, et la fin dit comment tout lire : la même commande avec `--entier`. Dans un tuyau ou un fichier (`studio game > mine.fiche`), rien n'est jamais coupé. Les étapes de `studio make` vont sur la sortie des messages, et seulement quand c'est un terminal.

## Les règles

Une réponse tient sur un écran de 40 lignes, sauf une liste demandée et les fautes d'un jeu. Elle commence par ce que la commande dit d'elle-même ; les nombres et les oui ou non se suivent sur une ligne ; elle finit par la suite, `Ensuite : studio …`, prise dans la réponse ou dans `AFTER`. Mesures, commande par commande : [REPONSES.md](REPONSES.md).

L'épreuve « each example runs » de `studio/mcp` lance chaque commande sans terminal : son JSON doit être entier, sur une ligne, sans texte autour, et son texte ne doit rien en laisser voir.

## Où c'est

- `lisible.blood` : n'importe quelle réponse. Une nouvelle commande n'a rien à faire ; ses mots se traduisent dans `LABELS`, ce que seul un programme lit se cache dans `hidden`.
- `parties.blood` : `studio play` et `studio make`. Une ligne par partie, chaque faute une fois, les remèdes dans `KNOWN`.
- `formes.blood` : `check`, `build`, `add`, `play --count`, `play --mots`, `vitrine`, et `state`, `query`, `change`, `undo`…
- `longues.blood` : les textes plus longs qu'un écran. Les dernières parties sont mises de côté d'abord ; `LESS` dit lesquelles avant, pour une commande où l'essentiel est à la fin.
- `mots_check.blood` : ce que `studio check` dit en français, et la même phrase en anglais.
- `mots.blood` : la table français et anglais du reste. `SENTENCES` traduit ce que forge, ops et le journal disent en anglais, `OWN` ce que ce paquet dit en français, `KINDS` les mots seuls. Une phrase absente reste comme elle est.
- `studio/forge/lecture.blood` : qui lit, et ce que le dossier du jeu ajoute (ce qui a changé depuis qu'une partie a réussi, gardé dans `build/garde/PARTIE.reussie`).

Ce paquet ne lit ni disque ni horloge : la même réponse donne le même texte.

## Une partie à refaire

Un script juste peut changer ce qu'une partie attendait. La réponse dit alors quels fichiers ont changé depuis sa dernière réussite, et la commande : `studio play JEU [PARTIE…] --refaire` écrit dans les lignes `expect-stat`, `expect-text` et `expect-seen` la valeur trouvée, puis rejoue. `studio undo JEU` rend les anciennes lignes. Rien n'est écrit pour une partie où un script s'arrête sur une erreur, ni quand deux lignes pareilles empêchent de savoir laquelle a échoué.

## Limites

- La réponse est montrée à la fin de la commande, pas au fur et à mesure.
- Une phrase qui n'est pas dans la table reste dans sa langue. Avec `--en`, les étiquettes des réponses dont le JSON est en français (`promesses`, `blocs`) le restent.
- Les textes que des outils écrivent eux-mêmes (`pret`, `robot`, `ux`…) sont seulement raccourcis, jamais traduits. Les réponses du serveur MCP ne passent pas par ici. Un programme `build/bloodstudio-…` lancé sans `studio` non plus ; seul `bloodstudio-audio list` montre ses familles dans un terminal.
- Un écran compte 40 lignes écrites : une ligne plus large que la fenêtre en prend deux.
