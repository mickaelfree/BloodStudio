--!strict
-- Minimal Roblox declarations for offline luau-analyze of BloodStudio output.
-- These describe the core API the transpiler binds. They are not a full dump
-- of the Roblox engine types.

export type RBXScriptConnection = {
    Disconnect: (self: RBXScriptConnection) -> (),
}

export type RBXScriptSignal = {
    Connect: (self: RBXScriptSignal, callback: (...any) -> ()) -> RBXScriptConnection,
    Wait: (self: RBXScriptSignal) -> ...any,
}

export type Vector3 = {
    X: number,
    Y: number,
    Z: number,
}

export type CFrame = {
    Position: Vector3,
}

export type Color3 = {
    R: number,
    G: number,
    B: number,
}

export type Instance = {
    Name: string,
    ClassName: string,
    Parent: Instance?,
    FindFirstChild: (self: Instance, name: string) -> Instance?,
    WaitForChild: (self: Instance, name: string) -> Instance,
    FindFirstChildOfClass: (self: Instance, className: string) -> Instance?,
    GetChildren: (self: Instance) -> { Instance },
    GetDescendants: (self: Instance) -> { Instance },
    Destroy: (self: Instance) -> (),
    Clone: (self: Instance) -> Instance,
    IsA: (self: Instance, className: string) -> boolean,
}

export type BasePart = Instance & {
    Anchored: boolean,
    CanCollide: boolean,
    Position: Vector3,
    Size: Vector3,
    Color: Color3,
    CFrame: CFrame,
    Touched: RBXScriptSignal,
}

export type Part = BasePart

export type Model = Instance & {
    PrimaryPart: BasePart?,
}

export type Humanoid = Instance & {
    JumpHeight: number,
    JumpPower: number,
    WalkSpeed: number,
    Health: number,
    MaxHealth: number,
}

export type Player = Instance & {
    Character: Model?,
    CharacterAdded: RBXScriptSignal,
    UserId: number,
}

export type Players = Instance & {
    PlayerAdded: RBXScriptSignal,
    PlayerRemoving: RBXScriptSignal,
    LocalPlayer: Player?,
    GetPlayers: (self: Players) -> { Player },
    GetPlayerFromCharacter: (self: Players, character: Model) -> Player?,
}

export type Workspace = Instance

export type ReplicatedStorage = Instance

export type RunService = Instance & {
    Heartbeat: RBXScriptSignal,
    Stepped: RBXScriptSignal,
}

export type Tween = {
    Play: (self: Tween) -> (),
    Cancel: (self: Tween) -> (),
}

export type TweenInfo = {}

export type TweenService = Instance & {
    Create: (self: TweenService, instance: Instance, info: TweenInfo, props: { [string]: any }) -> Tween,
}

export type RemoteEvent = Instance & {
    OnServerEvent: RBXScriptSignal,
    OnClientEvent: RBXScriptSignal,
    FireServer: (self: RemoteEvent, ...any) -> (),
    FireClient: (self: RemoteEvent, player: Player, ...any) -> (),
    FireAllClients: (self: RemoteEvent, ...any) -> (),
}

export type DataModel = Instance & {
    GetService: (self: DataModel, name: string) -> Instance,
}

declare game: DataModel
declare workspace: Workspace
declare script: Instance

declare Vector3: {
    new: (x: number?, y: number?, z: number?) -> Vector3,
    zero: Vector3,
    one: Vector3,
}

declare CFrame: {
    new: (...any) -> CFrame,
}

declare Color3: {
    new: (r: number?, g: number?, b: number?) -> Color3,
    fromRGB: (r: number, g: number, b: number) -> Color3,
}

declare Instance: {
    new: (className: string) -> any,
}

declare TweenInfo: {
    new: (...any) -> TweenInfo,
}

declare task: {
    wait: (seconds: number?) -> number,
    spawn: (callback: () -> ()) -> (),
    defer: (callback: () -> ()) -> (),
}
