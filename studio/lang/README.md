# Un jeu qui parle la langue du joueur

```
studio add JEU langues            le kit, une fois
studio lang JEU                   relève les textes, garde les traductions, écrit les langues du jeu
studio lang JEU --source fr       dit la langue du jeu (sinon : la fiche, puis l'anglais), retenue ensuite
studio lang JEU --dry             le rapport seul
studio lang JEU --play [LANGUE]   joue play/ et dit les textes vus à l'écran sans traduction
studio lang JEU --double COPIE    une copie aux textes deux fois plus longs, pour studio ux
studio lang kits                  la même chose pour tous les kits : kits/langues/textes.csv
```

Une personne ou une IA complète les cases vides de `langues/textes.csv`, puis relance `studio lang JEU`.

## Les fichiers du jeu

| Fichier | Contenu |
| --- | --- |
| `langues/textes.csv` | le tableau : `Key,Context,Example,Source`, puis une colonne par langue |
| `langues/pluriels.csv` | `Source,Language,Number,Form,Text` : l'autre forme d'un texte pour certains nombres |
| `langues/anciens.csv` | les traductions des textes partis ; elles reviennent avec eux |
| `langues/langue.txt` | la langue du jeu |
| `code/shared/LanguesTextes.blood`, `Langue_fr.blood`… | les mêmes, pour le kit ; faits par l'outil |

`textes.csv` est au format d'envoi de Roblox : [colonnes](https://create.roblox.com/docs/production/localization/manual-translations#cloud-localization-table), [trous](https://create.roblox.com/docs/production/localization/translate-dynamic-content), [codes des langues](https://create.roblox.com/docs/production/localization/language-codes), [envoi et limites](https://create.roblox.com/docs/production/localization/add-translations#with-file-upload).

- `%d` devient `{1:int}`, `%s` et `${x}` deviennent `{1}`. Roblox refuse de mêler nombres et textes dans une ligne : un seul `%s` rend tous les trous simples.
- `Example` dit où est le texte. Une ligne ajoutée à la main, sans cette place, n'est jamais retirée.
- Une ligne avec un `Context` est gardée pour Roblox ; le kit ne s'en sert pas.
- `Number` est le rang du nombre entier qui décide (1 : le premier), `Form` une forme d'Unicode : `zero one two few many other`.

## Le rapport

`new` nouveau, `changed` même place mais autre texte (l'ancienne traduction part dans `anciens.csv`), `gone` parti, `back` revenu, `broken` trous différents du texte (jamais montré au joueur), `missing` par langue, `left_out` mots qui ressemblent à des noms du code, `unread` fichiers illisibles. Français et anglais sont toujours demandés ; une autre langue, dès sa première traduction.

Un texte sans traduction s'affiche en anglais, sinon comme le jeu l'a écrit. Jamais une clé.

## Comment un texte est trouvé

Rien n'est écrit sur les kits. `flow.blood` part de ce que montre un écran (`label.Text = …`, `ActionText`, `Kick`…) et remonte aux textes : variables, fonctions, tables, attributs, messages du serveur. Blood et Luau passent par le même arbre (`studio/convert`). Le lien entre fichiers est le nom de la clé : il trouve un peu trop plutôt que pas assez.

| Fichier | Rôle |
| --- | --- |
| `gather.blood` `flow.blood` `text.blood` | lire, suivre, reconnaître un texte |
| `sheet.blood` `merge.blood` | le tableau, et ce qui a changé |
| `module.blood` | les langues écrites pour le kit |
| `try.blood` | la copie jouée ou allongée |
| `main.blood` | la commande et son rapport |

## Limites

- Un écran fait dans Roblox Studio, gardé dans le fichier d'un jeu importé, n'est pas relevé ; `--play` voit ses textes.
- Le message de `Kick` est dans le tableau, mais Roblox le montre tel que le serveur l'écrit : il reste dans la langue du jeu.
- La lettre dessinée sur une tuile du kit `menu` reste celle du nom d'origine.
- Dans un trou, un mot qui est aussi le nom d'un joueur présent n'est pas traduit.
- Le simulateur donne les mêmes objets du monde à tous les joueurs : les panneaux du monde en deux langues à la fois ne s'y prouvent pas. Les écrans, si.
- Le choix de langue fait dans le menu de Roblox (`GetTranslatorForPlayerAsync`) n'existe pas dans le simulateur : à essayer dans Roblox Studio.
