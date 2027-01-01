# Relecture de la deuxième vague, 1er janvier 2027

Quatre relecteurs ont cherché des fautes dans le travail réuni ; quatre autres ont essayé de les démentir. Ce qui suit a été confirmé. Les corrections proposées n'ont pas toutes été compilées : les lire, les essayer, et garder une épreuve qui échouait avant. Les numéros de ligne sont ceux du commit `02a3bc57`.

## Pour l'agent `angles-partout`

### A placed model given an Angle makes `studio ways take JEU carte` refuse the whole map: its reader of .place lines still knows only 3 or 4 numbers

`studio/ways/ground.blood:49`, important

**Ce qui arrive.** Make a game from tests/game/CandyFactory.fiche, then `studio change F2 --write set DECOR_ID Angle 0 45 0`. The file line becomes `Decor_Canne -8.4 0.5 -6 0 45 0`, and `studio check F2` is ok. `studio ways take F2 carte Hote2` then stops with exit 2. The same command on the unchanged game works. The seven-word line was added to forge and ops, but `blocks_of` was not updated. By reading only: studio/balance/arena.blood `solids_of` has the same gap and reads the first angle as a number of quarter turns.

**Vérifié.** Reproduced with a game made from CandyFactory.fiche, and SlimeArena.fiche as the host.
- Unchanged game: `ways take F1 carte Hote` gives ok:true, ecrit:true, exit 0.
- After `change F2 --write set o5avmwrlc Angle 0 45 0`, the line is `Decor_Canne -8.4 0.5 -6 0 45 0` and `studio check F2` gives ok:true.
- `ways take F2 carte Hote2` then gives {"ok":false,"error":"maps/Decor.place : « Decor_Canne -8.4 0.5 -6 0 45 0 » ne se lit pas"}, exit 2.

The proposed fix is not enough. studio/ways/piece.blood, in `annex`, rewrites each .place line with `if w.len() > 4 { " ${w[4]}" }`, so it keeps only the 5th word. If only ground.blood is corrected, `0 45 0` is copied as `0` and the angle is silently lost, while `12.5 30 0` is copied as `12.5`, which forge refuses ("expected 0 to 3 quarters").

By reading only: balance/arena.blood:113 takes w[4] as a number of quarters, so an RX of 1 degree becomes a quarter turn. Also by reading only: studio/game/apart.blood takes w[4] as the turn in the same way.

**Correction proposée.**

```
Three places, not compiled.

1) studio/ways/ground.blood, in `block`, use the straight box around the part:
    let size = p.around()
    let (px, pz, w, d) = (p.position.x.to_f64(), p.position.z.to_f64(), size.x.to_f64(), size.z.to_f64())
  and `h: size.y.to_f64()`. In `blocks_of`:
            if n.len() != 3 && n.len() != 4 && n.len() != 6 { fail Refused { reason: "${f.path} : « $line » ne se lit pas" } }
            let .Some(parts) = models.lookup(w[0]) else { continue }
            if n.len() == 6 {
                let (at, way) = (scene.vec(n[0].to_f32(), n[1].to_f32(), n[2].to_f32()), scene.vec(n[3].to_f32(), n[4].to_f32(), n[5].to_f32()))
                for p in parts { out.push(block(p.placed(at, way), w[0], 0.0, 0.0, 0.0, 0)) }
                continue
            }

2) studio/ways/piece.blood, in `annex`, replace `${if w.len() > 4 { " ${w[4]}" } else { "" }}` with
${if w.len() > 4 { " ${std.text.join(w[4..w.len()].to_vec(), " ")}" } else { "" }}

3) studio/balance/arena.blood, in `solids_of`, as last argument:
if w.len() == 7 { (((real(w[5]) / 90.0).round().to_i64() % 4 + 4) % 4).to_u64() } else if w.len() > 4 { std.num.parse_u64(w[4]) ?? 0 } else { 0 }
```

## Pour l'agent `api-entier`

### Trap "0 est vrai" is a false alarm on `if !GetAttribute(X) { SetAttribute(X, 0) }`, and the line it tells you to write breaks the game

`studio/api/traps.blood:169`, important

**Ce qui arrive.** Right code: `if !player.GetAttribute("Seen") { player.SetAttribute("Seen", 0) }`, which gives the attribute when it is missing. Here 0 being true is exactly what is wanted. `studio check` and `api check` flag it and say to write `player.GetAttribute("Seen") == 1`. Put in place as told, the line becomes `if !player.GetAttribute("Seen") == 1 {`, which means (not x) == 1 and is always false. The attribute is then never set, the alarm goes away, and the play that passed now fails. `truth` goes through `not` without remembering it, so the advice has the wrong sense.

**Vérifié.** Reproduced in trial game Tr, code/server/Guard.blood line 8: `if !player.GetAttribute("Seen") { player.SetAttribute("Seen", 0) ... }`.
- `studio check` gives the trap "0 est vrai en Luau : « Seen » vaut parfois 0 ... Écrire : player.GetAttribute(\"Seen\") == 1", and `api check` exits 2.
- The original game passes its play ("log first time Mia").
- With the advice pasted in place (`if !player.GetAttribute("Seen") == 1 {`), the alarm on line 8 goes away and the play fails: "failed":["log first time Mia"].

traps.blood:158 goes through `not` and forgets it. The nearest guard is the `bits & NUMBER && !says_yes(name)` test, which covers only names that also receive other numbers (the 'Coins' case of traps_tests). An attribute that gets only 0 or 1 is not covered.

The reviewer's rule (stay silent when the body sets the same attribute) is too wide. `if !p.GetAttribute("Owned_X") { p.SetAttribute("Owned_X", 1) }` with Owned_X at 0 is a real fault: one can never buy. It must stay flagged, as it is today (checked in trial Tr4, line 16).

**Correction proposée.**

