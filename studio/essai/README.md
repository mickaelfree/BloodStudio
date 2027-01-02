# essai : essayer une fonction du jeu, seule

```sh
build/studio test games/NOM                     # tous les essais
build/studio test games/NOM Monnaie             # un fichier de tests/
build/studio test games/NOM Monnaie:prendre     # les essais dont le nom contient « prendre »
build/studio test games/NOM Monnaie:31          # l'essai de la ligne 31
```

Dans `games/NOM/tests/Monnaie.blood`, jamais mis dans la place :

```blood
//! luau
namespace monnaie_essais

pub fn main() {
    essai("prendre enlève", { t =>
        let Monnaie = require("Monnaie")      // un module du jeu, par son nom
        let mia = t.player("Mia")
        t.wait(3)                             // le temps du jeu : rien n'attend pour de vrai
        t.ok(Monnaie.take(mia, 20))
        t.same(Monnaie.amount(mia), 30)
    })
}
```

Chaque essai a un jeu neuf : les vrais scripts viennent de démarrer, et rien ne reste de l'essai d'avant. Vingt essais du kit monnaie : 0,4 s. `let Monnaie = require("Monnaie")` s'écrit sur sa ligne : c'est ainsi que Blood sait que `Monnaie.take` s'appelle avec un point.

| Écrire | Ce qui est vérifié |
|---|---|
| `t.same(eu, voulu)` | pareil, tables comprises ; sinon ce qui diffère, ligne par ligne : `B.E : absent, attendu true` |
| `t.other(eu, pas_cela)` | différent |
| `t.ok(v)`, `t.no(v)` | vrai ; faux ou rien. Un second texte dit de quoi on parle |
| `t.near(n, voulu, 0.1)` | à 0,1 près |
| `t.has(texte ou liste, morceau)` | contient |
| `t.fails({ => … }, "mots")` | l'appel s'arrête avec une erreur qui contient ces mots |
| `t.error("mots")` | le jeu lui-même doit dire cette erreur pendant l'essai. Toute autre erreur du jeu fait échouer |
| `let s = t.spy(table, "nom")`, `t.called(s, 2)`, `t.given(s, mia, 7)` | la fonction a été appelée deux fois ; au moins une fois avec ces valeurs. `t.spy(table, "nom", f)` met `f` à la place |
| `t.fail("pourquoi")` | échoue |

| Écrire | Ce que cela fait |
|---|---|
| `t.player("Mia", Table { language: "fr-fr", friends: ["Bob"] })` | un faux joueur arrive, et une seconde passe |
| `t.act("touch Mia Rock1")` | une action d'une partie, voir `studio play --mots` |
| `t.as(mia, { => … })` | sur l'ordinateur de ce joueur : `LocalPlayer`, ce qu'il voit, ses modules |
| `t.wait(60)` | le jeu avance d'une minute |
| `t.time(2027, 1, 1, 12)` | l'heure de `os.time`, `os.date`, `DateTime.now` |
| `t.random([0, 0.5, 0.99])` | les prochains tirages de `math.random` et `Random.new()`, à tour de rôle. Un `Random.new(graine)` garde les siens |

Un jeu reçu garde ses essais en Luau : `tests/*.spec.luau`, ou `*.spec.luau` dans `src/`, avec `describe`, `it`, `itSKIP`, `beforeEach`, `afterEach` et `expect` comme TestEZ (`expect(a).to.equal(b)`) et Jest (`expect(a).toEqual(b)`). Seules les vérifications courantes y sont ; une autre est refusée par son nom.

La réponse est en JSON : `ok`, `passed`, `failed`, et pour chaque essai `file`, `line`, `name`, `ok`, `why`. Code 0 si tout est juste. Un essai qui attend encore après 600 secondes de jeu échoue (`--limite 900`). `studio fautes` compte les essais à côté des parties.
