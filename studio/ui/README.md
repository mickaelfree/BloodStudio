# Roblox UI designer

BloodStudio can author Roblox interfaces from a declarative Blood document, preview them at phone, tablet, PC and console sizes, and export RBXLX, RBXM, RBXMX and a Rojo project.

## Document format

```
ui JumpHud {
  theme roblox
  device phone
  ScreenGui JumpLab {
    Frame Panel {
      AnchorPoint 0.5 0
      Position 0.5 0 0.04 0
      Size 0.88 0 0 168
      TextLabel Banner { Size 1 0 0 44  Text "JUMP LAB" }
    }
  }
}
```

`Size` and `Position` take Roblox `UDim2` values: `scaleX offsetX scaleY offsetY`. Roots must be `ScreenGui`, `SurfaceGui` or `BillboardGui`. Supported children are `Frame`, `TextLabel`, `TextButton`, `ImageLabel`, `ImageButton`, `ScrollingFrame`, `CanvasGroup`, `TextBox`, `UIListLayout`, `UIGridLayout`, `UIPadding`, `UICorner`, `UIStroke`, `UIGradient`, `UIScale`, `UIFlexItem`, `UITextSizeConstraint`, `UISizeConstraint` and `UIAspectRatioConstraint`.

`Rotation`, `ZIndex`, `RichText`, `TextScaled`, `ScaleType Slice` with `SliceCenter left top right bottom`, and gradients of several colours and transparencies are kept the same in the preview, RBXLX and RBXM.

Written only when a screen says them, and not drawn by the preview: `SelectionGroup`, `SelectionBehaviorUp`/`Down`/`Left`/`Right` (`Escape`, `Stop`), `Interactable`, `SizeConstraint`, `TextStroke…`, `LineHeight`, `MaxVisibleGraphemes`, `PlaceholderText`, `ClearTextOnFocus`, `HoverImage`, `PressedImage`, `CanvasPosition`, `ScrollingEnabled`, `ElasticBehavior`, `ScreenInsets`, the sizes and lights of `SurfaceGui` and `BillboardGui`, `StartCorner`, and the rest of the list in `extras.blood`. What points to an object outside the screen (`Adornee`) is not written here.

`NextSelectionUp "Hud/Panel/Close"` (and `Down`, `Left`, `Right`) names another element of the file by its path; the second of two brothers with one name is `Close~2`. A path that leads nowhere is refused, with its line.

### Life without code

| Written | Meaning |
| --- | --- |
| `Opens pop 0.25` | how it comes each time it becomes visible: `pop`, `up`, `down`, `left`, `right`, or `fade` for a `CanvasGroup`; then its seconds |
| `Press sink 0.1` | a button that answers the finger: `sink` or `grow` |
| `Does show "Hud/Panel"` | what a button does: `show`, `hide`, `toggle` an element (`@Other/Panel` in another file), `open "Shop"` as the menu does (`OpenPanel`), `fire "RemoteName word 3"` to the server |

They become attributes, read by one script, `code/client/EcransVivants.blood`, which the command below adds to the game with the first of them. Without that script they do nothing. If a script of the game drives the `UIScale` or the `Visible` of the same window, the two disturb each other.

### Short ways

| Written | Meaning |
| --- | --- |
| `At x y w h` / `Mid x y w h` | place in pixels, from the corner / from the middle |
| `Box x y w h` | middle and size in percent of the parent |
| `Whole` / `Clear` / `Fill #RRGGBB` | full size / no background / background |
| `Round 50` / `Corner 12` | corner in percent / in pixels |
| `Line #RRGGBB 2` | outline |
| `Shade 90 0 #FFF 1 #000` / `Fade 90 0 0 1 1` | gradient of colours / of transparencies, after its angle |
| `Ink #RRGGBB` / `Write Font 24 "text"` / `Fit 12 24` | text colour / font, size, text / smallest and largest size |
| `repeat i 0 5 { Frame Row$i { … [2 + i * 10] … } }` | the same elements several times; `$i` or `[i + 1]` right after a name gives each its own |
| `[(tall + 8) / 2]` | a computed number: `*` and `/` before `+` and `-`, `( )` first. What is not a number is refused, with its line |
| `ViewportFrame Boat { Ambient #FFFFFF  LightDirection 0 -1 0 }` | the place where a script shows a model; the preview draws only its box |

A piece is drawn once and used many times: `piece Badge Frame (tint #FF0000) { Fill $tint }`, then `Badge New (tint #00FF00) { At 4 4 20 20 }`. `in CHILD { … }` adds to a child of a piece.

Themes: `dark`, `light`, `roblox`, `neon`, `parchment`. Devices: `phone` (390×844), `tablet` (820×1180), `pc` (1920×1080), `console` (1920×1080 with a 48 px safe area).

## Commands

```sh
make studio
build/bloodstudio --ui-check studio/ui/examples/hud.ui
build/bloodstudio --ui-preview studio/ui/examples/hud.ui phone > build/hud-phone.svg
build/bloodstudio --ui-png studio/ui/examples/hud.ui phone > build/hud-phone.png
build/bloodstudio --ui-export studio/ui/examples/hud.ui > build/hud.rbxlx
build/bloodstudio --ui-rbxm studio/ui/examples/hud.ui > build/hud.rbxm
build/bloodstudio --ui-rojo studio/ui/examples/hud.ui build/hud-rojo
```

### Draw a screen of a game

`studio/ui/atelier`, built by `bash tools/build-tools.sh ecrans`. Word of the studio: `studio ecrans`. The window (`studio desk`, Dessiner les écrans), a terminal and an AI ask the same program; each answer is one line of JSON.

```sh
build/bloodstudio-ecrans liste games/Mine
build/bloodstudio-ecrans voir games/Mine Boutique --appareil tele --montre Boutique/Panel --image vue.png
build/bloodstudio-ecrans changer games/Mine Boutique --write --do 'nudge Boutique/Open 0 12' --do 'set Boutique/Open Fill #2FBF71'
build/bloodstudio-ecrans annuler games/Mine Boutique
build/bloodstudio-ecrans actions games/Mine            # what `Does` can name in this game
build/bloodstudio-ecrans deviner ecran.png games/Mine Accueil --write
```

When nothing is seen, it says why: `empty` names what is closed, out of the screen, without size, or a text that a script fills. Asked to show it with `--montre`, it is refused with these words, and so is a path that the screen does not have.


Without arguments it lists every gesture. A gesture changes only its words (`edit.blood`, `source.blood`): comments, margins and formulas stay. A value computed between `[ ]` is not replaced; an element made by a `piece` changes in that place only, through `in`. What is in percent stays in percent, except 0, 0.5 and 1, which hold on to an edge. Several `--do` are done together or not at all. `--vu PATH=MARK`, with the `mark` that `voir` gave, refuses to write over what somebody else did to that element. Undo is kept in `.studio/ecrans/`, apart from `studio undo`, which does not know these gestures.

`voir` judges the screen on the six devices of `studio ux` (`judge.blood`), from the text alone: too small, too close, covered, out of the screen, unreadable, lost for a gamepad. What scripts change is not seen: `studio ux` plays the game.

`deviner` finds boxes, outlines, round corners, gradients, buttons and lines of text in a picture. It does not read letters nor fonts, and says what it guessed. Made for flat screens; a photo behind the screen gives poor results.

The MCP server advertises `ui_devices`, `ui_check`, `ui_preview` and `ui_export` when the native BloodStudio binary is available. These tools never publish a place.