```
Not compiled. In studio/api/traps.blood, `truth` takes a fourth argument `no: bool`. The three calls in check.blood (lines 101, 111, 131) pass `false`, and the and/or line passes `no` on.
    if node.kind == .Paren { r.truth(node.kids[0], loop_, no); return }
    if node.kind == .Unary && node.text == "not" { r.truth(node.kids[0], loop_, !no); return }

Before the attribute trap:
        if no && r.starts_at_zero(n, name) { return }

The advice, for both traps of `truth`, in parentheses when negated:
        let good = if bits & NUMBER == 0 { "$text == 1" } else { r.spoken_or("$text", " > 0") }
        if no { good = "${if r.blood { "!" } else { "not " }}($good)" }

New function:
// `if not x:GetAttribute("A") then x:SetAttribute("A", 0) end` asks only whether it is there.
pub fn Reader.starts_at_zero(mut r: Reader, n: u64, name: str) -> bool {
    let up = r.above(n)
    while up != NO_MEMBER && !(r.tree.nodes[up].kind is .If | .IfExpr | .Func) { up = r.above(up) }
    if up == NO_MEMBER || r.tree.nodes[up].kind != .If { return false }
    for one in r.under(r.tree.nodes[up].kids[1], false) {
        let node = r.tree.nodes[one].clone()
        if node.kind != .Method || node.text != "SetAttribute" || node.kids.len() != 3 { continue }
        if r.attribute(node.kids[1]) == name && r.written_bits(node.kids[2]) & ZERO != 0 { return true }
    }
    false
}

The existing tests on negated cases look for "(owned or 0) > 0" and "#list > 0", which are still contained in the parenthesised advice.
```

### Trap "chaque PlayerAdded ajoute une écoute" is a false alarm when a once-only guard returns first

`studio/api/traps.blood:438`, important

**Ce qui arrive.** Inside `Players.PlayerAdded.Connect({ player => if started { return }; started = true; RunService.Heartbeat.Connect({ dt => ... }) })`, the listener is added once for the whole server. `studio check` still says each PlayerAdded adds one and none stops. `studio api check` exits 2, and `studio pret` marks step 4 "À FAIRE" on right code. The form `if !begun { begun = true; RunService.Heartbeat.Connect(...) }` is flagged too. `often_at` only looks at the functions around the call, never at a guard.

**Vérifié.** Reproduced in trial game Tr. Line 18 (`if started { return }; started = true; RunService.Heartbeat.Connect(...)`) and line 25 (`if !begun { begun = true; RunService.Heartbeat.Connect(...) }`) are both flagged "chaque PlayerAdded ajoute une écoute de RunService.Heartbeat, et aucune ne s'arrête". `api check` exits 2 and `studio pret` shows step 4 "À FAIRE Les noms de Roblox : 5 à corriger", these two included.

The common helper form is flagged too: `fn start() { if running { return }; running = true; Heartbeat.Connect(...) }` called from PlayerAdded (trial Tr4, line 12). `often_at` (traps.blood:426) climbs only through `.Func` nodes and never looks at an `if`. The six games of games/ and two fresh fiche games give 0 traps, so it does not show in what is shipped today.

The reviewer's rule is a little too wide. A flag that is lowered again (`busy = true; Connect; task.wait(1); busy = false`) is a real leak and would be silenced.

**Correction proposée.**

```
Not compiled. In studio/api/traps.blood:
// A flag that goes up and is never put down again: `started`, or `not started`.
priv fn Reader.raised_once(r: Reader, n: u64, no: bool) -> bool {
    let m = r.bare(n)
    if r.tree.nodes[m].kind == .Unary && r.tree.nodes[m].text == "not" { return no && r.raised_once(r.tree.nodes[m].kids[0], false) }
    if no || r.tree.nodes[m].kind != .Name || r.b.decl[m] < 0 { return false }
    let (up, down) = (0u64, 0u64)
    for s in r.b.vars[r.b.decl[m].to_u64()].sources {
        let .Value { n: v } = s else { return false }
        if r.tree.nodes[v].kind == .True { up += 1 } else if r.tree.nodes[v].kind is .False | .Nil { down += 1 } else { return false }
    }
    up > 0 && down <= 1
}

and in `often_at`:
    let (last, up) = (n, r.above(n))
    while up != NO_MEMBER {
        let node = r.tree.nodes[up].clone()
        if node.kind == .If && node.kids[1] == last && r.raised_once(node.kids[0], true) { return "" }
        if node.kind == .Block { for k in node.kids {
            if k == last { break }
            let one = r.tree.nodes[k].clone()
            if one.kind == .If && one.kids.len() == 2 && r.leaves(one.kids[1]) && r.raised_once(one.kids[0], false) { return "" }
        } }
        ...the present .Func test...
        last = up
        up = r.above(up)
    }

Add the three forms to the test "what only looks like a trap is left alone", and the lowered flag as a trap that stays.
```

### Two other traps also flag right code: a rank shown on purpose, and the last item of a list removed with nil

`studio/api/traps.blood:94`, mineur

**Ce qui arrive.** (1) `for level in levels { print("level ${level} of ${luau.len(levels)}") }` wants the rank and prints "level 1 of 3", "level 2 of 3", "level 3 of 3". It is flagged "« level » reçoit le rang... Écrire : for (_, level) in levels", and following that prints "level bronze of 3". (2) `let slots = [0, 0, 0]; slots[3] = (); print(luau.len(slots))` empties the last item, so no hole is left and it prints 2. It is flagged "vider une case laisse un trou". Each one makes `studio api check` exit 2.

**Vérifié.** Reproduced in trial game Tr.
- Line 29, `for level in levels { print("level ${level} of ${luau.len(levels)}") }`, prints "level 1 of 3", "level 2 of 3", "level 3 of 3" as wanted. It is flagged "« level » reçoit le rang". Following the advice prints "level bronze of 3".
- Line 31, `slots[3] = ()` on `[0, 0, 0]`, then `luau.len(slots)` prints 2. It is flagged "vider une case laisse un trou". Following the advice (`table.remove(slots, 3)`) also gives 2, so that one only costs a false alarm.

Each one is a fault that makes `api check` exit 2. In `place_for_value`, `looked`/`reads` do not count `#list`. `cut_in_the_middle` accepts any number as the key.

**Correction proposée.**

```
Not compiled. studio/api/traps.blood.

(1) in the loop of `place_for_value`, next to the .Index line:
        // `3 of #list`: the rank is what is shown.
        if node.kind == .Unary && node.text == "#" { let said = r.expr(node.kids[0]); if !said.is_empty() && said == r.expr(list) { reads = true } }

(2) in `one_table`, just before `if !r.cut_in_the_middle(...)`:
            // The last one of the list leaves no hole.
            if r.number(target.kids[1]) is .Some(x) { if x == items.to_f64() { continue } }

