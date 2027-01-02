# Luau ↔ Blood, dans les deux sens

[Sommaire](../README.md#toutes-les-pages)

But : tous les scripts d'un jeu existant s'écrivent en Blood, sans changer ce que fait le jeu. Contrat commun des agents.

```
Luau  --read_luau-->   Tree  --write_blood-->  Blood exact
Luau  <--write_luau--  Tree  <--read_blood---  Blood exact
```

Un seul arbre (`studio/convert/tree.blood`) pour les deux langages. `to_blood` relit toujours son résultat et compare les arbres : un script qui changerait est refusé et reste en Luau. **Jamais de traduction approximative.** Un script que personne n'a modifié garde son texte Luau d'origine dans le fichier du jeu, octet pour octet.

Le « Blood exact » a la syntaxe de Blood, mais le sens de Luau : tables, index à partir de 1, nombres flottants, `nil`. Le compilateur officiel ne le compile pas ; seul Blood Studio le lit. Sa première ligne est `//! luau`. Les anciens fichiers (`transpile.translate_script`) n'ont pas cette ligne et ne changent pas.

## L'arbre

`text` et `note` sont vides et `kids` dans l'ordre donné, sauf mention. `?` : absent si inutile.

| Kind | text | note | kids |
| --- | --- | --- | --- |
| Block | | | instructions |
| Local | | | Names, Exprs (peut être vide) |
| LocalFn | nom | | Func |
| Fn | | `method` pour `function a:b()` | cible (Name ou Field), Func sans `self` |
| Assign | | | Exprs cibles, Exprs valeurs |
| Compound | `+ - * / // % ^ ..` | | cible, valeur |
| Do | | | Block |
| While | | | condition, Block |
| Repeat | | | Block, condition |
| If | | | condition, Block, (Block ou If)? |
| ForNum | | | Names (un), début, fin, pas?, Block |
| ForIn | | | Names, Exprs, Block |
| Return | | | Exprs |
| Break, Continue, Blank | | | |
| CallStmt | | | Call ou Method |
| TypeDecl | déclaration Luau entière | | |
| Comment | texte sans `--` ni crochets, `\n` si plusieurs lignes | `end` : sur la ligne de l'instruction précédente | |
| Nil, True, False, Varargs | | | |
| Number | littéral Luau d'origine | | |
| Str | valeur décodée | | |
| Name | nom | type Luau, dans une déclaration | |
| Field | champ | | objet |
| Index | | | objet, clé |
| Call | | | fonction, arguments |
| Method | nom | | objet, arguments |
| Func | type du résultat | génériques, `<T>` | Params, Block |
| Params | | | Name…, Varargs? (son type dans note) |
| Binary | opérateur Luau (`~= and or ..` compris) | | gauche, droite |
| Unary | `- not #` | | valeur |
| Paren | | | valeur (seulement où la source en a) |
| Table | | | Item, Named, Keyed |
| Item / Named / Keyed | – / clé / – | | valeur / valeur / clé, valeur |
| IfExpr | | | condition, valeur, autre valeur |
| Interp | | | Str et expressions, dans l'ordre |
| Cast | type Luau | | valeur |

Types : texte Luau, une seule espace entre deux mots, aucune autour de la ponctuation sauf `: ` `, ` ` -> ` ` | ` ` & ` ` = `. Un `Blank` au plus de suite. Un commentaire au milieu d'une expression passe devant l'instruction. La source est limitée à 1 Mio, l'imbrication à 200. Dans Interp, un Str est du texte, jamais vide, jamais deux de suite : `{"b"}` est lu comme du texte. Un Comment `end` en premier dans un Block est sur la ligne de l'en-tête (`if a then -- x`). `elseif` dans une valeur donne deux IfExpr imbriqués. Une chaîne qui n'est pas de l'UTF-8 est refusée (`Refused`), comme tout ce qui n'est pas dans ce tableau.

## Le Blood exact

```
//! luau
//!strict
namespace pets

pub fn main() {
    let Players = game.GetService("Players")
    let Rules = require(script.Parent.Rules)
    // Une valeur par joueur
    let scores: luau("{[Player]: number}") = Table {}

    fn give(player: Player, amount: f64) -> bool {
        if player.leaderstats == () || amount <= 0 { return false }
        scores[player] = (scores[player] || 0) + amount
        return true
    }

    Players.PlayerAdded.Connect({ player =>
        give(player, Rules.start(player))
    })
}
```

- Fichier : `//! luau`, puis les commentaires `--!…` écrits `//!…`, `namespace`, puis `pub fn main() { … }`, ou `pub fn module() { … }` si la dernière instruction est un `return`. Le corps est le Block de la racine : aucune fonction n'est ajoutée au Luau. Rien d'autre au premier niveau.
- `local x = 1` → `let x = 1` ; `local x` → `let x = ()` ; `local a, b = f()` → `let (a, b) = f()` ; `= 1, 2` → `= (1, 2)`. Dès deux valeurs, `( , )` est une liste ; `(f())` à une valeur est un Paren.
- `local function f(a)` → `fn f(a) { }`. `function M.f(a)` → `fn M.f(a) { }`. `function M:f(a)` → `fn M.f(self, a) { }`. Fonction anonyme → `{ a, b => … }`, `{ => … }` ; avec types ou génériques, `fn(a: f64) -> bool { … }`.
- **Aucun résultat implicite** : seul `return` rend une valeur, partout. `{ x => return x + 1 }`.
- **Point ou deux-points.** `a.b(c)` est un appel de méthode `a:b(c)`, sauf si `a` est un nom, ou une suite de champs partant d'un nom, dont la racine est : une bibliothèque ou un type global de Luau ou Roblox (`math string table task coroutine os utf8 bit32 buffer debug Vector3 CFrame Color3 Instance UDim2 …`, liste unique dans `dots.blood`), un `let` lié à `require(…)`, ou un `let` lié à une table littérale. Exception : `Connect`, `Once`, `Wait`, `Disconnect`, `Fire`, `GetEnumItems`… sur un champ (`Rules.Changed.Connect(f)`) sont toujours des deux-points. Un cast autour de `require(…)` ou de la table ne change rien. `self` est déclaré, sans point, dans `fn M.f(self)`. Le contraire s'écrit avec des parenthèses : `(a.b)(c)` force le point, `(a).b(c)` force les deux-points. Seule la portée lexicale compte ; un nom redéclaré perd la règle. Lecteur et écrivain appellent la même fonction de `dots.blood`.
- `nil` → `()`, `and or not` → `&& || !` (mêmes valeurs que Luau), `~=` → `!=`, `/ % + - *` inchangés, `-x` inchangé.
- Le reste passe par `luau.` : `luau.concat(a, b, c)` pour `a .. b .. c` (associé à droite), `luau.len(t)`, `luau.pow(a, b)`, `luau.idiv(a, b)`, `luau.args` pour `...`, `luau.cast("Tool", x)` pour `x :: Tool`, `luau.type("export type A = …")`, une instruction. Un script qui a une variable `luau` est refusé.
- `local a, b` → `let (a, b) = ()`. Une clé `match_` s'écrit `Table.of([("match_", 1)])`. Une variable appelée `Table` prend des parenthèses devant `{` et `.of`. `Table.of([` est toujours une table. Un texte interpolé sans valeur s'écrit `"${"a"}"`. Un commentaire de plusieurs lignes devient plusieurs `//`.
- Piège à la main : `a // b` commence un commentaire. Pour la division entière, écrire `luau.idiv(a, b)`.
- `x += 1` inchangé pour `+ - * / %` ; `..=` `^=` `//=` → `luau.append(x, y)` `luau.pow_set(x, y)` `luau.idiv_set(x, y)`.
- Paramètre `...` → `luau.args`, dernier de la liste.
- Tables : `Table {}` ; `Table { a: 1, b: 2 }` si toutes les clés sont des noms, `["a"]` compris ; `[1, 2]` si toutes les valeurs sont des positions ; sinon `Table.of([(k, v), x])` dans l'ordre, une clé nommée étant une chaîne.
- `if a { } else if b { } else { }`, `while`, `for i in 1..=n { }`, avec pas `for i in luau.range(a, b, s) { }`, `for (k, v) in t { }`, `for x in e { }`, plusieurs valeurs `for (k, v) in (next, t) { }`. `do … end` → `{ … }`. `repeat … until c` → `loop { …; until c }`. Les conditions d'un `if` valeur : `if a { b } else { c }`.
- Chaînes : guillemets doubles, échappements de Blood, `$$` pour `$`. Une chaîne interpolée de Luau devient `"${x} pièces"`. Une chaîne de plusieurs lignes garde des `\n`.
- Types : `number string boolean any` → `f64 str bool any` ; `T?` → `Option<T>` ; `{T}` → `Vec<T>` ; un nom simple reste tel quel ; tout autre type, et tout nom ambigu (`f64`, `Vec`…), → `luau("…")`.
- Un nom qui est un mot réservé de Blood prend un `_` à la fin (`match` → `match_`), et un nom de la forme mot réservé suivi de `_` en prend un de plus. Les champs après un point et les clés de table ne changent jamais. `fn M.f(self: T)` avec un type n'est pas une méthode. `function f()` sans `local` → `f = { … }`. Liste dans `dots.blood`.

## Égalité de deux programmes

Le lecteur **refuse** ce que l'arbre ne sait pas dire (attributs `@native`, `const`, `type function`, `f<<T>>()`), il ne l'oublie jamais. Pour jouer, `read_luau_to_run` lit tout cela : le script reste en Luau et se joue.

`difference` ignore : Comment (sauf ceux qui commencent par `!`, comme `--!strict`), Blank, les numéros de ligne, un Paren sans effet (tout Paren sauf autour d'un appel ou de `...` là où plusieurs valeurs comptent ; les priorités sont déjà dans l'arbre), `local x` contre `local x = nil`, l'écriture d'un nombre de même valeur, `function M.f` contre `M.f = function`, `function M:f(a)` contre `function M.f(self, a)`, une clé nommée contre la même clé en chaîne, `a["b"]` contre `a.b`. Tout le reste compte, types et ordre compris. `local f = function` n'est égal à `local function f` que si le corps ne cite pas `f`. Au moindre doute : différent.

## Commandes

| Commande | Effet |
| --- | --- |
| `studio convert DOSSIER` | Pour un jeu reçu de Roblox, qui a un dossier `src/` ; un jeu fait ici est déjà en Blood. Convertit les scripts de `src/` : `Nom.server.luau` → `Nom.server.blood`. Un script refusé reste en Luau et la raison est donnée. |
| `studio convert DOSSIER --to luau` | Sens inverse. |
| `studio convert FICHIER` | Écrit la conversion d'un seul fichier sur la sortie standard. |

Réponse : `{"ok":true,"converted":180,"kept":[{"path","line","reason"}]}`. Relancer la commande ne change rien. `build`, `push`, `play`, `pull` et `share` acceptent les deux écritures ; `Nom.luau` et `Nom.blood` ensemble sont une erreur.

## Données privées

Le dépôt est public. Aucun script d'un vrai jeu n'y entre. Les exemples de `tests/convert/` sont inventés. Le chef essaie les vrais jeux chez lui et ne transmet que des exemples réécrits.
