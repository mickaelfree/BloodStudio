# Ce que le studio lance encore du système

Relevé du 1er janvier 2027, dans les sources de `studio/` hors tests, `proof`, `pack` et l'ancienne fenêtre. Le but : ne plus rien lancer d'autre que les programmes du studio, `git`, `curl` et `blood`, et dire lequel manque.

## `env`, 18 endroits

Il ne sert qu'à poser des variables avant un programme. `cmd.env` le fait sans programme de plus :

```blood
/// The environment of this program, with these `NAME=VALUE` on top.
fn with_names(names: Vec<str>) -> Option<Vec<str>> needs { std.sys.Env } {
    let out = Vec.new<str>()
    for (k, v) in std.sys.Env.vars() {
        let given = false
        for n in names { if n.starts_with("$k=") { given = true } }
        if !given { out.push("$k=$v") }
    }
    for n in names { out.push(n.clone()) }
    .Some(out)
}
```

Puis `cmd.env = with_names([...])`. Essayé : même environnement que par `env`, espaces et valeurs vides compris.

| Fichier | Pour |
| --- | --- |
| `anim/cli/joue.blood:215`, `balance/main.blood:77`, `desk/link.blood:112`, `effets/jeu.blood:353`, `essai/main.blood:48`, `graphe/main.blood:72`, `poids/run.blood:57`, `pret/live.blood:83`, `replay/main.blood:24`, `sauve/witness.blood:117`, `styles/film.blood:263`, `vfx/film.blood:504`, `vfx/prise.blood:201`, `vm/arret/main.blood:71` | `studio play`, avec `STUDIO_PLAY_…` |
| `balance/guard.blood:30` | se relancer lui-même |
| `forge/main.blood:410`, `kit/partage.blood:212` | `git` |
| `compat/main.blood:52` | `blood test` |

## `sh`, 5 endroits

| Fichier | Ce qu'il fait | À la place |
| --- | --- | --- |
| `cloud/transport.blood:95`, `envoi/reseau.blood:76` | donne à `curl` ses options par un tuyau et le corps par un autre | rien à faire avec `STUDIO_HTTPS` : ni `sh` ni `curl`. Avec `curl`, `envoi` peut mettre un corps de texte dans les options (`data-raw`, comme `stats/transport.blood`) ; un fichier binaire garde `sh` |
| `poids/run.blood:95` | donne un fichier à lire à `bloodstudio-vm` | `std.sys.spawn_io` avec `stdin: .Pipe`, puis `write_all` et `close_stdin` |
| `vfx/regler.blood:175`, `desk/first_hall.blood:124` | joue un son sans l'attendre | `std.sys.which` pour trouver le lecteur, `spawn_io` avec `detached: true`, puis `IoChild.detach`, qui donne le numéro |

## Les autres

| Programme | Fichier | À la place |
| --- | --- | --- |
| `cp` | `lang/try.blood:24` | `std.sys.Fs.copy_file`, dossier par dossier |
| `pwd` | `forge/assets.blood:87` | `std.sys.Fs.resolve(path)` |
| `kill` | `desk/first_hall.blood:130` | `std.sys.Process.kill(numéro, 15)` |
| `sleep` | `cloud/transport.blood:174` | `std.sys.Clock.sleep` ; la lecture doit alors demander `std.sys.Clock` |
| `bash` | `compat/main.blood:67` | `with_names` et la commande, mot par mot |
| `curl` | `audio/ai.blood:37` | passer par l'entrée, et par `STUDIO_HTTPS` : aujourd'hui la clé est dans les arguments, visible de toute la machine |
| `xdg-open` | `desk/account.blood:221` | rien : c'est lui qui connaît le navigateur ; son absence est dite |

`detach`, `kill` et `cmd.env` sont essayés avec un petit programme ; aucun de ces endroits n'est encore changé.