The existing case `list[2] = nil` on `{ 1, 2, 3 }` stays flagged.
```

## Pour l'agent `boss`

### Boss: damage from the kit attaques is paid to whoever punched last, and to nobody if no one punched

`kits/boss/code/server/Boss.blood:321`, important

**Ce qui arrive.** Game with the kits boss and attaques (also reached by the weapons of armes that launch an attack).
(1) Ana beats Roi alone with the attack orbe: parts are empty and she earns 0 of the 150.
(2) Leo presses the hit key once (10 life points), then walks away. Ana takes all the rest with orbe. Leo is credited with 100 % and gets the whole gain; Ana gets nothing.
Cause: Attaques.strike calls human.TakeDamage without a `creator` tag, so Boss.author() falls back on the attribute HitBy, which still names the last player who went through Ennemis.hurt. The kit ennemis handles this case with its `thrown` list; the kit boss does not. By reading, the event boss (Evenements.reward, Money: 300) is paid from the same parts, so a modified client only needs one punch per boss.

**Vérifié.** Confirmed, could not refute. Attaques.blood:156 calls human.TakeDamage without an author. Boss.author (Boss.blood:321) only reads a `creator` tag or HitBy, and HitBy is written only by Ennemis.hurt. The `thrown` list that handles this case is private to Ennemis and is not used by the kit boss.
Trial game (kits boss attaques cinematique zones, code of kits/tests/boss), run with `build/studio play GAME`:
- Ana alone with orbe: `fallen Roi, parts 0 %, falls 1`, and she never gets the 150 (50 -> 90, the 40 come from elsewhere in the game).
- Leo punches once and leaves, then Ana throws 38 orbe: `p37: part of Leo: 98.5`, `fallen Roi, parts 100 %`, Ana 110, Leo 260.
An event boss (Evenements.reward) is paid from the same parts, read in the code only.
One correction to the proposed fix: passing `flat` as it is overwrites the HitWay that Ennemis.push has just set. For ombre (Push -14) the body would then fall away instead of toward the attacker, so the sign must be kept.
With the fix below: Ana alone gets parts 100 % and 50 -> 240; in the Leo case Ana has 97.9 %, Leo 0.6 %, and Ana goes to 259. All plays of kits/tests/boss, ennemis, attaques, armes and evenements still pass in my copies with the fix.

**Correction proposée.**

```
kits/attaques/code/server/Attaques.blood line 156, replace
                human.TakeDamage(about.Damage * share)
with
                if kit && model.HasTag("Ennemi") {
                    let Ennemis = require(kit)
                    // With its author, for who is paid; an attack that pulls makes it fall this way.
                    Ennemis.hurt(launch.Player, model, about.Damage * share, if (about.Push || 0) < 0 { -flat } else { flat })
                } else { human.TakeDamage(about.Damage * share) }
```

### Boss: from outside its Arena a boss can be killed without answering, and it pays

`kits/boss/code/server/Boss.blood:408`, important

**Ce qui arrive.** Two ways.
(a) With attaques (ranges up to 130 studs, default Arena 36): punch the boss once, go 55 studs away and wait until it sleeps again, then launch orbe. The step stays `asleep`. It never wakes and never heals, because Ennemis does not heal an enemy that has a `lead`, and calm_down only runs when the boss was awake. It dies and the player earns the full gain.
(b) With only the hit key (Reach 12): draw the boss toward the edge, then stand 1.5 stud outside the Arena. think() returns true for Patience (12 s), so the boss stands still and takes every hit. Stepping back in for a moment resets `state.alone`.

**Vérifié.** Both ways confirmed with the shipped code.
(a) Sniper, 55 studs away, after one punch and the return to sleep: `rest: boss 200 of 200, asleep`, then 155, 110, 65, 20, all `asleep`, then `fallen Roi, parts 100 %`. Ana ends with 220. Nothing guards it: Ennemis.blood:797 heals only when there is no `lead`, and calm_down runs only for a boss that was awake.
(b) Player at 37.5 studs, boss drawn to 28.2, stepping back to 34.5 for 0.2 s every 5 s: `combo: 99 hits in 24 s, boss gone`, the 1000 life points are taken and it is paid. The steps back in do cost some life: it took 3 blows (60 points). The wait of 12 s starts again at each step back in.
With the fix: (a) 200 of 200 after every shot, (b) `8 hits in 90 s, boss 920`. All 13 plays of kits/tests/boss and the 8 of kits/tests/evenements pass.
A player inside the Arena but beyond Sight (30 studs) still wakes the boss by hitting it, before and after the fix.
Apply it together with finding 1. With finding 1 alone, a sleeping event boss (`Stays`) shot from outside would now pay the shooter: I saw parts 100 %. So do not exclude `Stays` from the heal while asleep.
What remains, by reading only: a `Stays` boss that has been woken and then left alone does not heal, by design, so it can still be shot from outside.

**Correction proposée.**

```
kits/boss/code/server/Boss.blood, in think().
Line 408, replace `            if !player { return false }` with
            if !player {
                // Nobody fought it yet: hit from too far, it is whole again.
                if state.human.Health < state.human.MaxHealth { calm_down(state) }
                return false
            }
Line 417, replace `            if now - state.alone < patience { return true }` with
            if now - state.alone < patience {
                // Nobody hits it from the outside while it waits.
                Ennemis.walk(state.model, state.home, math.min(dt * state.pace, 1))
                return true
            }
```

### Boss: life added for passers-by stays after it goes back to sleep, so a lone player faces a boss made for the crowd

`kits/boss/code/server/Boss.blood:370`, mineur

**Ce qui arrive.** Three players come within 36 studs of Roi (1000 life), which grows to 2400. All leave and it goes back to sleep. Two leave the game. Ana comes back alone: the boss still has 2400 of 2400, although PerPlayer adds life only for each player after the first. calm_down resets neither `people` nor MaxHealth. By the formula, eight players passing once leave 5900 life for everyone until someone kills it, which also serves someone who wants to spoil the boss with several accounts.

**Vérifié.** Confirmed with three players, then two leave the game: `three: boss 2400 of 2400`, `asleep: boss 2400 of 2400, phase 1, asleep`, then Ana alone: `alone: boss 2400 of 2400, phase 1, warn`. calm_down (Boss.blood:370) resets neither state.people nor MaxHealth, and grow() never goes down. kit.txt says PerPlayer is life for each player present after the first. The comment `never less` above grow() is about a fight under way, not the next one.
With the fix: 1000 of 1000 asleep and alone, and the 13 plays of kits/tests/boss pass.
The order of the lines matters, by reading only: if Roblox lowers Health when MaxHealth goes down, HealthChanged reaches count(). With the proposed order (MaxHealth changed before state.life) that could count a false hit of 1400 in the parts that were just cleared. Writing state.life first avoids it.

**Correction proposée.**

```
kits/boss/code/server/Boss.blood, in calm_down(), replace
        state.life = state.human.MaxHealth
        state.human.Health = state.life
with
        // The life of the next fight is for who comes then.
        state.life = state.human.MaxHealth / (1 + per_player * (state.people - 1))
        state.people = 1
        state.human.MaxHealth = state.life
        state.human.Health = state.life
