# Coin Rush

A small Roblox game written in Blood and translated to Luau for Rojo.

1. Build the BloodStudio CLI with `BLOOD_TOOLCHAIN=0.0.29 make studio`.
2. Translate the Blood sources:

```sh
build/bloodstudio --transpile-script examples/CoinRush/blood/Rules.blood \
  > examples/CoinRush/src/ReplicatedStorage/Rules.luau
build/bloodstudio --transpile-script examples/CoinRush/blood/Main.server.blood \
  > examples/CoinRush/src/ServerScriptService/Main.server.luau
```

3. Sync `CoinRush.project.json` with Rojo 7. The generated Luau is what Rojo copies into the place. Keep the Blood files as the source of truth.

The round ends when a player collects five coins. This sample is original and does not publish anything to Roblox.
