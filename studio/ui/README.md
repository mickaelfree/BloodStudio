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

`Size` and `Position` take Roblox `UDim2` values: `scaleX offsetX scaleY offsetY`. Roots must be `ScreenGui`, `SurfaceGui` or `BillboardGui`. Supported children are `Frame`, `TextLabel`, `TextButton`, `ImageLabel`, `ImageButton`, `ScrollingFrame`, `UIListLayout`, `UIGridLayout`, `UIPadding`, `UICorner`, `UIStroke`, `UIGradient` and `UIAspectRatioConstraint`.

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