```

### A boss of the kit boss beaten with the kit attaques pays nobody, or pays someone else

`kits/boss/code/server/Boss.blood:325`, important

**Ce qui arrive.** Game with boss + attaques. Ana alone beats a Roi (Boss.spawn) with Attaques.launch (lame, fleche). Attaques ends in human.TakeDamage without naming the attacker. Boss.author reads only the tag `creator` or the attribute HitBy, which only Ennemis.hurt writes, so state.parts stays empty and Ennemis.on_gone pays 0 players (Gain 150 lost). Worse: if Leo gave 2 damage through Ennemis.hurt earlier, HitBy stays his, all of Ana's damage is counted as his, and he gets the full gain while Ana gets nothing. By reading only: Evenements.reward pays only the ids of the same `parts`, so an event boss beaten this way pays nobody either. The kit ennemis itself handles this case (it wraps Attaques.launch); a plain King led through Also is still paid.

**Vérifié.** Tried to refute it, could not. Code: Attaques.blood:156 ends in human.TakeDamage and nothing in the kit writes a `creator` tag or HitBy. Boss.author (Boss.blood:321-325) reads only those two; on_gone pays only the ids in state.parts. Ennemis.blood:884-908 wraps Attaques.launch, but only fills its private list `thrown`, which Boss never sees. I ran the trial game on a copy whose Attaques, Boss and Ennemis files are identical to the source (`build/studio play refute-tCpl/a`).
- Attack: `two: 140 of 170 by nil` ... `fallen Roi, paid to 0 players`, `b: Ana has 50` (50 before).
- Mixed (Leo hurts for 2, Ana does the rest with attaques): `fallen Roi, paid to 1 players`, `b: Ana has 50`, `b: Leo has 200`.
By reading: Evenements.reward (Evenements.blood:184-190) goes through the same `parts`, so an event boss pays nobody either. A launch without a Player cannot exist: Attaques.launch does `running[player] = launch`, which fails on nil. So the unchecked case in the finding is safe.

**Correction proposée.**

```
kits/attaques/code/server/Attaques.blood, in strike, just before `human.TakeDamage(about.Damage * share)` (line 156), add this line:
                // Who gave this damage: the kits boss and ressenti read it.
                if model.HasTag("Ennemi") { model.SetAttribute("HitBy", launch.Player.UserId) }

Tried in refute-tCpl/afix. Attack: `paid to 1 players`, `Ana has 200`. Mixed: `paid to 2 players`, Ana 275, Leo 88. By reading, it also makes RessentiMain.blood:133 give the hit feedback to the right player instead of guessing by distance.
```

### The line of the dungeon covers the countdown and the news of the kit evenements

`kits/evenements/code/client/EvenementsScreen.blood:85`, important

**Ce qui arrive.** Game with donjon + evenements, default settings. Ana stands on Donjon_Salon or is inside a dungeon while an event is announced. Donjon.Words is at x 480..800, y 110..150, DisplayOrder 6. Evenements.Now is at x 532..748, y 110..142 and Evenements.News at x 490..790, y 110..160, both DisplayOrder 5. The chip `Double gains in 0:30` is entirely inside the rectangle of the dungeon line and under it, and 40 of the 50 pixels of `Double gains now!` are too. Neither screen lists the other: EvenementsScreen `above` has no Donjon, DonjonScreen.blood:107 has no Evenements.

**Vérifié.** Reproduced in a copy of the game donjon + evenements whose kit code and ui files are identical to the source. With my client script that adds up the time when two visible boxes overlap (1280x720): `Evenements.Now Donjon.Words: 60.5 s`, `Evenements.News Donjon.Words: 4 s` (the whole life of the news), `Evenements.News Donjon.Leave: 4 s`. Positions: Donjon.Words x 480..800 y 110..150 order 6; Evenements.Now x 532..748 y 110..142 order 5; News x 490..790 y 110..160 order 5. Nothing guards it: `above` in EvenementsScreen.blood:85 has no Donjon, and the list in DonjonScreen.blood:107 has only Zones.Open, Tutoriel.Banner and Equipes.Won.
The proposed fix is not complete. It moves the words to y 208, where the big word of the dungeon (Donjon.Big, about y 215..275, DisplayOrder 12 while shown) covers them: `Evenements.News Donjon.Big: 2.5 s` of its 4 s, and `Evenements.Now Donjon.Big: 3.1 s`.

**Correction proposée.**

```
kits/evenements/code/client/EvenementsScreen.blood line 85, with Donjon.Big added:
    let above = ["Tutoriel.Banner", "Donjon.Words", "Donjon.Small", "Donjon.Leave", "Donjon.Big", "Equipes.Won", "Vagues.Words", "Course.Clock", "Vagues.Best", "Course.Best"]

Tried in refute-tCpl/dbig: no overlap at all over the same play. Only 1280x720 was measured, not small phones.
```

### docs/ATTAQUES.md still gives the keys G and T

`docs/ATTAQUES.md:25`, mineur

**Ce qui arrive.** A reader presses G for `lame` (line 25) or T for `fleche` (line 27), as the table says. AttaquesSettings now has RightBracket and LeftBracket, so no attack starts; with the kit arbre, T is the key of its own screen.

**Vérifié.** docs/ATTAQUES.md:25 is `| `lame` | ... | G |` and line 27 is `| `fleche` | ... | T |`. kits/attaques/code/shared/AttaquesSettings.blood:64 has `Key: "RightBracket"` (lame) and :72 has `Key: "LeftBracket"` (fleche). The other ten keys of the table match the settings. `git diff 2e274e9e HEAD --stat -- docs/ATTAQUES.md` is empty, so the wave changed the keys and not the page. kits/arbre/code/shared/ArbreSettings.blood has `Key: "T"`, as the finding says. kits/attaques/README.md, new in this wave, sends the reader to this page.

**Correction proposée.**

```
docs/ATTAQUES.md line 25: replace the end `| G |` by `| ] |`. Line 27: replace the end `| T |` by `| [ |`.
```

## Pour l'agent `creatures-serie`

### Two pictures whose names give the same file: the second weapon overwrites the first without a word

`studio/armes/main.blood:107`, mineur

**Ce qui arrive.** A folder with `Hache Rouge.png` and `hache-rouge.png`. By reading, `hache.png` with `hache.jpg`, or two names with no Latin letter (both become "arme"), do the same. The check "deux armes veulent le même fichier" exists for sheets (line 174), not for pictures. One mesh, one glb and one icon are lost, and serie.json, numeros.txt and ArmesCatalogue hold the same id twice.

**Vérifié.** Reproduced. A folder with `Hache Rouge.png` and `hache-rouge.png`: rc=0, 'images : 2 armes', mesh/ holds only hache-rouge.mesh, and serie.json and numeros.txt list hache-rouge twice. `hache.png` with `hache.jpg`: same result. Only the kit warns later, when the game runs ('two weapons have the Id', by reading ArmesRegles.blood:74). This code is older than the wave.
Two corrections:
1. The proposed place, just before `list.push(move p)`, is wrong. `shades.push` has already run, so shades and list no longer match, and `near = list[i].fichier` can read past the end for a later picture. The check must come first in the .Ok arm.
2. The case of two names with no Latin letter does not overwrite, it crashes: `file[i..i + 1]` on line 84 cuts inside a letter. This also hits an ordinary French name: a folder with only `épée.png` gives 'blood trap: utf8_boundary in armes:armes.from_images at armes/main.blood:84', rc=101. That crash matters more than the finding itself and needs its own one-line fix, given below.
Both fixes are type-checked (`blood check armes` ok), not built or run.

**Correction proposée.**

```
studio/armes/main.blood, first line inside `.Ok((p, m)) => {` in from_images:
                if for q in list { if q.fichier == p.fichier { break true } } else { false } { wrong.push("$name : donne le même fichier qu'une autre image, ${p.fichier} : la renommer"); continue }

