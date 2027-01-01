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

Written only when a screen says them, and not drawn by the preview: `SelectionGroup`, `SelectionBehaviorUp`/`Down`/`Left`/`Right` (`Escape`, `Stop`), `Interactable`, `SizeConstraint`, `TextStroke…`, `LineHeight`, `MaxVisibleGraphemes`, `PlaceholderText`, `ClearTextOnFocus`, `HoverImage`, `PressedImage`, `CanvasPosition`, `ScrollingEnabled`, `ElasticBehavior`, `ScreenInsets`, the sizes and lights of `SurfaceGui` and `BillboardGui`, `StartCorner`, and the rest of the list in `extras.blood`. What points to another object (`NextSelectionUp`, `Adornee`) is not written here.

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
| `repeat i 0 5 { … [i * 10 + 2] … }` | the same elements several times |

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

The MCP server advertises `ui_devices`, `ui_check`, `ui_preview` and `ui_export` when the native BloodStudio binary is available. These tools never publish a place.