And line 84, for the crash on `épée.png`, replace `if file[i..i + 1] == "." { dot = i }` by `if file.byte(i) == 46 { dot = i }`
```

### A `$` in a weapon name is read as code in ArmesCatalogue.blood

`studio/armes/catalogue.blood:121`, mineur

**Ce qui arrive.** `arme Ca$hKing`. The line is written as "ca_hking|Ca$hKing|…" in a Blood text, where `$hKing` inserts a variable. In the built game the name becomes `Ca{hKing}`, where hKing is an undefined name, so players should see "Canil". `check` and `build` say nothing. A name with `${1+1}` is also compiled as an expression. studio/armes did not change in this wave: this fault is older.

**Vérifié.** Reproduced up to the screen. The catalogue made from `arme Ca$hKing` and `arme Epee ${1+1}`, put in a game with the kit armes: `studio check` and `studio build` say ok:true with no issue. In `studio play`, the panel shows 'Title = Ca$hKing (found Cafunction: 0x0000561e15d5f4f0)'. The reviewer guessed "Canil"; in the studio's player it is the text of a function, because hKing is not nil there. What Roblox shows was not checked. After escaping `$` as `$$` in the same file, the play passes with the title Ca$hKing. This code is older than this wave. The fix in the tool is type-checked (`blood check armes` ok), not built.

**Correction proposée.**

```
studio/armes/catalogue.blood line 121, replace `"        ${dit(l)}," for l in lines` by `"        ${dit(l).replace("$", "$$")}," for l in lines`
```

## Pour l'agent `donjon`

### Donjon: a game that calls Donjon.leave in on_end makes the next player lose reward and win

`kits/donjon/code/server/Donjon.blood:464`, important

**Ce qui arrive.** Ana and Bob win an Easy dungeon. The game has `Donjon.on_end({ player, level, won, seconds => Donjon.leave(player) })`, two public functions of the kit. finish() walks over the live list group.members, and task.spawn runs the listener at once. drop(Ana) then removes Ana from the list during the loop, and Bob is skipped: no reward, no win saved, no end screen, no on_end. With four players, every second one loses. The on_room loop (line 490) has the same form.

**Vérifié.** Confirmed. finish() (Donjon.blood:467) walks over the live group.members. task.spawn runs the listener at once, and drop() does table.remove on that same list, so the next player is skipped. The kit already uses table.clone for the same reason at lines 353, 592 and 644.
Trial game with the code of kits/tests/donjon plus `Donjon.on_end({ player, level, won, seconds => Donjon.leave(player) })`, Ana and Bob in Easy:
- Shipped: only `end Ana: Easy won`; Ana 50 -> 270, Bob 50 -> 65 (the 15 is there without the reward of 60).
- With table.clone in both loops: `end Ana: Easy won`, `end Bob: Easy won`, Bob 50 -> 125.
No kit shipped here calls Donjon.leave in on_end, so it needs a game that does, but both functions are in the public list at the top of the file. I ran the on_room loop (line 490) with the clone but did not make it fail on its own; it has the same form.

**Correction proposée.**

```
kits/donjon/code/server/Donjon.blood
Line 467: `        for (_, player) in group.members {` -> `        for (_, player) in table.clone(group.members) {`
Line 490: `        for (_, player) in group.members { for (_, f) in room_listeners { task.spawn(f, player, group.room, rooms) } }` -> `        for (_, player) in table.clone(group.members) { for (_, f) in room_listeners { task.spawn(f, player, group.room, rooms) } }`
```

### The sample map of donjon is laid on the sample plot of tycoon

`kits/donjon/maps/Donjon.scene:7`, mineur

**Ce qui arrive.** build/studio new DIR; add DIR tycoon; add DIR donjon. Donjon_Salon (0 0 72, 24x24) lies inside Parcelle_1 (0 0 70, 44x44) with its top at the same height, and the dungeon's veil (z 84.6) stands over Place, where the plot owner appears (z 84). When Ana touches Caisse1 to empty her till, the dungeon vote opens: she stands in its meeting place. `studio add` reported no problem for the overlap. Both files say their lines are samples to move, and some older sample maps overlap too, hence minor.

**Vérifié.** Reproduced: in a game with tycoon + donjon, `touch Ana Caisse1`, `wait 2`, `expect-seen Ana Players/Ana/PlayerGui/Donjon/Vote Visible false` fails with `(found true)`. Donjon_Salon (0 0 72, 24x24) is inside Parcelle_1 (0 0 70, 44x44), and Donjon_Voile (z 84.6) is over Place (z 84). My overlap check over all kits/*/maps/*.scene finds 16 overlapping pairs for donjon/tycoon. Other samples overlap too (clients/nuit: 20 pairs), and both files say to move their lines, so it stays minor.
The finding misses one part of the cost: 17 lines `go ... 72` in kits/tests/donjon/play/*.play use this place and must move with it.

**Correction proposée.**

```
In kits/donjon/maps/Donjon.scene, replace the block lines (keep each `paint` line; the new second way takes `paint 9426080`):
add Donjon_Chemin -25 -0.15 50 6 1 60
paint 9426080
add Donjon_Chemin_2 -30 -0.15 76 4 1 8
paint 9426080
add Donjon_Salon -44 0 84 24 1 24
paint 6840960
add Donjon_Arche_1 -51 6 96 3 11 3
paint 4603490
add Donjon_Arche_2 -37 6 96 3 11 3
paint 4603490
add Donjon_Arche_3 -44 12.5 96 19 3 4
paint 4603490
add Donjon_Voile -44 5.5 96.6 11 10 0.4
paint 4251788

Then, in kits/donjon/play/Donjon.play and kits/tests/donjon/play/*.play, subtract 44 from X and add 12 to Z on each `go` line:
sed -i -E 's/^go (\w+) 0 4 72$/go \1 -44 4 84/; s/^go (\w+) 4 4 72$/go \1 -40 4 84/; s/^go (\w+) -4 4 72$/go \1 -48 4 84/; s/^go (\w+) 0 4 76$/go \1 -44 4 88/; s/^go (\w+) 4 4 76$/go \1 -40 4 88/'

Tried in copies. In tycoon + donjon, Plot, Tycoon and Donjon pass. All 10 plays of kits/tests/donjon pass before and after. The room then overlaps no other sample; only the flat way crosses the ways of boss and maison, a little lower. Nobody walked the new way in the trial: that it joins the ground to the room is by calculation.
```

## Pour l'agent `mcp-neuf`

### One change to an unrelated block of a map with `arc` or `ahead` rewrites the whole file: comments not at the top are lost and arcs become loose blocks, and the answer does not say so

`studio/ops/edit.blood:335`, important

**Ce qui arrive.** maps/Arena.scene of about 18 lines: a Ground, inner comments (`# the start: do not move`, `# first turn, climbs`, `# then the chicane`, `# a big rock`), `arc 40 90 12 7 11`, `ahead 30 5`, `arc 30 -180 16 10 20`, then a separate `add Rock ...`. Run `studio change Arc --at REV --write set ROCK_ID Color '#FF0000'`. Expected: the Rock's own lines change. Actual: the file grows to 126 lines, the four inner comments and every arc/ahead line are gone, and the answer reports only `total:1`, Rock. The circuit can no longer be tuned by its arc lines. The built place stays the same and `undo` restores the file byte for byte, so the source is hurt, not the game. studio/scene/README.md says arc blocks get written out one by one, but not that this happens for an unrelated object or that comments are lost.

**Vérifié.** Reproduced. Trial game with maps/Arena.scene of 15 lines: Ground, 3 inner comments, `arc 40 90 12 7 11`, `ahead 30 5`, `arc 30 -180 16 10 20`, `# a big rock`, `add Rock`. I ran `studio change Arc --at r281ba1113ac6 --write set oncebqlgx Color '#FF0000'`.
- Answer: finding CHANGED, total 1, Rock only, `where` maps/Arena.scene:123. There is no `notes` field and nothing about the rewrite.
- Afterwards the file had 124 lines, 1 comment left (the one at the top) and 0 arc/ahead lines.
- `studio undo` restored it byte for byte (cmp identical).

Cause: things.blood:88 puts `arc` and `ahead` in the same `plain = false` group as select/delete/undo/redo. Then edit.blood:335 runs `plain_scene` on the whole file for any target. Nothing guards it. The flattening was already there for select/undo scripts, but `arc` and `ahead` are new in this wave and are meant to stay as source.

**Correction proposée.**

```
Not compiled (no build allowed here). Keep the flattening for select/delete/undo/redo, because a later `select 1` + `move` would change the target and `settle` does not check the target. For arc/ahead only, try the block's own lines first.

studio/ops/things.blood:
struct SceneRead { things: Vec<Thing>, parts: Vec<scene.Part>, plain: bool, jumps: bool }
`let plain = true` becomes `let (plain, jumps) = (true, false)`
line 88:
        if verb == "select" || verb == "delete" || verb == "undo" || verb == "redo" { plain = false; jumps = true }
        if verb == "arc" || verb == "ahead" { plain = false }
line 90: `SceneRead { things: [], parts: [], plain, jumps }`

studio/ops/edit.blood, move the block edit of `rewrite` into a function:
priv fn block_changed(page: Page, read: SceneRead, t: u64, wants: Vec<Prop>) -> str fails { Refused } {
    let (first, end) = (page.things[t].line - 1, page.things[t].end - 1)
    let old = page.text.split("\n")[first..end].to_vec()
    let part = read.parts[t].clone()
    for want in wants { setting_of(mut part, want.name, want.value)? }
    let new = if wants.is_empty() { [l.clone() for l in old if silent(l)] } else { part_lines(old, part) }
    replace_lines(page.text, first, end, new)
}
and in `rewrite`:
        if !read.plain {
            // A block with its own lines is changed there, unless a track goes on from it.
            let verb = first_word(page.text.split("\n")[page.things[t].line - 1])
            if !read.jumps && (verb == "add" || verb == "spawn" || verb == "seat") {
                let text = block_changed(page, read, t, wants)?
                let kept = try { settle(mut page, move text, t, t, shift, mut used)?; true } catch { Refused { .. } => false }
                if kept { return }
            }
            ...the three present lines that flatten...
        }
        let text = block_changed(page, read, t, wants)?
        return settle(mut page, move text, t, t, shift, mut used)?

Catch every `Refused`, not only NOT_SAFE: deleting the block that an arc starts from gives BROKEN_FILE (NoSelection). When the file is still flattened, the answer should say so in `notes`.
```

### `studio change copy` of a placed model silently loses its three angles

`studio/ops/edit.blood:420`, important

**Ce qui arrive.** maps/Town.place holds `Hut -20 2 3 12.5 30.25 -7.125`. `studio change JEU --at REV --write copy HUT_ID 5 0 0` writes `Hut -15 2 3`, so the copy stands upright and straight. The `.Place` branch of `copy` reads only the `Turn` prop, while `read_place` gives `Angle` for a 7-word line. Copies of .scene blocks do keep their angle. The answer is CHANGED, with no warning.

**Vérifié.** Reproduced. maps/Forest.place held `Tree -24 0.5 -12 12.5 30.25 -7.125`. `studio change Arc --at REV --write copy obovvaqxc 5 0 0` answered CHANGED with after = {"Name":"Tree","Position":"-19 0.5 -12","Model":"Tree"} and wrote `Tree -19 0.5 -12`, with no warning. In the same file, copying `Tree 24 0.5 -12 1` gave `Tree 29 0.5 -12 1`, so quarter turns are kept and only angles are lost.

edit.blood:420 reads only `Turn`, while things.blood `read_place` gives `Angle`, and no `Turn`, for a 7-word line.

**Correction proposée.**

```
studio/ops/edit.blood line 420:
        let turn = thing.prop("Angle") ?? thing.prop("Turn") ?? ""

A chain of `??` is already used this way in studio/ops/find.blood:318.
```

### The help line of `studio change` does not say that `add FILE Model` takes three angles

`studio/ops/edit.blood:327`, mineur

**Ce qui arrive.** The FORMS text still ends with `add FILE Model NAME X Y Z [TURN]`, while lines 438 and 452 accept and announce `[TURN, or RX RY RZ]`. Someone reading the list of forms does not learn that a model can be placed tilted.

**Vérifié.** Confirmed. `studio change JEU foo bar` prints the list of forms ending in `add FILE Model NAME X Y Z [TURN]` (FORMS, edit.blood:327). Lines 438 and 452 of the same file, and studio/ops/README.md:139, announce `[TURN, or RX RY RZ]`, and the code accepts 10 words. FORMS is also what act.blood and live.blood print. No test or doc contains the old `[TURN]` text.

**Correction proposée.**

```
studio/ops/edit.blood line 327, end the text with:
add FILE Model NAME X Y Z [TURN, or RX RY RZ]"
```

## Pour l'agent `niveau-monde`

### A connection cut of about 4 seconds loses the player's keys: the level restarts, or its end is never counted

`studio/niveau/lettres/monde_serveur.blood:380`, important

**Ce qui arrive.** The screen sends one "keys" message every 15 steps, so 4 a second. After a 4 s network stall, 16 messages arrive in the same instant. `Demandes.allow(player, "CoteKeys", 12)` holds 12 tokens, so messages 13 to 16 are dropped with only CoteRefused counted. Line 140 says that a slow line may send 240 s of steps at once.
(a) Stall in the middle of the level: the next accepted message no longer matches the server, CoteApart goes up, and the honest player is put back at the start of the level, past every flag, with no message.
(b) Stall just before the flag: nothing arrives afterwards to show the gap. The player stays at the flag, no end screen comes, CoteDone stays 0 and CoteLevel stays 1.

**Vérifié.** Reproduced, nothing guards it. I generated the example LaLanterneVolee, cut the solution of level 1 into 86 messages of 15 steps, computed x,y with the generated CoteCorps under lune, and ran `studio play` with `also send` for the burst. Bursts of 8 and 12: CoteRefused 0, CoteApart 0, CoteDone 1. Burst of 16 in the middle: 'CoteRefused = 0 (found 4)', 'CoteApart = 0 (found 1)', 'CoteDone = 1 (found 0)'. Burst of the last 18: 'CoteRefused (found 6)', 'CoteDone = 1 (found 0)', 'CoteLevel = 0 (found 1)', CoteApart 0. CoteEcran has no answer to "apart" except the fresh "enter", so the player gets no message.
The reviewer's fix (bucket 120, text limit 4000) works for the example, whose longest solution is about 580 letters. But a very long level sent as one text, as Monde.play and Triche.play do, could pass 4000 letters and be refused. Splitting the bucket by text length avoids this: an honest screen sends at most 29 steps, so under 150 letters. I put the fix below in the generated game: bursts of 8, 12, 16, the last 18, and all 86 messages at once passed, and so did Monde and Triche. `blood check niveau/lettres` is ok on a copy.

**Correction proposée.**

```
studio/niveau/lettres/monde_serveur.blood line 380, replace
            if Demandes.allow(player, "CoteKeys", 12) { keys(player, a, b, c, d) } else { tally(player, "CoteRefused") }
by
            // Four short texts a second; a line that was cut for half a minute sends them all at once.
            let long = typeof(b) != "string" || luau.len(b) > 200
            if Demandes.allow(player, if long { "CoteLong" } else { "CoteKeys" }, if long { 12 } else { 120 }) { keys(player, a, b, c, d) } else { tally(player, "CoteRefused") }
```

### A power placed off the path: the tool accepts the next level, then the game fails without saying why

`studio/niveau/lettres/juge.blood:64`, important

**Ce qui arrive.** Level 1 has `1` (double jump) on a ledge above the path. Level 2 is `avec double` with a wall that needs it. `acquis()` counts the power as won because the letter is in the level, but the false player finishes level 1 without taking it. No fault is given. The game is written, and its own Monde.play stays blocked at level 2: the server gives no power, so the keys found do not work. The only answer is "CoteDone = 2 (found 1)", with no line of the sheet. A real player who walks straight is blocked in the same way, with nothing telling them to go back for the power.

**Vérifié.** Reproduced. Two levels: `1` on a ledge above a flat path, then a wall five high with `avec double`. The dry run `studio niveau pouvoir.niveau` answers ok:true, rc=0. With a folder: rc=2, 'ok': False, 'joue': False, no 'fautes'; play Monde fails with 'CoteDone = 2 (found 1)' and 'stat Niveaux = 2 (found 1)'; the four other plays pass. The same second level without `avec double` is refused with a line and column, so the proof does rely on a power that nobody took. Cause: Monde.acquis counts letters, not what the way takes. In the game the player can still go back to the map and replay level 1, so nobody is stuck for good.
The fix does not refuse the shipped example: a check added to its Monde.play finds CotePowers = 3 at the end. It is type-checked (`blood check niveau/lettres` ok), not built or run.

**Correction proposée.**

```
studio/niveau/lettres/juge.blood, in Etage.prouver, just before `let taken = Set.new<i64>()`:
    // The levels after count on it: nobody may reach the flag without it.
    if out.faults.is_empty() {
        let end = rejouer(e.debut(garde, acquis, r), out.visite)
        for (letter, power) in [(49i64, DOUBLE), (50, ELAN_POUVOIR)] { for (a, b) in start.trouve(letter) { if end.pouvoirs / power % 2 == 0 {
            let (l, c) = e.dit(a, b)
            out.faults.push(faute(l, c, "Ligne $l, colonne $c : on arrive au drapeau sans prendre ce pouvoir, et la suite compte dessus. Le poser sur le chemin.", "|.....1...D..|"))
        } } }
    }
```

### A short first level makes a good game answer "ok": false, even with the line the tool gives as an example

`studio/niveau/lettres/monde_ecrire.blood:176`, important

**Ce qui arrive.** A world whose first level is the tool's own example row, `|..J..o..D..|` (12 squares), or any first level of 5 s or less. The generated Triche.play sends all the keys, waits a fixed 5 s, and expects CoteDone 0. The level is honestly finished by then, so the play fails and the command returns 2. The level advice only says "court". Under one second (`|J.D|`) it is worse: the play has `wait 0`, which the studio refuses, so the game does not build.

**Vérifié.** Reproduced. `|..J..o..D..|` (1 s): rc=2, 'joue': False, only Triche fails: 'CoteDone = 0 (found 1)'. A level 28 wide (4 s): same. `|J.D|`: 'play/Triche.play line 19: wait between 0 and 600 seconds', the game is not built. A level 38 wide (6 s): rc=0. The dry run answers ok:true for the example row.
The proposed fix would drop the check for levels of 6 to 8 s, which hold it today. Making the wait follow the length of the level keeps the check down to 3 s and leaves levels of 7 s or more with the same bytes. I edited Triche.play that way in the three failing games: mini, 12 wide and 28 wide all build, and their five plays pass. Type-checked, not built into the tool.

**Correction proposée.**

```
studio/niveau/lettres/monde_ecrire.blood, line 176. Before the push that starts with "# All the keys in one message", add:
    // A level of three seconds is over before anyone can look.
    let early = std.num.clamp(first.temps / 60 - 2, 0, 5)
Then in that text replace
wait 5\nexpect-seen server Players/Ana @CoteDone 0\nwait ${first.temps / 60}\n
by
${if early > 0 { "wait $early\nexpect-seen server Players/Ana @CoteDone 0\n" } else { "" }}wait ${std.num.max(first.temps / 60, 2)}\n
```

## Pour l'agent `objets-serie`

### The numbers written by hand in numeros.txt are erased when the sheet makes fewer things once

`studio/objets/main.blood:59`, important

**Ce qui arrive.** Run a sheet with `nombre 4` and --maille, upload, and write the four Roblox numbers in DOSSIER/numeros.txt as the help asks. Try the sheet with `nombre 1`, then go back to `nombre 4`. numeros.txt is rewritten with only the names of the current run, so the other three numbers are gone for good, and objets.rbxm is made without them. By reading, studio/armes/main.blood:58 with roblox.blood:33 does the same.

**Vérifié.** Reproduced in both tools. objets: `studio objets num.objets num --maille --sans-vue` with nombre 4, numbers 111, 222, 333 and 444 written, then nombre 1, then nombre 4 again. Final file: 'CoffrePirate1 111', but LampeBraseroPirate1, TonneauPirate1 and LampeLanternePirate1 have no number, and objets.rbxm changed hash. armes: a series epee+arc rangs 2 with epee-feu-1 77, arc-feu-1 55, arc-feu-2 66, then a smaller series, then the first again: only 'epee-feu-1 77' is left. The comment 'what it knows already stays' in studio/armes/roblox.blood is therefore false. The armes side is older than this wave.
The fix is type-checked (`blood check objets` and `blood check armes` ok on a copy) but not built or run. Note that `names.contains` does not exist on a [str] slice in objets, hence the loop.

**Correction proposée.**

```
studio/objets/sortie.blood, Numeros.texte, after the `for name in names { … }` line:
    // What this sheet does not make this time keeps its number.
    let others = Vec.new<str>()
    for name in n.par_nom.keys_view() { if for x in names { if x == name { break false } } else { true } { others.push(name.clone()) } }
    others.sort()
    for name in others { out.push("$name ${n.par_nom.lookup(name) ?? ""}\n") }

studio/armes/roblox.blood, Numeros.texte, replace the two lines that push names by:
    let names = Vec.new<str>()
    for i in 0u64..pages { for name in ["couleur", "dur", "metal", "feu"] { names.push("$name-${i + 1}") } }
    for (p, _, _) in list { names.push(p.fichier.clone()) }
    for name in names { out.push(n.ligne(name)) }
    // What this sheet does not make this time keeps its number.
    let others = [name.clone() for name in n.par_nom.keys_view() if !names.contains(name)]
    others.sort()
    for name in others { out.push(n.ligne(name)) }
```

### A named object and a generated one can take the same file: the first is silently overwritten

`studio/objets/serie.blood:148`, important

**Ce qui arrive.** Sheet: `objet Chene Village 1 / theme village / famille caisse`, then `lot Cote / themes village / familles arbre / nombre 6`. The object becomes CheneVillage1. The lot starts its own count at 1 without looking at the names already taken, and makes another CheneVillage1. The chest is replaced by a tree in models/ and loin/, objets.json lists the name twice, and the answer says 7 objects with exit code 0. This is likely in practice, because someone who wants to rework a generated object copies its name.

**Vérifié.** Reproduced. Sheet `objet Chene Village 1 / theme village / famille caisse`, then `lot Cote / themes village / familles arbre / nombre 6`. Result: rc=0 and '7 objets, 130 blocs', but models/ holds 6 files, and objets.json has '"nom":"CheneVillage1",…"famille":"caisse"' and the same name again with '"famille":"arbre"'. Serie.un checks names, but it runs before the lots (main.blood: uns first, then lots), and Serie.ajoute only reads its own counter s.noms. No later check catches it.
A small helper is clearer than the one-line loop proposed. The fix is type-checked (`blood check objets` ok), not built or run. Sheets without a collision keep the same bytes.

**Correction proposée.**

```
studio/objets/serie.blood. Before `priv fn Serie.ajoute` (above its comment), add:
priv fn Serie.pris(s: Serie, nom: str) -> bool { for o in s.objets { if o.nom == nom || o.nom.starts_with("${nom}_") { return true } }; false }

In Serie.ajoute, just after `let n = (s.noms.lookup(name) ?? 0) + 1`:
        // An object of the sheet may already have this name.
        while s.pris("$name$n") { n += 1 }
```

### An object name that starts with « or with a letter outside the French list crashes the program

`studio/objets/serie.blood:59`, mineur

**Ce qui arrive.** `objet « Auberge »`, `objet Ñandú` or `objet 城` with `famille caisse`. `grand(w)` cuts the word at byte 1, in the middle of a letter that takes several bytes. The program stops with a backtrace instead of the prepared refusal "ne donne pas un nom de fichier : employer des lettres".

**Vérifié.** Reproduced: `objet « Auberge »`, `objet Ñandú` and `objet 城` (famille caisse) each end with rc=101 and a backtrace. `objet Éclair` works (rc=0), because simple() knows É. In Serie.un, grand(w) slices w[0..1], which is the middle of a multi-byte letter, before the filter and the prepared refusal two lines lower. With the fix, « Auberge » should give Auberge, Ñandú should give Andu, and 城 should reach the refusal. Type-checked (`blood check objets` ok), not built or run.

**Correction proposée.**

```
studio/objets/serie.blood line 187, replace `base.push(grand(if plain { w } else { simple(w) }))` by
let clean = ""; for c in (if plain { w.clone() } else { simple(w) }).chars() { if c < 128 { clean.push_char(c) } }; base.push(grand(clean))
```
