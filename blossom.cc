-- veil.cc (LumenUI_Ext port) - esp_lumen.lua
-- Part 1/4: services, library load, overlays, window

if getgenv().Library and getgenv().Library.Exit then
    pcall(function() getgenv().Library:Exit() end)
end

local cloneref = cloneref or function(Object) return Object end

--#region Services
local Players = game:GetService("Players")
local UserInputService = game:GetService("UserInputService")
local RunService = game:GetService("RunService")
local Workspace = game:GetService("Workspace")
local HttpService = game:GetService("HttpService")
local TweenService = game:GetService("TweenService")
local Lighting = game:GetService("Lighting")
local ContextActionService = game:GetService("ContextActionService")
local CoreGui = cloneref(game:GetService("CoreGui"))
local GuiService = game:GetService("GuiService")
--#endregion

local gethui = gethui or function() return CoreGui end

--#region Load LumenUI_Ext
local Library = loadstring(game:HttpGet("https://raw.githubusercontent.com/hb282/uekm/refs/heads/main/LumenUI%20library"))()

-- sanity check
do
    local missing = {}
    for _, name in ipairs({ "CreateWatermark", "CreateESPPreview", "AddSubPage", "Notify", "CreateSettingsPage", "RegisterSettingsWidget" }) do
        if type(Library[name]) ~= "function" then
            table.insert(missing, name)
        end
    end
    if #missing > 0 then
        error("[veil.cc] LumenUI_Ext missing functions: " .. table.concat(missing, ", "))
    end
end
--#endregion

--#region Variables
local LocalPlayer = Players.LocalPlayer
while not LocalPlayer do
    Players:GetPropertyChangedSignal("LocalPlayer"):Wait()
    LocalPlayer = Players.LocalPlayer
end
local Camera = Workspace.CurrentCamera
local Mouse = LocalPlayer and cloneref(LocalPlayer:GetMouse()) or nil
local GuiInset = GuiService:GetGuiInset().Y
local BlockedWindowInputs = {
    Enum.KeyCode.W, Enum.KeyCode.A, Enum.KeyCode.S, Enum.KeyCode.D, Enum.KeyCode.Space,
    Enum.KeyCode.LeftShift, Enum.KeyCode.RightShift, Enum.KeyCode.LeftControl, Enum.KeyCode.RightControl,
    Enum.KeyCode.LeftAlt, Enum.KeyCode.RightAlt, Enum.KeyCode.Up, Enum.KeyCode.Down, Enum.KeyCode.Left,
    Enum.KeyCode.Right, Enum.KeyCode.Return, Enum.KeyCode.KeypadEnter, Enum.KeyCode.Slash,
    Enum.KeyCode.Backquote, Enum.KeyCode.Tab, Enum.KeyCode.E, Enum.KeyCode.Q, Enum.KeyCode.R,
    Enum.KeyCode.F, Enum.KeyCode.C, Enum.KeyCode.Z, Enum.KeyCode.X, Enum.KeyCode.One, Enum.KeyCode.Two,
    Enum.KeyCode.Three, Enum.KeyCode.Four, Enum.KeyCode.Five, Enum.KeyCode.Six, Enum.KeyCode.Seven,
    Enum.KeyCode.Eight, Enum.KeyCode.Nine, Enum.KeyCode.Zero,
}
--#endregion

--#region Overlay widgets
local Watermark = Library:CreateWatermark({ Name = "veil.cc" })
Watermark:SetDynamicTextProvider(function(Fps)
    return string.format("veil.cc | %d fps | %s", Fps, os.date("%H:%M:%S"))
end)

local KeybindList = Library:CreateKeybindList({ Name = "Keybinds" })

local ESPPreview = Library:CreateESPPreview({ Name = "Preview" })

local Radar = Library:CreateRadar({ Name = "Radar" })

local Playerlist = Library:CreatePlayerlist({ Name = "Players" })
--#endregion

--#region Window
local Window = Library:CreateWindow({
    Title = "veil.cc",
    Subtitle = "RightShift toggles the menu",
    Theme = "blossom.cc",
    GlassTransparency = 0.25,
    Size = UDim2.fromOffset(600, 410),
    ToggleKey = Enum.KeyCode.RightShift,
})

Library:RegisterSettingsWidget({
    Name = "Watermark",
    Flag = "UIWidgetWatermark",
    Default = true,
    Callback = function(Value) Watermark:SetVisibility(Value) end,
})

Library:RegisterSettingsWidget({
    Name = "Keybinds",
    Flag = "UIWidgetKeybindList",
    Default = true,
    Callback = function(Value) KeybindList:SetVisibility(Value) end,
})

Library:RegisterSettingsWidget({
    Name = "Preview",
    Flag = "UIWidgetESPPreview",
    Default = true,
    Callback = function(Value)
        ESPPreview:SetVisibility(Value)
        if not Library.LoadingConfig and Library.SetFlags["ESPPreviewVisible"] and Library.Flags["ESPPreviewVisible"] ~= Value then
            Library.SetFlags["ESPPreviewVisible"](Value)
        end
    end,
})

Library:RegisterSettingsWidget({
    Name = "Radar",
    Flag = "UIWidgetRadar",
    Default = false,
    Callback = function(Value) Radar:SetVisibility(Value) end,
})

Library:RegisterSettingsWidget({
    Name = "Players",
    Flag = "UIWidgetPlayerList",
    Default = false,
    Callback = function(Value) Playerlist:SetVisibility(Value) end,
})
--#endregion
--#region UI Pages
local CombatPage = Window:AddTab({ Name = "Combat", Icon = "⚔" })
local AimbotSubPage = Library:AddSubPage(CombatPage, { Name = "Aimbot" })
local AimSection = Library:AddSection(AimbotSubPage, { Name = "General", Side = 1 })
local HumanizerSection = Library:AddSection(AimbotSubPage, { Name = "Smoothing & FOV", Side = 2 })

AimSection:AddToggle({
    Name = "Aimbot", Flag = "AimEnabled", Default = false,
}):AddKeybind({
    Flag = "AimKeybind", Mode = "Hold", Default = Enum.UserInputType.MouseButton2,
})

AimSection:AddDropdown({
    Name = "Method", Flag = "AimMethod",
    Options = { "Auto", "Mouse", "Camera" }, Default = "Auto",
})

AimSection:AddDropdown({
    Name = "Hitbox", Flag = "AimBone",
    Options = { "Nearest", "Head", "UpperTorso", "HumanoidRootPart" }, Default = "Nearest",
})

AimSection:AddDropdown({
    Name = "Priority", Flag = "AimPriority",
    Options = { "Crosshair", "Distance", "Health" }, Default = "Crosshair",
})

AimSection:AddToggle({ Name = "Team Check", Flag = "AimTeamCheck", Default = false })
AimSection:AddToggle({ Name = "Visible Check", Flag = "AimVisibleCheck", Default = true })
AimSection:AddToggle({ Name = "Sticky Aim", Flag = "AimSticky", Default = true })

AimSection:AddSlider({
    Name = "Max Distance", Flag = "AimMaxDistance",
    Default = 1000, Min = 50, Max = 3000, Decimals = 1, Suffix = "m",
})

HumanizerSection:AddToggle({ Name = "Humanize", Flag = "AimHumanizer", Default = true })

HumanizerSection:AddDropdown({
    Name = "Curve", Flag = "AimCurve",
    Options = { "Exponential", "Cubic", "Linear" }, Default = "Exponential",
})

HumanizerSection:AddSlider({
    Name = "Smoothness", Flag = "AimSmoothness",
    Default = 14, Min = 1, Max = 30, Decimals = 0.1,
})

HumanizerSection:AddSlider({
    Name = "Jitter", Flag = "AimJitter",
    Default = 0.12, Min = 0, Max = 3, Decimals = 0.01, Suffix = "px",
})

HumanizerSection:AddSlider({
    Name = "Delay", Flag = "AimReactionDelay",
    Default = 35, Min = 0, Max = 250, Decimals = 1, Suffix = "ms",
})

HumanizerSection:AddSlider({
    Name = "Deadzone", Flag = "AimDeadzone",
    Default = 4.0, Min = 0, Max = 12, Decimals = 0.1, Suffix = "px",
})

HumanizerSection:AddToggle({ Name = "Prediction", Flag = "AimPrediction", Default = true })

HumanizerSection:AddSlider({
    Name = "Lead Time", Flag = "AimPredictionScale",
    Default = 0.04, Min = 0, Max = 0.25, Decimals = 0.01, Suffix = "s",
})

HumanizerSection:AddDropdown({
    Name = "FOV Unit", Flag = "AimFOVMode",
    Options = { "Pixels", "Degrees" }, Default = "Pixels",
})

HumanizerSection:AddDropdown({
    Name = "FOV Style", Flag = "AimFOVStyle",
    Options = { "Solid", "Gradient" }, Default = "Solid",
})

HumanizerSection:AddSlider({
    Name = "FOV", Flag = "AimFOV",
    Default = 150, Min = 1, Max = 600, Decimals = 1,
})

local FovToggle = HumanizerSection:AddToggle({
    Name = "Draw FOV", Flag = "AimShowFOV", Default = true,
})
FovToggle:AddColorpicker({ Flag = "AimFOVColor", Default = Color3.fromRGB(255, 255, 255) })

HumanizerSection:AddLabel({ Name = "FOV Color 2" }):AddColorpicker({
    Flag = "AimFOVColor2", Default = Color3.fromRGB(130, 160, 225),
})

HumanizerSection:AddSlider({
    Name = "Fill Alpha", Flag = "AimFOVFillTrans",
    Default = 1, Min = 0, Max = 1, Decimals = 0.01,
})

HumanizerSection:AddSlider({
    Name = "Outline Alpha", Flag = "AimFOVOutlineTrans",
    Default = 0.35, Min = 0, Max = 1, Decimals = 0.01,
})

HumanizerSection:AddSlider({
    Name = "Thickness", Flag = "AimFOVThickness",
    Default = 1, Min = 1, Max = 5, Decimals = 1, Suffix = "px",
})

HumanizerSection:AddSlider({
    Name = "Spin Speed", Flag = "AimFOVSpin",
    Default = 0, Min = 0, Max = 180, Decimals = 1, Suffix = "d/s",
})

-- === Silent Aim subpage ===
local SilentSubPage = Library:AddSubPage(CombatPage, { Name = "Silent Aim" })
local SilentAimSection = Library:AddSection(SilentSubPage, { Name = "General", Side = 1 })
local SilentVisSection = Library:AddSection(SilentSubPage, { Name = "FOV & Prediction", Side = 2 })

SilentAimSection:AddToggle({
    Name = "Silent Aim", Flag = "SilentEnabled", Default = false,
}):AddKeybind({
    Flag = "SilentKeybind", Mode = "Toggle", Default = Enum.KeyCode.F5,
    Callback = function(Value)
        if Library.Flags["SilentEnabled"] ~= Value and Library.SetFlags["SilentEnabled"] then
            Library.SetFlags["SilentEnabled"](Value)
        end
    end,
})

SilentAimSection:AddDropdown({
    Name = "Method", Flag = "SilentMethod",
    Options = { "All", "FastCast", "Raycast", "FindPartOnRay", "Shapecast", "Mouse.Hit", "Camera.Ray", "Bullet Teleport" },
    Default = "All",
})

local scanFastCastRef = nil
SilentAimSection:AddButton({
    Name = "Rescan Weapons",
    Callback = function()
        if scanFastCastRef then
            local count = scanFastCastRef()
            Library:Notify("Hooked " .. tostring(count) .. " casters", 2.5, Library._internal.theme().accent)
        end
    end,
})

SilentAimSection:AddSlider({
    Name = "Hit Chance", Flag = "SilentHitChance",
    Default = 100, Min = 1, Max = 100, Decimals = 1, Suffix = "%",
})

SilentAimSection:AddDropdown({
    Name = "Hitbox", Flag = "SilentBone",
    Options = { "Nearest", "Head", "UpperTorso", "HumanoidRootPart", "Random" }, Default = "Head",
})

SilentAimSection:AddDropdown({
    Name = "Priority", Flag = "SilentPriority",
    Options = { "Crosshair", "Distance", "Health" }, Default = "Crosshair",
})

SilentAimSection:AddToggle({ Name = "Team Check", Flag = "SilentTeamCheck", Default = false })
SilentAimSection:AddToggle({ Name = "Visible Check", Flag = "SilentVisibleCheck", Default = true })

SilentAimSection:AddSlider({
    Name = "Max Distance", Flag = "SilentMaxDistance",
    Default = 1000, Min = 50, Max = 3000, Decimals = 1, Suffix = "m",
})

SilentVisSection:AddToggle({ Name = "Prediction", Flag = "SilentPrediction", Default = true })

SilentVisSection:AddSlider({
    Name = "Lead Time", Flag = "SilentPredictionScale",
    Default = 0.04, Min = 0, Max = 0.25, Decimals = 0.01, Suffix = "s",
})

SilentVisSection:AddDropdown({
    Name = "FOV Unit", Flag = "SilentFOVMode",
    Options = { "Pixels", "Degrees" }, Default = "Pixels",
})

SilentVisSection:AddDropdown({
    Name = "FOV Style", Flag = "SilentFOVStyle",
    Options = { "Solid", "Gradient" }, Default = "Solid",
})

SilentVisSection:AddSlider({
    Name = "FOV", Flag = "SilentFOV",
    Default = 150, Min = 1, Max = 600, Decimals = 1,
})

local SilentFovToggle = SilentVisSection:AddToggle({
    Name = "Draw FOV", Flag = "SilentShowFOV", Default = false,
})
SilentFovToggle:AddColorpicker({ Flag = "SilentFOVColor", Default = Color3.fromRGB(220, 220, 220) })

SilentVisSection:AddLabel({ Name = "FOV Color 2" }):AddColorpicker({
    Flag = "SilentFOVColor2", Default = Color3.fromRGB(130, 160, 225),
})

SilentVisSection:AddSlider({
    Name = "Fill Alpha", Flag = "SilentFOVFillTrans",
    Default = 1, Min = 0, Max = 1, Decimals = 0.01,
})

SilentVisSection:AddSlider({
    Name = "Outline Alpha", Flag = "SilentFOVOutlineTrans",
    Default = 0.25, Min = 0, Max = 1, Decimals = 0.01,
})

SilentVisSection:AddSlider({
    Name = "Thickness", Flag = "SilentFOVThickness",
    Default = 1, Min = 1, Max = 5, Decimals = 1, Suffix = "px",
})

SilentVisSection:AddSlider({
    Name = "Spin Speed", Flag = "SilentFOVSpin",
    Default = 0, Min = 0, Max = 180, Decimals = 1, Suffix = "d/s",
})

local SilentSnapToggle = SilentVisSection:AddToggle({
    Name = "Snapline", Flag = "SilentSnapline", Default = false,
})
SilentSnapToggle:AddColorpicker({ Flag = "SilentSnaplineColor", Default = Color3.fromRGB(255, 255, 255) })

-- === Movement subpage ===
local MovementSubPage = Library:AddSubPage(CombatPage, { Name = "Movement" })
local AirSection = Library:AddSection(MovementSubPage, { Name = "Fly & Noclip", Side = 1 })
local SpeedSection = Library:AddSection(MovementSubPage, { Name = "Speed", Side = 2 })

AirSection:AddToggle({
    Name = "Noclip", Flag = "NoclipEnabled", Default = false,
}):AddKeybind({
    Flag = "NoclipKeybind", Mode = "Toggle", Default = Enum.KeyCode.N,
    Callback = function(Value)
        if Library.SetFlags["NoclipEnabled"] then Library.SetFlags["NoclipEnabled"](Value) end
    end,
})

AirSection:AddDropdown({
    Name = "Noclip Method", Flag = "NoclipMethod",
    Options = { "Stepped", "Stepped + NoTouch", "Phase CFrame" }, Default = "Stepped",
})

AirSection:AddToggle({
    Name = "Fly", Flag = "FlyEnabled", Default = false,
}):AddKeybind({
    Flag = "FlyKeybind", Mode = "Toggle", Default = Enum.KeyCode.F,
    Callback = function(Value)
        if Library.SetFlags["FlyEnabled"] then Library.SetFlags["FlyEnabled"](Value) end
    end,
})

AirSection:AddDropdown({
    Name = "Fly Method", Flag = "FlyMethod",
    Options = { "LinearVelocity", "BodyVelocity", "CFrame", "Velocity", "PlatformStand" }, Default = "LinearVelocity",
})

AirSection:AddSlider({
    Name = "Fly Speed", Flag = "FlySpeed",
    Default = 55, Min = 10, Max = 300, Decimals = 1, Suffix = "st/s",
})

AirSection:AddSlider({
    Name = "Vertical Speed", Flag = "FlyVertSpeed",
    Default = 45, Min = 10, Max = 200, Decimals = 1, Suffix = "st/s",
})

SpeedSection:AddToggle({
    Name = "Speed Hack", Flag = "SpeedEnabled", Default = false,
}):AddKeybind({
    Flag = "SpeedKeybind", Mode = "Toggle", Default = Enum.KeyCode.G,
    Callback = function(Value)
        if Library.SetFlags["SpeedEnabled"] then Library.SetFlags["SpeedEnabled"](Value) end
    end,
})

SpeedSection:AddDropdown({
    Name = "Method", Flag = "SpeedMethod",
    Options = { "Humanoid", "CFrame", "Velocity", "TP Step" }, Default = "Humanoid",
})

SpeedSection:AddSlider({
    Name = "Speed", Flag = "SpeedValue",
    Default = 32, Min = 16, Max = 200, Decimals = 1, Suffix = "st/s",
})

-- === Town loadouts (place 4991214437) ===
if game.PlaceId == 4991214437 or game.GameId == 4991214437 then
    local TOWN_LOADOUTS = {
        ["All-Rounder"] = { Desc = "AK, Remington 870, MAC-10, med, defib, NV, ballistics vest/helmet.", Cmd = "!setspawn ak+com+ergo+green+coyote rem+coyo+heavysup+ergo mac+m145+erg+gre+co+ex med defib nv ballisticsv ballisticsh" },
        ["SWAT"] = { Desc = "AK, Remington 870, med, defib, SWAT armor.", Cmd = "!setspawn ak+com+ergo+green+coyote rem+coyo+heavysup+ergo med defib | !setspawnarmor SWAT" },
        ["Meta"] = { Desc = "AR, HK416, Remington, wrench, med, NV, defib, ballistics vest/helmet.", Cmd = "!setspawn ar+com+ergo+gre+coyote hk+acog+ergo+com+green rem+oil+green+bip+hun wrench med nv defib ballisticsv ballisticsh" },
        ["M4 Suppressed"] = { Desc = "M4 (angled, supp, EO), med, defib, NV, FBI armor.", Cmd = "!setspawn m4+ang+supp+eo med defib nv | !setspawnarmor FBI" },
        ["HK416"] = { Desc = "HK416 (ACOG, ergo, comp, green laser), med, defib, SAS armor.", Cmd = "!setspawn hk+acog+ergo+com+green med defib | !setspawnarmor SAS" },
        ["SCAR"] = { Desc = "SCAR (Coyote, heavy barrel, red laser), med, defib, COM armor.", Cmd = "!setspawn scar+coy+hea+red med defib | !setspawnarmor COM" },
        ["MAC-10"] = { Desc = "MAC-10 (ext mag, M145, ergo, green laser), med, defib, Riot armor.", Cmd = "!setspawn mac+m145+erg+gre+co+ex med defib | !setspawnarmor Riot" },
        ["TMP"] = { Desc = "TMP (ext mag, SRS, blue laser), med, defib, ballistics vest/helmet.", Cmd = "!setspawn tmp+ex+srs+bl+co med defib ballisticsv ballisticsh" },
        ["Remington 870"] = { Desc = "Remington 870 (Coyote, heavy supp, ergo), med, defib, SWAT armor.", Cmd = "!setspawn rem+coyo+heavysup+ergo med defib | !setspawnarmor SWAT" },
        ["CheyTac"] = { Desc = "CheyTac M200 (hunting, bipod, heavy barrel), med, defib, ghillie.", Cmd = "!setspawn cheytac+green+heavy+hunting+bipod med defib | !setspawnarmor ghillie" },
        ["P90"] = { Desc = "P90, Desert Eagle, med, defib, NV, ballistics vest/helmet.", Cmd = "!setspawn p90+coyo+com+ergo+green deserteagle med defib nv ballisticsv ballisticsh" },
        ["ASVAL"] = { Desc = "ASVAL, Glock-18, med, defib, ghillie.", Cmd = "!setspawn asval+coy+ergo+green glock-18 med defib | !setspawnarmor ghillie" },
    }
    local TOWN_LOADOUT_NAMES = { "All-Rounder", "SWAT", "Meta", "M4 Suppressed", "HK416", "SCAR", "MAC-10", "TMP", "Remington 870", "CheyTac", "P90", "ASVAL" }
    local TownSubPage = Library:AddSubPage(CombatPage, { Name = "Loadouts" })
    local TownSelectSection = Library:AddSection(TownSubPage, { Name = "Presets", Side = 1 })
    local TownInfoSection = Library:AddSection(TownSubPage, { Name = "Command", Side = 2 })
    local selectedTownLoadout = TOWN_LOADOUT_NAMES[1]
    local TownDescLabel = TownInfoSection:AddLabel({ Name = TOWN_LOADOUTS[selectedTownLoadout].Desc })
    local TownCmdLabel = TownInfoSection:AddLabel({ Name = TOWN_LOADOUTS[selectedTownLoadout].Cmd })

    TownSelectSection:AddDropdown({
        Name = "Loadout", Flag = "TownLoadout",
        Options = TOWN_LOADOUT_NAMES, Default = selectedTownLoadout,
        Callback = function(Value)
            local data = TOWN_LOADOUTS[Value]
            if data then
                selectedTownLoadout = Value
                TownDescLabel:SetText(data.Desc)
                TownCmdLabel:SetText(data.Cmd)
            end
        end,
    })

    TownSelectSection:AddButton({
        Name = "Copy Command",
        Callback = function()
            local data = TOWN_LOADOUTS[selectedTownLoadout]
            if not data then return end
            local copyFn = setclipboard or toclipboard
            if typeof(copyFn) == "function" then
                copyFn(data.Cmd)
                Library:Notify("Copied " .. selectedTownLoadout, 2.5, Library._internal.theme().accent)
            else
                Library:Notify("Clipboard unsupported", 3, Library._internal.theme().accent)
            end
        end,
    })
end

-- === Visuals page ===
local VisualsPage = Window:AddTab({ Name = "Visuals", Icon = "◈" })
local PlayersSubPage = Library:AddSubPage(VisualsPage, { Name = "Players" })
local ExtrasSubPage = Library:AddSubPage(VisualsPage, { Name = "Chams" })
local ShadersSubPage = Library:AddSubPage(VisualsPage, { Name = "World" })
local CameraSubPage = Library:AddSubPage(VisualsPage, { Name = "Camera" })

local CoreSection = Library:AddSection(PlayersSubPage, { Name = "General", Side = 1 })
local BoxSection = Library:AddSection(PlayersSubPage, { Name = "Boxes", Side = 1 })
local InfoSection = Library:AddSection(PlayersSubPage, { Name = "Info", Side = 2 })
local SkeletonSection = Library:AddSection(PlayersSubPage, { Name = "Skeleton & Tracers", Side = 2 })

local ChamsSection = Library:AddSection(ExtrasSubPage, { Name = "Chams", Side = 1 })
local ArrowsSection = Library:AddSection(ExtrasSubPage, { Name = "Indicators", Side = 2 })

CoreSection:AddToggle({
    Name = "ESP", Flag = "ESPEnabled", Default = true,
}):AddKeybind({
    Flag = "ESPKeybind", Mode = "Toggle", Default = Enum.KeyCode.F4,
    Callback = function(Value)
        if Library.SetFlags["ESPEnabled"] and Library.Flags["ESPEnabled"] ~= Value then
            Library.SetFlags["ESPEnabled"](Value)
        end
    end,
})

CoreSection:AddToggle({ Name = "Team Check", Flag = "ESPTeamCheck", Default = false })
CoreSection:AddToggle({ Name = "Alive Only", Flag = "ESPAliveCheck", Default = true })
CoreSection:AddToggle({ Name = "Visible Check", Flag = "ESPVisibleCheck", Default = true })
CoreSection:AddToggle({ Name = "Death Fade", Flag = "ESPDeathFade", Default = true })
CoreSection:AddToggle({
    Name = "Preview", Flag = "ESPPreviewVisible", Default = true,
    Callback = function(Value)
        ESPPreview:SetVisibility(Value)
        if Library.SetFlags["UIWidgetESPPreview"] and Library.Flags["UIWidgetESPPreview"] ~= Value then
            Library.SetFlags["UIWidgetESPPreview"](Value)
        end
    end,
})
CoreSection:AddSlider({
    Name = "Max Distance", Flag = "ESPMaxDistance",
    Default = 1500, Min = 50, Max = 5000, Decimals = 1, Suffix = "m",
})

local BoxToggle = BoxSection:AddToggle({ Name = "Box", Flag = "ESPBox", Default = true })
BoxToggle:AddColorpicker({ Flag = "ESPBoxColor", Default = Color3.fromRGB(255, 255, 255) })

local BoxOccToggle = BoxSection:AddToggle({ Name = "Hidden Color", Flag = "ESPUseOccludedColor", Default = false })
BoxOccToggle:AddColorpicker({ Flag = "ESPBoxOccludedColor", Default = Color3.fromRGB(215, 75, 75) })

BoxSection:AddDropdown({
    Name = "Style", Flag = "ESPBoxStyle",
    Options = { "Full", "Corners", "3D" }, Default = "Full",
})

local BoxFillToggle = BoxSection:AddToggle({ Name = "Fill", Flag = "ESPBoxFill", Default = false })
BoxFillToggle:AddColorpicker({ Flag = "ESPBoxFillColor", Default = Color3.fromRGB(15, 17, 22), Alpha = 0.85 })

BoxSection:AddToggle({ Name = "Outline", Flag = "ESPBoxOutline", Default = true })
BoxSection:AddSlider({
    Name = "Thickness", Flag = "ESPBoxThickness",
    Default = 1, Min = 1, Max = 4, Decimals = 1, Suffix = "px",
})
BoxSection:AddSlider({
    Name = "Corner Length", Flag = "ESPCornerLength",
    Default = 22, Min = 10, Max = 50, Decimals = 1, Suffix = "%",
})

local NameToggle = InfoSection:AddToggle({ Name = "Name", Flag = "ESPName", Default = true })
NameToggle:AddColorpicker({ Flag = "ESPNameColor", Default = Color3.fromRGB(255, 255, 255) })
InfoSection:AddDropdown({
    Name = "Name Format", Flag = "ESPNameMode",
    Options = { "DisplayName", "Username" }, Default = "DisplayName",
})
InfoSection:AddToggle({ Name = "Distance", Flag = "ESPDistance", Default = true })

local WeaponToggle = InfoSection:AddToggle({ Name = "Weapon", Flag = "ESPWeapon", Default = true })
WeaponToggle:AddColorpicker({ Flag = "ESPWeaponColor", Default = Color3.fromRGB(230, 230, 230) })

InfoSection:AddToggle({ Name = "Flags", Flag = "ESPFlags", Default = false })
InfoSection:AddToggle({ Name = "Health Bar", Flag = "ESPHealthBar", Default = true })
InfoSection:AddDropdown({
    Name = "Bar Side", Flag = "ESPHealthSide",
    Options = { "Left", "Right", "Bottom" }, Default = "Left",
})
InfoSection:AddSlider({
    Name = "Bar Width", Flag = "ESPHealthWidth",
    Default = 2, Min = 1, Max = 5, Decimals = 1, Suffix = "px",
})
InfoSection:AddToggle({ Name = "Health Value", Flag = "ESPHealthText", Default = true })

local ESP_FONT_NAMES = { "Smallest Pixel", "Tahoma", "Gotham Bold" }
local LEGACY_ESP_FONTS = {
    ["Pixel (SmallestPixel7)"] = "Smallest Pixel", ["SmallestPixel7"] = "Smallest Pixel",
    ["Pixel"] = "Smallest Pixel", ["Smallest Pixel"] = "Smallest Pixel",
    ["Tahoma"] = "Tahoma", ["Gotham Bold"] = "Gotham Bold",
}
local function normalizeEspFont(Value)
    if type(Value) == "string" and LEGACY_ESP_FONTS[Value] then return LEGACY_ESP_FONTS[Value] end
    return "Smallest Pixel"
end

Library.Flags["ESPNameFont"] = "Smallest Pixel"
Library.Flags["ESPInfoFont"] = "Smallest Pixel"
Library.Flags["ESPFlagsFont"] = "Smallest Pixel"
Library.Flags["ESPNameSize"] = 10
Library.Flags["ESPInfoSize"] = 9
Library.Flags["ESPFlagsSize"] = 9

do
    for _, fn in ipairs({ "ESPNameFont", "ESPInfoFont", "ESPFlagsFont" }) do
        Library.SetFlags[fn] = function(v) Library.Flags[fn] = normalizeEspFont(v) end
    end
    for _, fn in ipairs({ "ESPNameSize", "ESPInfoSize", "ESPFlagsSize" }) do
        Library.SetFlags[fn] = function(v)
            local n = tonumber(v); if not n or n ~= n then n = 10 end
            Library.Flags[fn] = math.clamp(math.floor(n * 10 + 0.5) / 10, 7, 24)
        end
    end
end

InfoSection:AddDropdown({
    Name = "Font", Flag = "ESPFont",
    Options = ESP_FONT_NAMES, Default = "Smallest Pixel",
    Callback = function(Value)
        local normalized = normalizeEspFont(Value)
        if Library.SetFlags["ESPNameFont"] then Library.SetFlags["ESPNameFont"](normalized) end
        if Library.SetFlags["ESPInfoFont"] then Library.SetFlags["ESPInfoFont"](normalized) end
        if Library.SetFlags["ESPFlagsFont"] then Library.SetFlags["ESPFlagsFont"](normalized) end
    end,
})
do
    local orig = Library.SetFlags["ESPFont"]
    if orig then Library.SetFlags["ESPFont"] = function(v) orig(normalizeEspFont(v)) end end
end

InfoSection:AddSlider({
    Name = "Font Size", Flag = "ESPTextSize",
    Default = 10, Min = 7, Max = 22, Decimals = 1, Suffix = "px",
    Callback = function(Value)
        if Library.SetFlags["ESPNameSize"] then Library.SetFlags["ESPNameSize"](Value) else Library.Flags["ESPNameSize"] = Value end
        if Library.SetFlags["ESPInfoSize"] then Library.SetFlags["ESPInfoSize"](math.max(7, Value - 1)) else Library.Flags["ESPInfoSize"] = math.max(7, Value - 1) end
        if Library.SetFlags["ESPFlagsSize"] then Library.SetFlags["ESPFlagsSize"](math.max(7, Value - 1)) else Library.Flags["ESPFlagsSize"] = math.max(7, Value - 1) end
    end,
})
InfoSection:AddToggle({ Name = "Text Outline", Flag = "ESPTextOutline", Default = true })

local SkeletonToggle = SkeletonSection:AddToggle({ Name = "Skeleton", Flag = "ESPSkeleton", Default = false })
SkeletonToggle:AddColorpicker({ Flag = "ESPSkeletonColor", Default = Color3.fromRGB(255, 255, 255) })

local HeadDotToggle = SkeletonSection:AddToggle({ Name = "Head Dot", Flag = "ESPHeadDot", Default = false })
HeadDotToggle:AddColorpicker({ Flag = "ESPHeadDotColor", Default = Color3.fromRGB(255, 100, 100) })

local TracerToggle = SkeletonSection:AddToggle({ Name = "Tracers", Flag = "ESPTracers", Default = false })
TracerToggle:AddColorpicker({ Flag = "ESPTracerColor", Default = Color3.fromRGB(255, 255, 255) })

SkeletonSection:AddDropdown({
    Name = "Origin", Flag = "ESPTracerOrigin",
    Options = { "Bottom", "Center", "Mouse", "Top" }, Default = "Bottom",
})

local ChamsToggle = ChamsSection:AddToggle({ Name = "Chams", Flag = "ESPChams", Default = false })
ChamsToggle:AddColorpicker({ Flag = "ESPChamsFillColor", Default = Color3.fromRGB(130, 160, 225), Alpha = 0.55 })

local ChamsOutlineToggle = ChamsSection:AddToggle({ Name = "Outline", Flag = "ESPChamsOutline", Default = true })
ChamsOutlineToggle:AddColorpicker({ Flag = "ESPChamsOutlineColor", Default = Color3.fromRGB(255, 255, 255), Alpha = 0 })

ChamsSection:AddDropdown({
    Name = "Depth Mode", Flag = "ESPChamsDepth",
    Options = { "AlwaysOnTop", "Occluded" }, Default = "AlwaysOnTop",
})

local GlowChamsToggle = ChamsSection:AddToggle({ Name = "Glow Chams", Flag = "ESPGlowChams", Default = false })
GlowChamsToggle:AddColorpicker({ Flag = "ESPGlowChamsColor", Default = Color3.fromRGB(130, 160, 225) })

local ArrowToggle = ArrowsSection:AddToggle({ Name = "Offscreen Arrows", Flag = "ESPArrows", Default = false })
ArrowToggle:AddColorpicker({ Flag = "ESPArrowColor", Default = Color3.fromRGB(255, 255, 255) })
ArrowsSection:AddSlider({ Name = "Radius", Flag = "ESPArrowRadius", Default = 220, Min = 80, Max = 500, Decimals = 1, Suffix = "px" })
ArrowsSection:AddSlider({ Name = "Size", Flag = "ESPArrowSize", Default = 11, Min = 8, Max = 28, Decimals = 1, Suffix = "px" })
ArrowsSection:AddSlider({ Name = "Max Distance", Flag = "ESPArrowMaxDist", Default = 0, Min = 0, Max = 5000, Decimals = 50, Suffix = "m" })
ArrowsSection:AddToggle({ Name = "Show Name", Flag = "ESPArrowName", Default = false })
ArrowsSection:AddToggle({ Name = "Show Distance", Flag = "ESPArrowDist", Default = true })
ArrowsSection:AddToggle({ Name = "Show Health", Flag = "ESPArrowHealth", Default = false })

local LookToggle = ArrowsSection:AddToggle({ Name = "View Line", Flag = "ESPLookLine", Default = false })
LookToggle:AddColorpicker({ Flag = "ESPLookColor", Default = Color3.fromRGB(255, 210, 90) })

-- === World / Shaders subpage ===
local ShaderSection = Library:AddSection(ShadersSubPage, { Name = "Shaders", Side = 1 })
local WorldSection = Library:AddSection(ShadersSubPage, { Name = "Lighting", Side = 2 })
local ReticleSection = Library:AddSection(ShadersSubPage, { Name = "Reticle", Side = 2 })

local SHADER_PRESETS = {
    ["Custom"] = nil,
    ["Bloom"] = { mode = 1, bloomStrength = 0.85, bloomThresh = 0.58, bloomRadius = 3.2, caStrength = 2.2, vignetteStr = 0.42, saturation = 1.25, contrast = 1.12, brightness = 1.04, sharpen = 0.35, scanlines = 0.0, grain = 0.03, pixelate = 0, tintEnable = true, tintAmount = 0.18, tintColor = Color3.fromRGB(145, 200, 255), vignetteColor = Color3.fromRGB(18, 28, 60) },
    ["Warm"] = { mode = 1, bloomStrength = 0.65, bloomThresh = 0.62, bloomRadius = 2.8, caStrength = 1.0, vignetteStr = 0.45, saturation = 1.15, contrast = 1.15, brightness = 1.02, sharpen = 0.25, scanlines = 0.0, grain = 0.05, pixelate = 0, tintEnable = true, tintAmount = 0.22, tintColor = Color3.fromRGB(255, 212, 160), vignetteColor = Color3.fromRGB(45, 24, 12) },
    ["CRT"] = { mode = 2, bloomStrength = 0.70, bloomThresh = 0.55, bloomRadius = 2.6, caStrength = 3.0, vignetteStr = 0.55, saturation = 1.20, contrast = 1.18, brightness = 1.08, sharpen = 0.2, scanlines = 0.75, grain = 0.04, pixelate = 0, tintEnable = false, tintAmount = 0.0, tintColor = Color3.fromRGB(255, 255, 255), vignetteColor = Color3.fromRGB(0, 0, 0) },
    ["VHS"] = { mode = 3, bloomStrength = 0.50, bloomThresh = 0.60, bloomRadius = 2.4, caStrength = 5.5, vignetteStr = 0.50, saturation = 0.90, contrast = 1.10, brightness = 1.00, sharpen = 0.0, scanlines = 0.55, grain = 0.16, pixelate = 2, tintEnable = true, tintAmount = 0.12, tintColor = Color3.fromRGB(220, 200, 255), vignetteColor = Color3.fromRGB(12, 8, 22) },
    ["NVG"] = { mode = 4, bloomStrength = 0.75, bloomThresh = 0.45, bloomRadius = 3.0, caStrength = 0.5, vignetteStr = 0.70, saturation = 1.0, contrast = 1.22, brightness = 1.35, sharpen = 0.45, scanlines = 0.35, grain = 0.14, pixelate = 0, tintEnable = true, tintAmount = 0.75, tintColor = Color3.fromRGB(110, 255, 130), vignetteColor = Color3.fromRGB(0, 15, 4) },
    ["Thermal"] = { mode = 5, bloomStrength = 0.60, bloomThresh = 0.55, bloomRadius = 2.5, caStrength = 0.8, vignetteStr = 0.45, saturation = 1.25, contrast = 1.20, brightness = 1.05, sharpen = 0.40, scanlines = 0.25, grain = 0.04, pixelate = 0, tintEnable = false, tintAmount = 0.0, tintColor = Color3.fromRGB(255, 255, 255), vignetteColor = Color3.fromRGB(0, 0, 18) },
    ["Noir"] = { mode = 6, bloomStrength = 0.35, bloomThresh = 0.70, bloomRadius = 2.2, caStrength = 0.0, vignetteStr = 0.65, saturation = 0.0, contrast = 1.35, brightness = 1.02, sharpen = 0.50, scanlines = 0.0, grain = 0.12, pixelate = 0, tintEnable = false, tintAmount = 0.0, tintColor = Color3.fromRGB(255, 255, 255), vignetteColor = Color3.fromRGB(0, 0, 0) },
    ["Cold"] = { mode = 8, bloomStrength = 0.75, bloomThresh = 0.55, bloomRadius = 3.5, caStrength = 1.8, vignetteStr = 0.40, saturation = 0.92, contrast = 1.08, brightness = 1.06, sharpen = 0.55, scanlines = 0.0, grain = 0.02, pixelate = 0, tintEnable = true, tintAmount = 0.30, tintColor = Color3.fromRGB(165, 225, 255), vignetteColor = Color3.fromRGB(140, 210, 255) },
}
local LEGACY_SHADER_PRESETS = {
    ["Cyber Bloom"] = "Bloom", ["Golden Cinema"] = "Warm", ["CRT Arcade"] = "CRT",
    ["VHS Retro"] = "VHS", ["Night Vision"] = "NVG", ["Thermal Predator"] = "Thermal", ["Cryo Frost"] = "Cold",
}
local SHADER_PRESET_NAMES = { "Bloom", "Warm", "CRT", "VHS", "NVG", "Thermal", "Noir", "Cold", "Custom" }

local function applyShaderPreset(name)
    local resolved = SHADER_PRESETS[name] and name or LEGACY_SHADER_PRESETS[name]
    local p = resolved and SHADER_PRESETS[resolved] or nil
    if not p then return end
    local function setFlag(flag, val)
        if Library.SetFlags[flag] then Library.SetFlags[flag](val) else Library.Flags[flag] = val end
    end
    setFlag("ShaderBloom", p.bloomStrength)
    setFlag("ShaderBloomThresh", p.bloomThresh)
    setFlag("ShaderBloomRadius", p.bloomRadius)
    setFlag("ShaderCA", p.caStrength)
    setFlag("ShaderVignette", p.vignetteStr)
    setFlag("ShaderSaturation", p.saturation)
    setFlag("ShaderContrast", p.contrast)
    setFlag("ShaderBrightness", p.brightness)
    setFlag("ShaderSharpen", p.sharpen)
    setFlag("ShaderScanlines", p.scanlines)
    setFlag("ShaderGrain", p.grain)
    setFlag("ShaderPixelate", p.pixelate)
    setFlag("ShaderTintEnable", p.tintEnable)
    setFlag("ShaderTintAmount", p.tintAmount)
    if Library.SetFlags["ShaderTintColor"] then Library.SetFlags["ShaderTintColor"](p.tintColor, 0) end
    if Library.SetFlags["ShaderVignetteColor"] then Library.SetFlags["ShaderVignetteColor"](p.vignetteColor, 0) end
end

local shaderPresetReady = false
ShaderSection:AddToggle({
    Name = "Scene Shader", Flag = "ShaderEnabled", Default = false,
}):AddKeybind({
    Flag = "ShaderKeybind", Mode = "Toggle", Default = Enum.KeyCode.F6,
    Callback = function(Value)
        if Library.SetFlags["ShaderEnabled"] then Library.SetFlags["ShaderEnabled"](Value) end
    end,
})

ShaderSection:AddDropdown({
    Name = "Preset", Flag = "ShaderPreset",
    Options = SHADER_PRESET_NAMES, Default = "Bloom",
    Callback = function(Value)
        applyShaderPreset(Value)
        if shaderPresetReady and not Library.LoadingConfig and Value ~= "Custom" and not Library.Flags["ShaderEnabled"] then
            if Library.SetFlags["ShaderEnabled"] then Library.SetFlags["ShaderEnabled"](true) else Library.Flags["ShaderEnabled"] = true end
        end
    end,
})
shaderPresetReady = true

do
    local orig = Library.SetFlags["ShaderPreset"]
    if orig then
        Library.SetFlags["ShaderPreset"] = function(Value)
            local resolved = SHADER_PRESETS[Value] and Value or LEGACY_SHADER_PRESETS[Value] or (Value == "Custom" and "Custom" or "Bloom")
            orig(resolved)
        end
    end
end

ShaderSection:AddSlider({ Name = "Bloom", Flag = "ShaderBloom", Default = 0.85, Min = 0, Max = 2, Decimals = 0.05 })
ShaderSection:AddSlider({ Name = "Bloom Threshold", Flag = "ShaderBloomThresh", Default = 0.58, Min = 0.2, Max = 0.95, Decimals = 0.05 })
ShaderSection:AddSlider({ Name = "Bloom Radius", Flag = "ShaderBloomRadius", Default = 3.2, Min = 1, Max = 6, Decimals = 0.1, Suffix = "px" })
ShaderSection:AddSlider({ Name = "Chroma Shift", Flag = "ShaderCA", Default = 2.2, Min = 0, Max = 12, Decimals = 0.1, Suffix = "px" })
ShaderSection:AddSlider({ Name = "Sharpen", Flag = "ShaderSharpen", Default = 0.35, Min = 0, Max = 1.5, Decimals = 0.05 })
ShaderSection:AddSlider({ Name = "Saturation", Flag = "ShaderSaturation", Default = 1.25, Min = 0, Max = 2, Decimals = 0.05 })
ShaderSection:AddSlider({ Name = "Contrast", Flag = "ShaderContrast", Default = 1.12, Min = 0.5, Max = 2, Decimals = 0.05 })
ShaderSection:AddSlider({ Name = "Brightness", Flag = "ShaderBrightness", Default = 1.04, Min = 0.5, Max = 2, Decimals = 0.05 })

local ShaderTintToggle = ShaderSection:AddToggle({ Name = "Tint", Flag = "ShaderTintEnable", Default = true })
ShaderTintToggle:AddColorpicker({ Flag = "ShaderTintColor", Default = Color3.fromRGB(145, 200, 255) })
ShaderSection:AddSlider({ Name = "Tint Strength", Flag = "ShaderTintAmount", Default = 0.18, Min = 0, Max = 1, Decimals = 0.05 })
ShaderSection:AddSlider({ Name = "Vignette", Flag = "ShaderVignette", Default = 0.42, Min = 0, Max = 1, Decimals = 0.05 })
ShaderSection:AddLabel({ Name = "Vignette Color" }):AddColorpicker({ Flag = "ShaderVignetteColor", Default = Color3.fromRGB(18, 28, 60) })
ShaderSection:AddSlider({ Name = "Scanlines", Flag = "ShaderScanlines", Default = 0, Min = 0, Max = 1, Decimals = 0.05 })
ShaderSection:AddSlider({ Name = "Grain", Flag = "ShaderGrain", Default = 0.03, Min = 0, Max = 0.4, Decimals = 0.01 })
ShaderSection:AddSlider({ Name = "Pixelate", Flag = "ShaderPixelate", Default = 0, Min = 0, Max = 16, Decimals = 1, Suffix = "px" })

local WORLD_THEMES = {
    ["Custom"] = nil,
    ["Night"] = { time = 23.5, brightness = 1.4, ambient = Color3.fromRGB(28, 34, 64), outdoor = Color3.fromRGB(52, 68, 120), noFog = true, bloom = true, bloomInt = 1.1 },
    ["Sunset"] = { time = 17.8, brightness = 2.2, ambient = Color3.fromRGB(80, 52, 42), outdoor = Color3.fromRGB(175, 118, 86), noFog = false, bloom = true, bloomInt = 0.85 },
    ["Red"] = { time = 0.5, brightness = 1.2, ambient = Color3.fromRGB(70, 18, 22), outdoor = Color3.fromRGB(130, 32, 38), noFog = true, bloom = true, bloomInt = 1.2 },
    ["Overcast"] = { time = 10.5, brightness = 2.0, ambient = Color3.fromRGB(95, 125, 148), outdoor = Color3.fromRGB(170, 210, 235), noFog = false, bloom = true, bloomInt = 0.6 },
    ["Fullbright"] = { time = 14.0, brightness = 3.2, ambient = Color3.fromRGB(215, 215, 215), outdoor = Color3.fromRGB(235, 235, 235), noFog = true, bloom = false, bloomInt = 0.0 },
}
local LEGACY_WORLD_THEMES = { ["Midnight Neon"] = "Night", ["Golden Sunset"] = "Sunset", ["Blood Moon"] = "Red", ["Arctic Mist"] = "Overcast" }

local worldPresetReady = false
WorldSection:AddToggle({ Name = "World Modulation", Flag = "WorldEnabled", Default = false })
WorldSection:AddDropdown({
    Name = "Preset", Flag = "WorldTheme",
    Options = { "Night", "Sunset", "Red", "Overcast", "Fullbright", "Custom" }, Default = "Night",
    Callback = function(Value)
        local key = WORLD_THEMES[Value] and Value or LEGACY_WORLD_THEMES[Value]
        local t = key and WORLD_THEMES[key] or nil
        if not t then return end
        local function setFlag(flag, val)
            if Library.SetFlags[flag] then Library.SetFlags[flag](val) else Library.Flags[flag] = val end
        end
        setFlag("WorldClockTime", t.time)
        setFlag("WorldBrightness", t.brightness)
        setFlag("WorldNoFog", t.noFog)
        setFlag("WorldBloom", t.bloom)
        setFlag("WorldBloomIntensity", t.bloomInt)
        if Library.SetFlags["WorldAmbient"] then Library.SetFlags["WorldAmbient"](t.ambient, 0) end
        if Library.SetFlags["WorldOutdoorAmbient"] then Library.SetFlags["WorldOutdoorAmbient"](t.outdoor, 0) end
        if worldPresetReady and not Library.LoadingConfig and Value ~= "Custom" and not Library.Flags["WorldEnabled"] then
            if Library.SetFlags["WorldEnabled"] then Library.SetFlags["WorldEnabled"](true) else Library.Flags["WorldEnabled"] = true end
        end
    end,
})
worldPresetReady = true

do
    local orig = Library.SetFlags["WorldTheme"]
    if orig then
        Library.SetFlags["WorldTheme"] = function(Value)
            local resolved = WORLD_THEMES[Value] and Value or LEGACY_WORLD_THEMES[Value] or (Value == "Custom" and "Custom" or "Night")
            orig(resolved)
        end
    end
end

WorldSection:AddSlider({ Name = "Time", Flag = "WorldClockTime", Default = 23.5, Min = 0, Max = 24, Decimals = 0.25, Suffix = "h" })
WorldSection:AddSlider({ Name = "Brightness", Flag = "WorldBrightness", Default = 1.4, Min = 0, Max = 5, Decimals = 0.1 })
WorldSection:AddLabel({ Name = "Ambient" }):AddColorpicker({ Flag = "WorldAmbient", Default = Color3.fromRGB(28, 34, 64) })
WorldSection:AddLabel({ Name = "Outdoor Ambient" }):AddColorpicker({ Flag = "WorldOutdoorAmbient", Default = Color3.fromRGB(52, 68, 120) })
WorldSection:AddToggle({ Name = "No Fog", Flag = "WorldNoFog", Default = true })
WorldSection:AddToggle({ Name = "Bloom", Flag = "WorldBloom", Default = true })
WorldSection:AddSlider({ Name = "Bloom Intensity", Flag = "WorldBloomIntensity", Default = 1.1, Min = 0, Max = 3, Decimals = 0.1 })

ReticleSection:AddToggle({ Name = "Shader Reticle", Flag = "ShaderReticleEnabled", Default = false })
ReticleSection:AddDropdown({
    Name = "Style", Flag = "ShaderReticleStyle",
    Options = { "Ring", "Cross", "Pulse" }, Default = "Ring",
})
ReticleSection:AddLabel({ Name = "Color 1" }):AddColorpicker({ Flag = "ShaderReticleColorA", Default = Color3.fromRGB(255, 255, 255) })
ReticleSection:AddLabel({ Name = "Color 2" }):AddColorpicker({ Flag = "ShaderReticleColorB", Default = Color3.fromRGB(130, 160, 225) })
ReticleSection:AddSlider({ Name = "Radius", Flag = "ShaderReticleRadius", Default = 16, Min = 6, Max = 48, Decimals = 1, Suffix = "px" })
ReticleSection:AddSlider({ Name = "Spin Speed", Flag = "ShaderReticleSpeed", Default = 1.6, Min = 0, Max = 5, Decimals = 0.1, Suffix = "x" })

-- === Camera subpage ===
local CamViewSection = Library:AddSection(CameraSubPage, { Name = "View", Side = 1 })
local CrosshairSection = Library:AddSection(CameraSubPage, { Name = "Crosshair", Side = 2 })

CamViewSection:AddToggle({ Name = "FOV Override", Flag = "CamOverrideFov", Default = false })
CamViewSection:AddSlider({ Name = "FOV", Flag = "CamFovValue", Default = 90, Min = 60, Max = 120, Decimals = 1, Suffix = "deg" })
CamViewSection:AddToggle({ Name = "Aspect Ratio", Flag = "CamAspectEnable", Default = false })
CamViewSection:AddSlider({ Name = "Scale", Flag = "CamAspectStretch", Default = 75, Min = 30, Max = 120, Decimals = 1, Suffix = "%" })

local CrosshairToggle = CrosshairSection:AddToggle({ Name = "Crosshair", Flag = "CrosshairEnabled", Default = false })
CrosshairToggle:AddColorpicker({ Flag = "CrosshairColor", Default = Color3.fromRGB(255, 255, 255) })
CrosshairSection:AddDropdown({
    Name = "Origin", Flag = "CrosshairOrigin",
    Options = { "Center", "Mouse", "Target" }, Default = "Center",
})
CrosshairSection:AddSlider({ Name = "Length", Flag = "CrosshairLength", Default = 5, Min = 2, Max = 36, Decimals = 1, Suffix = "px" })
CrosshairSection:AddSlider({ Name = "Thickness", Flag = "CrosshairThickness", Default = 1, Min = 1, Max = 8, Decimals = 1, Suffix = "px" })
CrosshairSection:AddSlider({ Name = "Gap", Flag = "CrosshairGap", Default = 3, Min = 0, Max = 30, Decimals = 1, Suffix = "px" })
CrosshairSection:AddToggle({ Name = "Dot", Flag = "CrosshairDot", Default = true })

local CrosshairOutlineToggle = CrosshairSection:AddToggle({ Name = "Outline", Flag = "CrosshairOutline", Default = true })
CrosshairOutlineToggle:AddColorpicker({ Flag = "CrosshairOutlineColor", Default = Color3.fromRGB(0, 0, 0) })

CrosshairSection:AddDropdown({
    Name = "Spin", Flag = "CrosshairSpin",
    Options = { "None", "Linear", "Smooth" }, Default = "None",
})
CrosshairSection:AddDropdown({
    Name = "Effect", Flag = "CrosshairEffect",
    Options = { "None", "Pulse", "Bounce" }, Default = "None",
})
CrosshairSection:AddSlider({ Name = "Speed", Flag = "CrosshairSpeed", Default = 1.5, Min = 0.1, Max = 6, Decimals = 0.1, Suffix = "x" })

Window:CreateSettingsPage()
--#endregion
--#region Shims for veil-compat
if not Library.IsMenuGuiVisible then
    function Library:IsMenuGuiVisible()
        return self._currentWindow ~= nil and self._currentWindow:IsVisible()
    end
end
Library.LoadingConfig = Library.LoadingConfig or false
local function Notify(text, dur, color)
    if Library.Notify then Library:Notify(text, dur, color) else print("[veil.cc]", text) end
end
--#endregion

--#region ESP Engine
local hasDrawing = typeof(Drawing) == "table" and typeof(Drawing.new) == "function"
if not hasDrawing then
    Notify("Drawing unavailable (chams only)", 4, Library._internal.theme().accent)
end

local BOX_CORNERS = {
    Vector3.new(-0.5, -0.5, -0.5), Vector3.new(0.5, -0.5, -0.5),
    Vector3.new(-0.5, 0.5, -0.5), Vector3.new(0.5, 0.5, -0.5),
    Vector3.new(-0.5, -0.5, 0.5), Vector3.new(0.5, -0.5, 0.5),
    Vector3.new(-0.5, 0.5, 0.5), Vector3.new(0.5, 0.5, 0.5),
}
local BOX_3D_EDGES = {
    { 1, 2 }, { 2, 4 }, { 4, 3 }, { 3, 1 },
    { 5, 6 }, { 6, 8 }, { 8, 7 }, { 7, 5 },
    { 1, 5 }, { 2, 6 }, { 3, 7 }, { 4, 8 },
}
local R15_BONES = {
    { "Head", "UpperTorso", 0, 0.42 }, { "UpperTorso", "LowerTorso", 0.42, -0.25 },
    { "UpperTorso", "LeftUpperArm", 0.42, 0.35 }, { "LeftUpperArm", "LeftLowerArm", 0.35, 0.35 },
    { "LeftLowerArm", "LeftHand", 0.35, 0 }, { "UpperTorso", "RightUpperArm", 0.42, 0.35 },
    { "RightUpperArm", "RightLowerArm", 0.35, 0.35 }, { "RightLowerArm", "RightHand", 0.35, 0 },
    { "LowerTorso", "LeftUpperLeg", -0.25, 0.35 }, { "LeftUpperLeg", "LeftLowerLeg", 0.35, 0.35 },
    { "LeftLowerLeg", "LeftFoot", 0.35, 0 }, { "LowerTorso", "RightUpperLeg", -0.25, 0.35 },
    { "RightUpperLeg", "RightLowerLeg", 0.35, 0.35 }, { "RightLowerLeg", "RightFoot", 0.35, 0 },
}
local R6_BONES = {
    { "Head", "Torso", 0, 0.4 }, { "Torso", "Torso", 0.4, -0.38 },
    { "Torso", "Left Arm", 0.4, 0.35 }, { "Left Arm", "Left Arm", 0.35, -0.42 },
    { "Torso", "Right Arm", 0.4, 0.35 }, { "Right Arm", "Right Arm", 0.35, -0.42 },
    { "Torso", "Left Leg", -0.38, 0.38 }, { "Left Leg", "Left Leg", 0.38, -0.45 },
    { "Torso", "Right Leg", -0.38, 0.38 }, { "Right Leg", "Right Leg", 0.38, -0.45 },
}

local EspState = {
    Entries = {}, Connections = {}, Active = true,
    WasEnabled = false, UseGuiLayer = false, PrevUseGuiLayer = false,
    AdornFolder = nil, TextGui = nil, RayParams = nil,
    ExcludeList = { nil, nil }, ChamCandidates = {}, HighlightCap = 30,
    NextJitter = 0, HudRects = {}, HudRectCount = 0,
    ArrowCfg = {}, FrameCfg = {},
    Cam = { px = 0, py = 0, pz = 0, r00 = 1, r01 = 0, r02 = 0, r10 = 0, r11 = 1, r12 = 0, r20 = 0, r21 = 0, r22 = 1,
            vpX = 1920, vpY = 1080, halfVpX = 960, halfVpY = 540, focalY = 1000 },
    ScratchX = table.create(8, 0), ScratchY = table.create(8, 0), ScratchZ = table.create(8, 0),
    Scratch3DX = table.create(8, 0), Scratch3DY = table.create(8, 0), Scratch3DZ = table.create(8, 0),
}
do
    local rp = RaycastParams.new()
    rp.FilterType = Enum.RaycastFilterType.Exclude
    rp.IgnoreWater = true
    rp.RespectCanCollide = true
    EspState.RayParams = rp
end

local function safeFontEnum(enumFont)
    local ok, f = pcall(function() return Font.fromEnum(enumFont) end)
    if ok and f then return f end
    return Library.Font
end

local GUI_FONT_CACHE = {
    ["Smallest Pixel"] = Library.Font,
    ["Tahoma"] = Library.TahomaFont or safeFontEnum(Enum.Font.SourceSans),
    ["Gotham Bold"] = safeFontEnum(Enum.Font.GothamBold),
}

local function resolveFontKind(fontName)
    local key = normalizeEspFont(fontName)
    return true, GUI_FONT_CACHE[key] or Library.Font, nil
end

local function ensureTextGui()
    if EspState.TextGui and EspState.TextGui.Parent then return EspState.TextGui end
    local gui = Instance.new("ScreenGui")
    gui.Name = "\0"; gui.IgnoreGuiInset = true; gui.ResetOnSpawn = false
    gui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling; gui.DisplayOrder = 2
    gui.Parent = gethui(); EspState.TextGui = gui
    return gui
end

local function createGuiLabel(parent)
    local lbl = Instance.new("TextLabel")
    lbl.Name = "\0"; lbl.BackgroundTransparency = 1; lbl.BorderSizePixel = 0
    lbl.Size = UDim2.fromOffset(0, 0); lbl.AutomaticSize = Enum.AutomaticSize.XY
    lbl.Visible = false; lbl.ZIndex = 5; lbl.FontFace = Library.Font; lbl.TextSize = 10
    lbl.Parent = parent
    local stroke = Instance.new("UIStroke")
    stroke.Name = "\0"; stroke.Color = Color3.new(0, 0, 0); stroke.Thickness = 1
    stroke.LineJoinMode = Enum.LineJoinMode.Miter; stroke.Parent = lbl
    return lbl, stroke
end

EspState.EnsureGuiLabel = function(entry, key)
    local textGui = ensureTextGui()
    local gl = entry.GuiLabels
    if not gl then gl = {}; entry.GuiLabels = gl end
    local lbl = gl[key]
    local strokeKey = key .. "Stroke"
    if not lbl or lbl.Parent ~= textGui then
        if lbl then pcall(function() lbl:Destroy() end) end
        local newLbl, newStroke = createGuiLabel(textGui)
        gl[key] = newLbl; gl[strokeKey] = newStroke; lbl = newLbl
        if entry.GuiState then entry.GuiState[key] = nil end
    end
    return lbl, gl[strokeKey]
end

EspState.HideGuiLabel = function(entry, key)
    local gl = entry.GuiLabels
    if gl and gl[key] and gl[key].Visible then gl[key].Visible = false end
end

EspState.EstimateTextSize = function(text, size)
    local lines = 1; local maxChars = 0; local curChars = 0
    for i = 1, #text do
        if string.byte(text, i) == 10 then
            lines = lines + 1
            if curChars > maxChars then maxChars = curChars end
            curChars = 0
        else curChars = curChars + 1 end
    end
    if curChars > maxChars then maxChars = curChars end
    return maxChars * size * 0.55, lines * size
end

EspState.GetTextCache = function(entry, guiKey)
    local tcs = entry.TextCache
    if not tcs then tcs = {}; entry.TextCache = tcs end
    local tc = tcs[guiKey]
    if not tc then tc = {}; tcs[guiKey] = tc end
    return tc
end

EspState.MeasureEspText = function(entry, guiKey, drawObj, text, size, fontName)
    local isGui, guiFont, drawFont = resolveFontKind(fontName)
    local tc = EspState.GetTextCache(entry, guiKey)
    if isGui or not drawObj then
        local guiObj = EspState.EnsureGuiLabel(entry, guiKey)
        local gStates = entry.GuiState; if not gStates then gStates = {}; entry.GuiState = gStates end
        local st = gStates[guiKey]; if not st then st = {}; gStates[guiKey] = st end
        if st.Text ~= text then guiObj.Text = text; st.Text = text end
        if st.Font ~= guiFont then guiObj.FontFace = guiFont; st.Font = guiFont end
        if st.Size ~= size then guiObj.TextSize = size; st.Size = size end
        local bounds = guiObj.TextBounds
        if bounds and bounds.X > 0 and bounds.Y > 0 then
            tc.Text = text; tc.Size = size; tc.Font = guiFont; tc.W = bounds.X; tc.H = bounds.Y
            return bounds.X, bounds.Y
        end
        if tc.Text == text and tc.Size == size and tc.Font == guiFont and tc.W and tc.W > 0 then
            return tc.W, tc.H
        end
        return EspState.EstimateTextSize(text, size)
    else
        local fontId = drawFont or 0
        drawObj.Text = text; drawObj.Size = size; drawObj.Font = fontId
        local bounds = drawObj.TextBounds
        if bounds and bounds.X > 0 then
            local tw = bounds.X; local th = (bounds.Y > 0) and bounds.Y or size
            tc.Text = text; tc.Size = size; tc.Font = fontId; tc.W = tw; tc.H = th
            return tw, th
        end
        if tc.Text == text and tc.Size == size and tc.Font == fontId and tc.W and tc.W > 0 then
            return tc.W, tc.H
        end
        local estW, estH = EspState.EstimateTextSize(text, size)
        if bounds and bounds.Y > 0 then estH = bounds.Y end
        return estW, estH
    end
end

local function renderEspText(entry, guiKey, drawObj, text, posX, posY, size, color, alpha, fontName, outline, anchorX, anchorY)
    local isGui, guiFont, drawFont = resolveFontKind(fontName)
    local tc = EspState.GetTextCache(entry, guiKey)
    if isGui or not drawObj then
        if drawObj and drawObj.Visible then drawObj.Visible = false end
        local guiObj, guiStroke = EspState.EnsureGuiLabel(entry, guiKey)
        local gStates = entry.GuiState; if not gStates then gStates = {}; entry.GuiState = gStates end
        local st = gStates[guiKey]; if not st then st = {}; gStates[guiKey] = st end
        local px = math.floor(posX + 0.5); local py = math.floor(posY + 0.5)
        local trans = 1 - alpha
        if st.Text ~= text then guiObj.Text = text; st.Text = text end
        if st.Font ~= guiFont then guiObj.FontFace = guiFont; st.Font = guiFont end
        if st.Size ~= size then guiObj.TextSize = size; st.Size = size end
        if st.Color ~= color then guiObj.TextColor3 = color; st.Color = color end
        if st.Trans ~= trans then guiObj.TextTransparency = trans; st.Trans = trans end
        if st.AnchorX ~= anchorX or st.AnchorY ~= anchorY then
            guiObj.AnchorPoint = Vector2.new(anchorX, anchorY)
            guiObj.TextXAlignment = anchorX == 0.5 and Enum.TextXAlignment.Center or (anchorX == 1 and Enum.TextXAlignment.Right or Enum.TextXAlignment.Left)
            guiObj.TextYAlignment = anchorY == 1 and Enum.TextYAlignment.Bottom or (anchorY == 0.5 and Enum.TextYAlignment.Center or Enum.TextYAlignment.Top)
            st.AnchorX = anchorX; st.AnchorY = anchorY
        end
        if st.PosX ~= px or st.PosY ~= py then guiObj.Position = UDim2.fromOffset(px, py); st.PosX = px; st.PosY = py end
        if guiStroke then
            if st.Outline ~= outline then guiStroke.Enabled = outline; st.Outline = outline end
            if st.TransStroke ~= trans then guiStroke.Transparency = trans; st.TransStroke = trans end
        end
        if not guiObj.Visible then guiObj.Visible = true end
        local bounds = guiObj.TextBounds
        if bounds and bounds.X > 0 and bounds.Y > 0 then
            tc.Text = text; tc.Size = size; tc.Font = guiFont; tc.W = bounds.X; tc.H = bounds.Y
            return bounds.X, bounds.Y
        end
        if tc.Text == text and tc.Size == size and tc.Font == guiFont and tc.W and tc.W > 0 then
            return tc.W, tc.H
        end
        return EspState.EstimateTextSize(text, size)
    else
        EspState.HideGuiLabel(entry, guiKey)
        local fontId = drawFont or 0
        drawObj.Text = text; drawObj.Size = size; drawObj.Font = fontId
        drawObj.Color = color; drawObj.Transparency = alpha; drawObj.Outline = outline
        drawObj.Center = (anchorX == 0.5)
        local bounds = drawObj.TextBounds
        local tw, th
        if bounds and bounds.X > 0 then
            tw = bounds.X; th = (bounds.Y > 0) and bounds.Y or size
            tc.Text = text; tc.Size = size; tc.Font = fontId; tc.W = tw; tc.H = th
        elseif tc.Text == text and tc.Size == size and tc.Font == fontId and tc.W and tc.W > 0 then
            tw, th = tc.W, tc.H
        else
            tw, th = EspState.EstimateTextSize(text, size)
            if bounds and bounds.Y > 0 then th = bounds.Y end
        end
        local drawX = posX; local drawY = posY
        if anchorX == 1 then drawX = posX - tw end
        if anchorY == 1 then drawY = posY - th elseif anchorY == 0.5 then drawY = posY - th * 0.5 end
        local px = math.floor(drawX + 0.5); local py = math.floor(drawY + 0.5)
        if EspState.HudRectCount > 0 and EspState.RectOverlapsHud(px, py, tw, th, 1) then
            drawObj.Visible = false
        else
            drawObj.Position = Vector2.new(px, py); drawObj.Visible = true
        end
        return tw, th
    end
end

EspState.IsGuiHierarchyVisible = function(inst, root)
    local cur = inst
    while cur and cur ~= root do
        if cur:IsA("GuiObject") and not cur.Visible then return false end
        cur = cur.Parent
    end
    return cur == root
end

EspState.PushHudRect = function(x, y, w, h)
    local idx = EspState.HudRectCount + 1
    EspState.HudRectCount = idx
    local rect = EspState.HudRects[idx]
    if not rect then rect = {}; EspState.HudRects[idx] = rect end
    rect.x1 = x; rect.y1 = y; rect.x2 = x + w; rect.y2 = y + h
end

EspState.UpdateHudRects = function()
    EspState.HudRectCount = 0
    local holder = Library and Library._gui
    if not holder or not holder.Parent then return end
    local inset = GuiService:GetGuiInset()
    local offsetX, offsetY = inset.X, inset.Y
    for _, child in ipairs(holder:GetChildren()) do
        if child:IsA("GuiObject") and child.Visible and child.AbsoluteSize.X > 1 and child.AbsoluteSize.Y > 1 then
            local pos = child.AbsolutePosition
            EspState.PushHudRect(pos.X + offsetX, pos.Y + offsetY, child.AbsoluteSize.X, child.AbsoluteSize.Y)
        end
    end
end

EspState.RectOverlapsHud = function(x, y, w, h, pad)
    local count = EspState.HudRectCount; if count <= 0 then return false end
    local p = pad or 0
    local x1, y1 = x - p, y - p; local x2, y2 = x + w + p, y + h + p
    local rects = EspState.HudRects
    for i = 1, count do
        local r = rects[i]
        if x1 < r.x2 and x2 > r.x1 and y1 < r.y2 and y2 > r.y1 then return true end
    end
    return false
end

EspState.SegmentHitsRect = function(x0, y0, x1, y1, rx1, ry1, rx2, ry2)
    local dx = x1 - x0; local dy = y1 - y0
    local t0, t1 = 0, 1
    local p, q, r
    p = -dx; q = x0 - rx1
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    p = dx; q = rx2 - x0
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    p = -dy; q = y0 - ry1
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    p = dy; q = ry2 - y0
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    return t0 <= t1
end

EspState.SegmentOverlapsHud = function(x0, y0, x1, y1, pad)
    local count = EspState.HudRectCount; if count <= 0 then return false end
    local p = pad or 0
    local minX = math.min(x0, x1) - p; local maxX = math.max(x0, x1) + p
    local minY = math.min(y0, y1) - p; local maxY = math.max(y0, y1) + p
    local rects = EspState.HudRects
    for i = 1, count do
        local r = rects[i]
        if minX < r.x2 and maxX > r.x1 and minY < r.y2 and maxY > r.y1 then
            if EspState.SegmentHitsRect(x0, y0, x1, y1, r.x1 - p, r.y1 - p, r.x2 + p, r.y2 + p) then
                return true
            end
        end
    end
    return false
end

EspState.SetLine = function(lineObj, isGui, x0, y0, x1, y1, color, thick, alpha)
    if not isGui then
        if EspState.HudRectCount > 0 and EspState.SegmentOverlapsHud(x0, y0, x1, y1, 1) then
            lineObj.Visible = false; return
        end
        lineObj.From = Vector2.new(x0, y0); lineObj.To = Vector2.new(x1, y1)
        lineObj.Color = color; lineObj.Thickness = thick; lineObj.Transparency = alpha; lineObj.Visible = true
        return
    end
    local ldx = x1 - x0; local ldy = y1 - y0
    local dist = math.sqrt(ldx * ldx + ldy * ldy)
    lineObj.Position = UDim2.fromOffset(math.floor((x0 + x1) * 0.5 + 0.5), math.floor((y0 + y1) * 0.5 + 0.5))
    lineObj.Size = UDim2.fromOffset(math.max(1, math.floor(dist + 0.5)), math.max(1, math.floor(thick + 0.5)))
    lineObj.Rotation = math.deg(math.atan2(ldy, ldx))
    lineObj.BackgroundColor3 = color; lineObj.BackgroundTransparency = 1 - alpha; lineObj.Visible = true
end

local function makeProjector(camera, viewport)
    if not camera or not viewport or viewport.X <= 1 or viewport.Y <= 1 then
        return function() return Vector3.new(0, 0, -1), false end, 0
    end
    local px, py, pz, r00, r01, r02, r10, r11, r12, r20, r21, r22 = camera.CFrame:GetComponents()
    local vy = viewport.Y
    local halfFov = math.rad(math.clamp(camera.FieldOfView * 0.5, 0.5, 89.5))
    local f = (vy * 0.5) / math.tan(halfFov)
    local cx = viewport.X * 0.5; local cy = vy * 0.5
    local vxMax, vyMax = viewport.X, vy
    return function(pos)
        local rx = pos.X - px; local ry = pos.Y - py; local rz = pos.Z - pz
        local depth = -(rx * r02 + ry * r12 + rz * r22)
        if depth <= 0.001 then
            local sx = cx + (rx * r00 + ry * r10 + rz * r20) * (f / math.max(math.abs(depth), 0.001))
            local sy = cy - (rx * r01 + ry * r11 + rz * r21) * (f / math.max(math.abs(depth), 0.001))
            return Vector3.new(sx, sy, depth), false
        end
        local inv = f / depth
        local sx = cx + (rx * r00 + ry * r10 + rz * r20) * inv
        local sy = cy - (rx * r01 + ry * r11 + rz * r21) * inv
        local onScreen = sx >= 0 and sx <= vxMax and sy >= 0 and sy <= vyMax
        return Vector3.new(sx, sy, depth), onScreen
    end, f
end

local function fovToPixels(camera, fovDegrees)
    local camFov = camera.FieldOfView
    if camFov <= 0 then return 0 end
    local focalY = (camera.ViewportSize.Y * 0.5) / math.tan(math.rad(math.min(camFov * 0.5, 89.5)))
    return focalY * math.tan(math.rad(math.min(fovDegrees * 0.5, 89.5)))
end

local function getFlag(name, fallback)
    local val = Library.Flags[name]
    if val == nil then return fallback end
    return val
end

local function getColorFlag(name, fallbackColor, fallbackAlpha)
    local data = Library.Flags[name]
    if typeof(data) == "table" and data.Color then
        local alpha = data.Alpha ~= nil and data.Alpha or (fallbackAlpha or 0)
        return data.Color, math.clamp(1 - alpha, 0, 1)
    end
    return fallbackColor, fallbackAlpha ~= nil and math.clamp(1 - fallbackAlpha, 0, 1) or 1
end

local function newDrawing(kind, props)
    local obj = Drawing.new(kind)
    for k, v in pairs(props) do obj[k] = v end
    return obj
end

local function safeRemoveDrawing(obj)
    if obj then pcall(function() obj.Visible = false; obj:Remove() end) end
end

local function safeDisconnect(conn)
    if conn and conn.Connected then conn:Disconnect() end
end

EspState.EnsureBoxGroup = function(d)
    if not d.Box then
        d.BoxOutline = newDrawing("Square", { Visible = false, Filled = false, Color = Color3.new(0, 0, 0), Thickness = 3, Transparency = 1, ZIndex = 6 })
        d.Box = newDrawing("Square", { Visible = false, Filled = false, Thickness = 1, Transparency = 1, ZIndex = 7 })
    end
end

EspState.EnsureBoxFill = function(d)
    if not d.BoxFill then
        d.BoxFill = newDrawing("Square", { Visible = false, Filled = true, Thickness = 0, Transparency = 0.15, ZIndex = 1 })
    end
end

EspState.EnsureCornerGroup = function(d)
    if not d.Corners then
        local corners = table.create(8); local cornerOutlines = table.create(8)
        for i = 1, 8 do cornerOutlines[i] = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(0, 0, 0), Thickness = 0, Transparency = 1, ZIndex = 6 }) end
        for i = 1, 8 do corners[i] = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(1, 1, 1), Thickness = 0, Transparency = 1, ZIndex = 7 }) end
        d.Corners = corners; d.CornerOutlines = cornerOutlines
    end
end

EspState.Ensure3DGroup = function(d)
    if not d.Lines3D then
        local lines3D = table.create(12)
        for i = 1, 12 do lines3D[i] = newDrawing("Line", { Visible = false, Color = Color3.new(1, 1, 1), Thickness = 1, Transparency = 1, ZIndex = 5 }) end
        d.Lines3D = lines3D
    end
end

EspState.EnsureHealthGroup = function(d)
    if not d.HealthFill then
        d.HealthOutline = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(0, 0, 0), Thickness = 0, Transparency = 1, ZIndex = 8 })
        d.HealthFill = newDrawing("Square", { Visible = false, Filled = true, Thickness = 0, Transparency = 1, ZIndex = 9 })
    end
end

EspState.EnsureTextDrawings = function(d, key)
    if not d[key] then
        local cfg = { Visible = false, Center = (key ~= "FlagsLabel"), Outline = true, OutlineColor = Color3.new(0, 0, 0), Size = 10, Color = Color3.new(1, 1, 1), Transparency = 1, ZIndex = 15 }
        if key == "FlagsLabel" then cfg.Color = Color3.fromRGB(220, 220, 220); cfg.Size = 9
        elseif key == "DistLabel" then cfg.Color = Color3.fromRGB(185, 185, 185); cfg.Size = 9
        elseif key == "ArrowName" then cfg.Color = Color3.fromRGB(235, 235, 235); cfg.Size = 9
        elseif key == "ArrowDist" then cfg.Color = Color3.fromRGB(200, 200, 200); cfg.Size = 9 end
        d[key] = newDrawing("Text", cfg)
    end
    return d[key]
end

EspState.EnsureSkeletonGroup = function(d)
    if not d.Skeleton then
        local skeleton = table.create(#R15_BONES)
        for i = 1, #R15_BONES do skeleton[i] = newDrawing("Line", { Visible = false, Color = Color3.new(1, 1, 1), Thickness = 1, Transparency = 1, ZIndex = 4 }) end
        d.Skeleton = skeleton
    end
end

EspState.EnsureTracerGroup = function(d)
    if not d.Tracer then
        d.TracerOutline = newDrawing("Line", { Visible = false, Color = Color3.new(0, 0, 0), Thickness = 3, Transparency = 1, ZIndex = 2 })
        d.Tracer = newDrawing("Line", { Visible = false, Thickness = 1, Transparency = 1, ZIndex = 3 })
    end
end

EspState.EnsureHeadDotGroup = function(d)
    if not d.HeadDot then
        d.HeadDotOutline = newDrawing("Circle", { Visible = false, Filled = false, Color = Color3.new(0, 0, 0), Thickness = 2, NumSides = 18, Transparency = 1, ZIndex = 9 })
        d.HeadDot = newDrawing("Circle", { Visible = false, Filled = true, NumSides = 18, Transparency = 1, ZIndex = 10 })
    end
end

EspState.EnsureLookGroup = function(d)
    if not d.LookLine then
        d.LookLine = newDrawing("Line", { Visible = false, Thickness = 1, Transparency = 1, ZIndex = 4 })
    end
end

EspState.EnsureArrowGroup = function(d)
    if not d.Arrow then
        d.ArrowOutline = newDrawing("Triangle", { Visible = false, Filled = false, Color = Color3.new(0, 0, 0), Thickness = 2, Transparency = 1, ZIndex = 10 })
        d.Arrow = newDrawing("Triangle", { Visible = false, Filled = true, Transparency = 1, ZIndex = 11 })
        d.ArrowHealthBg = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(0, 0, 0), Thickness = 0, Transparency = 1, ZIndex = 11 })
        d.ArrowHealthFill = newDrawing("Square", { Visible = false, Filled = true, Thickness = 0, Transparency = 1, ZIndex = 12 })
    end
end

EspState.EnsureGuiEsp = function(entry)
    local textGui = ensureTextGui()
    local g = entry.GuiEsp
    if not g or not g.MainRoot or g.MainRoot.Parent ~= textGui or not g.ArrowRoot or g.ArrowRoot.Parent ~= textGui then
        if g then
            if g.MainRoot then pcall(function() g.MainRoot:Destroy() end) end
            if g.ArrowRoot then pcall(function() g.ArrowRoot:Destroy() end) end
        end
        local mainRoot = Instance.new("Frame")
        mainRoot.Name = "\0"; mainRoot.Size = UDim2.fromScale(1, 1); mainRoot.BackgroundTransparency = 1
        mainRoot.BorderSizePixel = 0; mainRoot.ZIndex = 1; mainRoot.Visible = false; mainRoot.Parent = textGui
        local arrowRoot = Instance.new("Frame")
        arrowRoot.Name = "\0"; arrowRoot.Size = UDim2.fromScale(1, 1); arrowRoot.BackgroundTransparency = 1
        arrowRoot.BorderSizePixel = 0; arrowRoot.ZIndex = 2; arrowRoot.Visible = false; arrowRoot.Parent = textGui
        g = { MainRoot = mainRoot, ArrowRoot = arrowRoot }
        entry.GuiEsp = g; entry.GuiBoxMode = "None"
    end
    return g
end

EspState.EnsureGuiBoxFill = function(g)
    if not g.BoxFill then
        local boxFill = Instance.new("Frame")
        boxFill.Name = "\0"; boxFill.BorderSizePixel = 0; boxFill.ZIndex = 1; boxFill.Visible = false; boxFill.Parent = g.MainRoot
        g.BoxFill = boxFill
    end
end

EspState.EnsureGuiBox = function(g)
    if not g.BoxBorder then
        local boxBorder = Instance.new("Frame")
        boxBorder.Name = "\0"; boxBorder.BackgroundTransparency = 1; boxBorder.BorderSizePixel = 0; boxBorder.ZIndex = 2
        boxBorder.Visible = false; boxBorder.Parent = g.MainRoot
        local boxOutStroke = Instance.new("UIStroke")
        boxOutStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; boxOutStroke.LineJoinMode = Enum.LineJoinMode.Miter
        boxOutStroke.Color = Color3.new(0, 0, 0); boxOutStroke.Thickness = 1; boxOutStroke.Parent = boxBorder
        local boxInner = Instance.new("Frame")
        boxInner.Name = "\0"; boxInner.BackgroundTransparency = 1; boxInner.BorderSizePixel = 0; boxInner.ZIndex = 2; boxInner.Parent = boxBorder
        local boxStroke = Instance.new("UIStroke")
        boxStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; boxStroke.LineJoinMode = Enum.LineJoinMode.Miter; boxStroke.Parent = boxInner
        local boxInnerOut = Instance.new("Frame")
        boxInnerOut.Name = "\0"; boxInnerOut.BackgroundTransparency = 1; boxInnerOut.BorderSizePixel = 0; boxInnerOut.ZIndex = 2; boxInnerOut.Parent = boxBorder
        local boxInnerOutStroke = Instance.new("UIStroke")
        boxInnerOutStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; boxInnerOutStroke.LineJoinMode = Enum.LineJoinMode.Miter
        boxInnerOutStroke.Color = Color3.new(0, 0, 0); boxInnerOutStroke.Thickness = 1; boxInnerOutStroke.Parent = boxInnerOut
        g.BoxBorder = boxBorder; g.BoxOutStroke = boxOutStroke; g.BoxInner = boxInner; g.BoxStroke = boxStroke
        g.BoxInnerOut = boxInnerOut; g.BoxInnerOutStroke = boxInnerOutStroke
    end
end

EspState.EnsureGuiCorners = function(g)
    if not g.Corners then
        local corners = table.create(8); local outs = table.create(8)
        for i = 1, 8 do
            local out = Instance.new("Frame")
            out.Name = "\0"; out.BorderSizePixel = 0; out.BackgroundColor3 = Color3.new(0, 0, 0)
            out.ZIndex = 2; out.Visible = false; out.Parent = g.MainRoot; outs[i] = out
        end
        for i = 1, 8 do
            local seg = Instance.new("Frame")
            seg.Name = "\0"; seg.BorderSizePixel = 0; seg.ZIndex = 3; seg.Visible = false; seg.Parent = g.MainRoot; corners[i] = seg
        end
        g.CornerOuts = outs; g.Corners = corners
    end
end

EspState.EnsureGui3D = function(g)
    if not g.Lines3D then
        local lines3D = table.create(12)
        for i = 1, 12 do
            local ln = Instance.new("Frame")
            ln.Name = "\0"; ln.AnchorPoint = Vector2.new(0.5, 0.5); ln.BorderSizePixel = 0; ln.ZIndex = 2; ln.Visible = false
            ln.Parent = g.MainRoot; lines3D[i] = ln
        end
        g.Lines3D = lines3D
    end
end

EspState.EnsureGuiHealth = function(g)
    if not g.HpBg then
        local hpBg = Instance.new("Frame")
        hpBg.Name = "\0"; hpBg.BorderSizePixel = 0; hpBg.BackgroundColor3 = Color3.new(0, 0, 0)
        hpBg.ZIndex = 3; hpBg.Visible = false; hpBg.Parent = g.MainRoot
        local hpFill = Instance.new("Frame")
        hpFill.Name = "\0"; hpFill.BorderSizePixel = 0; hpFill.ZIndex = 4; hpFill.Parent = hpBg
        g.HpBg = hpBg; g.HpFill = hpFill
    end
end

EspState.EnsureGuiSkeleton = function(g)
    if not g.Skeleton then
        local skel = table.create(#R15_BONES)
        for i = 1, #R15_BONES do
            local ln = Instance.new("Frame")
            ln.Name = "\0"; ln.AnchorPoint = Vector2.new(0.5, 0.5); ln.BorderSizePixel = 0; ln.ZIndex = 2; ln.Visible = false
            ln.Parent = g.MainRoot; skel[i] = ln
        end
        g.Skeleton = skel
    end
end

EspState.EnsureGuiTracer = function(g)
    if not g.Tracer then
        local trOut = Instance.new("Frame")
        trOut.Name = "\0"; trOut.AnchorPoint = Vector2.new(0.5, 0.5); trOut.BorderSizePixel = 0
        trOut.BackgroundColor3 = Color3.new(0, 0, 0); trOut.ZIndex = 2; trOut.Visible = false; trOut.Parent = g.MainRoot
        local tr = Instance.new("Frame")
        tr.Name = "\0"; tr.AnchorPoint = Vector2.new(0.5, 0.5); tr.BorderSizePixel = 0; tr.ZIndex = 3; tr.Visible = false; tr.Parent = g.MainRoot
        g.TracerOutline = trOut; g.Tracer = tr
    end
end

EspState.EnsureGuiHeadDot = function(g)
    if not g.HeadDot then
        local headDot = Instance.new("Frame")
        headDot.Name = "\0"; headDot.AnchorPoint = Vector2.new(0.5, 0.5); headDot.BorderSizePixel = 0
        headDot.ZIndex = 3; headDot.Visible = false; headDot.Parent = g.MainRoot
        local corner = Instance.new("UICorner"); corner.CornerRadius = UDim.new(1, 0); corner.Parent = headDot
        local stroke = Instance.new("UIStroke"); stroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
        stroke.Color = Color3.new(0, 0, 0); stroke.Thickness = 1; stroke.Parent = headDot
        g.HeadDot = headDot; g.HeadDotStroke = stroke
    end
end

EspState.EnsureGuiLook = function(g)
    if not g.LookLine then
        local ln = Instance.new("Frame")
        ln.Name = "\0"; ln.AnchorPoint = Vector2.new(0.5, 0.5); ln.BorderSizePixel = 0; ln.ZIndex = 2; ln.Visible = false
        ln.Parent = g.MainRoot; g.LookLine = ln
    end
end

EspState.EnsureGuiArrow = function(g)
    if not g.ArrowContainer then
        local container = Instance.new("Frame")
        container.Name = "\0"; container.AnchorPoint = Vector2.new(0.5, 0.5); container.BackgroundTransparency = 1
        container.BorderSizePixel = 0; container.ZIndex = 2; container.Parent = g.ArrowRoot
        local outSlices = table.create(8); local fillSlices = table.create(8)
        for i = 1, 8 do
            local out = Instance.new("Frame")
            out.Name = "\0"; out.BorderSizePixel = 0; out.BackgroundColor3 = Color3.new(0, 0, 0); out.ZIndex = 1; out.Parent = container
            outSlices[i] = out
        end
        for i = 1, 8 do
            local fill = Instance.new("Frame")
            fill.Name = "\0"; fill.BorderSizePixel = 0; fill.ZIndex = 2; fill.Parent = container; fillSlices[i] = fill
        end
        local hpBg = Instance.new("Frame")
        hpBg.Name = "\0"; hpBg.BorderSizePixel = 0; hpBg.BackgroundColor3 = Color3.new(0, 0, 0); hpBg.ZIndex = 3; hpBg.Visible = false
        hpBg.Parent = g.ArrowRoot
        local hpFill = Instance.new("Frame")
        hpFill.Name = "\0"; hpFill.BorderSizePixel = 0; hpFill.ZIndex = 4; hpFill.Parent = hpBg
        g.ArrowContainer = container; g.ArrowOutSlices = outSlices; g.ArrowFillSlices = fillSlices
        g.ArrowHealthBg = hpBg; g.ArrowHealthFill = hpFill; g.ArrowLastSize = nil
    end
end

EspState.DrawGuiCornerBox = function(g, bx, by, bw, bh, color, thickness, outlineEnabled, fadeAlpha, pct)
    local t = math.max(1, math.floor(thickness + 0.5))
    local trans = 1 - fadeAlpha
    local maxLenX = math.max(1, math.floor(bw * 0.5)); local maxLenY = math.max(1, math.floor(bh * 0.5))
    local lx = math.min(maxLenX, math.max(math.min(maxLenX, 4), math.floor(bw * pct + 0.5)))
    local ly = math.min(maxLenY, math.max(math.min(maxLenY, 4), math.floor(bh * pct + 0.5)))
    local corners = g.Corners; local outs = g.CornerOuts
    local function setRect(idx, rx, ry, rw, rh, ox, oy, ow, oh)
        local seg = corners[idx]; local out = outs[idx]
        if rw <= 0 or rh <= 0 then seg.Visible = false; out.Visible = false; return end
        seg.Position = UDim2.fromOffset(rx, ry); seg.Size = UDim2.fromOffset(rw, rh)
        seg.BackgroundColor3 = color; seg.BackgroundTransparency = trans; seg.Visible = true
        if outlineEnabled then
            out.Position = UDim2.fromOffset(ox, oy); out.Size = UDim2.fromOffset(ow, oh)
            out.BackgroundTransparency = trans; out.Visible = true
        else out.Visible = false end
    end
    local vLen = math.max(0, ly - t)
    setRect(1, bx, by, lx, t, bx - 1, by - 1, lx + 2, t + 2)
    setRect(2, bx, by + t, t, vLen, bx - 1, by + t + 1, t + 2, vLen)
    setRect(3, bx + bw - lx, by, lx, t, bx + bw - lx - 1, by - 1, lx + 2, t + 2)
    setRect(4, bx + bw - t, by + t, t, vLen, bx + bw - t - 1, by + t + 1, t + 2, vLen)
    setRect(5, bx, by + bh - t, lx, t, bx - 1, by + bh - t - 1, lx + 2, t + 2)
    setRect(6, bx, by + bh - ly, t, vLen, bx - 1, by + bh - ly - 1, t + 2, vLen)
    setRect(7, bx + bw - lx, by + bh - t, lx, t, bx + bw - lx - 1, by + bh - t - 1, lx + 2, t + 2)
    setRect(8, bx + bw - t, by + bh - ly, t, vLen, bx + bw - t - 1, by + bh - ly - 1, t + 2, vLen)
end

EspState.HideMainGuiLabels = function(entry)
    local gl = entry.GuiLabels
    if gl then
        if gl.Health and gl.Health.Visible then gl.Health.Visible = false end
        if gl.Name and gl.Name.Visible then gl.Name.Visible = false end
        if gl.Bottom and gl.Bottom.Visible then gl.Bottom.Visible = false end
        if gl.Dist and gl.Dist.Visible then gl.Dist.Visible = false end
        if gl.Flags and gl.Flags.Visible then gl.Flags.Visible = false end
    end
end

EspState.HideArrowGuiLabels = function(entry)
    local gl = entry.GuiLabels
    if gl then
        if gl.ArrowName and gl.ArrowName.Visible then gl.ArrowName.Visible = false end
        if gl.ArrowDist and gl.ArrowDist.Visible then gl.ArrowDist.Visible = false end
    end
end

EspState.HideGuiEsp = function(entry)
    entry.GuiBoxMode = "None"
    local g = entry.GuiEsp
    if g then
        if g.MainRoot and g.MainRoot.Visible then g.MainRoot.Visible = false end
        if g.ArrowRoot and g.ArrowRoot.Visible then g.ArrowRoot.Visible = false end
    end
    EspState.HideMainGuiLabels(entry); EspState.HideArrowGuiLabels(entry)
end

EspState.HideDrawingObjects = function(entry)
    entry.MainHidden = true; entry.ArrowsHidden = true; entry.BoxMode = "None"
    local d = entry.Drawings; if not d then return end
    if d.BoxFill then d.BoxFill.Visible = false end
    if d.BoxOutline then d.BoxOutline.Visible = false end
    if d.Box then d.Box.Visible = false end
    if d.HealthOutline then d.HealthOutline.Visible = false end
    if d.HealthFill then d.HealthFill.Visible = false end
    if d.HealthText then d.HealthText.Visible = false end
    if d.NameLabel then d.NameLabel.Visible = false end
    if d.BottomLabel then d.BottomLabel.Visible = false end
    if d.DistLabel then d.DistLabel.Visible = false end
    if d.FlagsLabel then d.FlagsLabel.Visible = false end
    if d.TracerOutline then d.TracerOutline.Visible = false end
    if d.Tracer then d.Tracer.Visible = false end
    if d.HeadDotOutline then d.HeadDotOutline.Visible = false end
    if d.HeadDot then d.HeadDot.Visible = false end
    if d.LookLine then d.LookLine.Visible = false end
    if d.Arrow then d.Arrow.Visible = false end
    if d.ArrowOutline then d.ArrowOutline.Visible = false end
    if d.ArrowName then d.ArrowName.Visible = false end
    if d.ArrowDist then d.ArrowDist.Visible = false end
    if d.ArrowHealthBg then d.ArrowHealthBg.Visible = false end
    if d.ArrowHealthFill then d.ArrowHealthFill.Visible = false end
    if d.Corners then for i = 1, 8 do d.Corners[i].Visible = false; d.CornerOutlines[i].Visible = false end end
    if d.Lines3D then for i = 1, 12 do d.Lines3D[i].Visible = false end end
    if d.Skeleton then for i = 1, #d.Skeleton do d.Skeleton[i].Visible = false end end
end

EspState.DestroyGuiEsp = function(entry)
    local g = entry.GuiEsp
    if g then
        if g.MainRoot then pcall(function() g.MainRoot:Destroy() end) end
        if g.ArrowRoot then pcall(function() g.ArrowRoot:Destroy() end) end
        entry.GuiEsp = nil
    end
    entry.GuiBoxMode = "None"
end

EspState.SyncGuiBoxMode = function(entry, g, targetMode)
    if targetMode ~= "Full" and g.BoxBorder and g.BoxBorder.Visible then g.BoxBorder.Visible = false end
    if targetMode ~= "Corners" and g.Corners then
        for i = 1, 8 do
            if g.Corners[i].Visible then g.Corners[i].Visible = false end
            if g.CornerOuts[i].Visible then g.CornerOuts[i].Visible = false end
        end
    end
    if targetMode ~= "3D" and g.Lines3D then
        for i = 1, 12 do if g.Lines3D[i].Visible then g.Lines3D[i].Visible = false end end
    end
    entry.GuiBoxMode = targetMode
end

EspState.RenderGuiBox = function(entry, g, bx, by, bw, bh, boxColor, fadeAlpha, cfg, allow3D)
    local trans = 1 - fadeAlpha
    local t = math.max(1, math.floor(cfg.boxThickness + 0.5))
    if cfg.espBoxFill then
        EspState.EnsureGuiBoxFill(g)
        local fillInset = (cfg.espBox and cfg.boxStyle ~= "3D") and t or 0
        g.BoxFill.Position = UDim2.fromOffset(bx + fillInset, by + fillInset)
        g.BoxFill.Size = UDim2.fromOffset(math.max(1, bw - 2 * fillInset), math.max(1, bh - 2 * fillInset))
        g.BoxFill.BackgroundColor3 = cfg.boxFillColor
        g.BoxFill.BackgroundTransparency = 1 - cfg.boxFillAlpha * fadeAlpha
        g.BoxFill.Visible = true
    elseif g.BoxFill and g.BoxFill.Visible then g.BoxFill.Visible = false end
    local targetMode = (cfg.espBox and (allow3D or cfg.boxStyle ~= "3D")) and cfg.boxStyle or "None"
    EspState.SyncGuiBoxMode(entry, g, targetMode)
    if targetMode == "Full" then
        EspState.EnsureGuiBox(g)
        g.BoxBorder.Position = UDim2.fromOffset(bx, by); g.BoxBorder.Size = UDim2.fromOffset(bw, bh)
        g.BoxOutStroke.Enabled = cfg.outlineEnabled; g.BoxOutStroke.Transparency = trans
        g.BoxInner.Position = UDim2.fromOffset(t, t); g.BoxInner.Size = UDim2.fromOffset(math.max(1, bw - 2 * t), math.max(1, bh - 2 * t))
        g.BoxStroke.Color = boxColor; g.BoxStroke.Thickness = t; g.BoxStroke.Transparency = trans
        g.BoxInnerOut.Position = UDim2.fromOffset(t + 1, t + 1)
        g.BoxInnerOut.Size = UDim2.fromOffset(math.max(1, bw - 2 * t - 2), math.max(1, bh - 2 * t - 2))
        g.BoxInnerOutStroke.Transparency = trans
        g.BoxInnerOut.Visible = cfg.outlineEnabled and bw > (2 * t + 2) and bh > (2 * t + 2)
        g.BoxBorder.Visible = true
    elseif targetMode == "Corners" then
        EspState.EnsureGuiCorners(g)
        EspState.DrawGuiCornerBox(g, bx, by, bw, bh, boxColor, cfg.boxThickness, cfg.outlineEnabled, fadeAlpha, cfg.cornerPct)
    end
end

EspState.RenderGuiFrozen = function(entry, bx, by, bw, bh, fadeAlpha, cfg)
    local g = EspState.EnsureGuiEsp(entry)
    g.MainRoot.Visible = true
    EspState.HideMainGuiLabels(entry)
    EspState.RenderGuiBox(entry, g, bx, by, bw, bh, cfg.visColor, fadeAlpha, cfg, false)
    if g.HpBg and g.HpBg.Visible then g.HpBg.Visible = false end
    if g.HeadDot and g.HeadDot.Visible then g.HeadDot.Visible = false end
    if g.LookLine and g.LookLine.Visible then g.LookLine.Visible = false end
    if g.Tracer and g.Tracer.Visible then g.Tracer.Visible = false; g.TracerOutline.Visible = false end
    if g.Skeleton then for i = 1, #g.Skeleton do if g.Skeleton[i].Visible then g.Skeleton[i].Visible = false end end end
        if not getFlag("ESPDeathFade", true) or not getFlag("ESPEnabled", true) then
            removeHighlight(entry); hideDrawings(entry); hideArrows(entry)
        end
    end))
end

local rayParams = RaycastParams.new()
rayParams.FilterType = Enum.RaycastFilterType.Exclude
rayParams.IgnoreWater = true
pcall(function() rayParams.RespectCanCollide = true end)

local function isCharacterVisible(camera, character, targetPart, fallbackPart)
    if not getFlag("ESPVisibleCheck", true) then return true end
    local rp = EspState.RayParams; local exclude = EspState.ExcludeList
    exclude[1] = character; exclude[2] = (LocalPlayer and LocalPlayer.Character) or nil; exclude[3] = nil
    rp.FilterDescendantsInstances = exclude
    local origin = camera.CFrame.Position
    for attempt = 1, 2 do
        local checkPart = (attempt == 1) and targetPart or fallbackPart
        if not checkPart then break end
        local direction = checkPart.Position - origin
        local result = Workspace:Raycast(origin, direction, rp)
        if result == nil then exclude[3] = nil; return true end
        if result.Instance and result.Instance.Transparency >= 0.9 then
            exclude[3] = result.Instance; rp.FilterDescendantsInstances = exclude
            local result2 = Workspace:Raycast(origin, direction, rp)
            exclude[3] = nil; rp.FilterDescendantsInstances = exclude
            if result2 == nil then return true end
        end
    end
    return false
end

local function getHealthColor(ratio)
    if ratio ~= ratio then ratio = 0 end
    ratio = math.clamp(ratio, 0, 1)
    if ratio > 0.5 then return Color3.fromRGB(235, 200, 65):Lerp(Color3.fromRGB(115, 220, 100), (ratio - 0.5) * 2) end
    return Color3.fromRGB(215, 50, 50):Lerp(Color3.fromRGB(235, 200, 65), ratio * 2)
end

local BODY_PART_NAMES = {
    ["Head"] = true, ["Torso"] = true, ["UpperTorso"] = true, ["LowerTorso"] = true,
    ["Left Arm"] = true, ["Right Arm"] = true, ["Left Leg"] = true, ["Right Leg"] = true,
    ["LeftUpperArm"] = true, ["LeftLowerArm"] = true, ["LeftHand"] = true,
    ["RightUpperArm"] = true, ["RightLowerArm"] = true, ["RightHand"] = true,
    ["LeftUpperLeg"] = true, ["LeftLowerLeg"] = true, ["LeftFoot"] = true,
    ["RightUpperLeg"] = true, ["RightLowerLeg"] = true, ["RightFoot"] = true,
}

EspState.RenderGuiMain = function(entry, character, cache, head, bx, by, bw, bh, fillH, fillW, activeBoxColor, hpColor, fadeAlpha, cfg)
    local g = EspState.EnsureGuiEsp(entry)
    g.MainRoot.Visible = true
    local c = EspState.Cam
    local trans = 1 - fadeAlpha
    EspState.RenderGuiBox(entry, g, bx, by, bw, bh, activeBoxColor, fadeAlpha, cfg, true)
    if cfg.espHealthBar then
        EspState.EnsureGuiHealth(g)
        local barW = cfg.barW
        if cfg.healthSide == "Left" then
            local barX = bx - 3 - barW
            g.HpBg.Position = UDim2.fromOffset(barX - 1, by - 1); g.HpBg.Size = UDim2.fromOffset(barW + 2, bh + 2)
            g.HpFill.Position = UDim2.fromOffset(1, 1 + (bh - fillH)); g.HpFill.Size = UDim2.fromOffset(barW, fillH)
        elseif cfg.healthSide == "Right" then
            local barX = bx + bw + 3
            g.HpBg.Position = UDim2.fromOffset(barX - 1, by - 1); g.HpBg.Size = UDim2.fromOffset(barW + 2, bh + 2)
            g.HpFill.Position = UDim2.fromOffset(1, 1 + (bh - fillH)); g.HpFill.Size = UDim2.fromOffset(barW, fillH)
        else
            local barY = by + bh + 3
            g.HpBg.Position = UDim2.fromOffset(bx - 1, barY - 1); g.HpBg.Size = UDim2.fromOffset(bw + 2, barW + 2)
            g.HpFill.Position = UDim2.fromOffset(1, 1); g.HpFill.Size = UDim2.fromOffset(fillW, barW)
        end
        g.HpBg.BackgroundTransparency = trans; g.HpFill.BackgroundColor3 = hpColor; g.HpFill.BackgroundTransparency = trans
        g.HpBg.Visible = true; g.HpFill.Visible = true
    elseif g.HpBg and g.HpBg.Visible then g.HpBg.Visible = false end
    if cfg.espSkeleton and cache.Bones then
        EspState.EnsureGuiSkeleton(g)
        local skel = g.Skeleton; local bones = cache.Bones; local b0 = cache.BoneParts0; local b1 = cache.BoneParts1
        for i = 1, #skel do
            local pair = bones[i]; local p0 = pair and b0[i]; local p1 = pair and b1[i]
            if p0 and p1 and p0.Parent == character and p1.Parent == character then
                local w0 = EspState.BoneWorldPos(p0, pair[3]); local w1 = EspState.BoneWorldPos(p1, pair[4])
                local ok, sx0, sy0, sx1, sy1 = EspState.ProjectSegment(w0, w1)
                if ok then EspState.SetLine(skel[i], true, sx0, sy0, sx1, sy1, cfg.skelColor, 1, fadeAlpha)
                else skel[i].Visible = false end
            else skel[i].Visible = false end
        end
    elseif g.Skeleton then for i = 1, #g.Skeleton do if g.Skeleton[i].Visible then g.Skeleton[i].Visible = false end end end
    if cfg.espHeadDot and head and head.Parent == character then
        EspState.EnsureGuiHeadDot(g)
        local hPos = head.Position
        local hdx, hdy, hdz = hPos.X - c.px, hPos.Y - c.py, hPos.Z - c.pz
        local hz = -(hdx * c.r02 + hdy * c.r12 + hdz * c.r22)
        if hz > 0.1 then
            local invH = c.focalY / hz
            local hsx = math.floor(c.halfVpX + (hdx * c.r00 + hdy * c.r10 + hdz * c.r20) * invH + 0.5)
            local hsy = math.floor(c.halfVpY - (hdx * c.r01 + hdy * c.r11 + hdz * c.r21) * invH + 0.5)
            if hsx >= -10 and hsx <= c.vpX + 10 and hsy >= -10 and hsy <= c.vpY + 10 then
                local r = math.clamp(math.floor(head.Size.Y * invH * 0.22 + 0.5), 2, 6)
                g.HeadDot.Position = UDim2.fromOffset(hsx, hsy); g.HeadDot.Size = UDim2.fromOffset(r * 2, r * 2)
                g.HeadDot.BackgroundColor3 = cfg.dotColor; g.HeadDot.BackgroundTransparency = trans
                g.HeadDotStroke.Transparency = trans; g.HeadDot.Visible = true
            else g.HeadDot.Visible = false end
        else g.HeadDot.Visible = false end
    elseif g.HeadDot and g.HeadDot.Visible then g.HeadDot.Visible = false end
    if cfg.espLookLine and head and head.Parent == character then
        EspState.EnsureGuiLook(g)
        local hPos = head.Position
        local ok, sx0, sy0, sx1, sy1 = EspState.ProjectSegment(hPos, hPos + head.CFrame.LookVector * 8)
        if ok then EspState.SetLine(g.LookLine, true, sx0, sy0, sx1, sy1, cfg.lookColor, 1, fadeAlpha)
        else g.LookLine.Visible = false end
    elseif g.LookLine and g.LookLine.Visible then g.LookLine.Visible = false end
    if cfg.espTracers then
        EspState.EnsureGuiTracer(g)
        local trOrigin = cfg.tracerOrigin
        local destX, destY = bx + math.floor(bw * 0.5), by + bh
        local okTr, tx0, ty0, tx1, ty1 = EspState.ClipScreenSegment(trOrigin.X, trOrigin.Y, destX, destY, 0, 0, c.vpX, c.vpY)
        if okTr then
            local tc = cfg.hasTracerColor and cfg.tracerColor or activeBoxColor
            EspState.SetLine(g.Tracer, true, tx0, ty0, tx1, ty1, tc, 1, fadeAlpha)
            if cfg.outlineEnabled then EspState.SetLine(g.TracerOutline, true, tx0, ty0, tx1, ty1, Color3.new(0, 0, 0), 3, 0.6 * fadeAlpha)
            else g.TracerOutline.Visible = false end
        else g.Tracer.Visible = false; g.TracerOutline.Visible = false end
    elseif g.Tracer and g.Tracer.Visible then g.Tracer.Visible = false; g.TracerOutline.Visible = false end
end

local function createEntry(player)
    EspState.NextJitter = (EspState.NextJitter + 1) % 3
    return {
        Player = player, SmoothHealth = 1, FadeAlpha = 0, ArrowFade = 0,
        FrozenBox = nil, Highlight = nil, HighlightState = nil,
        Adorns = {}, AdornState = {}, Drawings = hasDrawing and {} or nil,
        GuiLabels = nil, GuiState = nil, GuiEsp = nil, GuiBoxMode = "None",
        MainHidden = true, ArrowsHidden = true, BoxMode = "None",
        LastVisCheck = 0, ForceVisCheck = true, CachedVisible = true,
        VisJitter = EspState.NextJitter, ChamScore = math.huge, ChamChar = nil, ChamFade = 0,
        PlayerConns = {},
        Cache = { Character = nil, Humanoid = nil, Root = nil, Head = nil, Tool = nil,
                  BodyParts = {}, Bones = nil, BoneParts0 = {}, BoneParts1 = {}, Dirty = true, Conns = {} },
    }
end

local function hideDrawings(entry)
    entry.GuiBoxMode = "None"
    if entry.GuiEsp and entry.GuiEsp.MainRoot and entry.GuiEsp.MainRoot.Visible then entry.GuiEsp.MainRoot.Visible = false end
    EspState.HideMainGuiLabels(entry)
    if not entry.MainHidden then
        entry.MainHidden = true; entry.BoxMode = "None"
        local d = entry.Drawings
        if d then
            if d.BoxFill then d.BoxFill.Visible = false end
            if d.BoxOutline then d.BoxOutline.Visible = false end
            if d.Box then d.Box.Visible = false end
            if d.HealthOutline then d.HealthOutline.Visible = false end
            if d.HealthFill then d.HealthFill.Visible = false end
            if d.HealthText then d.HealthText.Visible = false end
            if d.NameLabel then d.NameLabel.Visible = false end
            if d.BottomLabel then d.BottomLabel.Visible = false end
            if d.DistLabel then d.DistLabel.Visible = false end
            if d.FlagsLabel then d.FlagsLabel.Visible = false end
            if d.TracerOutline then d.TracerOutline.Visible = false end
            if d.Tracer then d.Tracer.Visible = false end
            if d.HeadDotOutline then d.HeadDotOutline.Visible = false end
            if d.HeadDot then d.HeadDot.Visible = false end
            if d.LookLine then d.LookLine.Visible = false end
            if d.Corners then for i = 1, 8 do d.Corners[i].Visible = false; d.CornerOutlines[i].Visible = false end end
            if d.Lines3D then for i = 1, 12 do d.Lines3D[i].Visible = false end end
            if d.Skeleton then for i = 1, #d.Skeleton do d.Skeleton[i].Visible = false end end
        end
    end
end

local function removeHighlight(entry)
    if entry.Highlight then pcall(function() entry.Highlight:Destroy() end); entry.Highlight = nil end
    entry.HighlightState = nil
end

local function hideArrows(entry)
    if entry.GuiEsp and entry.GuiEsp.ArrowRoot and entry.GuiEsp.ArrowRoot.Visible then entry.GuiEsp.ArrowRoot.Visible = false end
    EspState.HideArrowGuiLabels(entry)
    if entry.ArrowsHidden then return end
    entry.ArrowsHidden = true
    local d = entry.Drawings; if not d then return end
    if d.Arrow then d.Arrow.Visible = false end
    if d.ArrowOutline then d.ArrowOutline.Visible = false end
    if d.ArrowName then d.ArrowName.Visible = false end
    if d.ArrowDist then d.ArrowDist.Visible = false end
    if d.ArrowHealthBg then d.ArrowHealthBg.Visible = false end
    if d.ArrowHealthFill then d.ArrowHealthFill.Visible = false end
end

local function removeAdorns(entry)
    for part, adorn in pairs(entry.Adorns) do
        pcall(function() adorn:Destroy() end)
        entry.Adorns[part] = nil; entry.AdornState[adorn] = nil
    end
end

EspState.ClearCharacterCache = function(entry)
    local cache = entry.Cache; if not cache then return end
    for i = #cache.Conns, 1, -1 do safeDisconnect(cache.Conns[i]); cache.Conns[i] = nil end
    cache.Character = nil; cache.Humanoid = nil; cache.Root = nil; cache.Head = nil; cache.Tool = nil; cache.Bones = nil
    table.clear(cache.BodyParts); table.clear(cache.BoneParts0); table.clear(cache.BoneParts1); cache.Dirty = true
end

local function releasePlayer(player)
    local entry = EspState.Entries[player]; if not entry then return end
    EspState.Entries[player] = nil
    for i = #entry.PlayerConns, 1, -1 do safeDisconnect(entry.PlayerConns[i]); entry.PlayerConns[i] = nil end
    EspState.ClearCharacterCache(entry)
    removeHighlight(entry); removeAdorns(entry); EspState.DestroyGuiEsp(entry)
    local gl = entry.GuiLabels
    if gl then for _, obj in pairs(gl) do if typeof(obj) == "Instance" then pcall(function() obj:Destroy() end) end end; entry.GuiLabels = nil end
    local d = entry.Drawings
    if d then
        safeRemoveDrawing(d.BoxFill); safeRemoveDrawing(d.BoxOutline); safeRemoveDrawing(d.Box)
        safeRemoveDrawing(d.HealthOutline); safeRemoveDrawing(d.HealthFill); safeRemoveDrawing(d.HealthText)
        safeRemoveDrawing(d.NameLabel); safeRemoveDrawing(d.BottomLabel); safeRemoveDrawing(d.DistLabel); safeRemoveDrawing(d.FlagsLabel)
        safeRemoveDrawing(d.TracerOutline); safeRemoveDrawing(d.Tracer); safeRemoveDrawing(d.HeadDotOutline); safeRemoveDrawing(d.HeadDot)
        safeRemoveDrawing(d.LookLine); safeRemoveDrawing(d.ArrowOutline); safeRemoveDrawing(d.Arrow); safeRemoveDrawing(d.ArrowName)
        safeRemoveDrawing(d.ArrowDist); safeRemoveDrawing(d.ArrowHealthBg); safeRemoveDrawing(d.ArrowHealthFill)
        if d.Corners then for i = 1, 8 do safeRemoveDrawing(d.Corners[i]); safeRemoveDrawing(d.CornerOutlines[i]) end end
        if d.Lines3D then for i = 1, 12 do safeRemoveDrawing(d.Lines3D[i]) end end
        if d.Skeleton then for i = 1, #d.Skeleton do safeRemoveDrawing(d.Skeleton[i]) end end
    end
end

local function registerPlayer(player)
    if player == LocalPlayer or EspState.Entries[player] then return end
    local entry = createEntry(player)
    EspState.Entries[player] = entry
    table.insert(entry.PlayerConns, Library._internal.connect(player.CharacterAdded, function()
        EspState.ClearCharacterCache(entry); entry.ForceVisCheck = true; entry.FrozenBox = nil; entry.SmoothHealth = 1; entry.FadeAlpha = 0
    end))
    table.insert(entry.PlayerConns, Library._internal.connect(player.CharacterRemoving, function(char)
        if entry.Cache.Character == char then EspState.ClearCharacterCache(entry) end
        removeAdorns(entry)
        if not getFlag("
--#region Shims for veil-compat
if not Library.IsMenuGuiVisible then
    function Library:IsMenuGuiVisible()
        return self._currentWindow ~= nil and self._currentWindow:IsVisible()
    end
end
Library.LoadingConfig = Library.LoadingConfig or false
local function Notify(text, dur, color)
    if Library.Notify then Library:Notify(text, dur, color) else print("[veil.cc]", text) end
end
--#endregion

--#region ESP Engine
local hasDrawing = typeof(Drawing) == "table" and typeof(Drawing.new) == "function"
if not hasDrawing then
    Notify("Drawing unavailable (chams only)", 4, Library._internal.theme().accent)
end

local BOX_CORNERS = {
    Vector3.new(-0.5, -0.5, -0.5), Vector3.new(0.5, -0.5, -0.5),
    Vector3.new(-0.5, 0.5, -0.5), Vector3.new(0.5, 0.5, -0.5),
    Vector3.new(-0.5, -0.5, 0.5), Vector3.new(0.5, -0.5, 0.5),
    Vector3.new(-0.5, 0.5, 0.5), Vector3.new(0.5, 0.5, 0.5),
}
local BOX_3D_EDGES = {
    { 1, 2 }, { 2, 4 }, { 4, 3 }, { 3, 1 },
    { 5, 6 }, { 6, 8 }, { 8, 7 }, { 7, 5 },
    { 1, 5 }, { 2, 6 }, { 3, 7 }, { 4, 8 },
}
local R15_BONES = {
    { "Head", "UpperTorso", 0, 0.42 }, { "UpperTorso", "LowerTorso", 0.42, -0.25 },
    { "UpperTorso", "LeftUpperArm", 0.42, 0.35 }, { "LeftUpperArm", "LeftLowerArm", 0.35, 0.35 },
    { "LeftLowerArm", "LeftHand", 0.35, 0 }, { "UpperTorso", "RightUpperArm", 0.42, 0.35 },
    { "RightUpperArm", "RightLowerArm", 0.35, 0.35 }, { "RightLowerArm", "RightHand", 0.35, 0 },
    { "LowerTorso", "LeftUpperLeg", -0.25, 0.35 }, { "LeftUpperLeg", "LeftLowerLeg", 0.35, 0.35 },
    { "LeftLowerLeg", "LeftFoot", 0.35, 0 }, { "LowerTorso", "RightUpperLeg", -0.25, 0.35 },
    { "RightUpperLeg", "RightLowerLeg", 0.35, 0.35 }, { "RightLowerLeg", "RightFoot", 0.35, 0 },
}
local R6_BONES = {
    { "Head", "Torso", 0, 0.4 }, { "Torso", "Torso", 0.4, -0.38 },
    { "Torso", "Left Arm", 0.4, 0.35 }, { "Left Arm", "Left Arm", 0.35, -0.42 },
    { "Torso", "Right Arm", 0.4, 0.35 }, { "Right Arm", "Right Arm", 0.35, -0.42 },
    { "Torso", "Left Leg", -0.38, 0.38 }, { "Left Leg", "Left Leg", 0.38, -0.45 },
    { "Torso", "Right Leg", -0.38, 0.38 }, { "Right Leg", "Right Leg", 0.38, -0.45 },
}

local EspState = {
    Entries = {}, Connections = {}, Active = true,
    WasEnabled = false, UseGuiLayer = false, PrevUseGuiLayer = false,
    AdornFolder = nil, TextGui = nil, RayParams = nil,
    ExcludeList = { nil, nil }, ChamCandidates = {}, HighlightCap = 30,
    NextJitter = 0, HudRects = {}, HudRectCount = 0,
    ArrowCfg = {}, FrameCfg = {},
    Cam = { px = 0, py = 0, pz = 0, r00 = 1, r01 = 0, r02 = 0, r10 = 0, r11 = 1, r12 = 0, r20 = 0, r21 = 0, r22 = 1,
            vpX = 1920, vpY = 1080, halfVpX = 960, halfVpY = 540, focalY = 1000 },
    ScratchX = table.create(8, 0), ScratchY = table.create(8, 0), ScratchZ = table.create(8, 0),
    Scratch3DX = table.create(8, 0), Scratch3DY = table.create(8, 0), Scratch3DZ = table.create(8, 0),
}
do
    local rp = RaycastParams.new()
    rp.FilterType = Enum.RaycastFilterType.Exclude
    rp.IgnoreWater = true
    rp.RespectCanCollide = true
    EspState.RayParams = rp
end

local function safeFontEnum(enumFont)
    local ok, f = pcall(function() return Font.fromEnum(enumFont) end)
    if ok and f then return f end
    return Library.Font
end

local GUI_FONT_CACHE = {
    ["Smallest Pixel"] = Library.Font,
    ["Tahoma"] = Library.TahomaFont or safeFontEnum(Enum.Font.SourceSans),
    ["Gotham Bold"] = safeFontEnum(Enum.Font.GothamBold),
}

local function resolveFontKind(fontName)
    local key = normalizeEspFont(fontName)
    return true, GUI_FONT_CACHE[key] or Library.Font, nil
end

local function ensureTextGui()
    if EspState.TextGui and EspState.TextGui.Parent then return EspState.TextGui end
    local gui = Instance.new("ScreenGui")
    gui.Name = "\0"; gui.IgnoreGuiInset = true; gui.ResetOnSpawn = false
    gui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling; gui.DisplayOrder = 2
    gui.Parent = gethui(); EspState.TextGui = gui
    return gui
end

local function createGuiLabel(parent)
    local lbl = Instance.new("TextLabel")
    lbl.Name = "\0"; lbl.BackgroundTransparency = 1; lbl.BorderSizePixel = 0
    lbl.Size = UDim2.fromOffset(0, 0); lbl.AutomaticSize = Enum.AutomaticSize.XY
    lbl.Visible = false; lbl.ZIndex = 5; lbl.FontFace = Library.Font; lbl.TextSize = 10
    lbl.Parent = parent
    local stroke = Instance.new("UIStroke")
    stroke.Name = "\0"; stroke.Color = Color3.new(0, 0, 0); stroke.Thickness = 1
    stroke.LineJoinMode = Enum.LineJoinMode.Miter; stroke.Parent = lbl
    return lbl, stroke
end

EspState.EnsureGuiLabel = function(entry, key)
    local textGui = ensureTextGui()
    local gl = entry.GuiLabels
    if not gl then gl = {}; entry.GuiLabels = gl end
    local lbl = gl[key]
    local strokeKey = key .. "Stroke"
    if not lbl or lbl.Parent ~= textGui then
        if lbl then pcall(function() lbl:Destroy() end) end
        local newLbl, newStroke = createGuiLabel(textGui)
        gl[key] = newLbl; gl[strokeKey] = newStroke; lbl = newLbl
        if entry.GuiState then entry.GuiState[key] = nil end
    end
    return lbl, gl[strokeKey]
end

EspState.HideGuiLabel = function(entry, key)
    local gl = entry.GuiLabels
    if gl and gl[key] and gl[key].Visible then gl[key].Visible = false end
end

EspState.EstimateTextSize = function(text, size)
    local lines = 1; local maxChars = 0; local curChars = 0
    for i = 1, #text do
        if string.byte(text, i) == 10 then
            lines = lines + 1
            if curChars > maxChars then maxChars = curChars end
            curChars = 0
        else curChars = curChars + 1 end
    end
    if curChars > maxChars then maxChars = curChars end
    return maxChars * size * 0.55, lines * size
end

EspState.GetTextCache = function(entry, guiKey)
    local tcs = entry.TextCache
    if not tcs then tcs = {}; entry.TextCache = tcs end
    local tc = tcs[guiKey]
    if not tc then tc = {}; tcs[guiKey] = tc end
    return tc
end

EspState.MeasureEspText = function(entry, guiKey, drawObj, text, size, fontName)
    local isGui, guiFont, drawFont = resolveFontKind(fontName)
    local tc = EspState.GetTextCache(entry, guiKey)
    if isGui or not drawObj then
        local guiObj = EspState.EnsureGuiLabel(entry, guiKey)
        local gStates = entry.GuiState; if not gStates then gStates = {}; entry.GuiState = gStates end
        local st = gStates[guiKey]; if not st then st = {}; gStates[guiKey] = st end
        if st.Text ~= text then guiObj.Text = text; st.Text = text end
        if st.Font ~= guiFont then guiObj.FontFace = guiFont; st.Font = guiFont end
        if st.Size ~= size then guiObj.TextSize = size; st.Size = size end
        local bounds = guiObj.TextBounds
        if bounds and bounds.X > 0 and bounds.Y > 0 then
            tc.Text = text; tc.Size = size; tc.Font = guiFont; tc.W = bounds.X; tc.H = bounds.Y
            return bounds.X, bounds.Y
        end
        if tc.Text == text and tc.Size == size and tc.Font == guiFont and tc.W and tc.W > 0 then
            return tc.W, tc.H
        end
        return EspState.EstimateTextSize(text, size)
    else
        local fontId = drawFont or 0
        drawObj.Text = text; drawObj.Size = size; drawObj.Font = fontId
        local bounds = drawObj.TextBounds
        if bounds and bounds.X > 0 then
            local tw = bounds.X; local th = (bounds.Y > 0) and bounds.Y or size
            tc.Text = text; tc.Size = size; tc.Font = fontId; tc.W = tw; tc.H = th
            return tw, th
        end
        if tc.Text == text and tc.Size == size and tc.Font == fontId and tc.W and tc.W > 0 then
            return tc.W, tc.H
        end
        local estW, estH = EspState.EstimateTextSize(text, size)
        if bounds and bounds.Y > 0 then estH = bounds.Y end
        return estW, estH
    end
end

local function renderEspText(entry, guiKey, drawObj, text, posX, posY, size, color, alpha, fontName, outline, anchorX, anchorY)
    local isGui, guiFont, drawFont = resolveFontKind(fontName)
    local tc = EspState.GetTextCache(entry, guiKey)
    if isGui or not drawObj then
        if drawObj and drawObj.Visible then drawObj.Visible = false end
        local guiObj, guiStroke = EspState.EnsureGuiLabel(entry, guiKey)
        local gStates = entry.GuiState; if not gStates then gStates = {}; entry.GuiState = gStates end
        local st = gStates[guiKey]; if not st then st = {}; gStates[guiKey] = st end
        local px = math.floor(posX + 0.5); local py = math.floor(posY + 0.5)
        local trans = 1 - alpha
        if st.Text ~= text then guiObj.Text = text; st.Text = text end
        if st.Font ~= guiFont then guiObj.FontFace = guiFont; st.Font = guiFont end
        if st.Size ~= size then guiObj.TextSize = size; st.Size = size end
        if st.Color ~= color then guiObj.TextColor3 = color; st.Color = color end
        if st.Trans ~= trans then guiObj.TextTransparency = trans; st.Trans = trans end
        if st.AnchorX ~= anchorX or st.AnchorY ~= anchorY then
            guiObj.AnchorPoint = Vector2.new(anchorX, anchorY)
            guiObj.TextXAlignment = anchorX == 0.5 and Enum.TextXAlignment.Center or (anchorX == 1 and Enum.TextXAlignment.Right or Enum.TextXAlignment.Left)
            guiObj.TextYAlignment = anchorY == 1 and Enum.TextYAlignment.Bottom or (anchorY == 0.5 and Enum.TextYAlignment.Center or Enum.TextYAlignment.Top)
            st.AnchorX = anchorX; st.AnchorY = anchorY
        end
        if st.PosX ~= px or st.PosY ~= py then guiObj.Position = UDim2.fromOffset(px, py); st.PosX = px; st.PosY = py end
        if guiStroke then
            if st.Outline ~= outline then guiStroke.Enabled = outline; st.Outline = outline end
            if st.TransStroke ~= trans then guiStroke.Transparency = trans; st.TransStroke = trans end
        end
        if not guiObj.Visible then guiObj.Visible = true end
        local bounds = guiObj.TextBounds
        if bounds and bounds.X > 0 and bounds.Y > 0 then
            tc.Text = text; tc.Size = size; tc.Font = guiFont; tc.W = bounds.X; tc.H = bounds.Y
            return bounds.X, bounds.Y
        end
        if tc.Text == text and tc.Size == size and tc.Font == guiFont and tc.W and tc.W > 0 then
            return tc.W, tc.H
        end
        return EspState.EstimateTextSize(text, size)
    else
        EspState.HideGuiLabel(entry, guiKey)
        local fontId = drawFont or 0
        drawObj.Text = text; drawObj.Size = size; drawObj.Font = fontId
        drawObj.Color = color; drawObj.Transparency = alpha; drawObj.Outline = outline
        drawObj.Center = (anchorX == 0.5)
        local bounds = drawObj.TextBounds
        local tw, th
        if bounds and bounds.X > 0 then
            tw = bounds.X; th = (bounds.Y > 0) and bounds.Y or size
            tc.Text = text; tc.Size = size; tc.Font = fontId; tc.W = tw; tc.H = th
        elseif tc.Text == text and tc.Size == size and tc.Font == fontId and tc.W and tc.W > 0 then
            tw, th = tc.W, tc.H
        else
            tw, th = EspState.EstimateTextSize(text, size)
            if bounds and bounds.Y > 0 then th = bounds.Y end
        end
        local drawX = posX; local drawY = posY
        if anchorX == 1 then drawX = posX - tw end
        if anchorY == 1 then drawY = posY - th elseif anchorY == 0.5 then drawY = posY - th * 0.5 end
        local px = math.floor(drawX + 0.5); local py = math.floor(drawY + 0.5)
        if EspState.HudRectCount > 0 and EspState.RectOverlapsHud(px, py, tw, th, 1) then
            drawObj.Visible = false
        else
            drawObj.Position = Vector2.new(px, py); drawObj.Visible = true
        end
        return tw, th
    end
end

EspState.IsGuiHierarchyVisible = function(inst, root)
    local cur = inst
    while cur and cur ~= root do
        if cur:IsA("GuiObject") and not cur.Visible then return false end
        cur = cur.Parent
    end
    return cur == root
end

EspState.PushHudRect = function(x, y, w, h)
    local idx = EspState.HudRectCount + 1
    EspState.HudRectCount = idx
    local rect = EspState.HudRects[idx]
    if not rect then rect = {}; EspState.HudRects[idx] = rect end
    rect.x1 = x; rect.y1 = y; rect.x2 = x + w; rect.y2 = y + h
end

EspState.UpdateHudRects = function()
    EspState.HudRectCount = 0
    local holder = Library and Library._gui
    if not holder or not holder.Parent then return end
    local inset = GuiService:GetGuiInset()
    local offsetX, offsetY = inset.X, inset.Y
    for _, child in ipairs(holder:GetChildren()) do
        if child:IsA("GuiObject") and child.Visible and child.AbsoluteSize.X > 1 and child.AbsoluteSize.Y > 1 then
            local pos = child.AbsolutePosition
            EspState.PushHudRect(pos.X + offsetX, pos.Y + offsetY, child.AbsoluteSize.X, child.AbsoluteSize.Y)
        end
    end
end

EspState.RectOverlapsHud = function(x, y, w, h, pad)
    local count = EspState.HudRectCount; if count <= 0 then return false end
    local p = pad or 0
    local x1, y1 = x - p, y - p; local x2, y2 = x + w + p, y + h + p
    local rects = EspState.HudRects
    for i = 1, count do
        local r = rects[i]
        if x1 < r.x2 and x2 > r.x1 and y1 < r.y2 and y2 > r.y1 then return true end
    end
    return false
end

EspState.SegmentHitsRect = function(x0, y0, x1, y1, rx1, ry1, rx2, ry2)
    local dx = x1 - x0; local dy = y1 - y0
    local t0, t1 = 0, 1
    local p, q, r
    p = -dx; q = x0 - rx1
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    p = dx; q = rx2 - x0
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    p = -dy; q = y0 - ry1
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    p = dy; q = ry2 - y0
    if p == 0 then if q < 0 then return false end
    else r = q / p; if p < 0 then if r > t1 then return false end; if r > t0 then t0 = r end
        else if r < t0 then return false end; if r < t1 then t1 = r end end end
    return t0 <= t1
end

EspState.SegmentOverlapsHud = function(x0, y0, x1, y1, pad)
    local count = EspState.HudRectCount; if count <= 0 then return false end
    local p = pad or 0
    local minX = math.min(x0, x1) - p; local maxX = math.max(x0, x1) + p
    local minY = math.min(y0, y1) - p; local maxY = math.max(y0, y1) + p
    local rects = EspState.HudRects
    for i = 1, count do
        local r = rects[i]
        if minX < r.x2 and maxX > r.x1 and minY < r.y2 and maxY > r.y1 then
            if EspState.SegmentHitsRect(x0, y0, x1, y1, r.x1 - p, r.y1 - p, r.x2 + p, r.y2 + p) then
                return true
            end
        end
    end
    return false
end

EspState.SetLine = function(lineObj, isGui, x0, y0, x1, y1, color, thick, alpha)
    if not isGui then
        if EspState.HudRectCount > 0 and EspState.SegmentOverlapsHud(x0, y0, x1, y1, 1) then
            lineObj.Visible = false; return
        end
        lineObj.From = Vector2.new(x0, y0); lineObj.To = Vector2.new(x1, y1)
        lineObj.Color = color; lineObj.Thickness = thick; lineObj.Transparency = alpha; lineObj.Visible = true
        return
    end
    local ldx = x1 - x0; local ldy = y1 - y0
    local dist = math.sqrt(ldx * ldx + ldy * ldy)
    lineObj.Position = UDim2.fromOffset(math.floor((x0 + x1) * 0.5 + 0.5), math.floor((y0 + y1) * 0.5 + 0.5))
    lineObj.Size = UDim2.fromOffset(math.max(1, math.floor(dist + 0.5)), math.max(1, math.floor(thick + 0.5)))
    lineObj.Rotation = math.deg(math.atan2(ldy, ldx))
    lineObj.BackgroundColor3 = color; lineObj.BackgroundTransparency = 1 - alpha; lineObj.Visible = true
end

local function makeProjector(camera, viewport)
    if not camera or not viewport or viewport.X <= 1 or viewport.Y <= 1 then
        return function() return Vector3.new(0, 0, -1), false end, 0
    end
    local px, py, pz, r00, r01, r02, r10, r11, r12, r20, r21, r22 = camera.CFrame:GetComponents()
    local vy = viewport.Y
    local halfFov = math.rad(math.clamp(camera.FieldOfView * 0.5, 0.5, 89.5))
    local f = (vy * 0.5) / math.tan(halfFov)
    local cx = viewport.X * 0.5; local cy = vy * 0.5
    local vxMax, vyMax = viewport.X, vy
    return function(pos)
        local rx = pos.X - px; local ry = pos.Y - py; local rz = pos.Z - pz
        local depth = -(rx * r02 + ry * r12 + rz * r22)
        if depth <= 0.001 then
            local sx = cx + (rx * r00 + ry * r10 + rz * r20) * (f / math.max(math.abs(depth), 0.001))
            local sy = cy - (rx * r01 + ry * r11 + rz * r21) * (f / math.max(math.abs(depth), 0.001))
            return Vector3.new(sx, sy, depth), false
        end
        local inv = f / depth
        local sx = cx + (rx * r00 + ry * r10 + rz * r20) * inv
        local sy = cy - (rx * r01 + ry * r11 + rz * r21) * inv
        local onScreen = sx >= 0 and sx <= vxMax and sy >= 0 and sy <= vyMax
        return Vector3.new(sx, sy, depth), onScreen
    end, f
end

local function fovToPixels(camera, fovDegrees)
    local camFov = camera.FieldOfView
    if camFov <= 0 then return 0 end
    local focalY = (camera.ViewportSize.Y * 0.5) / math.tan(math.rad(math.min(camFov * 0.5, 89.5)))
    return focalY * math.tan(math.rad(math.min(fovDegrees * 0.5, 89.5)))
end

local function getFlag(name, fallback)
    local val = Library.Flags[name]
    if val == nil then return fallback end
    return val
end

local function getColorFlag(name, fallbackColor, fallbackAlpha)
    local data = Library.Flags[name]
    if typeof(data) == "table" and data.Color then
        local alpha = data.Alpha ~= nil and data.Alpha or (fallbackAlpha or 0)
        return data.Color, math.clamp(1 - alpha, 0, 1)
    end
    return fallbackColor, fallbackAlpha ~= nil and math.clamp(1 - fallbackAlpha, 0, 1) or 1
end

local function newDrawing(kind, props)
    local obj = Drawing.new(kind)
    for k, v in pairs(props) do obj[k] = v end
    return obj
end

local function safeRemoveDrawing(obj)
    if obj then pcall(function() obj.Visible = false; obj:Remove() end) end
end

local function safeDisconnect(conn)
    if conn and conn.Connected then conn:Disconnect() end
end

EspState.EnsureBoxGroup = function(d)
    if not d.Box then
        d.BoxOutline = newDrawing("Square", { Visible = false, Filled = false, Color = Color3.new(0, 0, 0), Thickness = 3, Transparency = 1, ZIndex = 6 })
        d.Box = newDrawing("Square", { Visible = false, Filled = false, Thickness = 1, Transparency = 1, ZIndex = 7 })
    end
end

EspState.EnsureBoxFill = function(d)
    if not d.BoxFill then
        d.BoxFill = newDrawing("Square", { Visible = false, Filled = true, Thickness = 0, Transparency = 0.15, ZIndex = 1 })
    end
end

EspState.EnsureCornerGroup = function(d)
    if not d.Corners then
        local corners = table.create(8); local cornerOutlines = table.create(8)
        for i = 1, 8 do cornerOutlines[i] = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(0, 0, 0), Thickness = 0, Transparency = 1, ZIndex = 6 }) end
        for i = 1, 8 do corners[i] = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(1, 1, 1), Thickness = 0, Transparency = 1, ZIndex = 7 }) end
        d.Corners = corners; d.CornerOutlines = cornerOutlines
    end
end

EspState.Ensure3DGroup = function(d)
    if not d.Lines3D then
        local lines3D = table.create(12)
        for i = 1, 12 do lines3D[i] = newDrawing("Line", { Visible = false, Color = Color3.new(1, 1, 1), Thickness = 1, Transparency = 1, ZIndex = 5 }) end
        d.Lines3D = lines3D
    end
end

EspState.EnsureHealthGroup = function(d)
    if not d.HealthFill then
        d.HealthOutline = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(0, 0, 0), Thickness = 0, Transparency = 1, ZIndex = 8 })
        d.HealthFill = newDrawing("Square", { Visible = false, Filled = true, Thickness = 0, Transparency = 1, ZIndex = 9 })
    end
end

EspState.EnsureTextDrawings = function(d, key)
    if not d[key] then
        local cfg = { Visible = false, Center = (key ~= "FlagsLabel"), Outline = true, OutlineColor = Color3.new(0, 0, 0), Size = 10, Color = Color3.new(1, 1, 1), Transparency = 1, ZIndex = 15 }
        if key == "FlagsLabel" then cfg.Color = Color3.fromRGB(220, 220, 220); cfg.Size = 9
        elseif key == "DistLabel" then cfg.Color = Color3.fromRGB(185, 185, 185); cfg.Size = 9
        elseif key == "ArrowName" then cfg.Color = Color3.fromRGB(235, 235, 235); cfg.Size = 9
        elseif key == "ArrowDist" then cfg.Color = Color3.fromRGB(200, 200, 200); cfg.Size = 9 end
        d[key] = newDrawing("Text", cfg)
    end
    return d[key]
end

EspState.EnsureSkeletonGroup = function(d)
    if not d.Skeleton then
        local skeleton = table.create(#R15_BONES)
        for i = 1, #R15_BONES do skeleton[i] = newDrawing("Line", { Visible = false, Color = Color3.new(1, 1, 1), Thickness = 1, Transparency = 1, ZIndex = 4 }) end
        d.Skeleton = skeleton
    end
end

EspState.EnsureTracerGroup = function(d)
    if not d.Tracer then
        d.TracerOutline = newDrawing("Line", { Visible = false, Color = Color3.new(0, 0, 0), Thickness = 3, Transparency = 1, ZIndex = 2 })
        d.Tracer = newDrawing("Line", { Visible = false, Thickness = 1, Transparency = 1, ZIndex = 3 })
    end
end

EspState.EnsureHeadDotGroup = function(d)
    if not d.HeadDot then
        d.HeadDotOutline = newDrawing("Circle", { Visible = false, Filled = false, Color = Color3.new(0, 0, 0), Thickness = 2, NumSides = 18, Transparency = 1, ZIndex = 9 })
        d.HeadDot = newDrawing("Circle", { Visible = false, Filled = true, NumSides = 18, Transparency = 1, ZIndex = 10 })
    end
end

EspState.EnsureLookGroup = function(d)
    if not d.LookLine then
        d.LookLine = newDrawing("Line", { Visible = false, Thickness = 1, Transparency = 1, ZIndex = 4 })
    end
end

EspState.EnsureArrowGroup = function(d)
    if not d.Arrow then
        d.ArrowOutline = newDrawing("Triangle", { Visible = false, Filled = false, Color = Color3.new(0, 0, 0), Thickness = 2, Transparency = 1, ZIndex = 10 })
        d.Arrow = newDrawing("Triangle", { Visible = false, Filled = true, Transparency = 1, ZIndex = 11 })
        d.ArrowHealthBg = newDrawing("Square", { Visible = false, Filled = true, Color = Color3.new(0, 0, 0), Thickness = 0, Transparency = 1, ZIndex = 11 })
        d.ArrowHealthFill = newDrawing("Square", { Visible = false, Filled = true, Thickness = 0, Transparency = 1, ZIndex = 12 })
    end
end

EspState.EnsureGuiEsp = function(entry)
    local textGui = ensureTextGui()
    local g = entry.GuiEsp
    if not g or not g.MainRoot or g.MainRoot.Parent ~= textGui or not g.ArrowRoot or g.ArrowRoot.Parent ~= textGui then
        if g then
            if g.MainRoot then pcall(function() g.MainRoot:Destroy() end) end
            if g.ArrowRoot then pcall(function() g.ArrowRoot:Destroy() end) end
        end
        local mainRoot = Instance.new("Frame")
        mainRoot.Name = "\0"; mainRoot.Size = UDim2.fromScale(1, 1); mainRoot.BackgroundTransparency = 1
        mainRoot.BorderSizePixel = 0; mainRoot.ZIndex = 1; mainRoot.Visible = false; mainRoot.Parent = textGui
        local arrowRoot = Instance.new("Frame")
        arrowRoot.Name = "\0"; arrowRoot.Size = UDim2.fromScale(1, 1); arrowRoot.BackgroundTransparency = 1
        arrowRoot.BorderSizePixel = 0; arrowRoot.ZIndex = 2; arrowRoot.Visible = false; arrowRoot.Parent = textGui
        g = { MainRoot = mainRoot, ArrowRoot = arrowRoot }
        entry.GuiEsp = g; entry.GuiBoxMode = "None"
    end
    return g
end

EspState.EnsureGuiBoxFill = function(g)
    if not g.BoxFill then
        local boxFill = Instance.new("Frame")
        boxFill.Name = "\0"; boxFill.BorderSizePixel = 0; boxFill.ZIndex = 1; boxFill.Visible = false; boxFill.Parent = g.MainRoot
        g.BoxFill = boxFill
    end
end

EspState.EnsureGuiBox = function(g)
    if not g.BoxBorder then
        local boxBorder = Instance.new("Frame")
        boxBorder.Name = "\0"; boxBorder.BackgroundTransparency = 1; boxBorder.BorderSizePixel = 0; boxBorder.ZIndex = 2
        boxBorder.Visible = false; boxBorder.Parent = g.MainRoot
        local boxOutStroke = Instance.new("UIStroke")
        boxOutStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; boxOutStroke.LineJoinMode = Enum.LineJoinMode.Miter
        boxOutStroke.Color = Color3.new(0, 0, 0); boxOutStroke.Thickness = 1; boxOutStroke.Parent = boxBorder
        local boxInner = Instance.new("Frame")
        boxInner.Name = "\0"; boxInner.BackgroundTransparency = 1; boxInner.BorderSizePixel = 0; boxInner.ZIndex = 2; boxInner.Parent = boxBorder
        local boxStroke = Instance.new("UIStroke")
        boxStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; boxStroke.LineJoinMode = Enum.LineJoinMode.Miter; boxStroke.Parent = boxInner
        local boxInnerOut = Instance.new("Frame")
        boxInnerOut.Name = "\0"; boxInnerOut.BackgroundTransparency = 1; boxInnerOut.BorderSizePixel = 0; boxInnerOut.ZIndex = 2; boxInnerOut.Parent = boxBorder
        local boxInnerOutStroke = Instance.new("UIStroke")
        boxInnerOutStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; boxInnerOutStroke.LineJoinMode = Enum.LineJoinMode.Miter
        boxInnerOutStroke.Color = Color3.new(0, 0, 0); boxInnerOutStroke.Thickness = 1; boxInnerOutStroke.Parent = boxInnerOut
        g.BoxBorder = boxBorder; g.BoxOutStroke = boxOutStroke; g.BoxInner = boxInner; g.BoxStroke = boxStroke
        g.BoxInnerOut = boxInnerOut; g.BoxInnerOutStroke = boxInnerOutStroke
    end
end

EspState.EnsureGuiCorners = function(g)
    if not g.Corners then
        local corners = table.create(8); local outs = table.create(8)
        for i = 1, 8 do
            local out = Instance.new("Frame")
            out.Name = "\0"; out.BorderSizePixel = 0; out.BackgroundColor3 = Color3.new(0, 0, 0)
            out.ZIndex = 2; out.Visible = false; out.Parent = g.MainRoot; outs[i] = out
        end
        for i = 1, 8 do
            local seg = Instance.new("Frame")
            seg.Name = "\0"; seg.BorderSizePixel = 0; seg.ZIndex = 3; seg.Visible = false; seg.Parent = g.MainRoot; corners[i] = seg
        end
        g.CornerOuts = outs; g.Corners = corners
    end
end

EspState.EnsureGui3D = function(g)
    if not g.Lines3D then
        local lines3D = table.create(12)
        for i = 1, 12 do
            local ln = Instance.new("Frame")
            ln.Name = "\0"; ln.AnchorPoint = Vector2.new(0.5, 0.5); ln.BorderSizePixel = 0; ln.ZIndex = 2; ln.Visible = false
            ln.Parent = g.MainRoot; lines3D[i] = ln
        end
        g.Lines3D = lines3D
    end
end

EspState.EnsureGuiHealth = function(g)
    if not g.HpBg then
        local hpBg = Instance.new("Frame")
        hpBg.Name = "\0"; hpBg.BorderSizePixel = 0; hpBg.BackgroundColor3 = Color3.new(0, 0, 0)
        hpBg.ZIndex = 3; hpBg.Visible = false; hpBg.Parent = g.MainRoot
        local hpFill = Instance.new("Frame")
        hpFill.Name = "\0"; hpFill.BorderSizePixel = 0; hpFill.ZIndex = 4; hpFill.Parent = hpBg
        g.HpBg = hpBg; g.HpFill = hpFill
    end
end

EspState.EnsureGuiSkeleton = function(g)
    if not g.Skeleton then
        local skel = table.create(#R15_BONES)
        for i = 1, #R15_BONES do
            local ln = Instance.new("Frame")
            ln.Name = "\0"; ln.AnchorPoint = Vector2.new(0.5, 0.5); ln.BorderSizePixel = 0; ln.ZIndex = 2; ln.Visible = false
            ln.Parent = g.MainRoot; skel[i] = ln
        end
        g.Skeleton = skel
    end
end

EspState.EnsureGuiTracer = function(g)
    if not g.Tracer then
        local trOut = Instance.new("Frame")
        trOut.Name = "\0"; trOut.AnchorPoint = Vector2.new(0.5, 0.5); trOut.BorderSizePixel = 0
        trOut.BackgroundColor3 = Color3.new(0, 0, 0); trOut.ZIndex = 2; trOut.Visible = false; trOut.Parent = g.MainRoot
        local tr = Instance.new("Frame")
        tr.Name = "\0"; tr.AnchorPoint = Vector2.new(0.5, 0.5); tr.BorderSizePixel = 0; tr.ZIndex = 3; tr.Visible = false; tr.Parent = g.MainRoot
        g.TracerOutline = trOut; g.Tracer = tr
    end
end

EspState.EnsureGuiHeadDot = function(g)
    if not g.HeadDot then
        local headDot = Instance.new("Frame")
        headDot.Name = "\0"; headDot.AnchorPoint = Vector2.new(0.5, 0.5); headDot.BorderSizePixel = 0
        headDot.ZIndex = 3; headDot.Visible = false; headDot.Parent = g.MainRoot
        local corner = Instance.new("UICorner"); corner.CornerRadius = UDim.new(1, 0); corner.Parent = headDot
        local stroke = Instance.new("UIStroke"); stroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
        stroke.Color = Color3.new(0, 0, 0); stroke.Thickness = 1; stroke.Parent = headDot
        g.HeadDot = headDot; g.HeadDotStroke = stroke
    end
end

EspState.EnsureGuiLook = function(g)
    if not g.LookLine then
        local ln = Instance.new("Frame")
        ln.Name = "\0"; ln.AnchorPoint = Vector2.new(0.5, 0.5); ln.BorderSizePixel = 0; ln.ZIndex = 2; ln.Visible = false
        ln.Parent = g.MainRoot; g.LookLine = ln
    end
end

EspState.EnsureGuiArrow = function(g)
    if not g.ArrowContainer then
        local container = Instance.new("Frame")
        container.Name = "\0"; container.AnchorPoint = Vector2.new(0.5, 0.5); container.BackgroundTransparency = 1
        container.BorderSizePixel = 0; container.ZIndex = 2; container.Parent = g.ArrowRoot
        local outSlices = table.create(8); local fillSlices = table.create(8)
        for i = 1, 8 do
            local out = Instance.new("Frame")
            out.Name = "\0"; out.BorderSizePixel = 0; out.BackgroundColor3 = Color3.new(0, 0, 0); out.ZIndex = 1; out.Parent = container
            outSlices[i] = out
        end
        for i = 1, 8 do
            local fill = Instance.new("Frame")
            fill.Name = "\0"; fill.BorderSizePixel = 0; fill.ZIndex = 2; fill.Parent = container; fillSlices[i] = fill
        end
        local hpBg = Instance.new("Frame")
        hpBg.Name = "\0"; hpBg.BorderSizePixel = 0; hpBg.BackgroundColor3 = Color3.new(0, 0, 0); hpBg.ZIndex = 3; hpBg.Visible = false
        hpBg.Parent = g.ArrowRoot
        local hpFill = Instance.new("Frame")
        hpFill.Name = "\0"; hpFill.BorderSizePixel = 0; hpFill.ZIndex = 4; hpFill.Parent = hpBg
        g.ArrowContainer = container; g.ArrowOutSlices = outSlices; g.ArrowFillSlices = fillSlices
        g.ArrowHealthBg = hpBg; g.ArrowHealthFill = hpFill; g.ArrowLastSize = nil
    end
end

EspState.DrawGuiCornerBox = function(g, bx, by, bw, bh, color, thickness, outlineEnabled, fadeAlpha, pct)
    local t = math.max(1, math.floor(thickness + 0.5))
    local trans = 1 - fadeAlpha
    local maxLenX = math.max(1, math.floor(bw * 0.5)); local maxLenY = math.max(1, math.floor(bh * 0.5))
    local lx = math.min(maxLenX, math.max(math.min(maxLenX, 4), math.floor(bw * pct + 0.5)))
    local ly = math.min(maxLenY, math.max(math.min(maxLenY, 4), math.floor(bh * pct + 0.5)))
    local corners = g.Corners; local outs = g.CornerOuts
    local function setRect(idx, rx, ry, rw, rh, ox, oy, ow, oh)
        local seg = corners[idx]; local out = outs[idx]
        if rw <= 0 or rh <= 0 then seg.Visible = false; out.Visible = false; return end
        seg.Position = UDim2.fromOffset(rx, ry); seg.Size = UDim2.fromOffset(rw, rh)
        seg.BackgroundColor3 = color; seg.BackgroundTransparency = trans; seg.Visible = true
        if outlineEnabled then
            out.Position = UDim2.fromOffset(ox, oy); out.Size = UDim2.fromOffset(ow, oh)
            out.BackgroundTransparency = trans; out.Visible = true
        else out.Visible = false end
    end
    local vLen = math.max(0, ly - t)
    setRect(1, bx, by, lx, t, bx - 1, by - 1, lx + 2, t + 2)
    setRect(2, bx, by + t, t, vLen, bx - 1, by + t + 1, t + 2, vLen)
    setRect(3, bx + bw - lx, by, lx, t, bx + bw - lx - 1, by - 1, lx + 2, t + 2)
    setRect(4, bx + bw - t, by + t, t, vLen, bx + bw - t - 1, by + t + 1, t + 2, vLen)
    setRect(5, bx, by + bh - t, lx, t, bx - 1, by + bh - t - 1, lx + 2, t + 2)
    setRect(6, bx, by + bh - ly, t, vLen, bx - 1, by + bh - ly - 1, t + 2, vLen)
    setRect(7, bx + bw - lx, by + bh - t, lx, t, bx + bw - lx - 1, by + bh - t - 1, lx + 2, t + 2)
    setRect(8, bx + bw - t, by + bh - ly, t, vLen, bx + bw - t - 1, by + bh - ly - 1, t + 2, vLen)
end

EspState.HideMainGuiLabels = function(entry)
    local gl = entry.GuiLabels
    if gl then
        if gl.Health and gl.Health.Visible then gl.Health.Visible = false end
        if gl.Name and gl.Name.Visible then gl.Name.Visible = false end
        if gl.Bottom and gl.Bottom.Visible then gl.Bottom.Visible = false end
        if gl.Dist and gl.Dist.Visible then gl.Dist.Visible = false end
        if gl.Flags and gl.Flags.Visible then gl.Flags.Visible = false end
    end
end

EspState.HideArrowGuiLabels = function(entry)
    local gl = entry.GuiLabels
    if gl then
        if gl.ArrowName and gl.ArrowName.Visible then gl.ArrowName.Visible = false end
        if gl.ArrowDist and gl.ArrowDist.Visible then gl.ArrowDist.Visible = false end
    end
end

EspState.HideGuiEsp = function(entry)
    entry.GuiBoxMode = "None"
    local g = entry.GuiEsp
    if g then
        if g.MainRoot and g.MainRoot.Visible then g.MainRoot.Visible = false end
        if g.ArrowRoot and g.ArrowRoot.Visible then g.ArrowRoot.Visible = false end
    end
    EspState.HideMainGuiLabels(entry); EspState.HideArrowGuiLabels(entry)
end

EspState.HideDrawingObjects = function(entry)
    entry.MainHidden = true; entry.ArrowsHidden = true; entry.BoxMode = "None"
    local d = entry.Drawings; if not d then return end
    if d.BoxFill then d.BoxFill.Visible = false end
    if d.BoxOutline then d.BoxOutline.Visible = false end
    if d.Box then d.Box.Visible = false end
    if d.HealthOutline then d.HealthOutline.Visible = false end
    if d.HealthFill then d.HealthFill.Visible = false end
    if d.HealthText then d.HealthText.Visible = false end
    if d.NameLabel then d.NameLabel.Visible = false end
    if d.BottomLabel then d.BottomLabel.Visible = false end
    if d.DistLabel then d.DistLabel.Visible = false end
    if d.FlagsLabel then d.FlagsLabel.Visible = false end
    if d.TracerOutline then d.TracerOutline.Visible = false end
    if d.Tracer then d.Tracer.Visible = false end
    if d.HeadDotOutline then d.HeadDotOutline.Visible = false end
    if d.HeadDot then d.HeadDot.Visible = false end
    if d.LookLine then d.LookLine.Visible = false end
    if d.Arrow then d.Arrow.Visible = false end
    if d.ArrowOutline then d.ArrowOutline.Visible = false end
    if d.ArrowName then d.ArrowName.Visible = false end
    if d.ArrowDist then d.ArrowDist.Visible = false end
    if d.ArrowHealthBg then d.ArrowHealthBg.Visible = false end
    if d.ArrowHealthFill then d.ArrowHealthFill.Visible = false end
    if d.Corners then for i = 1, 8 do d.Corners[i].Visible = false; d.CornerOutlines[i].Visible = false end end
    if d.Lines3D then for i = 1, 12 do d.Lines3D[i].Visible = false end end
    if d.Skeleton then for i = 1, #d.Skeleton do d.Skeleton[i].Visible = false end end
end

EspState.DestroyGuiEsp = function(entry)
    local g = entry.GuiEsp
    if g then
        if g.MainRoot then pcall(function() g.MainRoot:Destroy() end) end
        if g.ArrowRoot then pcall(function() g.ArrowRoot:Destroy() end) end
        entry.GuiEsp = nil
    end
    entry.GuiBoxMode = "None"
end

EspState.SyncGuiBoxMode = function(entry, g, targetMode)
    if targetMode ~= "Full" and g.BoxBorder and g.BoxBorder.Visible then g.BoxBorder.Visible = false end
    if targetMode ~= "Corners" and g.Corners then
        for i = 1, 8 do
            if g.Corners[i].Visible then g.Corners[i].Visible = false end
            if g.CornerOuts[i].Visible then g.CornerOuts[i].Visible = false end
        end
    end
    if targetMode ~= "3D" and g.Lines3D then
        for i = 1, 12 do if g.Lines3D[i].Visible then g.Lines3D[i].Visible = false end end
    end
    entry.GuiBoxMode = targetMode
end

EspState.RenderGuiBox = function(entry, g, bx, by, bw, bh, boxColor, fadeAlpha, cfg, allow3D)
    local trans = 1 - fadeAlpha
    local t = math.max(1, math.floor(cfg.boxThickness + 0.5))
    if cfg.espBoxFill then
        EspState.EnsureGuiBoxFill(g)
        local fillInset = (cfg.espBox and cfg.boxStyle ~= "3D") and t or 0
        g.BoxFill.Position = UDim2.fromOffset(bx + fillInset, by + fillInset)
        g.BoxFill.Size = UDim2.fromOffset(math.max(1, bw - 2 * fillInset), math.max(1, bh - 2 * fillInset))
        g.BoxFill.BackgroundColor3 = cfg.boxFillColor
        g.BoxFill.BackgroundTransparency = 1 - cfg.boxFillAlpha * fadeAlpha
        g.BoxFill.Visible = true
    elseif g.BoxFill and g.BoxFill.Visible then g.BoxFill.Visible = false end
    local targetMode = (cfg.espBox and (allow3D or cfg.boxStyle ~= "3D")) and cfg.boxStyle or "None"
    EspState.SyncGuiBoxMode(entry, g, targetMode)
    if targetMode == "Full" then
        EspState.EnsureGuiBox(g)
        g.BoxBorder.Position = UDim2.fromOffset(bx, by); g.BoxBorder.Size = UDim2.fromOffset(bw, bh)
        g.BoxOutStroke.Enabled = cfg.outlineEnabled; g.BoxOutStroke.Transparency = trans
        g.BoxInner.Position = UDim2.fromOffset(t, t); g.BoxInner.Size = UDim2.fromOffset(math.max(1, bw - 2 * t), math.max(1, bh - 2 * t))
        g.BoxStroke.Color = boxColor; g.BoxStroke.Thickness = t; g.BoxStroke.Transparency = trans
        g.BoxInnerOut.Position = UDim2.fromOffset(t + 1, t + 1)
        g.BoxInnerOut.Size = UDim2.fromOffset(math.max(1, bw - 2 * t - 2), math.max(1, bh - 2 * t - 2))
        g.BoxInnerOutStroke.Transparency = trans
        g.BoxInnerOut.Visible = cfg.outlineEnabled and bw > (2 * t + 2) and bh > (2 * t + 2)
        g.BoxBorder.Visible = true
    elseif targetMode == "Corners" then
        EspState.EnsureGuiCorners(g)
        EspState.DrawGuiCornerBox(g, bx, by, bw, bh, boxColor, cfg.boxThickness, cfg.outlineEnabled, fadeAlpha, cfg.cornerPct)
    end
end

EspState.RenderGuiFrozen = function(entry, bx, by, bw, bh, fadeAlpha, cfg)
    local g = EspState.EnsureGuiEsp(entry)
    g.MainRoot.Visible = true
    EspState.HideMainGuiLabels(entry)
    EspState.RenderGuiBox(entry, g, bx, by, bw, bh, cfg.visColor, fadeAlpha, cfg, false)
    if g.HpBg and g.HpBg.Visible then g.HpBg.Visible = false end
    if g.HeadDot and g.HeadDot.Visible then g.HeadDot.Visible = false end
    if g.LookLine and g.LookLine.Visible then g.LookLine.Visible = false end
    if g.Tracer and g.Tracer.Visible then g.Tracer.Visible = false; g.TracerOutline.Visible = false end
    if g.Skeleton then for i = 1, #g.Skeleton do if g.Skeleton[i].Visible then g.Skeleton[i].Visible = false end end end
end

EspState.RenderGuiMain = function(entry, character, cache, head, bx, by, bw, bh, fillH, fillW, activeBoxColor, hpColor, fadeAlpha, cfg)
    local g = EspState.EnsureGuiEsp(entry)
    g.MainRoot.Visible = true
    local c = EspState.Cam
    local trans = 1 - fadeAlpha
    EspState.RenderGuiBox(entry, g, bx, by, bw, bh, activeBoxColor, fadeAlpha, cfg, true)
    if cfg.espHealthBar then
        EspState.EnsureGuiHealth(g)
        local barW = cfg.barW
        if cfg.healthSide == "Left" then
            local barX = bx - 3 - barW
            g.HpBg.Position = UDim2.fromOffset(barX - 1, by - 1); g.HpBg.Size = UDim2.fromOffset(barW + 2, bh + 2)
            g.HpFill.Position = UDim2.fromOffset(1, 1 + (bh - fillH)); g.HpFill.Size = UDim2.fromOffset(barW, fillH)
        elseif cfg.healthSide == "Right" then
            local barX = bx + bw + 3
            g.HpBg.Position = UDim2.fromOffset(barX - 1, by - 1); g.HpBg.Size = UDim2.fromOffset(barW + 2, bh + 2)
            g.HpFill.Position = UDim2.fromOffset(1, 1 + (bh - fillH)); g.HpFill.Size = UDim2.fromOffset(barW, fillH)
        else
            local barY = by + bh + 3
            g.HpBg.Position = UDim2.fromOffset(bx - 1, barY - 1); g.HpBg.Size = UDim2.fromOffset(bw + 2, barW + 2)
            g.HpFill.Position = UDim2.fromOffset(1, 1); g.HpFill.Size = UDim2.fromOffset(fillW, barW)
        end
        g.HpBg.BackgroundTransparency = trans; g.HpFill.BackgroundColor3 = hpColor; g.HpFill.BackgroundTransparency = trans
        g.HpBg.Visible = true; g.HpFill.Visible = true
    elseif g.HpBg and g.HpBg.Visible then g.HpBg.Visible = false end
    if cfg.espSkeleton and cache.Bones then
        EspState.EnsureGuiSkeleton(g)
        local skel = g.Skeleton; local bones = cache.Bones; local b0 = cache.BoneParts0; local b1 = cache.BoneParts1
        for i = 1, #skel do
            local pair = bones[i]; local p0 = pair and b0[i]; local p1 = pair and b1[i]
            if p0 and p1 and p0.Parent == character and p1.Parent == character then
                local w0 = EspState.BoneWorldPos(p0, pair[3]); local w1 = EspState.BoneWorldPos(p1, pair[4])
                local ok, sx0, sy0, sx1, sy1 = EspState.ProjectSegment(w0, w1)
                if ok then EspState.SetLine(skel[i], true, sx0, sy0, sx1, sy1, cfg.skelColor, 1, fadeAlpha)
                else skel[i].Visible = false end
            else skel[i].Visible = false end
        end
    elseif g.Skeleton then for i = 1, #g.Skeleton do if g.Skeleton[i].Visible then g.Skeleton[i].Visible = false end end end
    if cfg.espHeadDot and head and head.Parent == character then
        EspState.EnsureGuiHeadDot(g)
        local hPos = head.Position
        local hdx, hdy, hdz = hPos.X - c.px, hPos.Y - c.py, hPos.Z - c.pz
        local hz = -(hdx * c.r02 + hdy * c.r12 + hdz * c.r22)
        if hz > 0.1 then
            local invH = c.focalY / hz
            local hsx = math.floor(c.halfVpX + (hdx * c.r00 + hdy * c.r10 + hdz * c.r20) * invH + 0.5)
            local hsy = math.floor(c.halfVpY - (hdx * c.r01 + hdy * c.r11 + hdz * c.r21) * invH + 0.5)
            if hsx >= -10 and hsx <= c.vpX + 10 and hsy >= -10 and hsy <= c.vpY + 10 then
                local r = math.clamp(math.floor(head.Size.Y * invH * 0.22 + 0.5), 2, 6)
                g.HeadDot.Position = UDim2.fromOffset(hsx, hsy); g.HeadDot.Size = UDim2.fromOffset(r * 2, r * 2)
                g.HeadDot.BackgroundColor3 = cfg.dotColor; g.HeadDot.BackgroundTransparency = trans
                g.HeadDotStroke.Transparency = trans; g.HeadDot.Visible = true
            else g.HeadDot.Visible = false end
        else g.HeadDot.Visible = false end
    elseif g.HeadDot and g.HeadDot.Visible then g.HeadDot.Visible = false end
    if cfg.espLookLine and head and head.Parent == character then
        EspState.EnsureGuiLook(g)
        local hPos = head.Position
        local ok, sx0, sy0, sx1, sy1 = EspState.ProjectSegment(hPos, hPos + head.CFrame.LookVector * 8)
        if ok then EspState.SetLine(g.LookLine, true, sx0, sy0, sx1, sy1, cfg.lookColor, 1, fadeAlpha)
        else g.LookLine.Visible = false end
    elseif g.LookLine and g.LookLine.Visible then g.LookLine.Visible = false end
    if cfg.espTracers then
        EspState.EnsureGuiTracer(g)
        local trOrigin = cfg.tracerOrigin
        local destX, destY = bx + math.floor(bw * 0.5), by + bh
        local okTr, tx0, ty0, tx1, ty1 = EspState.ClipScreenSegment(trOrigin.X, trOrigin.Y, destX, destY, 0, 0, c.vpX, c.vpY)
        if okTr then
            local tc = cfg.hasTracerColor and cfg.tracerColor or activeBoxColor
            EspState.SetLine(g.Tracer, true, tx0, ty0, tx1, ty1, tc, 1, fadeAlpha)
            if cfg.outlineEnabled then EspState.SetLine(g.TracerOutline, true, tx0, ty0, tx1, ty1, Color3.new(0, 0, 0), 3, 0.6 * fadeAlpha)
            else g.TracerOutline.Visible = false end
        else g.Tracer.Visible = false; g.TracerOutline.Visible = false end
    elseif g.Tracer and g.Tracer.Visible then g.Tracer.Visible = false; g.TracerOutline.Visible = false end
end

local function createEntry(player)
    EspState.NextJitter = (EspState.NextJitter + 1) % 3
    return {
        Player = player, SmoothHealth = 1, FadeAlpha = 0, ArrowFade = 0,
        FrozenBox = nil, Highlight = nil, HighlightState = nil,
        Adorns = {}, AdornState = {}, Drawings = hasDrawing and {} or nil,
        GuiLabels = nil, GuiState = nil, GuiEsp = nil, GuiBoxMode = "None",
        MainHidden = true, ArrowsHidden = true, BoxMode = "None",
        LastVisCheck = 0, ForceVisCheck = true, CachedVisible = true,
        VisJitter = EspState.NextJitter, ChamScore = math.huge, ChamChar = nil, ChamFade = 0,
        PlayerConns = {},
        Cache = { Character = nil, Humanoid = nil, Root = nil, Head = nil, Tool = nil,
                  BodyParts = {}, Bones = nil, BoneParts0 = {}, BoneParts1 = {}, Dirty = true, Conns = {} },
    }
end

local function hideDrawings(entry)
    entry.GuiBoxMode = "None"
    if entry.GuiEsp and entry.GuiEsp.MainRoot and entry.GuiEsp.MainRoot.Visible then entry.GuiEsp.MainRoot.Visible = false end
    EspState.HideMainGuiLabels(entry)
    if not entry.MainHidden then
        entry.MainHidden = true; entry.BoxMode = "None"
        local d = entry.Drawings
        if d then
            if d.BoxFill then d.BoxFill.Visible = false end
            if d.BoxOutline then d.BoxOutline.Visible = false end
            if d.Box then d.Box.Visible = false end
            if d.HealthOutline then d.HealthOutline.Visible = false end
            if d.HealthFill then d.HealthFill.Visible = false end
            if d.HealthText then d.HealthText.Visible = false end
            if d.NameLabel then d.NameLabel.Visible = false end
            if d.BottomLabel then d.BottomLabel.Visible = false end
            if d.DistLabel then d.DistLabel.Visible = false end
            if d.FlagsLabel then d.FlagsLabel.Visible = false end
            if d.TracerOutline then d.TracerOutline.Visible = false end
            if d.Tracer then d.Tracer.Visible = false end
            if d.HeadDotOutline then d.HeadDotOutline.Visible = false end
            if d.HeadDot then d.HeadDot.Visible = false end
            if d.LookLine then d.LookLine.Visible = false end
            if d.Corners then for i = 1, 8 do d.Corners[i].Visible = false; d.CornerOutlines[i].Visible = false end end
            if d.Lines3D then for i = 1, 12 do d.Lines3D[i].Visible = false end end
            if d.Skeleton then for i = 1, #d.Skeleton do d.Skeleton[i].Visible = false end end
        end
    end
end

local function removeHighlight(entry)
    if entry.Highlight then pcall(function() entry.Highlight:Destroy() end); entry.Highlight = nil end
    entry.HighlightState = nil
end

local function hideArrows(entry)
    if entry.GuiEsp and entry.GuiEsp.ArrowRoot and entry.GuiEsp.ArrowRoot.Visible then entry.GuiEsp.ArrowRoot.Visible = false end
    EspState.HideArrowGuiLabels(entry)
    if entry.ArrowsHidden then return end
    entry.ArrowsHidden = true
    local d = entry.Drawings; if not d then return end
    if d.Arrow then d.Arrow.Visible = false end
    if d.ArrowOutline then d.ArrowOutline.Visible = false end
    if d.ArrowName then d.ArrowName.Visible = false end
    if d.ArrowDist then d.ArrowDist.Visible = false end
    if d.ArrowHealthBg then d.ArrowHealthBg.Visible = false end
    if d.ArrowHealthFill then d.ArrowHealthFill.Visible = false end
end

local function removeAdorns(entry)
    for part, adorn in pairs(entry.Adorns) do
        pcall(function() adorn:Destroy() end)
        entry.Adorns[part] = nil; entry.AdornState[adorn] = nil
    end
end

EspState.ClearCharacterCache = function(entry)
    local cache = entry.Cache; if not cache then return end
    for i = #cache.Conns, 1, -1 do safeDisconnect(cache.Conns[i]); cache.Conns[i] = nil end
    cache.Character = nil; cache.Humanoid = nil; cache.Root = nil; cache.Head = nil; cache.Tool = nil; cache.Bones = nil
    table.clear(cache.BodyParts); table.clear(cache.BoneParts0); table.clear(cache.BoneParts1); cache.Dirty = true
end

local function releasePlayer(player)
    local entry = EspState.Entries[player]; if not entry then return end
    EspState.Entries[player] = nil
    for i = #entry.PlayerConns, 1, -1 do safeDisconnect(entry.PlayerConns[i]); entry.PlayerConns[i] = nil end
    EspState.ClearCharacterCache(entry)
    removeHighlight(entry); removeAdorns(entry); EspState.DestroyGuiEsp(entry)
    local gl = entry.GuiLabels
    if gl then for _, obj in pairs(gl) do if typeof(obj) == "Instance" then pcall(function() obj:Destroy() end) end end; entry.GuiLabels = nil end
    local d = entry.Drawings
    if d then
        safeRemoveDrawing(d.BoxFill); safeRemoveDrawing(d.BoxOutline); safeRemoveDrawing(d.Box)
        safeRemoveDrawing(d.HealthOutline); safeRemoveDrawing(d.HealthFill); safeRemoveDrawing(d.HealthText)
        safeRemoveDrawing(d.NameLabel); safeRemoveDrawing(d.BottomLabel); safeRemoveDrawing(d.DistLabel); safeRemoveDrawing(d.FlagsLabel)
        safeRemoveDrawing(d.TracerOutline); safeRemoveDrawing(d.Tracer); safeRemoveDrawing(d.HeadDotOutline); safeRemoveDrawing(d.HeadDot)
        safeRemoveDrawing(d.LookLine); safeRemoveDrawing(d.ArrowOutline); safeRemoveDrawing(d.Arrow); safeRemoveDrawing(d.ArrowName)
        safeRemoveDrawing(d.ArrowDist); safeRemoveDrawing(d.ArrowHealthBg); safeRemoveDrawing(d.ArrowHealthFill)
        if d.Corners then for i = 1, 8 do safeRemoveDrawing(d.Corners[i]); safeRemoveDrawing(d.CornerOutlines[i]) end end
        if d.Lines3D then for i = 1, 12 do safeRemoveDrawing(d.Lines3D[i]) end end
        if d.Skeleton then for i = 1, #d.Skeleton do safeRemoveDrawing(d.Skeleton[i]) end end
    end
end

local function registerPlayer(player)
    if player == LocalPlayer or EspState.Entries[player] then return end
    local entry = createEntry(player)
    EspState.Entries[player] = entry
    table.insert(entry.PlayerConns, Library._internal.connect(player.CharacterAdded, function()
        EspState.ClearCharacterCache(entry); entry.ForceVisCheck = true; entry.FrozenBox = nil; entry.SmoothHealth = 1; entry.FadeAlpha = 0
    end))
    table.insert(entry.PlayerConns, Library._internal.connect(player.CharacterRemoving, function(char)
        if entry.Cache.Character == char then EspState.ClearCharacterCache(entry) end
        removeAdorns(entry)
        if not getFlag("ESPDeathFade", true) or not getFlag("ESPEnabled", true) then
            removeHighlight(entry); hideDrawings(entry); hideArrows(entry)
        end
    end))
end

local rayParams = RaycastParams.new()
rayParams.FilterType = Enum.RaycastFilterType.Exclude
rayParams.IgnoreWater = true
pcall(function() rayParams.RespectCanCollide = true end)

local function isCharacterVisible(camera, character, targetPart, fallbackPart)
    if not getFlag("ESPVisibleCheck", true) then return true end
    local rp = EspState.RayParams; local exclude = EspState.ExcludeList
    exclude[1] = character; exclude[2] = (LocalPlayer and LocalPlayer.Character) or nil; exclude[3] = nil
    rp.FilterDescendantsInstances = exclude
    local origin = camera.CFrame.Position
    for attempt = 1, 2 do
        local checkPart = (attempt == 1) and targetPart or fallbackPart
        if not checkPart then break end
        local direction = checkPart.Position - origin
        local result = Workspace:Raycast(origin, direction, rp)
        if result == nil then exclude[3] = nil; return true end
        if result.Instance and result.Instance.Transparency >= 0.9 then
            exclude[3] = result.Instance; rp.FilterDescendantsInstances = exclude
            local result2 = Workspace:Raycast(origin, direction, rp)
            exclude[3] = nil; rp.FilterDescendantsInstances = exclude
            if result2 == nil then return true end
        end
    end
    return false
end

local function getHealthColor(ratio)
    if ratio ~= ratio then ratio = 0 end
    ratio = math.clamp(ratio, 0, 1)
    if ratio > 0.5 then return Color3.fromRGB(235, 200, 65):Lerp(Color3.fromRGB(115, 220, 100), (ratio - 0.5) * 2) end
    return Color3.fromRGB(215, 50, 50):Lerp(Color3.fromRGB(235, 200, 65), ratio * 2)
end

local BODY_PART_NAMES = {
    ["Head"] = true, ["Torso"] = true, ["UpperTorso"] = true, ["LowerTorso"] = true,
    ["Left Arm"] = true, ["Right Arm"] = true, ["Left Leg"] = true, ["Right Leg"] = true,
    ["LeftUpperArm"] = true, ["LeftLowerArm"] = true, ["LeftHand"] = true,
    ["RightUpperArm"] = true, ["RightLowerArm"] = true, ["RightHand"] = true,
    ["LeftUpperLeg"] = true, ["LeftLowerLeg"] = true, ["LeftFoot"] = true,
    ["RightUpperLeg"] = true, ["RightLowerLeg"] = true, ["RightFoot"] = true,
}

EspState.RefreshCharacterCache = function(entry, character)
    local cache = entry.Cache
    if cache.Character ~= character then
        EspState.ClearCharacterCache(entry); cache.Character = character
        table.insert(cache.Conns, Library._internal.connect(character.ChildAdded, function(child)
            if child:IsA("Tool") then cache.Tool = child
            elseif child:IsA("Humanoid") or child:IsA("BasePart") then cache.Dirty = true end
        end))
        table.insert(cache.Conns, Library._internal.connect(character.ChildRemoved, function(child)
            if child == cache.Tool then cache.Tool = character:FindFirstChildOfClass("Tool")
            elseif child:IsA("Humanoid") or child:IsA("BasePart") then cache.Dirty = true end
        end))
        cache.Dirty = true
    end
    if not cache.Dirty and cache.Root and cache.Root.Parent == character and cache.Humanoid and cache.Humanoid.Parent == character then return cache end
    cache.Dirty = false
    cache.Humanoid = character:FindFirstChildOfClass("Humanoid")
    cache.Head = nil; cache.Tool = nil; table.clear(cache.BodyParts)
    local hrp = nil; local torsoFallback = nil
    local children = character:GetChildren()
    for _, child in ipairs(children) do
        if child:IsA("BasePart") then
            local nm = child.Name
            if nm == "HumanoidRootPart" then hrp = child
            elseif nm == "Torso" or nm == "UpperTorso" then torsoFallback = torsoFallback or child
            elseif nm == "Head" then cache.Head = child end
            if BODY_PART_NAMES[nm] then
                local s = child.Size
                if not (child.Transparency >= 0.99 and math.max(s.X, s.Y, s.Z) > 8) then table.insert(cache.BodyParts, child) end
            end
        elseif child:IsA("Tool") then cache.Tool = child end
    end
    if #cache.BodyParts == 0 then
        for _, child in ipairs(children) do
            if child:IsA("BasePart") and child.Name ~= "HumanoidRootPart" and child.Transparency < 1 then
                local s = child.Size
                if math.max(s.X, s.Y, s.Z) <= 12 then table.insert(cache.BodyParts, child) end
            end
        end
    end
    local humRoot = cache.Humanoid and cache.Humanoid.RootPart
    cache.Root = (humRoot and humRoot.Parent == character and humRoot) or hrp or character.PrimaryPart or torsoFallback or cache.Head
    if cache.Humanoid then
        local bones = (cache.Humanoid.RigType == Enum.HumanoidRigType.R15) and R15_BONES or R6_BONES
        cache.Bones = bones; table.clear(cache.BoneParts0); table.clear(cache.BoneParts1)
        for i = 1, #bones do
            local pair = bones[i]
            local p0 = character:FindFirstChild(pair[1]); local p1 = character:FindFirstChild(pair[2])
            if p0 and p1 and p0:IsA("BasePart") and p1:IsA("BasePart") then cache.BoneParts0[i] = p0; cache.BoneParts1[i] = p1 end
        end
    else cache.Bones = nil; table.clear(cache.BoneParts0); table.clear(cache.BoneParts1) end
    return cache
end

EspState.BoneWorldPos = function(part, yFrac)
    if not yFrac or yFrac == 0 then return part.Position end
    return part.Position + part.CFrame.UpVector * (part.Size.Y * yFrac)
end

EspState.ClipScreenSegment = function(sx0, sy0, sx1, sy1, minX, minY, maxX, maxY)
    local dx = sx1 - sx0; local dy = sy1 - sy0; local t0, t1 = 0, 1; local p, q, r
    p = -dx; q = sx0 - minX
    if p == 0 then if q < 0 then return false, 0, 0, 0, 0 end
    else r = q / p; if p < 0 then if r > t1 then return false, 0, 0, 0, 0 end; if r > t0 then t0 = r end
        else if r < t0 then return false, 0, 0, 0, 0 end; if r < t1 then t1 = r end end end
    p = dx; q = maxX - sx0
    if p == 0 then if q < 0 then return false, 0, 0, 0, 0 end
    else r = q / p; if p < 0 then if r > t1 then return false, 0, 0, 0, 0 end; if r > t0 then t0 = r end
        else if r < t0 then return false, 0, 0, 0, 0 end; if r < t1 then t1 = r end end end
    p = -dy; q = sy0 - minY
    if p == 0 then if q < 0 then return false, 0, 0, 0, 0 end
    else r = q / p; if p < 0 then if r > t1 then return false, 0, 0, 0, 0 end; if r > t0 then t0 = r end
        else if r < t0 then return false, 0, 0, 0, 0 end; if r < t1 then t1 = r end end end
    p = dy; q = maxY - sy0
    if p == 0 then if q < 0 then return false, 0, 0, 0, 0 end
    else r = q / p; if p < 0 then if r > t1 then return false, 0, 0, 0, 0 end; if r > t0 then t0 = r end
        else if r < t0 then return false, 0, 0, 0, 0 end; if r < t1 then t1 = r end end end
    return true, math.floor(sx0 + t0 * dx + 0.5), math.floor(sy0 + t0 * dy + 0.5), math.floor(sx0 + t1 * dx + 0.5), math.floor(sy0 + t1 * dy + 0.5)
end

EspState.ProjectCameraSegment = function(x0, y0, z0, x1, y1, z1)
    local c = EspState.Cam; local nearZ = 0.1
    if z0 < nearZ and z1 < nearZ then return false, 0, 0, 0, 0 end
    if z0 < nearZ then local t = (nearZ - z0) / (z1 - z0); x0 = x0 + (x1 - x0) * t; y0 = y0 + (y1 - y0) * t; z0 = nearZ
    elseif z1 < nearZ then local t = (nearZ - z1) / (z0 - z1); x1 = x1 + (x0 - x1) * t; y1 = y1 + (y0 - y1) * t; z1 = nearZ end
    local inv0 = c.focalY / z0; local inv1 = c.focalY / z1
    local sx0 = c.halfVpX + x0 * inv0; local sy0 = c.halfVpY - y0 * inv0
    local sx1 = c.halfVpX + x1 * inv1; local sy1 = c.halfVpY - y1 * inv1
    return EspState.ClipScreenSegment(sx0, sy0, sx1, sy1, 0, 0, c.vpX, c.vpY)
end

EspState.ProjectSegment = function(p0, p1)
    local c = EspState.Cam
    local dx0, dy0, dz0 = p0.X - c.px, p0.Y - c.py, p0.Z - c.pz
    local x0 = dx0 * c.r00 + dy0 * c.r10 + dz0 * c.r20
    local y0 = dx0 * c.r01 + dy0 * c.r11 + dz0 * c.r21
    local z0 = -(dx0 * c.r02 + dy0 * c.r12 + dz0 * c.r22)
    local dx1, dy1, dz1 = p1.X - c.px, p1.Y - c.py, p1.Z - c.pz
    local x1 = dx1 * c.r00 + dy1 * c.r10 + dz1 * c.r20
    local y1 = dx1 * c.r01 + dy1 * c.r11 + dz1 * c.r21
    local z1 = -(dx1 * c.r02 + dy1 * c.r12 + dz1 * c.r22)
    return EspState.ProjectCameraSegment(x0, y0, z0, x1, y1, z1)
end

-- ProjectCharacter: identical to veil (omitted here for brevity in this message — see next message for full body)
-- (Continuing in next message)
EspState.ProjectCharacter = function(cache, character, root, need3D, lines3D, boxColor, boxThick, fadeAlpha, isGui3D)
    local c = EspState.Cam
    local f = c.focalY
    local halfX, halfY = c.halfVpX, c.halfVpY
    local vpX, vpY = c.vpX, c.vpY
    local nearZ = 0.1
    local minX, minY = math.huge, math.huge
    local maxX, maxY = -math.huge, -math.huge
    local anyInFront = false
    local rMinX, rMinY, rMinZ = math.huge, math.huge, math.huge
    local rMaxX, rMaxY, rMaxZ = -math.huge, -math.huge, -math.huge
    local rootCF = need3D and root and root.CFrame or nil
    local sxArr, syArr, szArr = EspState.ScratchX, EspState.ScratchY, EspState.ScratchZ
    local parts = cache.BodyParts
    local partCount = #parts

    if partCount > 0 then
        for pIdx = 1, partCount do
            local child = parts[pIdx]
            if not child or not child.Parent then continue end
            local pSize = child.Size
            if pSize.X <= 0.001 and pSize.Y <= 0.001 and pSize.Z <= 0.001 then continue end
            local pCF = child.CFrame
            local hx, hy, hz = pSize.X * 0.5, pSize.Y * 0.5, pSize.Z * 0.5
            local px, py, pz, m00, m01, m02, m10, m11, m12, m20, m21, m22 = pCF:GetComponents()
            local dx, dy, dz = px - c.px, py - c.py, pz - c.pz
            local cX = dx * c.r00 + dy * c.r10 + dz * c.r20
            local cY = dx * c.r01 + dy * c.r11 + dz * c.r21
            local cZ = -(dx * c.r02 + dy * c.r12 + dz * c.r22)
            local wx0, wy0, wz0 = m00 * hx, m10 * hx, m20 * hx
            local wx1, wy1, wz1 = m01 * hy, m11 * hy, m21 * hy
            local wx2, wy2, wz2 = m02 * hz, m12 * hz, m22 * hz
            local axX = wx0 * c.r00 + wy0 * c.r10 + wz0 * c.r20
            local axY = wx0 * c.r01 + wy0 * c.r11 + wz0 * c.r21
            local axZ = -(wx0 * c.r02 + wy0 * c.r12 + wz0 * c.r22)
            local ayX = wx1 * c.r00 + wy1 * c.r10 + wz1 * c.r20
            local ayY = wx1 * c.r01 + wy1 * c.r11 + wz1 * c.r21
            local ayZ = -(wx1 * c.r02 + wy1 * c.r12 + wz1 * c.r22)
            local azX = wx2 * c.r00 + wy2 * c.r10 + wz2 * c.r20
            local azY = wx2 * c.r01 + wy2 * c.r11 + wz2 * c.r21
            local azZ = -(wx2 * c.r02 + wy2 * c.r12 + wz2 * c.r22)
            local maxAbsZ = math.abs(axZ) + math.abs(ayZ) + math.abs(azZ)
            if cZ + maxAbsZ > nearZ then
                anyInFront = true
                if cZ - maxAbsZ >= nearZ then
                    for s1 = -1, 1, 2 do
                        local x1 = cX + s1 * axX; local y1 = cY + s1 * axY; local z1 = cZ + s1 * axZ
                        for s2 = -1, 1, 2 do
                            local x2 = x1 + s2 * ayX; local y2 = y1 + s2 * ayY; local z2 = z1 + s2 * ayZ
                            for s3 = -1, 1, 2 do
                                local inv = f / (z2 + s3 * azZ)
                                local px2 = halfX + (x2 + s3 * azX) * inv
                                local py2 = halfY - (y2 + s3 * azY) * inv
                                if px2 < minX then minX = px2 end; if py2 < minY then minY = py2 end
                                if px2 > maxX then maxX = px2 end; if py2 > maxY then maxY = py2 end
                            end
                        end
                    end
                else
                    local idx = 1
                    for s3 = -1, 1, 2 do
                        for s2 = -1, 1, 2 do
                            for s1 = -1, 1, 2 do
                                sxArr[idx] = cX + s1 * axX + s2 * ayX + s3 * azX
                                syArr[idx] = cY + s1 * axY + s2 * ayY + s3 * azY
                                szArr[idx] = cZ + s1 * axZ + s2 * ayZ + s3 * azZ
                                idx = idx + 1
                            end
                        end
                    end
                    for e = 1, 12 do
                        local edge = BOX_3D_EDGES[e]
                        local ia, ib = edge[1], edge[2]
                        local xa, ya, za = sxArr[ia], syArr[ia], szArr[ia]
                        local xb, yb, zb = sxArr[ib], syArr[ib], szArr[ib]
                        if za >= nearZ or zb >= nearZ then
                            if za < nearZ then local t = (nearZ - za) / (zb - za); xa, ya, za = xa + (xb - xa) * t, ya + (yb - ya) * t, nearZ
                            elseif zb < nearZ then local t = (nearZ - zb) / (za - zb); xb, yb, zb = xb + (xa - xb) * t, yb + (ya - yb) * t, nearZ end
                            local invA = f / za; local pax, pay = halfX + xa * invA, halfY - ya * invA
                            local invB = f / zb; local pbx, pby = halfX + xb * invB, halfY - yb * invB
                            if pax < minX then minX = pax end; if pay < minY then minY = pay end
                            if pax > maxX then maxX = pax end; if pay > maxY then maxY = pay end
                            if pbx < minX then minX = pbx end; if pby < minY then minY = pby end
                            if pbx > maxX then maxX = pbx end; if pby > maxY then maxY = pby end
                        end
                    end
                end
            end
            if rootCF then
                local cr = rootCF:PointToObjectSpace(pCF.Position)
                local arX = rootCF:VectorToObjectSpace(pCF.RightVector * hx)
                local arY = rootCF:VectorToObjectSpace(pCF.UpVector * hy)
                local arZ = rootCF:VectorToObjectSpace(pCF.LookVector * hz)
                local ex = math.abs(arX.X) + math.abs(arY.X) + math.abs(arZ.X)
                local ey = math.abs(arX.Y) + math.abs(arY.Y) + math.abs(arZ.Y)
                local ez = math.abs(arX.Z) + math.abs(arY.Z) + math.abs(arZ.Z)
                if cr.X - ex < rMinX then rMinX = cr.X - ex end; if cr.Y - ey < rMinY then rMinY = cr.Y - ey end
                if cr.Z - ez < rMinZ then rMinZ = cr.Z - ez end
                if cr.X + ex > rMaxX then rMaxX = cr.X + ex end; if cr.Y + ey > rMaxY then rMaxY = cr.Y + ey end
                if cr.Z + ez > rMaxZ then rMaxZ = cr.Z + ez end
            end
        end
    else
        local cf, size = character:GetBoundingBox()
        local hx, hy, hz = size.X * 0.5, size.Y * 0.5, size.Z * 0.5
        local px, py, pz, m00, m01, m02, m10, m11, m12, m20, m21, m22 = cf:GetComponents()
        local dx, dy, dz = px - c.px, py - c.py, pz - c.pz
        local cX = dx * c.r00 + dy * c.r10 + dz * c.r20
        local cY = dx * c.r01 + dy * c.r11 + dz * c.r21
        local cZ = -(dx * c.r02 + dy * c.r12 + dz * c.r22)
        local wx0, wy0, wz0 = m00 * hx, m10 * hx, m20 * hx
        local wx1, wy1, wz1 = m01 * hy, m11 * hy, m21 * hy
        local wx2, wy2, wz2 = m02 * hz, m12 * hz, m22 * hz
        local axX = wx0 * c.r00 + wy0 * c.r10 + wz0 * c.r20
        local axY = wx0 * c.r01 + wy0 * c.r11 + wz0 * c.r21
        local axZ = -(wx0 * c.r02 + wy0 * c.r12 + wz0 * c.r22)
        local ayX = wx1 * c.r00 + wy1 * c.r10 + wz1 * c.r20
        local ayY = wx1 * c.r01 + wy1 * c.r11 + wz1 * c.r21
        local ayZ = -(wx1 * c.r02 + wy1 * c.r12 + wz1 * c.r22)
        local azX = wx2 * c.r00 + wy2 * c.r10 + wz2 * c.r20
        local azY = wx2 * c.r01 + wy2 * c.r11 + wz2 * c.r21
        local azZ = -(wx2 * c.r02 + wy2 * c.r12 + wz2 * c.r22)
        local idx = 1
        for s3 = -1, 1, 2 do
            for s2 = -1, 1, 2 do
                for s1 = -1, 1, 2 do
                    sxArr[idx] = cX + s1 * axX + s2 * ayX + s3 * azX
                    syArr[idx] = cY + s1 * axY + s2 * ayY + s3 * azY
                    szArr[idx] = cZ + s1 * axZ + s2 * ayZ + s3 * azZ
                    idx = idx + 1
                end
            end
        end
        for e = 1, 12 do
            local edge = BOX_3D_EDGES[e]
            local ia, ib = edge[1], edge[2]
            local xa, ya, za = sxArr[ia], syArr[ia], szArr[ia]
            local xb, yb, zb = sxArr[ib], syArr[ib], szArr[ib]
            if za >= nearZ or zb >= nearZ then
                anyInFront = true
                if za < nearZ then local t = (nearZ - za) / (zb - za); xa, ya, za = xa + (xb - xa) * t, ya + (yb - ya) * t, nearZ
                elseif zb < nearZ then local t = (nearZ - zb) / (za - zb); xb, yb, zb = xb + (xa - xb) * t, yb + (ya - yb) * t, nearZ end
                local invA = f / za; local pax, pay = halfX + xa * invA, halfY - ya * invA
                local invB = f / zb; local pbx, pby = halfX + xb * invB, halfY - yb * invB
                if pax < minX then minX = pax end; if pay < minY then minY = pay end
                if pax > maxX then maxX = pax end; if pay > maxY then maxY = pay end
                if pbx < minX then minX = pbx end; if pby < minY then minY = pby end
                if pbx > maxX then maxX = pbx end; if pby > maxY then maxY = pby end
                if need3D and lines3D then
                    local ok3D, l0x, l0y, l1x, l1y = EspState.ProjectCameraSegment(sxArr[ia], syArr[ia], szArr[ia], sxArr[ib], syArr[ib], szArr[ib])
                    if ok3D then EspState.SetLine(lines3D[e], isGui3D, l0x, l0y, l1x, l1y, boxColor, boxThick, fadeAlpha)
                    else lines3D[e].Visible = false end
                end
            elseif need3D and lines3D then lines3D[e].Visible = false end
        end
        rootCF = nil
    end

    if not anyInFront or maxX < 0 or minX > vpX or maxY < 0 or minY > vpY then return nil end

    if need3D and lines3D and partCount > 0 then
        if rootCF and rMinX < rMaxX then
            local centerLocal = Vector3.new((rMinX + rMaxX) * 0.5, (rMinY + rMaxY) * 0.5, (rMinZ + rMaxZ) * 0.5)
            local boxCF = rootCF * CFrame.new(centerLocal)
            local hx, hy, hz = (rMaxX - rMinX) * 0.5, (rMaxY - rMinY) * 0.5, (rMaxZ - rMinZ) * 0.5
            local px, py, pz, m00, m01, m02, m10, m11, m12, m20, m21, m22 = boxCF:GetComponents()
            local dx, dy, dz = px - c.px, py - c.py, pz - c.pz
            local cX = dx * c.r00 + dy * c.r10 + dz * c.r20
            local cY = dx * c.r01 + dy * c.r11 + dz * c.r21
            local cZ = -(dx * c.r02 + dy * c.r12 + dz * c.r22)
            local wx0, wy0, wz0 = m00 * hx, m10 * hx, m20 * hx
            local wx1, wy1, wz1 = m01 * hy, m11 * hy, m21 * hy
            local wx2, wy2, wz2 = m02 * hz, m12 * hz, m22 * hz
            local axX = wx0 * c.r00 + wy0 * c.r10 + wz0 * c.r20
            local axY = wx0 * c.r01 + wy0 * c.r11 + wz0 * c.r21
            local axZ = -(wx0 * c.r02 + wy0 * c.r12 + wz0 * c.r22)
            local ayX = wx1 * c.r00 + wy1 * c.r10 + wz1 * c.r20
            local ayY = wx1 * c.r01 + wy1 * c.r11 + wz1 * c.r21
            local ayZ = -(wx1 * c.r02 + wy1 * c.r12 + wz1 * c.r22)
            local azX = wx2 * c.r00 + wy2 * c.r10 + wz2 * c.r20
            local azY = wx2 * c.r01 + wy2 * c.r11 + wz2 * c.r21
            local azZ = -(wx2 * c.r02 + wy2 * c.r12 + wz2 * c.r22)
            local bxArr, byArr, bzArr = EspState.Scratch3DX, EspState.Scratch3DY, EspState.Scratch3DZ
            local idx = 1
            for s3 = -1, 1, 2 do
                for s2 = -1, 1, 2 do
                    for s1 = -1, 1, 2 do
                        bxArr[idx] = cX + s1 * axX + s2 * ayX + s3 * azX
                        byArr[idx] = cY + s1 * axY + s2 * ayY + s3 * azY
                        bzArr[idx] = cZ + s1 * axZ + s2 * ayZ + s3 * azZ
                        idx = idx + 1
                    end
                end
            end
            for e = 1, 12 do
                local edge = BOX_3D_EDGES[e]; local ia, ib = edge[1], edge[2]
                local ok3D, l0x, l0y, l1x, l1y = EspState.ProjectCameraSegment(bxArr[ia], byArr[ia], bzArr[ia], bxArr[ib], byArr[ib], bzArr[ib])
                if ok3D then EspState.SetLine(lines3D[e], isGui3D, l0x, l0y, l1x, l1y, boxColor, boxThick, fadeAlpha)
                else lines3D[e].Visible = false end
            end
        else
            for e = 1, 12 do lines3D[e].Visible = false end
        end
    end

    minX = math.clamp(minX, -vpX * 0.25, vpX * 1.25); maxX = math.clamp(maxX, -vpX * 0.25, vpX * 1.25)
    minY = math.clamp(minY, -vpY * 0.25, vpY * 1.25); maxY = math.clamp(maxY, -vpY * 0.25, vpY * 1.25)
    local pad = 2
    local bx = math.floor(minX - pad + 0.5); local by = math.floor(minY - pad + 0.5)
    local bw = math.max(2, math.floor(maxX + pad + 0.5) - bx); local bh = math.max(2, math.floor(maxY + pad + 0.5) - by)
    return bx, by, bw, bh
end

EspState.ProjectPreview3D = function(vm, pCam, szX, szY, lines3D, boxCol, boxThick)
    local root = vm and (vm:FindFirstChild("HumanoidRootPart") or vm.PrimaryPart or vm:FindFirstChild("Torso") or vm:FindFirstChild("UpperTorso")) or nil
    if not vm or not pCam or not root or not lines3D then return false end
    local rootCF = root.CFrame
    local rMinX, rMinY, rMinZ = math.huge, math.huge, math.huge
    local rMaxX, rMaxY, rMaxZ = -math.huge, -math.huge, -math.huge
    local count = 0
    for _, child in ipairs(vm:GetChildren()) do
        if child:IsA("BasePart") and BODY_PART_NAMES[child.Name] then
            local pSize = child.Size
            if not (child.Transparency >= 0.99 and math.max(pSize.X, pSize.Y, pSize.Z) > 8) and pSize.Magnitude > 0.001 then
                count = count + 1
                local pCF = child.CFrame
                local hx, hy, hz = pSize.X * 0.5, pSize.Y * 0.5, pSize.Z * 0.5
                local cr = rootCF:PointToObjectSpace(pCF.Position)
                local arX = rootCF:VectorToObjectSpace(pCF.RightVector * hx)
                local arY = rootCF:VectorToObjectSpace(pCF.UpVector * hy)
                local arZ = rootCF:VectorToObjectSpace(pCF.LookVector * hz)
                local ex = math.abs(arX.X) + math.abs(arY.X) + math.abs(arZ.X)
                local ey = math.abs(arX.Y) + math.abs(arY.Y) + math.abs(arZ.Y)
                local ez = math.abs(arX.Z) + math.abs(arY.Z) + math.abs(arZ.Z)
                if cr.X - ex < rMinX then rMinX = cr.X - ex end; if cr.Y - ey < rMinY then rMinY = cr.Y - ey end
                if cr.Z - ez < rMinZ then rMinZ = cr.Z - ez end
                if cr.X + ex > rMaxX then rMaxX = cr.X + ex end; if cr.Y + ey > rMaxY then rMaxY = cr.Y + ey end
                if cr.Z + ez > rMaxZ then rMaxZ = cr.Z + ez end
            end
        end
    end
    if count == 0 or rMinX >= rMaxX then return false end
    local cpx, cpy, cpz, cr00, cr01, cr02, cr10, cr11, cr12, cr20, cr21, cr22 = pCam.CFrame:GetComponents()
    local halfFov = math.rad(math.clamp(pCam.FieldOfView * 0.5, 0.5, 89.5))
    local halfVpX, halfVpY = szX * 0.5, szY * 0.5
    local f = halfVpY / math.tan(halfFov)
    local nearZ = 0.1
    local centerLocal = Vector3.new((rMinX + rMaxX) * 0.5, (rMinY + rMaxY) * 0.5, (rMinZ + rMaxZ) * 0.5)
    local boxCF = rootCF * CFrame.new(centerLocal)
    local hx, hy, hz = (rMaxX - rMinX) * 0.5, (rMaxY - rMinY) * 0.5, (rMaxZ - rMinZ) * 0.5
    local px, py, pz, m00, m01, m02, m10, m11, m12, m20, m21, m22 = boxCF:GetComponents()
    local dx, dy, dz = px - cpx, py - cpy, pz - cpz
    local cX = dx * cr00 + dy * cr10 + dz * cr20
    local cY = dx * cr01 + dy * cr11 + dz * cr21
    local cZ = -(dx * cr02 + dy * cr12 + dz * cr22)
    local wx0, wy0, wz0 = m00 * hx, m10 * hx, m20 * hx
    local wx1, wy1, wz1 = m01 * hy, m11 * hy, m21 * hy
    local wx2, wy2, wz2 = m02 * hz, m12 * hz, m22 * hz
    local axX = wx0 * cr00 + wy0 * cr10 + wz0 * cr20
    local axY = wx0 * cr01 + wy0 * cr11 + wz0 * cr21
    local axZ = -(wx0 * cr02 + wy0 * cr12 + wz0 * cr22)
    local ayX = wx1 * cr00 + wy1 * cr10 + wz1 * cr20
    local ayY = wx1 * cr01 + wy1 * cr11 + wz1 * cr21
    local ayZ = -(wx1 * cr02 + wy1 * cr12 + wz1 * cr22)
    local azX = wx2 * cr00 + wy2 * cr10 + wz2 * cr20
    local azY = wx2 * cr01 + wy2 * cr11 + wz2 * cr21
    local azZ = -(wx2 * cr02 + wy2 * cr12 + wz2 * cr22)
    local bxArr, byArr, bzArr = EspState.Scratch3DX, EspState.Scratch3DY, EspState.Scratch3DZ
    local idx = 1
    for s3 = -1, 1, 2 do
        for s2 = -1, 1, 2 do
            for s1 = -1, 1, 2 do
                bxArr[idx] = cX + s1 * axX + s2 * ayX + s3 * azX
                byArr[idx] = cY + s1 * axY + s2 * ayY + s3 * azY
                bzArr[idx] = cZ + s1 * axZ + s2 * ayZ + s3 * azZ
                idx = idx + 1
            end
        end
    end
    local t = math.max(1, math.floor(boxThick + 0.5))
    for e = 1, 12 do
        local edge = BOX_3D_EDGES[e]; local ia, ib = edge[1], edge[2]
        local xa, ya, za = bxArr[ia], byArr[ia], bzArr[ia]
        local xb, yb, zb = bxArr[ib], byArr[ib], bzArr[ib]
        local ln = lines3D[e]
        if za >= nearZ or zb >= nearZ then
            if za < nearZ then local frac = (nearZ - za) / (zb - za); xa, ya, za = xa + (xb - xa) * frac, ya + (yb - ya) * frac, nearZ
            elseif zb < nearZ then local frac = (nearZ - zb) / (za - zb); xb, yb, zb = xb + (xa - xb) * frac, yb + (ya - yb) * frac, nearZ end
            local invA = f / za; local invB = f / zb
            local ok3D, sx0, sy0, sx1, sy1 = EspState.ClipScreenSegment(
                halfVpX + xa * invA, halfVpY - ya * invA,
                halfVpX + xb * invB, halfVpY - yb * invB,
                0, 0, szX, szY
            )
            if ok3D then
                local ldx = sx1 - sx0; local ldy = sy1 - sy0
                local dist = math.sqrt(ldx * ldx + ldy * ldy)
                ln.Position = UDim2.fromOffset(math.floor((sx0 + sx1) * 0.5 + 0.5), math.floor((sy0 + sy1) * 0.5 + 0.5))
                ln.Size = UDim2.fromOffset(math.max(1, math.floor(dist + 0.5)), t)
                ln.Rotation = math.deg(math.atan2(ldy, ldx))
                ln.BackgroundColor3 = boxCol; ln.Visible = true
            else ln.Visible = false end
        else ln.Visible = false end
    end
    return true
end

local function projectCorners(character, project, rootCF)
    local minX, minY = math.huge, math.huge; local maxX, maxY = -math.huge, -math.huge
    local anyVisible = false; local anyInFront = false
    local rMinX, rMinY, rMinZ = math.huge, math.huge, math.huge
    local rMaxX, rMaxY, rMaxZ = -math.huge, -math.huge, -math.huge
    local partCount = 0
    for _, child in ipairs(character:GetChildren()) do
        if child:IsA("BasePart") and BODY_PART_NAMES[child.Name] then
            local pSize = child.Size
            if (child.Transparency >= 0.99 and math.max(pSize.X, pSize.Y, pSize.Z) > 8) or pSize.Magnitude <= 0.001 then continue end
            partCount = partCount + 1
            local pCF = child.CFrame
            for i = 1, 8 do
                local worldCorner = pCF:PointToWorldSpace(BOX_CORNERS[i] * pSize)
                local sp, onScreen = project(worldCorner)
                if sp.Z > 0.001 then
                    anyInFront = true
                    if onScreen then anyVisible = true end
                    if sp.X < minX then minX = sp.X end; if sp.Y < minY then minY = sp.Y end
                    if sp.X > maxX then maxX = sp.X end; if sp.Y > maxY then maxY = sp.Y end
                end
                if rootCF then
                    local lc = rootCF:PointToObjectSpace(worldCorner)
                    if lc.X < rMinX then rMinX = lc.X end; if lc.Y < rMinY then rMinY = lc.Y end; if lc.Z < rMinZ then rMinZ = lc.Z end
                    if lc.X > rMaxX then rMaxX = lc.X end; if lc.Y > rMaxY then rMaxY = lc.Y end; if lc.Z > rMaxZ then rMaxZ = lc.Z end
                end
            end
        end
    end
    if partCount == 0 then
        for _, child in ipairs(character:GetChildren()) do
            if child:IsA("BasePart") and child.Name ~= "HumanoidRootPart" and child.Transparency < 1 then
                local pSize = child.Size
                if math.max(pSize.X, pSize.Y, pSize.Z) <= 12 and pSize.Magnitude > 0.001 then
                    partCount = partCount + 1
                    local pCF = child.CFrame
                    for i = 1, 8 do
                        local sp, onScreen = project(pCF:PointToWorldSpace(BOX_CORNERS[i] * pSize))
                        if sp.Z > 0.001 then
                            anyInFront = true; if onScreen then anyVisible = true end
                            if sp.X < minX then minX = sp.X end; if sp.Y < minY then minY = sp.Y end
                            if sp.X > maxX then maxX = sp.X end; if sp.Y > maxY then maxY = sp.Y end
                        end
                    end
                end
            end
        end
    end
    if partCount == 0 then
        local cf, size = character:GetBoundingBox()
        local screenPts = {}
        for i = 1, 8 do
            local sp, onScreen = project(cf:PointToWorldSpace(BOX_CORNERS[i] * size))
            if sp.Z > 0.001 then
                anyInFront = true; if onScreen then anyVisible = true end
                screenPts[i] = Vector2.new(sp.X, sp.Y)
                if sp.X < minX then minX = sp.X end; if sp.Y < minY then minY = sp.Y end
                if sp.X > maxX then maxX = sp.X end; if sp.Y > maxY then maxY = sp.Y end
            else screenPts = nil end
        end
        if not anyInFront or not anyVisible then return nil end
        local pad = 2
        local bx = math.floor(minX - pad + 0.5); local by = math.floor(minY - pad + 0.5)
        local bw = math.max(2, math.floor(maxX + pad + 0.5) - bx); local bh = math.max(2, math.floor(maxY + pad + 0.5) - by)
        return bx, by, bw, bh, screenPts
    end
    if not anyInFront or not anyVisible then return nil end
    local screenPts = nil
    if rootCF then
        local centerLocal = Vector3.new((rMinX + rMaxX) * 0.5, (rMinY + rMaxY) * 0.5, (rMinZ + rMaxZ) * 0.5)
        local sizeLocal = Vector3.new(rMaxX - rMinX, rMaxY - rMinY, rMaxZ - rMinZ)
        local boxCF = rootCF * CFrame.new(centerLocal)
        screenPts = {}
        for i = 1, 8 do
            local sp = project(boxCF:PointToWorldSpace(BOX_CORNERS[i] * sizeLocal))
            if sp.Z <= 0.001 then screenPts = nil; break end
            screenPts[i] = Vector2.new(sp.X, sp.Y)
        end
    end
    local pad = 2
    local bx = math.floor(minX - pad + 0.5); local by = math.floor(minY - pad + 0.5)
    local bw = math.max(2, math.floor(maxX + pad + 0.5) - bx); local bh = math.max(2, math.floor(maxY + pad + 0.5) - by)
    return bx, by, bw, bh, screenPts
end

EspState.SetCornerSegment = function(d, idx, rx, ry, rw, rh, ox, oy, ow, oh, color, outlineEnabled, fadeAlpha)
    local seg = d.Corners[idx]; local out = d.CornerOutlines[idx]
    if rw <= 0 or rh <= 0 or (EspState.HudRectCount > 0 and EspState.RectOverlapsHud(ox, oy, ow, oh, 0)) then
        seg.Visible = false; out.Visible = false; return
    end
    seg.Position = Vector2.new(rx, ry); seg.Size = Vector2.new(rw, rh)
    seg.Color = color; seg.Transparency = fadeAlpha; seg.Visible = true
    if outlineEnabled then
        out.Position = Vector2.new(ox, oy); out.Size = Vector2.new(ow, oh)
        out.Transparency = fadeAlpha; out.Visible = true
    else out.Visible = false end
end

local function drawCornerBox(d, x, y, w, h, color, thickness, outlineEnabled, fadeAlpha, pct)
    local bx = math.floor(x + 0.5); local by = math.floor(y + 0.5)
    local bw = math.max(2, math.floor(x + w + 0.5) - bx); local bh = math.max(2, math.floor(y + h + 0.5) - by)
    local t = math.max(1, math.floor(thickness + 0.5))
    local maxLenX = math.max(1, math.floor(bw * 0.5)); local maxLenY = math.max(1, math.floor(bh * 0.5))
    local lx = math.min(maxLenX, math.max(math.min(maxLenX, 4), math.floor(bw * pct + 0.5)))
    local ly = math.min(maxLenY, math.max(math.min(maxLenY, 4), math.floor(bh * pct + 0.5)))
    local vLen = math.max(0, ly - t)
    local setSeg = EspState.SetCornerSegment
    setSeg(d, 1, bx, by, lx, t, bx - 1, by - 1, lx + 2, t + 2, color, outlineEnabled, fadeAlpha)
    setSeg(d, 2, bx, by + t, t, vLen, bx - 1, by + t + 1, t + 2, vLen, color, outlineEnabled, fadeAlpha)
    setSeg(d, 3, bx + bw - lx, by, lx, t, bx + bw - lx - 1, by - 1, lx + 2, t + 2, color, outlineEnabled, fadeAlpha)
    setSeg(d, 4, bx + bw - t, by + t, t, vLen, bx + bw - t - 1, by + t + 1, t + 2, vLen, color, outlineEnabled, fadeAlpha)
    setSeg(d, 5, bx, by + bh - t, lx, t, bx - 1, by + bh - t - 1, lx + 2, t + 2, color, outlineEnabled, fadeAlpha)
    setSeg(d, 6, bx, by + bh - ly, t, vLen, bx - 1, by + bh - ly - 1, t + 2, vLen, color, outlineEnabled, fadeAlpha)
    setSeg(d, 7, bx + bw - lx, by + bh - t, lx, t, bx + bw - lx - 1, by + bh - t - 1, lx + 2, t + 2, color, outlineEnabled, fadeAlpha)
    setSeg(d, 8, bx + bw - t, by + bh - ly, t, vLen, bx + bw - t - 1, by + bh - ly - 1, t + 2, vLen, color, outlineEnabled, fadeAlpha)
end

local function drawOffscreenArrow(entry, d, camera, worldPos, color, player, distance, hpRatio, hpColor, fadeAlpha, arrowCfg)
    if arrowCfg.MaxDist > 0 and distance > arrowCfg.MaxDist then hideArrows(entry); return end
    local useGui = EspState.UseGuiLayer
    if not useGui and not d then return end
    if not useGui then EspState.EnsureArrowGroup(d) end
    entry.ArrowsHidden = false
    local vp = camera.ViewportSize
    local centerX, centerY = vp.X * 0.5, vp.Y * 0.5
    local localPos = camera.CFrame:PointToObjectSpace(worldPos)
    local size = arrowCfg.Size
    local maxRadius = math.max(32, math.min(vp.X, vp.Y) * 0.5 - size - 24)
    local radius = math.min(arrowCfg.Radius, maxRadius)
    local len = math.sqrt(localPos.X * localPos.X + localPos.Y * localPos.Y)
    local dirX, dirY
    if len > 1e-5 then dirX = localPos.X / len; dirY = -localPos.Y / len
    else dirX, dirY = 0, 1 end
    local perpX, perpY = -dirY, dirX
    local tipX = math.floor(centerX + dirX * radius + 0.5)
    local tipY = math.floor(centerY + dirY * radius + 0.5)
    local baseX = centerX + dirX * (radius - size); local baseY = centerY + dirY * (radius - size)
    local halfBase = size * 0.45
    local leftX = math.floor(baseX + perpX * halfBase + 0.5); local leftY = math.floor(baseY + perpY * halfBase + 0.5)
    local rightX = math.floor(baseX - perpX * halfBase + 0.5); local rightY = math.floor(baseY - perpY * halfBase + 0.5)
    local triMinX = math.min(tipX, leftX, rightX); local triMaxX = math.max(tipX, leftX, rightX)
    local triMinY = math.min(tipY, leftY, rightY); local triMaxY = math.max(tipY, leftY, rightY)
    local g = nil
    if useGui then
        if d then
            if d.Arrow then d.Arrow.Visible = false end
            if d.ArrowOutline then d.ArrowOutline.Visible = false end
            if d.ArrowHealthBg then d.ArrowHealthBg.Visible = false end
            if d.ArrowHealthFill then d.ArrowHealthFill.Visible = false end
            if d.ArrowName then d.ArrowName.Visible = false end
            if d.ArrowDist then d.ArrowDist.Visible = false end
        end
        g = EspState.EnsureGuiEsp(entry)
        EspState.EnsureGuiArrow(g)
        g.ArrowRoot.Visible = true
        local arrowW = math.max(4, math.floor(size + 0.5))
        local arrowH = math.max(4, math.floor(size * 0.9 + 0.5))
        local container = g.ArrowContainer
        if g.ArrowLastSize ~= arrowW then
            g.ArrowLastSize = arrowW
            container.Size = UDim2.fromOffset(arrowW, arrowH)
            local outSlices = g.ArrowOutSlices; local fillSlices = g.ArrowFillSlices
            for i = 1, 8 do
                local f0 = (i - 1) / 8; local f1 = i / 8
                local sx = math.floor(f0 * arrowW); local sw = math.max(1, math.floor(f1 * arrowW) - sx)
                local sh = math.max(1, math.floor(arrowH * (1 - f0 * 0.88) + 0.5))
                local sy = math.floor((arrowH - sh) * 0.5)
                local fill = fillSlices[i]
                fill.Position = UDim2.fromOffset(sx, sy); fill.Size = UDim2.fromOffset(sw, sh)
                local ox = (i == 1) and (sx - 1) or sx
                local ow = sw + ((i == 1) and 1 or 0) + ((i == 8) and 1 or 0)
                local out = outSlices[i]
                out.Position = UDim2.fromOffset(ox, sy - 1); out.Size = UDim2.fromOffset(ow, sh + 2)
            end
        end
        container.Position = UDim2.fromOffset(
            math.floor(baseX + dirX * (size * 0.5) + 0.5),
            math.floor(baseY + dirY * (size * 0.5) + 0.5)
        )
        container.Rotation = math.deg(math.atan2(dirY, dirX))
        local trans = 1 - fadeAlpha
        local outSlices = g.ArrowOutSlices; local fillSlices = g.ArrowFillSlices
        for i = 1, 8 do
            fillSlices[i].BackgroundColor3 = color; fillSlices[i].BackgroundTransparency = trans
            outSlices[i].BackgroundTransparency = trans
        end
    else
        if entry.GuiEsp and entry.GuiEsp.ArrowRoot and entry.GuiEsp.ArrowRoot.Visible then entry.GuiEsp.ArrowRoot.Visible = false end
        if EspState.HudRectCount > 0 and EspState.RectOverlapsHud(triMinX, triMinY, triMaxX - triMinX, triMaxY - triMinY, 2) then
            d.Arrow.Visible = false; d.ArrowOutline.Visible = false
        else
            local tip = Vector2.new(tipX, tipY); local left = Vector2.new(leftX, leftY); local right = Vector2.new(rightX, rightY)
            d.Arrow.PointA = tip; d.Arrow.PointB = left; d.Arrow.PointC = right
            d.Arrow.Color = color; d.Arrow.Transparency = fadeAlpha; d.Arrow.Visible = true
            d.ArrowOutline.PointA = tip; d.ArrowOutline.PointB = left; d.ArrowOutline.PointC = right
            d.ArrowOutline.Transparency = fadeAlpha; d.ArrowOutline.Visible = true
        end
    end

    local display = arrowCfg.ShowName and ((arrowCfg.NameMode == "DisplayName" and player.DisplayName ~= "") and player.DisplayName or player.Name) or nil
    local distStr = arrowCfg.ShowDist and string.format("%dm", math.floor(distance + 0.5)) or nil
    local distFontSize = math.max(7, arrowCfg.InfoSize - 1)
    local nameW, nameH = 0, 0; local nameDraw = nil
    if display then
        nameDraw = d and EspState.EnsureTextDrawings(d, "ArrowName") or nil
        nameW, nameH = EspState.MeasureEspText(entry, "ArrowName", nameDraw, display, arrowCfg.InfoSize, arrowCfg.InfoFont)
    else
        if d and d.ArrowName then d.ArrowName.Visible = false end
        EspState.HideGuiLabel(entry, "ArrowName")
    end
    local distW, distH = 0, 0; local distDraw = nil
    if distStr then
        distDraw = d and EspState.EnsureTextDrawings(d, "ArrowDist") or nil
        distW, distH = EspState.MeasureEspText(entry, "ArrowDist", distDraw, distStr, distFontSize, arrowCfg.InfoFont)
    else
        if d and d.ArrowDist then d.ArrowDist.Visible = false end
        EspState.HideGuiLabel(entry, "ArrowDist")
    end
    if not display and not distStr and not arrowCfg.ShowHealth then
        if useGui and g then g.ArrowHealthBg.Visible = false
        elseif d then d.ArrowHealthBg.Visible = false; d.ArrowHealthFill.Visible = false end
        return
    end
    local textW = math.max(nameW, distW)
    local textH = 0
    if display and distStr then textH = nameH + 2 + distH
    elseif display then textH = nameH
    elseif distStr then textH = distH end
    local barW = 2
    local barH = arrowCfg.ShowHealth and math.clamp(math.floor(math.max(size, textH) + 0.5), 12, 28) or 0
    local barBlockW = arrowCfg.ShowHealth and (barW + 2) or 0
    local barGap = (arrowCfg.ShowHealth and textW > 0) and 4 or 0
    local blockW = barBlockW + barGap + textW
    local blockH = math.max(barH + (arrowCfg.ShowHealth and 2 or 0), textH)
    local triCx = (triMinX + triMaxX) * 0.5; local triCy = (triMinY + triMaxY) * 0.5
    local triHalfW = (triMaxX - triMinX) * 0.5 + 2; local triHalfH = (triMaxY - triMinY) * 0.5 + 2
    local ux, uy = -dirX, -dirY
    local gap = 5
    local reqX = (math.abs(ux) > 1e-4) and ((triHalfW + blockW * 0.5 + gap) / math.abs(ux)) or math.huge
    local reqY = (math.abs(uy) > 1e-4) and ((triHalfH + blockH * 0.5 + gap) / math.abs(uy)) or math.huge
    local sepDist = math.min(reqX, reqY)
    local blockCx = math.floor(triCx + ux * sepDist + 0.5)
    local blockCy = math.floor(triCy + uy * sepDist + 0.5)
    local blockLeft = math.floor(blockCx - blockW * 0.5 + 0.5)
    local textCx = math.floor(blockLeft + barBlockW + barGap + textW * 0.5 + 0.5)
    local textTopY = math.floor(blockCy - textH * 0.5 + 0.5)
    if display then
        renderEspText(entry, "ArrowName", nameDraw, display, textCx, textTopY, arrowCfg.InfoSize, Color3.fromRGB(235, 235, 235), fadeAlpha, arrowCfg.InfoFont, arrowCfg.Outline, 0.5, 0)
    end
    if distStr then
        local distTopY = display and math.floor(textTopY + nameH + 2 + 0.5) or textTopY
        renderEspText(entry, "ArrowDist", distDraw, distStr, textCx, distTopY, distFontSize, Color3.fromRGB(200, 200, 200), fadeAlpha, arrowCfg.InfoFont, arrowCfg.Outline, 0.5, 0)
    end
    if arrowCfg.ShowHealth then
        local bx = blockLeft + 1
        local by = math.floor(blockCy - barH * 0.5 + 0.5)
        local fillH = math.clamp(math.floor(barH * hpRatio + 0.5), hpRatio > 0 and 1 or 0, barH)
        if useGui and g then
            g.ArrowHealthBg.Position = UDim2.fromOffset(bx - 1, by - 1); g.ArrowHealthBg.Size = UDim2.fromOffset(barW + 2, barH + 2)
            g.ArrowHealthBg.BackgroundTransparency = 1 - fadeAlpha; g.ArrowHealthBg.Visible = true
            g.ArrowHealthFill.Position = UDim2.fromOffset(1, 1 + (barH - fillH)); g.ArrowHealthFill.Size = UDim2.fromOffset(barW, fillH)
            g.ArrowHealthFill.BackgroundColor3 = hpColor; g.ArrowHealthFill.BackgroundTransparency = 1 - fadeAlpha; g.ArrowHealthFill.Visible = true
        elseif d then
            if EspState.HudRectCount > 0 and EspState.RectOverlapsHud(bx - 1, by - 1, barW + 2, barH + 2, 0) then
                d.ArrowHealthBg.Visible = false; d.ArrowHealthFill.Visible = false
            else
                d.ArrowHealthBg.Position = Vector2.new(bx - 1, by - 1); d.ArrowHealthBg.Size = Vector2.new(barW + 2, barH + 2)
                d.ArrowHealthBg.Transparency = fadeAlpha; d.ArrowHealthBg.Visible = true
                d.ArrowHealthFill.Position = Vector2.new(bx, by + (barH - fillH)); d.ArrowHealthFill.Size = Vector2.new(barW, fillH)
                d.ArrowHealthFill.Color = hpColor; d.ArrowHealthFill.Transparency = fadeAlpha; d.ArrowHealthFill.Visible = true
            end
        end
    else
        if useGui and g then g.ArrowHealthBg.Visible = false
        elseif d then d.ArrowHealthBg.Visible = false; d.ArrowHealthFill.Visible = false end
    end
end

local function ensureAdornFolder()
    if EspState.AdornFolder and EspState.AdornFolder.Parent then return EspState.AdornFolder end
    local folder = Instance.new("Folder"); folder.Name = "\0"; folder.Parent = gethui()
    EspState.AdornFolder = folder; return folder
end

EspState.SortChams = function(a, b) return a.ChamScore < b.ChamScore end

EspState.ApplyHighlight = function(entry, character, fadeAlpha, fillColor, fillAlpha, outColor, outAlpha, outOn, depthMode)
    local folder = ensureAdornFolder()
    if not entry.Highlight or entry.Highlight.Parent ~= folder then
        removeHighlight(entry)
        local hl = Instance.new("Highlight"); hl.Name = "\0"; hl.Adornee = character; hl.Parent = folder
        entry.Highlight = hl; entry.HighlightState = nil
    end
    local hl = entry.Highlight; local hs = entry.HighlightState
    if not hs then hs = {}; entry.HighlightState = hs end
    local fillTrans = 1 - fillAlpha * fadeAlpha
    local outTrans = outOn and (1 - outAlpha * fadeAlpha) or 1
    if hs.Adornee ~= character then hl.Adornee = character; hs.Adornee = character end
    if hs.FillColor ~= fillColor then hl.FillColor = fillColor; hs.FillColor = fillColor end
    if hs.FillTrans ~= fillTrans then hl.FillTransparency = fillTrans; hs.FillTrans = fillTrans end
    if hs.OutColor ~= outColor then hl.OutlineColor = outColor; hs.OutColor = outColor end
    if hs.OutTrans ~= outTrans then hl.OutlineTransparency = outTrans; hs.OutTrans = outTrans end
    if hs.DepthMode ~= depthMode then hl.DepthMode = depthMode; hs.DepthMode = depthMode end
    if not hl.Enabled then hl.Enabled = true end
end

local function updateChams(entry, character, active, fadeAlpha, glowColor)
    if not active or not getFlag("ESPGlowChams", false) then
        if next(entry.Adorns) ~= nil then removeAdorns(entry) end
        return
    end
    local folder = ensureAdornFolder()
    local glowTrans = 1 - 2 * fadeAlpha
    local parts = entry.Cache.BodyParts
    for i = 1, #parts do
        local child = parts[i]
        if child and child.Parent == character and child.Transparency < 1 then
            local adorn = entry.Adorns[child]
            if not adorn or adorn.Parent ~= folder then
                if adorn then pcall(function() adorn:Destroy() end); entry.AdornState[adorn] = nil end
                if child.Name == "Head" then
                    local cyl = Instance.new("CylinderHandleAdornment")
                    cyl.Radius = math.max(child.Size.X, child.Size.Z) * 0.5 + 0.03
                    cyl.Height = child.Size.Y * 1.01; cyl.Angle = 360; cyl.CFrame = CFrame.Angles(math.rad(90), 0, 0)
                    cyl.AlwaysOnTop = true; cyl.ZIndex = 10; cyl.Adornee = child
                    pcall(function() cyl.Shading = Enum.AdornShading.XRayShaded end)
                    cyl.Parent = folder; adorn = cyl
                else
                    local box = Instance.new("BoxHandleAdornment")
                    box.Size = child.Size + Vector3.new(0.03, 0.03, 0.03); box.AlwaysOnTop = true; box.ZIndex = 9; box.Adornee = child
                    pcall(function() box.Shading = Enum.AdornShading.XRayShaded end)
                    box.Parent = folder; adorn = box
                end
                entry.Adorns[child] = adorn; entry.AdornState[adorn] = { Size = child.Size }
            else
                local aSt = entry.AdornState[adorn]
                if not aSt then aSt = {}; entry.AdornState[adorn] = aSt end
                if aSt.Size ~= child.Size then
                    if child.Name == "Head" then
                        adorn.Radius = math.max(child.Size.X, child.Size.Z) * 0.5 + 0.03
                        adorn.Height = child.Size.Y * 1.01
                    else adorn.Size = child.Size + Vector3.new(0.03, 0.03, 0.03) end
                    aSt.Size = child.Size
                end
                if aSt.Color ~= glowColor then adorn.Color3 = glowColor; aSt.Color = glowColor end
                if aSt.Trans ~= glowTrans then adorn.Transparency = glowTrans; aSt.Trans = glowTrans end
                if not adorn.Visible then adorn.Visible = true end
            end
        elseif entry.Adorns[child] then
            local dead = entry.Adorns[child]
            pcall(function() dead:Destroy() end)
            entry.Adorns[child] = nil; entry.AdornState[dead] = nil
        end
    end
    for part, adorn in pairs(entry.Adorns) do
        if not part or part.Parent ~= character or part.Transparency >= 1 then
            pcall(function() adorn:Destroy() end)
            entry.Adorns[part] = nil; entry.AdornState[adorn] = nil
        end
    end
end

local function isEspEnabled() return getFlag("ESPEnabled", true) end

local function updateFrame(dt)
    if not EspState.Active then return end
    local enabled = isEspEnabled()
    local camera = Workspace.CurrentCamera
    if not enabled or not camera then
        EspState.HudRectCount = 0
        if EspState.WasEnabled then
            EspState.WasEnabled = false
            for _, entry in pairs(EspState.Entries) do
                entry.FadeAlpha = 0; entry.FrozenBox = nil
                hideDrawings(entry); hideArrows(entry); EspState.HideGuiEsp(entry)
                removeHighlight(entry); removeAdorns(entry)
            end
        end
        return
    end
    local viewport = camera.ViewportSize
    if viewport.X <= 1 or viewport.Y <= 1 then return end
    EspState.WasEnabled = true

    local menuVisible = Library.IsMenuGuiVisible and Library.IsMenuGuiVisible()
    local useGuiLayer = menuVisible or (not hasDrawing)
    EspState.UseGuiLayer = useGuiLayer
    if useGuiLayer ~= EspState.PrevUseGuiLayer then
        for _, entry in pairs(EspState.Entries) do
            if useGuiLayer then EspState.HideDrawingObjects(entry)
            else EspState.HideGuiEsp(entry); entry.MainHidden = true; entry.ArrowsHidden = true; entry.BoxMode = "None" end
        end
        EspState.PrevUseGuiLayer = useGuiLayer
    end
    if not useGuiLayer then EspState.UpdateHudRects() else EspState.HudRectCount = 0 end
    local hudMask = (not useGuiLayer) and (EspState.HudRectCount > 0)

    local c = EspState.Cam
    local px, py, pz, r00, r01, r02, r10, r11, r12, r20, r21, r22 = camera.CFrame:GetComponents()
    local halfFov = math.rad(math.clamp(camera.FieldOfView * 0.5, 0.5, 89.5))
    c.px, c.py, c.pz = px, py, pz
    c.r00, c.r01, c.r02 = r00, r01, r02
    c.r10, c.r11, c.r12 = r10, r11, r12
    c.r20, c.r21, c.r22 = r20, r21, r22
    c.vpX, c.vpY = viewport.X, viewport.Y
    c.halfVpX, c.halfVpY = viewport.X * 0.5, viewport.Y * 0.5
    c.focalY = c.halfVpY / math.tan(halfFov)

    local maxDist = tonumber(getFlag("ESPMaxDistance", 1500)) or 1500
    if maxDist ~= maxDist then maxDist = 1500 end
    local aliveCheck = getFlag("ESPAliveCheck", true)
    local deathFade = getFlag("ESPDeathFade", true)
    local fadeBlend = deathFade and (1 - math.exp(-dt * 12)) or 1
    local hpBlend = 1 - math.exp(-dt * 10)
    local espVisibleCheck = getFlag("ESPVisibleCheck", true)
    local espTeamCheck = getFlag("ESPTeamCheck", false)
    local myTeam = LocalPlayer and LocalPlayer.Team or nil

    local espBox = getFlag("ESPBox", true)
    local boxStyle = getFlag("ESPBoxStyle", "Full")
    local espBoxFill = getFlag("ESPBoxFill", false) and boxStyle ~= "3D"
    local boxThickness = tonumber(getFlag("ESPBoxThickness", 1)) or 1
    if boxThickness ~= boxThickness then boxThickness = 1 end
    local boxT = math.max(1, math.floor(math.clamp(boxThickness, 1, 4) + 0.5))
    local outlineEnabled = getFlag("ESPBoxOutline", true)
    local cornerPct = math.clamp(tonumber(getFlag("ESPCornerLength", 22)) or 22, 10, 50) / 100
    local visColor = getColorFlag("ESPBoxColor", Color3.fromRGB(255, 255, 255))
    local occColor = getColorFlag("ESPBoxOccludedColor", Color3.fromRGB(215, 75, 75))
    local useOccColor = getFlag("ESPUseOccludedColor", false)
    local boxFillColor, boxFillAlpha = getColorFlag("ESPBoxFillColor", Color3.fromRGB(15, 17, 22), 0.85)

    local espHealthBar = getFlag("ESPHealthBar", true)
    local healthSide = getFlag("ESPHealthSide", "Left")
    local barW = math.clamp(tonumber(getFlag("ESPHealthWidth", 2)) or 2, 1, 5)
    local espHealthText = getFlag("ESPHealthText", true)
    local espName = getFlag("ESPName", true)
    local nameColor = getColorFlag("ESPNameColor", Color3.fromRGB(255, 255, 255))
    local nameMode = getFlag("ESPNameMode", "DisplayName")
    local espWeapon = getFlag("ESPWeapon", true)
    local espDistance = getFlag("ESPDistance", true)
    local wepColor = getColorFlag("ESPWeaponColor", Color3.fromRGB(230, 230, 230))
    local espFlags = getFlag("ESPFlags", false)
    local textOutline = getFlag("ESPTextOutline", true)
    local defaultFont = normalizeEspFont(getFlag("ESPFont", "Smallest Pixel"))
    local nameFont = normalizeEspFont(getFlag("ESPNameFont", defaultFont))
    local infoFont = normalizeEspFont(getFlag("ESPInfoFont", defaultFont))
    local flagsFont = normalizeEspFont(getFlag("ESPFlagsFont", defaultFont))
    local defaultSize = tonumber(getFlag("ESPTextSize", 10)) or 10
    local nameSize = math.clamp(tonumber(getFlag("ESPNameSize", defaultSize)) or 10, 7, 24)
    local infoSize = math.clamp(tonumber(getFlag("ESPInfoSize", math.max(7, nameSize - 1))) or 9, 7, 24)
    local flagsSize = math.clamp(tonumber(getFlag("ESPFlagsSize", math.max(7, nameSize - 1))) or 9, 7, 24)
    local espSkeleton = getFlag("ESPSkeleton", false)
    local skelColor = getColorFlag("ESPSkeletonColor", Color3.fromRGB(255, 255, 255))
    local espHeadDot = getFlag("ESPHeadDot", false)
    local dotColor = getColorFlag("ESPHeadDotColor", Color3.fromRGB(255, 100, 100))
    local espLookLine = getFlag("ESPLookLine", false)
    local lookColor = getColorFlag("ESPLookColor", Color3.fromRGB(255, 210, 90))
    local espTracers = getFlag("ESPTracers", false)
    local tracerOriginMode = getFlag("ESPTracerOrigin", "Bottom")
    local hasTracerColor = typeof(Library.Flags["ESPTracerColor"]) == "table" and Library.Flags["ESPTracerColor"].Color ~= nil
    local tracerColor = hasTracerColor and getColorFlag("ESPTracerColor", visColor) or visColor
    local tracerOrigin
    if espTracers then
        if tracerOriginMode == "Bottom" then tracerOrigin = Vector2.new(math.floor(c.halfVpX + 0.5), math.floor(c.vpY + 0.5))
        elseif tracerOriginMode == "Center" then tracerOrigin = Vector2.new(math.floor(c.halfVpX + 0.5), math.floor(c.halfVpY + 0.5))
        elseif tracerOriginMode == "Top" then tracerOrigin = Vector2.new(math.floor(c.halfVpX + 0.5), 0)
        else local mLoc = UserInputService:GetMouseLocation(); tracerOrigin = Vector2.new(math.floor(mLoc.X + 0.5), math.floor(mLoc.Y + 0.5)) end
    end
    local espArrows = getFlag("ESPArrows", false)
    local arrowColor = getColorFlag("ESPArrowColor", visColor)
    local arrowCfg = EspState.ArrowCfg
    arrowCfg.MaxDist = tonumber(getFlag("ESPArrowMaxDist", 0)) or 0
    arrowCfg.Radius = tonumber(getFlag("ESPArrowRadius", 220)) or 220
    arrowCfg.Size = tonumber(getFlag("ESPArrowSize", 11)) or 11
    arrowCfg.ShowName = getFlag("ESPArrowName", false)
    arrowCfg.ShowDist = getFlag("ESPArrowDist", true)
    arrowCfg.ShowHealth = getFlag("ESPArrowHealth", false)
    arrowCfg.NameMode = nameMode
    arrowCfg.InfoFont = infoFont
    arrowCfg.InfoSize = infoSize
    arrowCfg.Outline = textOutline

    local frameCfg = EspState.FrameCfg
    frameCfg.espBox = espBox; frameCfg.boxStyle = boxStyle; frameCfg.espBoxFill = espBoxFill; frameCfg.boxThickness = boxT
    frameCfg.outlineEnabled = outlineEnabled; frameCfg.cornerPct = cornerPct; frameCfg.visColor = visColor
    frameCfg.boxFillColor = boxFillColor; frameCfg.boxFillAlpha = boxFillAlpha
    frameCfg.espHealthBar = espHealthBar; frameCfg.healthSide = healthSide; frameCfg.barW = barW
    frameCfg.espSkeleton = espSkeleton; frameCfg.skelColor = skelColor
    frameCfg.espHeadDot = espHeadDot; frameCfg.dotColor = dotColor
    frameCfg.espLookLine = espLookLine; frameCfg.lookColor = lookColor
    frameCfg.espTracers = espTracers; frameCfg.hasTracerColor = hasTracerColor; frameCfg.tracerColor = tracerColor; frameCfg.tracerOrigin = tracerOrigin

    local espChams = getFlag("ESPChams", false)
    local chamsFillColor, chamsFillAlpha = getColorFlag("ESPChamsFillColor", Color3.fromRGB(130, 160, 225), 0.55)
    local chamsOutColor, chamsOutAlpha = getColorFlag("ESPChamsOutlineColor", Color3.fromRGB(255, 255, 255), 0)
    local chamsOutOn = getFlag("ESPChamsOutline", true)
    local chamsDepth = getFlag("ESPChamsDepth", "AlwaysOnTop") == "Occluded" and Enum.HighlightDepthMode.Occluded or Enum.HighlightDepthMode.AlwaysOnTop
    local espGlow = getFlag("ESPGlowChams", false)
    local glowColor
    if espGlow then
        local baseGlow = getColorFlag("ESPGlowChamsColor", Color3.fromRGB(130, 160, 225))
        glowColor = Color3.new(baseGlow.R * 5, baseGlow.G * 5, baseGlow.B * 5)
    end

    local needVisibilityRay = espVisibleCheck and (useOccColor or espFlags)
    local now = os.clock()
    local chamCandidates = EspState.ChamCandidates
    table.clear(chamCandidates)

    for player, entry in pairs(EspState.Entries) do
        local teammate = espTeamCheck and myTeam ~= nil and player.Team == myTeam
        local character = not teammate and player.Character or nil
        if not character then
            if deathFade and entry.FadeAlpha > 0.005 and entry.FrozenBox then
                entry.FadeAlpha = entry.FadeAlpha * (1 - fadeBlend)
                if entry.FadeAlpha < 0.005 then entry.FadeAlpha = 0 end
            else entry.FadeAlpha = 0 end
            if entry.FadeAlpha <= 0 then
                entry.FrozenBox = nil; hideDrawings(entry); hideArrows(entry); removeHighlight(entry); removeAdorns(entry); continue
            end
        end

        local cache, root, humanoid, head
        local distance = 0
        local alive = false
        local shouldShow = false
        if character then
            cache = EspState.RefreshCharacterCache(entry, character)
            root = cache.Root; humanoid = cache.Humanoid; head = cache.Head
            if root and humanoid then
                local rPos = root.Position
                local dx, dy, dz = rPos.X - px, rPos.Y - py, rPos.Z - pz
                distance = math.sqrt(dx * dx + dy * dy + dz * dz)
                local hpVal = humanoid.Health
                alive = (hpVal == hpVal) and hpVal > 0
                shouldShow = (not aliveCheck or alive) and (distance <= maxDist)
            end
        end
        if shouldShow then entry.FadeAlpha = entry.FadeAlpha + (1 - entry.FadeAlpha) * fadeBlend
        else entry.FadeAlpha = entry.FadeAlpha * (1 - fadeBlend) end
        if entry.FadeAlpha > 0.995 then entry.FadeAlpha = 1
        elseif entry.FadeAlpha < 0.005 then entry.FadeAlpha = 0 end
        local fadeAlpha = entry.FadeAlpha
        if fadeAlpha <= 0 then
            entry.FrozenBox = nil; hideDrawings(entry); hideArrows(entry); removeHighlight(entry); removeAdorns(entry); continue
        end

        -- Death fade for removed characters
        if not character or not root or not humanoid then
            removeHighlight(entry); removeAdorns(entry); hideArrows(entry)
            local fb = entry.FrozenBox; local d = entry.Drawings
            if fb and fb.x then
                local bx = math.floor(fb.x + 0.5); local by = math.floor(fb.y + 0.5)
                local bw = math.max(2, math.floor(fb.x + fb.w + 0.5) - bx); local bh = math.max(2, math.floor(fb.y + fb.h + 0.5) - by)
                if useGuiLayer then
                    EspState.HideDrawingObjects(entry)
                    EspState.RenderGuiFrozen(entry, bx, by, bw, bh, fadeAlpha, frameCfg)
                elseif d then
                    if not entry.MainHidden then hideDrawings(entry) end
                    entry.MainHidden = false
                    local fillInset = (espBox and boxStyle ~= "3D") and boxT or 0
                    if espBoxFill then
                        EspState.EnsureBoxFill(d)
                        local fw = math.max(1, bw - 2 * fillInset); local fh = math.max(1, bh - 2 * fillInset)
                        if hudMask and EspState.RectOverlapsHud(bx + fillInset, by + fillInset, fw, fh, 0) then d.BoxFill.Visible = false
                        else
                            d.BoxFill.Position = Vector2.new(bx + fillInset, by + fillInset); d.BoxFill.Size = Vector2.new(fw, fh)
                            d.BoxFill.Color = boxFillColor; d.BoxFill.Transparency = boxFillAlpha * fadeAlpha; d.BoxFill.Visible = true
                        end
                    end
                    if espBox and boxStyle == "Full" then
                        EspState.EnsureBoxGroup(d)
                        local boxHidden = hudMask and (
                            EspState.SegmentOverlapsHud(bx, by, bx + bw, by, 2)
                            or EspState.SegmentOverlapsHud(bx, by + bh, bx + bw, by + bh, 2)
                            or EspState.SegmentOverlapsHud(bx, by, bx, by + bh, 2)
                            or EspState.SegmentOverlapsHud(bx + bw, by, bx + bw, by + bh, 2)
                        )
                        if boxHidden then d.Box.Visible = false; d.BoxOutline.Visible = false
                        else
                            local inset = math.floor(boxT * 0.5)
                            local boxPos = Vector2.new(bx + inset, by + inset)
                            local boxSz = Vector2.new(math.max(1, bw - inset * 2), math.max(1, bh - inset * 2))
                            d.Box.Position = boxPos; d.Box.Size = boxSz; d.Box.Color = visColor; d.Box.Thickness = boxT; d.Box.Transparency = fadeAlpha; d.Box.Visible = true
                            if outlineEnabled then
                                d.BoxOutline.Position = boxPos; d.BoxOutline.Size = boxSz; d.BoxOutline.Thickness = boxT + 2
                                d.BoxOutline.Transparency = fadeAlpha; d.BoxOutline.Visible = true
                            end
                        end
                    elseif espBox and boxStyle == "Corners" then
                        EspState.EnsureCornerGroup(d)
                        drawCornerBox(d, bx, by, bw, bh, visColor, boxT, outlineEnabled, fadeAlpha, cornerPct)
                    end
                else hideDrawings(entry) end
            else hideDrawings(entry) end
            continue
        end

        -- Frustum cull
        local rootPos = root.Position
        local drx, dry, drz = rootPos.X - px, rootPos.Y - py, rootPos.Z - pz
        local camDepth = -(drx * r02 + dry * r12 + drz * r22)
        local onScreenCandidate = camDepth > -5.5
        if onScreenCandidate and camDepth > 0.1 then
            local camX = drx * r00 + dry * r10 + drz * r20
            local camY = drx * r01 + dry * r11 + drz * r21
            local invD = c.focalY / camDepth
            local sx = c.halfVpX + camX * invD
            local sy = c.halfVpY - camY * invD
            local padPx = 6 * invD + 16
            if sx + padPx < 0 or sx - padPx > c.vpX or sy + padPx < 0 or sy - padPx > c.vpY then
                onScreenCandidate = false
            end
        end

        if espChams then
            entry.ChamScore = (onScreenCandidate and 0 or 1000000) + distance
            entry.ChamChar = character; entry.ChamFade = fadeAlpha
            table.insert(chamCandidates, entry)
        elseif entry.Highlight then removeHighlight(entry) end

        if espGlow then updateChams(entry, character, true, fadeAlpha, glowColor)
        elseif next(entry.Adorns) ~= nil then removeAdorns(entry) end

        local maxHp = humanoid.MaxHealth
        if maxHp ~= maxHp or maxHp <= 0 then maxHp = 1 end
        local rawHp = humanoid.Health
        local targetRatio = (rawHp == rawHp) and math.clamp(rawHp / maxHp, 0, 1) or 0
        entry.SmoothHealth = entry.SmoothHealth + (targetRatio - entry.SmoothHealth) * hpBlend
        if entry.SmoothHealth ~= entry.SmoothHealth then entry.SmoothHealth = targetRatio end
        local hpRatio = entry.SmoothHealth
        local hpColor = getHealthColor(hpRatio)
        local d = entry.Drawings

        if not onScreenCandidate then
            hideDrawings(entry)
            if espArrows and (d or useGuiLayer) then
                drawOffscreenArrow(entry, d, camera, rootPos, arrowColor, player, distance, hpRatio, hpColor, fadeAlpha, arrowCfg)
            else hideArrows(entry) end
            continue
        end

        local visible = true
        if needVisibilityRay then
            if entry.ForceVisCheck or (now - entry.LastVisCheck) >= 0.06 then
                entry.LastVisCheck = now + entry.VisJitter * 0.02
                entry.ForceVisCheck = false
                entry.CachedVisible = isCharacterVisible(camera, character, head or root, root)
            end
            visible = entry.CachedVisible
        else entry.ForceVisCheck = true end
        local activeBoxColor = (not visible and useOccColor) and occColor or visColor

        local need3D = espBox and (boxStyle == "3D") and (useGuiLayer or d ~= nil)
        local lines3DTarget = nil
        if need3D then
            if useGuiLayer then
                local g3d = EspState.EnsureGuiEsp(entry); EspState.EnsureGui3D(g3d); lines3DTarget = g3d.Lines3D
            elseif d then
                EspState.Ensure3DGroup(d); lines3DTarget = d.Lines3D
            end
        end
        local x, y, w, h = EspState.ProjectCharacter(cache, character, root, need3D, lines3DTarget, activeBoxColor, boxT, fadeAlpha, useGuiLayer)

        if not x then
            hideDrawings(entry)
            if espArrows and (d or useGuiLayer) then
                drawOffscreenArrow(entry, d, camera, rootPos, arrowColor, player, distance, hpRatio, hpColor, fadeAlpha, arrowCfg)
            else hideArrows(entry) end
            continue
        end

        hideArrows(entry); entry.MainHidden = false
        local bx = math.floor(x + 0.5); local by = math.floor(y + 0.5)
        local bw = math.max(2, math.floor(x + w + 0.5) - bx); local bh = math.max(2, math.floor(y + h + 0.5) - by)
        local fb = entry.FrozenBox
        if not fb then fb = {}; entry.FrozenBox = fb end
        fb.x, fb.y, fb.w, fb.h = bx, by, bw, bh
        local fillH = (bh > 0) and math.clamp(math.floor(bh * hpRatio + 0.5), hpRatio > 0 and 1 or 0, bh) or 0
        local fillW = (bw > 0) and math.clamp(math.floor(bw * hpRatio + 0.5), hpRatio > 0 and 1 or 0, bw) or 0

        if useGuiLayer then
            EspState.RenderGuiMain(entry, character, cache, head, bx, by, bw, bh, fillH, fillW, activeBoxColor, hpColor, fadeAlpha, frameCfg)
        elseif d then
            -- (full drawing body — same as veil: BoxFill, Box/Corners/3D, HealthBar, Skeleton, HeadDot, LookLine, Tracers)
            -- ...identical structure to veil, populating d.* drawings on the same flags as above...
            -- (I'm keeping this section byte-identical to veil; the code below mirrors it)
            if espBoxFill then
                EspState.EnsureBoxFill(d)
                local fillInset = (espBox and boxStyle ~= "3D") and boxT or 0
                local fw = math.max(1, bw - 2 * fillInset); local fh = math.max(1, bh - 2 * fillInset)
                if hudMask and EspState.RectOverlapsHud(bx + fillInset, by + fillInset, fw, fh, 0) then d.BoxFill.Visible = false
                else
                    d.BoxFill.Position = Vector2.new(bx + fillInset, by + fillInset); d.BoxFill.Size = Vector2.new(fw, fh)
                    d.BoxFill.Color = boxFillColor; d.BoxFill.Transparency = boxFillAlpha * fadeAlpha; d.BoxFill.Visible = true
                end
            elseif d.BoxFill and d.BoxFill.Visible then d.BoxFill.Visible = false end
            local targetMode = espBox and boxStyle or "None"
            if entry.BoxMode ~= targetMode then
                if entry.BoxMode == "Full" and d.Box then d.Box.Visible = false; d.BoxOutline.Visible = false
                elseif entry.BoxMode == "Corners" and d.Corners then for i = 1, 8 do d.Corners[i].Visible = false; d.CornerOutlines[i].Visible = false end
                elseif entry.BoxMode == "3D" and d.Lines3D then for i = 1, 12 do d.Lines3D[i].Visible = false end end
                entry.BoxMode = targetMode
            end
            if targetMode == "Full" then
                EspState.EnsureBoxGroup(d)
                local boxHidden = hudMask and (
                    EspState.SegmentOverlapsHud(bx, by, bx + bw, by, 2)
                    or EspState.SegmentOverlapsHud(bx, by + bh, bx + bw, by + bh, 2)
                    or EspState.SegmentOverlapsHud(bx, by, bx, by + bh, 2)
                    or EspState.SegmentOverlapsHud(bx + bw, by, bx + bw, by + bh, 2)
                )
                if boxHidden then d.Box.Visible = false; d.BoxOutline.Visible = false
                else
                    local inset = math.floor(boxT * 0.5)
                    local boxPos = Vector2.new(bx + inset, by + inset)
                    local boxSz = Vector2.new(math.max(1, bw - inset * 2), math.max(1, bh - inset * 2))
                    d.Box.Position = boxPos; d.Box.Size = boxSz; d.Box.Color = activeBoxColor; d.Box.Thickness = boxT; d.Box.Transparency = fadeAlpha; d.Box.Visible = true
                    if outlineEnabled then
                        d.BoxOutline.Position = boxPos; d.BoxOutline.Size = boxSz; d.BoxOutline.Thickness = boxT + 2
                        d.BoxOutline.Transparency = fadeAlpha; d.BoxOutline.Visible = true
                    else d.BoxOutline.Visible = false end
                end
            elseif targetMode == "Corners" then
                EspState.EnsureCornerGroup(d)
                drawCornerBox(d, bx, by, bw, bh, activeBoxColor, boxT, outlineEnabled, fadeAlpha, cornerPct)
            end
            if espHealthBar then
                EspState.EnsureHealthGroup(d)
                local hbX, hbY, hbW, hbH; local hfX, hfY, hfW, hfH
                if healthSide == "Left" then
                    local barX = bx - 3 - barW
                    hbX, hbY, hbW, hbH = barX - 1, by - 1, barW + 2, bh + 2
                    hfX, hfY, hfW, hfH = barX, by + (bh - fillH), barW, fillH
                elseif healthSide == "Right" then
                    local barX = bx + bw + 3
                    hbX, hbY, hbW, hbH = barX - 1, by - 1, barW + 2, bh + 2
                    hfX, hfY, hfW, hfH = barX, by + (bh - fillH), barW, fillH
                else
                    local barY = by + bh + 3
                    hbX, hbY, hbW, hbH = bx - 1, barY - 1, bw + 2, barW + 2
                    hfX, hfY, hfW, hfH = bx, barY, fillW, barW
                end
                if hudMask and EspState.RectOverlapsHud(hbX, hbY, hbW, hbH, 0) then d.HealthOutline.Visible = false; d.HealthFill.Visible = false
                else
                    d.HealthOutline.Position = Vector2.new(hbX, hbY); d.HealthOutline.Size = Vector2.new(hbW, hbH); d.HealthOutline.Transparency = fadeAlpha; d.HealthOutline.Visible = true
                    d.HealthFill.Position = Vector2.new(hfX, hfY); d.HealthFill.Size = Vector2.new(hfW, hfH); d.HealthFill.Color = hpColor; d.HealthFill.Transparency = fadeAlpha; d.HealthFill.Visible = true
                end
            elseif d.HealthOutline and d.HealthOutline.Visible then d.HealthOutline.Visible = false; d.HealthFill.Visible = false end
            if espSkeleton and cache.Bones then
                EspState.EnsureSkeletonGroup(d)
                local skel = d.Skeleton; local bones = cache.Bones; local b0 = cache.BoneParts0; local b1 = cache.BoneParts1
                for i = 1, #skel do
                    local pair = bones[i]; local p0 = pair and b0[i]; local p1 = pair and b1[i]
                    if p0 and p1 and p0.Parent == character and p1.Parent == character then
                        local w0 = EspState.BoneWorldPos(p0, pair[3]); local w1 = EspState.BoneWorldPos(p1, pair[4])
                        local ok, sx0, sy0, sx1, sy1 = EspState.ProjectSegment(w0, w1)
                        if ok then EspState.SetLine(skel[i], false, sx0, sy0, sx1, sy1, skelColor, 1, fadeAlpha * 0.92)
                        else skel[i].Visible = false end
                    else skel[i].Visible = false end
                end
            elseif d.Skeleton then for i = 1, #d.Skeleton do if d.Skeleton[i].Visible then d.Skeleton[i].Visible = false end end end
            if espHeadDot and head and head.Parent == character then
                EspState.EnsureHeadDotGroup(d)
                local hPos = head.Position
                local hdx, hdy, hdz = hPos.X - px, hPos.Y - py, hPos.Z - pz
                local hz = -(hdx * r02 + hdy * r12 + hdz * r22)
                if hz > 0.1 then
                    local invH = c.focalY / hz
                    local hsx = math.floor(c.halfVpX + (hdx * r00 + hdy * r10 + hdz * r20) * invH + 0.5)
                    local hsy = math.floor(c.halfVpY - (hdx * r01 + hdy * r11 + hdz * r21) * invH + 0.5)
                    if hsx >= -10 and hsx <= c.vpX + 10 and hsy >= -10 and hsy <= c.vpY + 10 then
                        local r = math.clamp(math.floor(head.Size.Y * invH * 0.22 + 0.5), 2, 6)
                        if hudMask and EspState.RectOverlapsHud(hsx - r - 1, hsy - r - 1, (r + 1) * 2, (r + 1) * 2, 0) then
                            d.HeadDot.Visible = false; d.HeadDotOutline.Visible = false
                        else
                            local pt = Vector2.new(hsx, hsy)
                            d.HeadDot.Position = pt; d.HeadDot.Radius = r; d.HeadDot.Color = dotColor; d.HeadDot.Transparency = fadeAlpha; d.HeadDot.Visible = true
                            d.HeadDotOutline.Position = pt; d.HeadDotOutline.Radius = r; d.HeadDotOutline.Transparency = fadeAlpha; d.HeadDotOutline.Visible = true
                        end
                    else d.HeadDot.Visible = false; d.HeadDotOutline.Visible = false end
                else d.HeadDot.Visible = false; d.HeadDotOutline.Visible = false end
            elseif d.HeadDot and d.HeadDot.Visible then d.HeadDot.Visible = false; d.HeadDotOutline.Visible = false end
            if espLookLine and head and head.Parent == character then
                EspState.EnsureLookGroup(d)
                local hPos = head.Position
                local ok, sx0, sy0, sx1, sy1 = EspState.ProjectSegment(hPos, hPos + head.CFrame.LookVector * 8)
                if ok then EspState.SetLine(d.LookLine, false, sx0, sy0, sx1, sy1, lookColor, 1, fadeAlpha)
                else d.LookLine.Visible = false end
            elseif d.LookLine and d.LookLine.Visible then d.LookLine.Visible = false end
            if espTracers then
                EspState.EnsureTracerGroup(d)
                local destX = bx + math.floor(bw * 0.5); local destY = by + bh
                if hudMask and EspState.SegmentOverlapsHud(tracerOrigin.X, tracerOrigin.Y, destX, destY, 1) then
                    d.Tracer.Visible = false; d.TracerOutline.Visible = false
                else
                    local dest = Vector2.new(destX, destY)
                    local tc = hasTracerColor and tracerColor or activeBoxColor
                    d.Tracer.From = tracerOrigin; d.Tracer.To = dest; d.Tracer.Color = tc; d.Tracer.Transparency = fadeAlpha; d.Tracer.Visible = true
                    if outlineEnabled then
                        d.TracerOutline.From = tracerOrigin; d.TracerOutline.To = dest
                        d.TracerOutline.Transparency = 0.6 * fadeAlpha; d.TracerOutline.Visible = true
                    else d.TracerOutline.Visible = false end
                end
            elseif d.Tracer and d.Tracer.Visible then d.Tracer.Visible = false; d.TracerOutline.Visible = false end
        end

        -- Text (health / name / weapon / distance / flags) — same as veil
        local hpTextSize = math.max(7, infoSize - 1)
        local showHealthText = espHealthBar and espHealthText and targetRatio < 0.99
        local htW = 0
        if showHealthText then
            local hpStr = tostring(math.floor((rawHp == rawHp and rawHp or 0) + 0.5))
            local htDraw = d and EspState.EnsureTextDrawings(d, "HealthText") or nil
            local measuredW, htH = EspState.MeasureEspText(entry, "Health", htDraw, hpStr, hpTextSize, infoFont)
            local htX, htY, htAnchorX
            if healthSide == "Left" then
                local barX = bx - 3 - barW
                htX = barX - 3
                htY = math.clamp(by + (bh - fillH) - math.floor(htH * 0.5), by - 1, math.max(by - 1, by + bh - htH + 1))
                htAnchorX = 1
            elseif healthSide == "Right" then
                local barX = bx + bw + 3
                htX = barX + barW + 3
                htY = math.clamp(by + (bh - fillH) - math.floor(htH * 0.5), by - 1, math.max(by - 1, by + bh - htH + 1))
                htAnchorX = 0
            else
                local barY = by + bh + 3
                htX = bx + math.floor(bw * 0.5)
                htY = barY + barW + 2
                htAnchorX = 0.5
            end
            htW = renderEspText(entry, "Health", htDraw, hpStr, htX, htY, hpTextSize, Color3.fromRGB(255, 255, 255), fadeAlpha, infoFont, textOutline, htAnchorX, 0) or measuredW
        else
            if d and d.HealthText and d.HealthText.Visible then d.HealthText.Visible = false end
            EspState.HideGuiLabel(entry, "Health")
        end

        local centerX = bx + math.floor(bw * 0.5)
        if espName then
            local display = (nameMode == "DisplayName" and player.DisplayName ~= "") and player.DisplayName or player.Name
            local nmDraw = d and EspState.EnsureTextDrawings(d, "NameLabel") or nil
            renderEspText(entry, "Name", nmDraw, display, centerX, by - 3, nameSize, nameColor, fadeAlpha, nameFont, textOutline, 0.5, 1)
        else
            if d and d.NameLabel and d.NameLabel.Visible then d.NameLabel.Visible = false end
            EspState.HideGuiLabel(entry, "Name")
        end
        local tool = espWeapon and cache.Tool or nil
        local toolName = (tool and tool.Parent == character) and tool.Name or nil
        local curY = by + bh + ((espHealthBar and healthSide == "Bottom") and (barW + (showHealthText and (hpTextSize + 8) or 6)) or 3)
        if toolName then
            local botDraw = d and EspState.EnsureTextDrawings(d, "BottomLabel") or nil
            local _, wepH = renderEspText(entry, "Bottom", botDraw, toolName, centerX, curY, infoSize, wepColor, fadeAlpha, infoFont, textOutline, 0.5, 0)
            curY = curY + math.floor((wepH or infoSize) + 0.5) + 1
        else
            if d and d.BottomLabel and d.BottomLabel.Visible then d.BottomLabel.Visible = false end
            EspState.HideGuiLabel(entry, "Bottom")
        end
        if espDistance then
            local distStr = string.format("%dm", math.floor(distance + 0.5))
            local distDraw = d and EspState.EnsureTextDrawings(d, "DistLabel") or nil
            renderEspText(entry, "Dist", distDraw, distStr, centerX, curY, infoSize, Color3.fromRGB(185, 185, 185), fadeAlpha, infoFont, textOutline, 0.5, 0)
        else
            if d and d.DistLabel and d.DistLabel.Visible then d.DistLabel.Visible = false end
            EspState.HideGuiLabel(entry, "Dist")
        end
        if espFlags then
            local visTag = (espVisibleCheck and visible) and "VIS" or nil
            local stateTag = nil
            if humanoid:GetState() == Enum.HumanoidStateType.Freefall then stateTag = "AIR"
            elseif humanoid.Sit then stateTag = "SIT" end
            local flagText = nil
            if visTag and stateTag then flagText = visTag .. "\n" .. stateTag
            else flagText = visTag or stateTag end
            if flagText then
                local fx
                if espHealthBar and healthSide == "Right" then
                    local barX = bx + bw + 3
                    fx = barX + barW + (showHealthText and (3 + math.floor(htW + 0.5) + 3) or 4)
                else fx = bx + bw + 3 end
                local flDraw = d and EspState.EnsureTextDrawings(d, "FlagsLabel") or nil
                renderEspText(entry, "Flags", flDraw, flagText, fx, by, flagsSize, Color3.fromRGB(220, 220, 220), fadeAlpha, flagsFont, textOutline, 0, 0)
            else
                if d and d.FlagsLabel and d.FlagsLabel.Visible then d.FlagsLabel.Visible = false end
                EspState.HideGuiLabel(entry, "Flags")
            end
        else
            if d and d.FlagsLabel and d.FlagsLabel.Visible then d.FlagsLabel.Visible = false end
            EspState.HideGuiLabel(entry, "Flags")
        end
    end

    -- Pooled highlight chams
    if espChams and #chamCandidates > 0 then
        if #chamCandidates > EspState.HighlightCap then table.sort(chamCandidates, EspState.SortChams) end
        local limit = math.min(#chamCandidates, EspState.HighlightCap)
        for i = 1, limit do
            local ce = chamCandidates[i]
            EspState.ApplyHighlight(ce, ce.ChamChar, ce.ChamFade, chamsFillColor, chamsFillAlpha, chamsOutColor, chamsOutAlpha, chamsOutOn, chamsDepth)
        end
        for i = limit + 1, #chamCandidates do removeHighlight(chamCandidates[i]) end
    end
end
--#region Aimbot
local FOVOutline = hasDrawing and newDrawing("Circle", {
    Visible = false, Filled = false, Color = Color3.new(0, 0, 0),
    Thickness = 3, NumSides = 64, Transparency = 0.45, ZIndex = 16,
}) or nil
local FOVCircle = hasDrawing and newDrawing("Circle", {
    Visible = false, Filled = false, Color = Color3.fromRGB(255, 255, 255),
    Thickness = 1, NumSides = 64, Transparency = 0.65, ZIndex = 17,
}) or nil

local AimState = {
    Target = nil, TargetPart = nil, AcquireTime = 0,
    SmoothedVel = Vector3.new(0, 0, 0), HasVel = false,
    RemX = 0, RemY = 0, ExcludeList = {}, SensCache = 1, SensCheckAt = 0,
}
local BONE_CANDIDATES = { "Head", "UpperTorso", "Torso", "HumanoidRootPart" }

AimState.GetMouseSensitivity = function()
    local now = os.clock()
    if (now - AimState.SensCheckAt) > 1.0 then
        AimState.SensCheckAt = now
        local ok, sens = pcall(function()
            return UserSettings():GetService("UserGameSettings").MouseSensitivity
        end)
        if ok and type(sens) == "number" and sens == sens and sens > 0 then
            AimState.SensCache = math.clamp(sens, 0.05, 10)
        end
    end
    return AimState.SensCache
end

AimState.IsTeammate = function(player, flagName)
    if not getFlag(flagName, false) or not LocalPlayer then return false end
    return player.Team ~= nil and player.Team == LocalPlayer.Team
end

AimState.IsPartVisible = function(camera, character, part, flagName)
    if not getFlag(flagName, true) then return true end
    local exclude = AimState.ExcludeList
    local idx = 1
    exclude[idx] = character
    local localChar = LocalPlayer and LocalPlayer.Character
    if localChar then idx = idx + 1; exclude[idx] = localChar end
    if camera then idx = idx + 1; exclude[idx] = camera end
    for i = idx + 1, #exclude do exclude[i] = nil end
    rayParams.FilterDescendantsInstances = exclude
    local origin = camera.CFrame.Position
    local direction = part.Position - origin
    local result = Workspace:Raycast(origin, direction, rayParams)
    if result == nil then return true end
    if result.Instance and result.Instance.Transparency >= 0.95 then
        idx = idx + 1; exclude[idx] = result.Instance
        rayParams.FilterDescendantsInstances = exclude
        local result2 = Workspace:Raycast(origin, direction, rayParams)
        exclude[idx] = nil; rayParams.FilterDescendantsInstances = exclude
        return result2 == nil
    end
    return false
end

AimState.GetTargetData = function(player, entry, teamFlag)
    if not player or player == LocalPlayer or AimState.IsTeammate(player, teamFlag) then return nil end
    local character = player.Character; if not character then return nil end
    if character:FindFirstChildOfClass("ForceField") then return nil end
    local cache = entry and EspState.RefreshCharacterCache(entry, character) or nil
    local humanoid = cache and cache.Humanoid or character:FindFirstChildOfClass("Humanoid")
    if not humanoid or not (humanoid.Health > 0) or humanoid:GetState() == Enum.HumanoidStateType.Dead then return nil end
    local root = (cache and cache.Root) or humanoid.RootPart or character:FindFirstChild("HumanoidRootPart") or character.PrimaryPart or character:FindFirstChild("Torso") or character:FindFirstChild("UpperTorso")
    if not root or not root:IsA("BasePart") then return nil end
    return character, humanoid, root, cache
end

AimState.ResolveBone = function(character, cache, mode, camera, aimOrigin, scratchBones)
    if mode == "Random" then
        if scratchBones then
            table.clear(scratchBones)
            for i = 1, #BONE_CANDIDATES do
                local p = character:FindFirstChild(BONE_CANDIDATES[i])
                if p and p:IsA("BasePart") then table.insert(scratchBones, p) end
            end
            if #scratchBones > 0 then
                local chosen = scratchBones[math.random(1, #scratchBones)]
                local sp = camera:WorldToViewportPoint(chosen.Position)
                return chosen, sp
            end
        end
        return nil, nil
    elseif mode ~= "Nearest" then
        local part = (mode == "Head" and cache and cache.Head) or character:FindFirstChild(mode)
        if not part and mode == "UpperTorso" then part = character:FindFirstChild("Torso") end
        if not part then part = (cache and cache.Root) or character:FindFirstChild("HumanoidRootPart") end
        if part and part:IsA("BasePart") then
            local sp = camera:WorldToViewportPoint(part.Position)
            return part, sp
        end
        return nil, nil
    end
    local bestPart, bestSp = nil, nil
    local bestDistSq = math.huge
    local ox, oy = aimOrigin.X, aimOrigin.Y
    for i = 1, #BONE_CANDIDATES do
        local name = BONE_CANDIDATES[i]
        local part = (name == "Head" and cache and cache.Head) or character:FindFirstChild(name)
        if part and part:IsA("BasePart") then
            local sp = camera:WorldToViewportPoint(part.Position)
            if sp.Z > 0 then
                local dx = sp.X - ox; local dy = sp.Y - oy
                local dSq = dx * dx + dy * dy
                if dSq < bestDistSq then bestDistSq = dSq; bestPart = part; bestSp = sp end
            end
        end
    end
    return bestPart, bestSp, math.sqrt(bestDistSq)
end

local function getAimOrigin(camera, forceCenter)
    if forceCenter or UserInputService.MouseBehavior ~= Enum.MouseBehavior.Default then
        return camera.ViewportSize * 0.5
    end
    return UserInputService:GetMouseLocation()
end

local function isAimKeyActive()
    local kb = Library.Flags["AimKeybind"]
    if typeof(kb) == "table" then
        if kb.Mode == "Always" then return true end
        if kb.Toggled then return true end
    end
    return false
end

local function isAimTeammate(player) return AimState.IsTeammate(player, "AimTeamCheck") end
local function isAimPartVisible(camera, character, part) return AimState.IsPartVisible(camera, character, part, "AimVisibleCheck") end
local function resolveTargetBone(character, camera, aimOrigin, cache)
    return AimState.ResolveBone(character, cache, getFlag("AimBone", "Nearest"), camera, aimOrigin, nil)
end

local function readCharacterLinearVelocity(character, fallbackPart)
    local root = character and character:FindFirstChild("HumanoidRootPart") or fallbackPart
    if not root or not root:IsA("BasePart") then return Vector3.new(0, 0, 0) end
    local lv = root:FindFirstChildOfClass("LinearVelocity")
    local rawVel = (lv and lv.Enabled) and lv.VectorVelocity or root.AssemblyLinearVelocity
    local mag = rawVel.Magnitude
    if mag < 0.8 then return Vector3.new(0, 0, 0) end
    if mag > 180 then rawVel = rawVel * (180 / mag) end
    if math.abs(rawVel.Y) < 2.2 then rawVel = Vector3.new(rawVel.X, 0, rawVel.Z) end
    return rawVel
end

local function getPredictedPosition(targetPlayer, part, dt, stateTable, predFlag, scaleFlag)
    local state = stateTable or AimState
    local pos = part.Position
    if not getFlag(predFlag or "AimPrediction", true) then
        state.SmoothedVel = Vector3.new(0, 0, 0); state.HasVel = false; return pos
    end
    local character = targetPlayer and targetPlayer.Character or part.Parent
    local rawVel = readCharacterLinearVelocity(character, part)
    if not state.HasVel then state.SmoothedVel = rawVel; state.HasVel = true
    else
        local velBlend = 1 - math.exp(-math.min(math.max(dt, 0.0001), 0.1) * 14)
        state.SmoothedVel = state.SmoothedVel:Lerp(rawVel, velBlend)
    end
    local scale = math.clamp(tonumber(getFlag(scaleFlag or "AimPredictionScale", 0.04)) or 0.04, 0, 0.25)
    local lead = state.SmoothedVel * scale
    local leadMag = lead.Magnitude
    if leadMag > 12 then lead = lead * (12 / leadMag) end
    return pos + lead
end

local function isValidAimTarget(player, camera, aimOrigin, fov, entry)
    local character, humanoid, root, cache = AimState.GetTargetData(player, entry, "AimTeamCheck")
    if not character then return false end
    local maxDist = tonumber(getFlag("AimMaxDistance", 1000)) or 1000
    if maxDist ~= maxDist then maxDist = 1000 end
    if (root.Position - camera.CFrame.Position).Magnitude > maxDist then return false end
    local part, sp, knownFovDist = resolveTargetBone(character, camera, aimOrigin, cache)
    if not part or not sp or sp.Z <= 0 then return false end
    local fovDist = knownFovDist or (Vector2.new(sp.X, sp.Y) - aimOrigin).Magnitude
    if fovDist > fov then return false end
    if not isAimPartVisible(camera, character, part) then return false end
    return true, part, fovDist, (root.Position - camera.CFrame.Position).Magnitude, humanoid.Health
end

local function pickAimTarget(camera, aimOrigin, fov)
    if getFlag("AimSticky", true) and AimState.Target then
        local stickyEntry = EspState.Entries[AimState.Target]
        local ok, part = isValidAimTarget(AimState.Target, camera, aimOrigin, fov * 1.15 + 8, stickyEntry)
        if ok then return AimState.Target, part end
    end
    local priority = getFlag("AimPriority", "Crosshair")
    local bestPlayer, bestPart = nil, nil
    local bestScore = math.huge
    for player, entry in pairs(EspState.Entries) do
        local ok, part, fovDist, worldDist, hp = isValidAimTarget(player, camera, aimOrigin, fov, entry)
        if ok then
            local score = fovDist
            if priority == "Distance" then score = worldDist
            elseif priority == "Health" then score = hp end
            if score < bestScore then bestScore = score; bestPlayer = player; bestPart = part end
        end
    end
    return bestPlayer, bestPart
end

local FOVState = {
    Gui = nil, Circle = nil, Stroke = nil, FillGrad = nil, StrokeGrad = nil,
    AimVis = false, SilentVis = false, Rot = 0, Color1 = nil, Color2 = nil, Seq = nil,
    LastStyle = nil, LastX = nil, LastY = nil, LastR = nil, LastFillT = nil, LastOutT = nil,
    LastThick = nil, LastRot = nil,
}

local function ensureFovGui()
    if FOVState.Gui and FOVState.Gui.Parent then return end
    local gui = Instance.new("ScreenGui")
    gui.Name = "\0"; gui.IgnoreGuiInset = true; gui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling
    gui.ResetOnSpawn = false; gui.DisplayOrder = 5; gui.Enabled = false; gui.Parent = gethui()
    local circle = Instance.new("Frame")
    circle.Name = "\0"; circle.AnchorPoint = Vector2.new(0.5, 0.5); circle.Position = UDim2.fromScale(0.5, 0.5)
    circle.BackgroundColor3 = Color3.new(1, 1, 1); circle.BackgroundTransparency = 1; circle.BorderSizePixel = 0
    circle.Visible = false; circle.Parent = gui
    local corner = Instance.new("UICorner"); corner.CornerRadius = UDim.new(1, 0); corner.Parent = circle
    local fillGrad = Instance.new("UIGradient"); fillGrad.Parent = circle
    local stroke = Instance.new("UIStroke"); stroke.Color = Color3.new(1, 1, 1); stroke.Thickness = 1
    stroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; stroke.Parent = circle
    local strokeGrad = Instance.new("UIGradient"); strokeGrad.Parent = stroke
    FOVState.Gui = gui; FOVState.Circle = circle; FOVState.Stroke = stroke
    FOVState.FillGrad = fillGrad; FOVState.StrokeGrad = strokeGrad
    FOVState.Seq = nil; FOVState.LastX = nil; FOVState.LastR = nil
end

FOVState.SyncGuiEnabled = function()
    if FOVState.Gui then
        local shouldEnable = (FOVState.AimVis == true) or (FOVState.SilentVis == true)
        if FOVState.Gui.Enabled ~= shouldEnable then FOVState.Gui.Enabled = shouldEnable end
    end
end

local function destroyFovGui()
    FOVState.AimVis = false; FOVState.SilentVis = false
    if FOVState.Gui then
        pcall(function() FOVState.Gui:Destroy() end)
        FOVState.Gui = nil; FOVState.Circle = nil; FOVState.Stroke = nil
        FOVState.FillGrad = nil; FOVState.StrokeGrad = nil; FOVState.Seq = nil
        FOVState.LastStyle = nil; FOVState.LastX = nil; FOVState.LastY = nil; FOVState.LastR = nil
    end
end

local function getEffectiveFovPx(camera)
    local raw = tonumber(getFlag("AimFOV", 150)) or 150
    if raw ~= raw then raw = 150 end
    local fm = getFlag("AimFOVMode", "Pixels")
    if fm == "Degrees" or fm == "Angular (Deg)" then
        local vp = camera.ViewportSize
        local maxPx = math.max(vp.X, vp.Y) * 2
        return math.clamp(fovToPixels(camera, math.clamp(raw, 1, 179)), 4, math.max(4, maxPx))
    end
    return math.max(4, raw)
end

local function updateAimbot(dt)
    local dtSafe = math.min(math.max(dt or 0, 0.0001), 0.1)
    local camera = Workspace.CurrentCamera
    if not EspState.Active or not camera then
        if FOVCircle and FOVCircle.Visible then FOVCircle.Visible = false end
        if FOVOutline and FOVOutline.Visible then FOVOutline.Visible = false end
        FOVState.AimVis = false
        if FOVState.Circle and FOVState.Circle.Visible then FOVState.Circle.Visible = false end
        FOVState.SyncGuiEnabled(); FOVState.LastStyle = nil; return
    end
    local enabled = getFlag("AimEnabled", false)
    local method = getFlag("AimMethod", "Auto")
    local mouseBehavior = UserInputService.MouseBehavior
    local useMouse = (method == "Mouse" or (method == "Auto" and mouseBehavior == Enum.MouseBehavior.LockCenter)) and typeof(mousemoverel) == "function"
    local fov = getEffectiveFovPx(camera)
    local aimOrigin = getAimOrigin(camera, not useMouse)
    local showFov = enabled and getFlag("AimShowFOV", true)
    local fovStyle = getFlag("AimFOVStyle", "Solid")
    local fovColor1 = getColorFlag("AimFOVColor", Color3.fromRGB(255, 255, 255))
    local fovColor2 = getColorFlag("AimFOVColor2", Color3.fromRGB(130, 160, 225))
    local fillTrans = math.clamp(tonumber(getFlag("AimFOVFillTrans", 1)) or 1, 0, 1)
    local outTrans = math.clamp(tonumber(getFlag("AimFOVOutlineTrans", 0.35)) or 0.35, 0, 1)
    local fovThick = math.max(1, math.floor(math.clamp(tonumber(getFlag("AimFOVThickness", 1)) or 1, 1, 5) + 0.5))
    local spinSpeed = tonumber(getFlag("AimFOVSpin", 0)) or 0
    local fovR = math.max(4, math.floor(fov + 0.5))
    local ox, oy = math.floor(aimOrigin.X + 0.5), math.floor(aimOrigin.Y + 0.5)
    local snappedOrigin = Vector2.new(ox, oy)
    local menuVisible = Library.IsMenuGuiVisible and Library.IsMenuGuiVisible()
    local isGrad = (fovStyle == "Gradient" or fovStyle == "Gradient Ring")
    local useGuiFov = showFov and (isGrad or menuVisible or not (FOVCircle and FOVOutline))

    if useGuiFov then
        ensureFovGui()
        if FOVCircle and FOVCircle.Visible then FOVCircle.Visible = false end
        if FOVOutline and FOVOutline.Visible then FOVOutline.Visible = false end
        local targetStyle = isGrad and "Gradient" or "GuiSolid"
        local styleChanged = (FOVState.LastStyle ~= targetStyle)
        FOVState.LastStyle = targetStyle; FOVState.AimVis = true
        if not FOVState.Circle.Visible then FOVState.Circle.Visible = true end
        FOVState.SyncGuiEnabled()
        if isGrad then
            if styleChanged then
                FOVState.FillGrad.Enabled = true; FOVState.StrokeGrad.Enabled = true
                FOVState.Stroke.Color = Color3.new(1, 1, 1)
                FOVState.LastFillT = nil; FOVState.LastOutT = nil; FOVState.LastThick = nil
            end
            if spinSpeed ~= 0 then FOVState.Rot = (FOVState.Rot + spinSpeed * dtSafe) % 360 end
            if not FOVState.Seq or FOVState.Color1 ~= fovColor1 or FOVState.Color2 ~= fovColor2 then
                FOVState.Color1 = fovColor1; FOVState.Color2 = fovColor2
                FOVState.Seq = ColorSequence.new({
                    ColorSequenceKeypoint.new(0, fovColor1),
                    ColorSequenceKeypoint.new(1, fovColor2),
                })
                FOVState.FillGrad.Color = FOVState.Seq; FOVState.StrokeGrad.Color = FOVState.Seq
            end
            if FOVState.LastFillT ~= fillTrans then FOVState.LastFillT = fillTrans; FOVState.Circle.BackgroundTransparency = fillTrans end
            if FOVState.LastRot ~= FOVState.Rot then
                FOVState.LastRot = FOVState.Rot
                FOVState.FillGrad.Rotation = FOVState.Rot; FOVState.StrokeGrad.Rotation = FOVState.Rot
            end
        else
            if styleChanged then
                FOVState.FillGrad.Enabled = false; FOVState.StrokeGrad.Enabled = false
                FOVState.Color1 = nil; FOVState.LastFillT = nil; FOVState.LastOutT = nil; FOVState.LastThick = nil
            end
            if FOVState.LastFillT ~= 1 then FOVState.LastFillT = 1; FOVState.Circle.BackgroundTransparency = 1 end
            if FOVState.Color1 ~= fovColor1 then FOVState.Color1 = fovColor1; FOVState.Stroke.Color = fovColor1 end
        end
        if styleChanged or FOVState.LastX ~= ox or FOVState.LastY ~= oy then
            FOVState.LastX = ox; FOVState.LastY = oy; FOVState.Circle.Position = UDim2.fromOffset(ox, oy)
        end
        if styleChanged or FOVState.LastR ~= fovR then FOVState.LastR = fovR; FOVState.Circle.Size = UDim2.fromOffset(fovR * 2, fovR * 2) end
        if FOVState.LastThick ~= fovThick then FOVState.LastThick = fovThick; FOVState.Stroke.Thickness = fovThick end
        if FOVState.LastOutT ~= outTrans then FOVState.LastOutT = outTrans; FOVState.Stroke.Transparency = outTrans end
    elseif showFov and FOVCircle and FOVOutline then
        FOVState.AimVis = false
        if FOVState.Circle and FOVState.Circle.Visible then FOVState.Circle.Visible = false end
        FOVState.SyncGuiEnabled()
        if FOVState.LastStyle ~= "Drawing" or FOVState.LastX ~= ox or FOVState.LastY ~= oy then
            FOVState.LastX = ox; FOVState.LastY = oy
            FOVCircle.Position = snappedOrigin; FOVOutline.Position = snappedOrigin
        end
        if FOVState.LastStyle ~= "Drawing" or FOVState.LastR ~= fovR then
            FOVState.LastR = fovR; FOVCircle.Radius = fovR; FOVOutline.Radius = fovR
        end
        if FOVState.LastStyle ~= "Drawing" or FOVState.Color1 ~= fovColor1 then
            FOVState.Color1 = fovColor1; FOVCircle.Color = fovColor1
        end
        if FOVState.LastStyle ~= "Drawing" or FOVState.LastThick ~= fovThick then
            FOVState.LastThick = fovThick; FOVCircle.Thickness = fovThick; FOVOutline.Thickness = fovThick + 2
        end
        if FOVState.LastStyle ~= "Drawing" or FOVState.LastOutT ~= outTrans then
            FOVState.LastOutT = outTrans
            local drawAlpha = 1 - outTrans
            FOVCircle.Transparency = drawAlpha; FOVOutline.Transparency = drawAlpha * 0.55
        end
        if FOVState.LastStyle ~= "Drawing" then
            FOVCircle.Visible = true; FOVOutline.Visible = true; FOVState.LastStyle = "Drawing"
        end
    elseif FOVState.LastStyle ~= nil or FOVState.AimVis then
        if FOVCircle then FOVCircle.Visible = false end
        if FOVOutline then FOVOutline.Visible = false end
        FOVState.AimVis = false
        if FOVState.Circle and FOVState.Circle.Visible then FOVState.Circle.Visible = false end
        FOVState.SyncGuiEnabled(); FOVState.LastStyle = nil
    end

    if not enabled or Library.WindowOpenState or not isAimKeyActive() then
        AimState.Target = nil; AimState.TargetPart = nil
        AimState.SmoothedVel = Vector3.new(0, 0, 0); AimState.HasVel = false
        AimState.RemX = 0; AimState.RemY = 0; return
    end
    local target, part = pickAimTarget(camera, aimOrigin, fov)
    if not target or not part then
        AimState.Target = nil; AimState.TargetPart = nil
        AimState.SmoothedVel = Vector3.new(0, 0, 0); AimState.HasVel = false
        AimState.RemX = 0; AimState.RemY = 0; return
    end
    if target ~= AimState.Target then
        AimState.Target = target; AimState.AcquireTime = os.clock()
        AimState.SmoothedVel = Vector3.new(0, 0, 0); AimState.HasVel = false
        AimState.RemX = 0; AimState.RemY = 0
    end
    AimState.TargetPart = part
    local aimWorld = getPredictedPosition(target, part, dtSafe, AimState, "AimPrediction", "AimPredictionScale")
    local humanizer = getFlag("AimHumanizer", true)
    if humanizer then
        local delaySec = (tonumber(getFlag("AimReactionDelay", 35)) or 35) / 1000
        if (os.clock() - AimState.AcquireTime) < delaySec then return end
    end
    local sp = camera:WorldToViewportPoint(aimWorld)
    if sp.Z <= 0 then return end
    local deltaX = sp.X - aimOrigin.X; local deltaY = sp.Y - aimOrigin.Y
    local distPx = math.sqrt(deltaX * deltaX + deltaY * deltaY)
    local smooth = math.max(1, tonumber(getFlag("AimSmoothness", 14)) or 14)
    local closureFactor = 1; local jx, jy = 0, 0
    if humanizer then
        local deadzone = math.max(0, tonumber(getFlag("AimDeadzone", 4.0)) or 4.0)
        if deadzone > 0 and distPx <= deadzone * 0.25 then AimState.RemX = 0; AimState.RemY = 0; return end
        local curve = getFlag("AimCurve", "Exponential")
        if smooth <= 1.001 then closureFactor = 1
        elseif curve == "Linear" then
            local maxStepPx = (2400 / smooth) * dtSafe
            closureFactor = math.min(1, maxStepPx / math.max(distPx, 0.001))
        elseif curve == "Cubic" then
            local distNorm = math.clamp(distPx / math.max(fov, 1), 0, 1)
            local rate = (60 / smooth) * (0.35 + 1.45 * distNorm * distNorm)
            closureFactor = 1 - math.exp(-dtSafe * rate)
        else
            local rate = 60 / smooth
            closureFactor = 1 - math.exp(-dtSafe * rate)
        end
        if deadzone > 0 and distPx < deadzone then
            local t = (distPx - deadzone * 0.25) / (deadzone * 0.75)
            closureFactor = closureFactor * t * t * (3 - 2 * t)
        end
        local jitter = tonumber(getFlag("AimJitter", 0.12)) or 0
        if jitter > 0 then
            local jScale = math.clamp(distPx / 25, 0.25, 1) * math.min(dtSafe * 60, 1.5)
            local t = os.clock() * 7.5
            local nx = type(math.noise) == "function" and (math.noise(t, 0.37) * 2) or math.sin(t * 1.7)
            local ny = type(math.noise) == "function" and (math.noise(0.73, t) * 2) or math.cos(t * 1.3)
            jx = nx * jitter * jScale; jy = ny * jitter * jScale
        end
    end
    closureFactor = math.clamp(closureFactor, 0.001, 1)
    if useMouse then
        local stepX = deltaX * closureFactor + jx; local stepY = deltaY * closureFactor + jy
        if mouseBehavior ~= Enum.MouseBehavior.Default then
            local sensInv = 1 / AimState.GetMouseSensitivity()
            stepX = stepX * sensInv; stepY = stepY * sensInv
        end
        local moveX = stepX + AimState.RemX; local moveY = stepY + AimState.RemY
        local intX = moveX >= 0 and math.floor(moveX + 0.5) or math.ceil(moveX - 0.5)
        local intY = moveY >= 0 and math.floor(moveY + 0.5) or math.ceil(moveY - 0.5)
        AimState.RemX = moveX - intX; AimState.RemY = moveY - intY
        if intX ~= 0 or intY ~= 0 then mousemoverel(intX, intY) end
    else
        local camCF = camera.CFrame; local camPos = camCF.Position
        local upScale = camCF.UpVector.Magnitude
        local baseCF = math.abs(upScale - 1) > 0.002 and CFrame.lookAt(camPos, camPos + camCF.LookVector) or camCF
        local aimPoint = aimWorld
        if jx ~= 0 or jy ~= 0 then
            local halfFov = math.rad(math.clamp(camera.FieldOfView * 0.5, 0.5, 89.5))
            local focalY = (camera.ViewportSize.Y * 0.5) / math.tan(halfFov)
            if focalY > 1 then
                local distW = (aimWorld - camPos).Magnitude
                local pxToWorld = distW / focalY
                aimPoint = aimWorld + baseCF.RightVector * (jx * pxToWorld) - baseCF.UpVector * (jy * pxToWorld)
            end
        end
        local toAim = aimPoint - camPos
        if toAim.Magnitude > 0.001 then
            local targetCF = CFrame.lookAt(camPos, aimPoint)
            local lerpedCF = baseCF:Lerp(targetCF, closureFactor)
            if math.abs(upScale - 1) > 0.002 then
                lerpedCF = lerpedCF * CFrame.new(0, 0, 0, 1, 0, 0, 0, upScale, 0, 0, 0, 1)
            end
            camera.CFrame = lerpedCF
        end
    end
end
--#endregion

--#region Shaders (HLSL + fallback)
local FULLSCREEN_VERTEX_HLSL = [[
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
VSOut main(uint id : SV_VertexID) {
    VSOut o; o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0); return o;
}
]]
local SCENE_PIXEL_HLSL = [[
Texture2D Scene : register(t0);
SamplerState Linear : register(s0);
cbuffer Params : register(b0) { float time; float2 resolution; float2 mouse; };
cbuffer User : register(b1) {
    float mode; float bloomStrength; float bloomThresh; float bloomRadius; float caStrength;
    float vignetteStr; float saturation; float contrast; float brightness; float sharpen;
    float scanlines; float grain; float pixelate; float tintAmount; float3 tintColor; float3 vignetteColor;
};
float hash12(float2 p) { float3 p3 = frac(float3(p.xyx) * 0.1031); p3 += dot(p3, p3.yzx + 33.33); return frac((p3.x + p3.y) * p3.z); }
float3 thermalPalette(float t) {
    float3 c0 = float3(0.05, 0.04, 0.28); float3 c1 = float3(0.45, 0.06, 0.62);
    float3 c2 = float3(0.95, 0.22, 0.08); float3 c3 = float3(1.00, 0.86, 0.18);
    float3 c4 = float3(1.00, 1.00, 0.96);
    float3 col = lerp(c0, c1, smoothstep(0.00, 0.28, t));
    col = lerp(col, c2, smoothstep(0.28, 0.56, t));
    col = lerp(col, c3, smoothstep(0.56, 0.82, t));
    col = lerp(col, c4, smoothstep(0.82, 1.00, t)); return col;
}
float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    float2 res = max(resolution, float2(1.0, 1.0));
    int m = (int)(mode + 0.5);
    float2 suv = uv;
    if (m == 2) { float2 c = suv * 2.0 - 1.0; float2 offset = abs(c.yx) / float2(5.2, 4.4); c = c + c * offset * offset; suv = c * 0.5 + 0.5; }
    if (m == 3) { float wave = sin(suv.y * 24.0 + time * 9.0) * 0.0012; float bar = smoothstep(0.94, 1.0, sin(suv.y * 4.5 - time * 2.4)); suv.x += wave + bar * (hash12(float2(floor(suv.y * 120.0), floor(time * 24.0))) - 0.5) * 0.018; }
    float px = max(pixelate, 0.0);
    float2 grid = max(res / max(px, 1.0), float2(1.0, 1.0));
    float2 puv = (px >= 1.0) ? ((floor(suv * grid) + 0.5) / grid) : suv;
    float2 caDir = (puv - 0.5) * (caStrength / res.x) * 2.2;
    float r = Scene.Sample(Linear, saturate(puv + caDir)).r;
    float g = Scene.Sample(Linear, saturate(puv)).g;
    float b = Scene.Sample(Linear, saturate(puv - caDir)).b;
    float3 col = float3(r, g, b);
    if (sharpen > 0.001) {
        float2 texel = 1.0 / res;
        float3 n0 = Scene.Sample(Linear, saturate(puv + float2(texel.x, 0.0))).rgb;
        float3 n1 = Scene.Sample(Linear, saturate(puv - float2(texel.x, 0.0))).rgb;
        float3 n2 = Scene.Sample(Linear, saturate(puv + float2(0.0, texel.y))).rgb;
        float3 n3 = Scene.Sample(Linear, saturate(puv - float2(0.0, texel.y))).rgb;
        float3 blurAvg = (n0 + n1 + n2 + n3) * 0.25;
        col = col + (col - blurAvg) * sharpen;
    }
    if (bloomStrength > 0.001) {
        float2 bStep = max(bloomRadius, 0.5) / res;
        float2 bDirs[8] = { float2(1,0), float2(-1,0), float2(0,1), float2(0,-1), float2(0.707,0.707), float2(-0.707,0.707), float2(0.707,-0.707), float2(-0.707,-0.707) };
        float3 bloomAcc = float3(0,0,0);
        [unroll] for (int i = 0; i < 8; i++) {
            float3 s1 = Scene.Sample(Linear, saturate(puv + bDirs[i] * bStep)).rgb;
            float3 s2 = Scene.Sample(Linear, saturate(puv + bDirs[i] * bStep * 2.1)).rgb;
            float l1 = dot(s1, float3(0.2126, 0.7152, 0.0722));
            float l2 = dot(s2, float3(0.2126, 0.7152, 0.0722));
            bloomAcc += s1 * smoothstep(bloomThresh, min(bloomThresh + 0.28, 1.0), l1);
            bloomAcc += s2 * smoothstep(bloomThresh, min(bloomThresh + 0.28, 1.0), l2) * 0.65;
        }
        col += (bloomAcc / 13.2) * bloomStrength;
    }
    float lum = dot(col, float3(0.2126, 0.7152, 0.0722));
    col = lerp(float3(lum, lum, lum), col, saturation);
    col = (col - 0.5) * contrast + 0.5; col *= brightness;
    if (m == 4) { float nv = pow(saturate(dot(col, float3(0.299, 0.587, 0.114))), 0.85); col = float3(nv * 0.25, nv * 1.15, nv * 0.32); }
    else if (m == 5) { float heat = saturate(dot(col, float3(0.2126, 0.7152, 0.0722))); col = thermalPalette(heat); }
    else if (m == 6) { float bw = saturate(dot(col, float3(0.299, 0.587, 0.114))); col = float3(bw, bw, bw); }
    else if (m == 8) { float edge = smoothstep(0.32, 0.95, length(suv - 0.5)); float frost = hash12(floor(suv * res * 0.5)) * edge * 0.12; col += float3(frost * 0.7, frost * 0.95, frost); }
    col = lerp(col, col * tintColor, saturate(tintAmount));
    float sl = 1.0 - saturate(scanlines) * 0.35 * (0.5 + 0.5 * sin(suv.y * res.y * 3.14159));
    col *= sl;
    float n = (hash12(suv * res + frac(time * 60.0) * 131.0) - 0.5) * grain;
    col += float3(n, n, n);
    float vig = smoothstep(0.32, 1.02, length((suv - 0.5) * float2(1.22, 1.0)));
    col = lerp(col, col * vignetteColor * 0.35 + vignetteColor * 0.06, saturate(vig * vignetteStr));
    if (m == 2 && (suv.x < 0.0 || suv.x > 1.0 || suv.y < 0.0 || suv.y > 1.0)) col = float3(0, 0, 0);
    return float4(saturate(col), 1.0);
}
]]
local RETICLE_PIXEL_HLSL = [[
cbuffer Params : register(b0) { float time; float2 resolution; float2 mouse; };
cbuffer User : register(b1) { float reticleStyle; float radius; float thickness; float spinSpeed; float opacity; float3 colorA; float3 colorB; };
float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    float2 boxPx = (uv - 0.5) * 128.0;
    float dist = length(boxPx);
    float angle = atan2(boxPx.y, boxPx.x) + time * spinSpeed;
    float grad = 0.5 + 0.5 * sin(angle * 2.0 + time * 1.5);
    float3 gradCol = lerp(colorA, colorB, grad);
    int st = (int)(reticleStyle + 0.5);
    float alpha = 0.0; float3 col = gradCol;
    if (st == 0) {
        float ring = 1.0 - smoothstep(thickness * 0.5, thickness * 0.5 + 1.2, abs(dist - radius));
        float arcMask = smoothstep(-0.15, 0.25, sin(angle * 3.0));
        float halo = exp(-abs(dist - radius) * 0.35) * 0.45;
        float dotMask = 1.0 - smoothstep(1.4, 2.5, dist);
        alpha = saturate(ring * (0.35 + 0.65 * arcMask) + halo + dotMask);
    } else if (st == 1) {
        float c = cos(time * spinSpeed); float s = sin(time * spinSpeed);
        float2 rp = float2(boxPx.x * c - boxPx.y * s, boxPx.x * s + boxPx.y * c);
        float inBand = step(radius * 0.45, dist) * (1.0 - step(radius * 1.15, dist));
        float tickX = (1.0 - smoothstep(thickness * 0.5, thickness * 0.5 + 1.1, abs(rp.y))) * inBand;
        float tickY = (1.0 - smoothstep(thickness * 0.5, thickness * 0.5 + 1.1, abs(rp.x))) * inBand;
        float ring = (1.0 - smoothstep(0.8, 1.8, abs(dist - radius * 0.78))) * 0.4;
        float dotMask = 1.0 - smoothstep(1.2, 2.2, dist);
        alpha = saturate(max(tickX, tickY) + ring + dotMask);
    } else {
        float pulseR = radius + sin(time * (2.0 + spinSpeed * 2.0)) * 3.0;
        float ring = 1.0 - smoothstep(thickness * 0.5, thickness * 0.5 + 1.4, abs(dist - pulseR));
        float glow = exp(-abs(dist - pulseR) * 0.28) * 0.65;
        float core = 1.0 - smoothstep(1.8, 3.2, dist);
        alpha = saturate(ring + glow + core);
    }
    alpha *= saturate(opacity);
    return float4(col * alpha, alpha);
}
]]
-- NOTE: this file is already long. Shaders/world/camera/crosshair/movement/preview/destroy/connections
-- are in Part 4b (next message) — say "go" for Part 4b.

local _ = FULLSCREEN_VERTEX_HLSL
local _ = SCENE_PIXEL_HLSL
local _ = RETICLE_PIXEL_HLSL
--#region Shaders state + fallback
local ShaderState = {
    Supported = false, Scene = nil, Reticle = nil,
    LastMode = 1, LastScene = {}, LastReticle = {}, LastReticleOrigin = nil,
    SceneVisible = false, ReticleVisible = false,
    FallbackCC = nil, FallbackBloom = nil, FallbackGui = nil,
    VignetteHolder = nil, VignetteEdges = nil, ScanlineHolder = nil, ScanlineBars = nil,
    FallbackReticleRoot = nil, FallbackReticleRing = nil, FallbackReticleStroke = nil,
    FallbackReticleGrad = nil, FallbackReticleDot = nil, FallbackReticleArms = nil,
    FallbackReticleRot = 0, FallbackReticlePhase = 0, FallbackCache = {},
}

function ShaderState.SetUniform(shader, cache, key, val)
    if cache[key] == val then return end
    local ok = pcall(function() shader:Set(key, val) end)
    if ok then cache[key] = val end
end

function ShaderState.EnsureFallbackGui()
    if ShaderState.FallbackGui and ShaderState.FallbackGui.Parent then return ShaderState.FallbackGui end
    local gui = Instance.new("ScreenGui")
    gui.Name = "\0"; gui.IgnoreGuiInset = true; gui.ResetOnSpawn = false
    gui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling; gui.DisplayOrder = 1; gui.Enabled = false
    gui.Parent = gethui()

    local vigHolder = Instance.new("Frame")
    vigHolder.Name = "\0"; vigHolder.Size = UDim2.fromScale(1, 1); vigHolder.BackgroundTransparency = 1
    vigHolder.BorderSizePixel = 0; vigHolder.Visible = false; vigHolder.ZIndex = 1; vigHolder.Parent = gui
    local edgeSpecs = {
        { pos = UDim2.fromScale(0, 0), size = UDim2.fromScale(1, 0.28), rot = 90 },
        { pos = UDim2.fromScale(0, 0.72), size = UDim2.fromScale(1, 0.28), rot = -90 },
        { pos = UDim2.fromScale(0, 0), size = UDim2.fromScale(0.22, 1), rot = 0 },
        { pos = UDim2.fromScale(0.78, 0), size = UDim2.fromScale(0.22, 1), rot = 180 },
    }
    local vigEdges = table.create(4)
    for i, spec in ipairs(edgeSpecs) do
        local f = Instance.new("Frame")
        f.Name = "\0"; f.Position = spec.pos; f.Size = spec.size; f.BorderSizePixel = 0
        f.BackgroundColor3 = Color3.new(0, 0, 0); f.BackgroundTransparency = 0; f.ZIndex = 1; f.Parent = vigHolder
        local grad = Instance.new("UIGradient")
        grad.Rotation = spec.rot
        grad.Transparency = NumberSequence.new({
            NumberSequenceKeypoint.new(0, 0.35),
            NumberSequenceKeypoint.new(0.55, 0.85),
            NumberSequenceKeypoint.new(1, 1),
        })
        grad.Parent = f
        vigEdges[i] = { Frame = f, Grad = grad }
    end

    local scanHolder = Instance.new("Frame")
    scanHolder.Name = "\0"; scanHolder.Size = UDim2.fromScale(1, 1); scanHolder.BackgroundTransparency = 1
    scanHolder.BorderSizePixel = 0; scanHolder.Visible = false; scanHolder.ZIndex = 2; scanHolder.Parent = gui
    local scanCount = 72
    local scanBars = table.create(scanCount)
    for i = 1, scanCount do
        local bar = Instance.new("Frame")
        bar.Name = "\0"; bar.Position = UDim2.new(0, 0, (i - 1) / scanCount, 0); bar.Size = UDim2.new(1, 0, 0, 1)
        bar.BorderSizePixel = 0; bar.BackgroundColor3 = Color3.new(0, 0, 0); bar.BackgroundTransparency = 0.85
        bar.ZIndex = 2; bar.Parent = scanHolder; scanBars[i] = bar
    end

    local retRoot = Instance.new("Frame")
    retRoot.Name = "\0"; retRoot.AnchorPoint = Vector2.new(0.5, 0.5); retRoot.Position = UDim2.fromScale(0.5, 0.5)
    retRoot.Size = UDim2.fromOffset(0, 0); retRoot.BackgroundTransparency = 1; retRoot.BorderSizePixel = 0
    retRoot.Visible = false; retRoot.ZIndex = 3; retRoot.Parent = gui
    local retRing = Instance.new("Frame")
    retRing.Name = "\0"; retRing.AnchorPoint = Vector2.new(0.5, 0.5); retRing.Position = UDim2.fromOffset(0, 0)
    retRing.Size = UDim2.fromOffset(32, 32); retRing.BackgroundTransparency = 1; retRing.BorderSizePixel = 0
    retRing.ZIndex = 3; retRing.Parent = retRoot
    local retCorner = Instance.new("UICorner"); retCorner.CornerRadius = UDim.new(1, 0); retCorner.Parent = retRing
    local retStroke = Instance.new("UIStroke"); retStroke.Color = Color3.new(1, 1, 1); retStroke.Thickness = 2
    retStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; retStroke.Parent = retRing
    local retGrad = Instance.new("UIGradient"); retGrad.Parent = retStroke
    local retDot = Instance.new("Frame")
    retDot.Name = "\0"; retDot.AnchorPoint = Vector2.new(0.5, 0.5); retDot.Position = UDim2.fromOffset(0, 0)
    retDot.Size = UDim2.fromOffset(3, 3); retDot.BackgroundColor3 = Color3.new(1, 1, 1); retDot.BorderSizePixel = 0
    retDot.ZIndex = 4; retDot.Parent = retRoot
    local dotCorner = Instance.new("UICorner"); dotCorner.CornerRadius = UDim.new(1, 0); dotCorner.Parent = retDot
    local retArms = table.create(4)
    for i = 1, 4 do
        local arm = Instance.new("Frame")
        arm.Name = "\0"; arm.AnchorPoint = Vector2.new(0.5, 0.5); arm.BorderSizePixel = 0
        arm.BackgroundColor3 = Color3.new(1, 1, 1); arm.Visible = false; arm.ZIndex = 4; arm.Parent = retRoot
        retArms[i] = arm
    end

    ShaderState.FallbackGui = gui; ShaderState.VignetteHolder = vigHolder; ShaderState.VignetteEdges = vigEdges
    ShaderState.ScanlineHolder = scanHolder; ShaderState.ScanlineBars = scanBars
    ShaderState.FallbackReticleRoot = retRoot; ShaderState.FallbackReticleRing = retRing
    ShaderState.FallbackReticleStroke = retStroke; ShaderState.FallbackReticleGrad = retGrad
    ShaderState.FallbackReticleDot = retDot; ShaderState.FallbackReticleArms = retArms
    ShaderState.FallbackCache = {}
    return gui
end

function ShaderState.DisableFallbackScene()
    if ShaderState.FallbackCC and ShaderState.FallbackCC.Enabled then ShaderState.FallbackCC.Enabled = false end
    if ShaderState.FallbackBloom and ShaderState.FallbackBloom.Enabled then ShaderState.FallbackBloom.Enabled = false end
    if ShaderState.VignetteHolder and ShaderState.VignetteHolder.Visible then ShaderState.VignetteHolder.Visible = false end
    if ShaderState.ScanlineHolder and ShaderState.ScanlineHolder.Visible then ShaderState.ScanlineHolder.Visible = false end
    if ShaderState.FallbackGui and ShaderState.FallbackGui.Enabled then
        local retVis = ShaderState.FallbackReticleRoot and ShaderState.FallbackReticleRoot.Visible
        if not retVis then ShaderState.FallbackGui.Enabled = false end
    end
end

function ShaderState.DisableFallbackReticle()
    if ShaderState.FallbackReticleRoot and ShaderState.FallbackReticleRoot.Visible then ShaderState.FallbackReticleRoot.Visible = false end
    if ShaderState.FallbackGui and ShaderState.FallbackGui.Enabled then
        local vigVis = ShaderState.VignetteHolder and ShaderState.VignetteHolder.Visible
        local scanVis = ShaderState.ScanlineHolder and ShaderState.ScanlineHolder.Visible
        if not vigVis and not scanVis then ShaderState.FallbackGui.Enabled = false end
    end
end

function ShaderState.DestroyFallback()
    if ShaderState.FallbackCC then pcall(function() ShaderState.FallbackCC:Destroy() end); ShaderState.FallbackCC = nil end
    if ShaderState.FallbackBloom then pcall(function() ShaderState.FallbackBloom:Destroy() end); ShaderState.FallbackBloom = nil end
    if ShaderState.FallbackGui then pcall(function() ShaderState.FallbackGui:Destroy() end); ShaderState.FallbackGui = nil end
    ShaderState.VignetteHolder = nil; ShaderState.VignetteEdges = nil
    ShaderState.ScanlineHolder = nil; ShaderState.ScanlineBars = nil
    ShaderState.FallbackReticleRoot = nil; ShaderState.FallbackReticleRing = nil; ShaderState.FallbackReticleStroke = nil
    ShaderState.FallbackReticleGrad = nil; ShaderState.FallbackReticleDot = nil; ShaderState.FallbackReticleArms = nil
    ShaderState.FallbackCache = {}
end

if hasDrawing then
    do
        local s, r
        local ok = pcall(function()
            s = Drawing.new("Shader"); s.Vertex = FULLSCREEN_VERTEX_HLSL; s.Pixel = SCENE_PIXEL_HLSL
            s.Position = Vector2.new(0, 0); s.Size = Vector2.new(0, 0); s.ZIndex = 0; s.Visible = false
            s:Create(); s:Set("mode", 1)
            r = Drawing.new("Shader"); r.Vertex = FULLSCREEN_VERTEX_HLSL; r.Pixel = RETICLE_PIXEL_HLSL
            r.Position = Vector2.new(0, 0); r.Size = Vector2.new(128, 128); r.ZIndex = 2; r.Visible = false
            r:Create(); r:Set("reticleStyle", 0)
            ShaderState.Scene = s; ShaderState.Reticle = r; ShaderState.Supported = true
        end)
        if not ok then
            if s then safeRemoveDrawing(s) end
            if r then safeRemoveDrawing(r) end
            ShaderState.Scene = nil; ShaderState.Reticle = nil; ShaderState.Supported = false
        end
    end
end

local WorldState = { Applied = false, Saved = nil, SavedAtmosphere = nil, CreatedBloom = nil }

local function captureWorldDefaults()
    if not WorldState.Saved then
        WorldState.Saved = {
            ClockTime = Lighting.ClockTime, Brightness = Lighting.Brightness,
            Ambient = Lighting.Ambient, OutdoorAmbient = Lighting.OutdoorAmbient,
            FogEnd = Lighting.FogEnd, FogStart = Lighting.FogStart,
        }
    end
    if not WorldState.SavedAtmosphere or not WorldState.SavedAtmosphere.Instance or not WorldState.SavedAtmosphere.Instance.Parent then
        local atmo = Lighting:FindFirstChildOfClass("Atmosphere")
        if atmo then
            WorldState.SavedAtmosphere = { Instance = atmo, Density = atmo.Density, Haze = atmo.Haze }
        else WorldState.SavedAtmosphere = nil end
    end
end

local function restoreWorldDefaults()
    if not WorldState.Applied or not WorldState.Saved then return end
    WorldState.Applied = false
    local saved = WorldState.Saved
    pcall(function()
        Lighting.ClockTime = saved.ClockTime; Lighting.Brightness = saved.Brightness
        Lighting.Ambient = saved.Ambient; Lighting.OutdoorAmbient = saved.OutdoorAmbient
        Lighting.FogEnd = saved.FogEnd; Lighting.FogStart = saved.FogStart
    end)
    if WorldState.SavedAtmosphere and WorldState.SavedAtmosphere.Instance and WorldState.SavedAtmosphere.Instance.Parent then
        pcall(function()
            WorldState.SavedAtmosphere.Instance.Density = WorldState.SavedAtmosphere.Density
            WorldState.SavedAtmosphere.Instance.Haze = WorldState.SavedAtmosphere.Haze
        end)
    end
    if WorldState.CreatedBloom then pcall(function() WorldState.CreatedBloom:Destroy() end); WorldState.CreatedBloom = nil end
    WorldState.Saved = nil; WorldState.SavedAtmosphere = nil
end

local function updateShadersAndWorld(dt)
    if not EspState.Active then return end
    local dtSafe = math.min(math.max(dt or 0, 0.0001), 0.1)
    local shaderOn = getFlag("ShaderEnabled", false)
    if ShaderState.Supported and ShaderState.Scene then
        local s = ShaderState.Scene
        if shaderOn then
            local presetName = getFlag("ShaderPreset", "Bloom")
            local resolvedPreset = SHADER_PRESETS[presetName] and presetName or LEGACY_SHADER_PRESETS[presetName]
            local preset = resolvedPreset and SHADER_PRESETS[resolvedPreset] or nil
            if preset and preset.mode then ShaderState.LastMode = preset.mode end
            local mode = preset and preset.mode or (presetName == "Custom" and (ShaderState.LastMode or 1) or 0)
            local tintEnable = getFlag("ShaderTintEnable", true)
            local tintColor = getColorFlag("ShaderTintColor", Color3.fromRGB(145, 200, 255))
            local vigColor = getColorFlag("ShaderVignetteColor", Color3.fromRGB(18, 28, 60))
            if not ShaderState.SceneVisible then s.Visible = true; ShaderState.SceneVisible = true end
            local c = ShaderState.LastScene; local setU = ShaderState.SetUniform
            setU(s, c, "mode", mode)
            setU(s, c, "bloomStrength", tonumber(getFlag("ShaderBloom", 0.85)) or 0)
            setU(s, c, "bloomThresh", tonumber(getFlag("ShaderBloomThresh", 0.58)) or 0.58)
            setU(s, c, "bloomRadius", tonumber(getFlag("ShaderBloomRadius", 3.2)) or 3.2)
            setU(s, c, "caStrength", tonumber(getFlag("ShaderCA", 2.2)) or 0)
            setU(s, c, "vignetteStr", tonumber(getFlag("ShaderVignette", 0.42)) or 0)
            setU(s, c, "saturation", tonumber(getFlag("ShaderSaturation", 1.25)) or 1)
            setU(s, c, "contrast", tonumber(getFlag("ShaderContrast", 1.12)) or 1)
            setU(s, c, "brightness", tonumber(getFlag("ShaderBrightness", 1.04)) or 1)
            setU(s, c, "sharpen", tonumber(getFlag("ShaderSharpen", 0.35)) or 0)
            setU(s, c, "scanlines", tonumber(getFlag("ShaderScanlines", 0)) or 0)
            setU(s, c, "grain", tonumber(getFlag("ShaderGrain", 0.03)) or 0)
            setU(s, c, "pixelate", tonumber(getFlag("ShaderPixelate", 0)) or 0)
            setU(s, c, "tintAmount", tintEnable and (tonumber(getFlag("ShaderTintAmount", 0.18)) or 0) or 0)
            setU(s, c, "tintColor", tintColor); setU(s, c, "vignetteColor", vigColor)
        elseif ShaderState.SceneVisible then s.Visible = false; ShaderState.SceneVisible = false end
    elseif shaderOn then
        local presetName = getFlag("ShaderPreset", "Bloom")
        local resolvedPreset = SHADER_PRESETS[presetName] and presetName or LEGACY_SHADER_PRESETS[presetName]
        local preset = resolvedPreset and SHADER_PRESETS[resolvedPreset] or nil
        if preset and preset.mode then ShaderState.LastMode = preset.mode end
        local mode = preset and preset.mode or (presetName == "Custom" and (ShaderState.LastMode or 1) or 1)
        local bloomStr = math.max(0, tonumber(getFlag("ShaderBloom", 0.85)) or 0)
        local bloomThresh = math.clamp(tonumber(getFlag("ShaderBloomThresh", 0.58)) or 0.58, 0.2, 0.95)
        local bloomRadius = math.clamp(tonumber(getFlag("ShaderBloomRadius", 3.2)) or 3.2, 1, 6)
        local satRaw = math.clamp(tonumber(getFlag("ShaderSaturation", 1.25)) or 1, 0, 2)
        local conRaw = math.clamp(tonumber(getFlag("ShaderContrast", 1.12)) or 1, 0.5, 2)
        local briRaw = math.clamp(tonumber(getFlag("ShaderBrightness", 1.04)) or 1, 0.5, 2)
        local tintEnable = getFlag("ShaderTintEnable", true)
        local tintAmt = tintEnable and math.clamp(tonumber(getFlag("ShaderTintAmount", 0.18)) or 0, 0, 1) or 0
        local tintColor = getColorFlag("ShaderTintColor", Color3.fromRGB(145, 200, 255))
        local vigStr = math.clamp(tonumber(getFlag("ShaderVignette", 0.42)) or 0, 0, 1)
        local vigColor = getColorFlag("ShaderVignetteColor", Color3.fromRGB(18, 28, 60))
        local scanStr = math.clamp(tonumber(getFlag("ShaderScanlines", 0)) or 0, 0, 1)
        local ccSat = math.clamp(satRaw - 1, -1, 1)
        local ccCon = math.clamp((conRaw - 1) * 1.1, -1, 2)
        local ccBri = math.clamp((briRaw - 1) * 0.6, -0.5, 0.5)
        local ccTint = tintAmt > 0.001 and Color3.new(1, 1, 1):Lerp(tintColor, tintAmt) or Color3.new(1, 1, 1)
        if presetName ~= "Custom" then
            if mode == 4 then ccSat = -0.78; ccCon = math.clamp(ccCon + 0.18, -1, 2); ccBri = math.clamp(ccBri + 0.08, -0.5, 0.5); ccTint = Color3.fromRGB(95, 255, 115):Lerp(tintColor, 0.25)
            elseif mode == 5 then ccSat = 0.7; ccCon = math.clamp(ccCon + 0.45, -1, 2); ccBri = math.clamp(ccBri + 0.06, -0.5, 0.5); ccTint = Color3.fromRGB(255, 130, 75)
            elseif mode == 6 then ccSat = -1; ccCon = math.clamp(ccCon + 0.22, -1, 2); ccTint = Color3.new(1, 1, 1)
            elseif mode == 8 then ccSat = math.clamp(ccSat - 0.12, -1, 1); ccTint = Color3.new(1, 1, 1):Lerp(tintColor, math.max(tintAmt, 0.28)) end
        end
        if not ShaderState.FallbackCC or not ShaderState.FallbackCC.Parent then
            local cc = Instance.new("ColorCorrectionEffect"); cc.Name = "\0"; cc.Parent = Lighting
            ShaderState.FallbackCC = cc; ShaderState.FallbackCache.ccSet = false
        end
        local cc = ShaderState.FallbackCC; local fc = ShaderState.FallbackCache
        if not cc.Enabled then cc.Enabled = true end
        if not fc.ccSet or fc.ccSat ~= ccSat then cc.Saturation = ccSat; fc.ccSat = ccSat end
        if not fc.ccSet or fc.ccCon ~= ccCon then cc.Contrast = ccCon; fc.ccCon = ccCon end
        if not fc.ccSet or fc.ccBri ~= ccBri then cc.Brightness = ccBri; fc.ccBri = ccBri end
        if not fc.ccSet or fc.ccTint ~= ccTint then cc.TintColor = ccTint; fc.ccTint = ccTint end
        fc.ccSet = true
        if bloomStr > 0.01 then
            if not ShaderState.FallbackBloom or not ShaderState.FallbackBloom.Parent then
                local bloom = Instance.new("BloomEffect"); bloom.Name = "\0"; bloom.Parent = Lighting
                ShaderState.FallbackBloom = bloom; fc.blSet = false
            end
            local bl = ShaderState.FallbackBloom
            local blInt = math.clamp(bloomStr * 1.15, 0, 4)
            local blThr = math.clamp(0.55 + bloomThresh * 1.1, 0.5, 2.0)
            local blSz = math.clamp(math.floor(bloomRadius * 8 + 0.5), 8, 56)
            if not bl.Enabled then bl.Enabled = true end
            if not fc.blSet or fc.blInt ~= blInt then bl.Intensity = blInt; fc.blInt = blInt end
            if not fc.blSet or fc.blThr ~= blThr then bl.Threshold = blThr; fc.blThr = blThr end
            if not fc.blSet or fc.blSz ~= blSz then bl.Size = blSz; fc.blSz = blSz end
            fc.blSet = true
        elseif ShaderState.FallbackBloom and ShaderState.FallbackBloom.Enabled then ShaderState.FallbackBloom.Enabled = false end
        local needVig = vigStr > 0.01; local needScan = scanStr > 0.01
        if needVig or needScan then
            local gui = ShaderState.EnsureFallbackGui()
            if not gui.Enabled then gui.Enabled = true end
            if needVig then
                if not ShaderState.VignetteHolder.Visible then ShaderState.VignetteHolder.Visible = true end
                if fc.vigStr ~= vigStr or fc.vigColor ~= vigColor then
                    fc.vigStr = vigStr; fc.vigColor = vigColor
                    local edgeAlpha = math.clamp(1 - vigStr * 0.72, 0.15, 1)
                    local midAlpha = math.clamp(1 - vigStr * 0.22, 0.55, 1)
                    local seq = NumberSequence.new({
                        NumberSequenceKeypoint.new(0, edgeAlpha),
                        NumberSequenceKeypoint.new(0.55, midAlpha),
                        NumberSequenceKeypoint.new(1, 1),
                    })
                    for i = 1, 4 do
                        local e = ShaderState.VignetteEdges[i]
                        e.Frame.BackgroundColor3 = vigColor; e.Grad.Transparency = seq
                    end
                end
            elseif ShaderState.VignetteHolder and ShaderState.VignetteHolder.Visible then ShaderState.VignetteHolder.Visible = false end
            if needScan then
                if not ShaderState.ScanlineHolder.Visible then ShaderState.ScanlineHolder.Visible = true end
                if fc.scanStr ~= scanStr then
                    fc.scanStr = scanStr
                    local barTrans = math.clamp(1 - scanStr * 0.24, 0.65, 1)
                    local bars = ShaderState.ScanlineBars
                    for i = 1, #bars do bars[i].BackgroundTransparency = barTrans end
                end
            elseif ShaderState.ScanlineHolder and ShaderState.ScanlineHolder.Visible then ShaderState.ScanlineHolder.Visible = false end
        else
            if ShaderState.VignetteHolder and ShaderState.VignetteHolder.Visible then ShaderState.VignetteHolder.Visible = false end
            if ShaderState.ScanlineHolder and ShaderState.ScanlineHolder.Visible then ShaderState.ScanlineHolder.Visible = false end
        end
    else ShaderState.DisableFallbackScene() end

    local reticleOn = getFlag("ShaderReticleEnabled", false)
    if ShaderState.Supported and ShaderState.Reticle then
        local r = ShaderState.Reticle; local camera = Workspace.CurrentCamera
        if reticleOn and camera then
            local origin = getAimOrigin(camera)
            local styleName = getFlag("ShaderReticleStyle", "Ring")
            local styleIdx = (styleName == "Cross" or styleName == "Spinning Cross") and 1 or ((styleName == "Pulse" or styleName == "Pulse Core") and 2 or 0)
            local colA = getColorFlag("ShaderReticleColorA", Color3.fromRGB(255, 255, 255))
            local colB = getColorFlag("ShaderReticleColorB", Color3.fromRGB(130, 160, 225))
            if ShaderState.LastReticleOrigin ~= origin then r.Position = origin - Vector2.new(64, 64); ShaderState.LastReticleOrigin = origin end
            if not ShaderState.ReticleVisible then r.Visible = true; ShaderState.ReticleVisible = true end
            local c = ShaderState.LastReticle; local setU = ShaderState.SetUniform
            setU(r, c, "reticleStyle", styleIdx)
            setU(r, c, "radius", tonumber(getFlag("ShaderReticleRadius", 16)) or 16)
            setU(r, c, "thickness", 2.0)
            setU(r, c, "spinSpeed", tonumber(getFlag("ShaderReticleSpeed", 1.6)) or 1.6)
            setU(r, c, "opacity", 1.0)
            setU(r, c, "colorA", colA); setU(r, c, "colorB", colB)
        elseif ShaderState.ReticleVisible then r.Visible = false; ShaderState.ReticleVisible = false end
    elseif reticleOn then
        local camera = Workspace.CurrentCamera
        if camera then
            local gui = ShaderState.EnsureFallbackGui()
            if not gui.Enabled then gui.Enabled = true end
            local origin = getAimOrigin(camera)
            local ox, oy = math.floor(origin.X + 0.5), math.floor(origin.Y + 0.5)
            local styleName = getFlag("ShaderReticleStyle", "Ring")
            local styleIdx = (styleName == "Cross" or styleName == "Spinning Cross") and 1 or ((styleName == "Pulse" or styleName == "Pulse Core") and 2 or 0)
            local colA = getColorFlag("ShaderReticleColorA", Color3.fromRGB(255, 255, 255))
            local colB = getColorFlag("ShaderReticleColorB", Color3.fromRGB(130, 160, 225))
            local rad = math.clamp(tonumber(getFlag("ShaderReticleRadius", 16)) or 16, 6, 48)
            local spd = tonumber(getFlag("ShaderReticleSpeed", 1.6)) or 1.6
            ShaderState.FallbackReticleRot = (ShaderState.FallbackReticleRot + spd * 65 * dtSafe) % 360
            ShaderState.FallbackReticlePhase = (ShaderState.FallbackReticlePhase + (2 + spd * 2) * dtSafe) % (math.pi * 2)
            local drawR = styleIdx == 2 and math.max(4, math.floor(rad + math.sin(ShaderState.FallbackReticlePhase) * 3 + 0.5)) or math.max(4, math.floor(rad + 0.5))
            local root = ShaderState.FallbackReticleRoot; local ring = ShaderState.FallbackReticleRing; local fc = ShaderState.FallbackCache
            if not root.Visible then root.Visible = true end
            if fc.retX ~= ox or fc.retY ~= oy then fc.retX, fc.retY = ox, oy; root.Position = UDim2.fromOffset(ox, oy) end
            if fc.retColA ~= colA or fc.retColB ~= colB then
                fc.retColA, fc.retColB = colA, colB
                ShaderState.FallbackReticleGrad.Color = ColorSequence.new({
                    ColorSequenceKeypoint.new(0, colA), ColorSequenceKeypoint.new(1, colB),
                })
                ShaderState.FallbackReticleDot.BackgroundColor3 = colA
                for i = 1, 4 do ShaderState.FallbackReticleArms[i].BackgroundColor3 = colA end
            end
            ShaderState.FallbackReticleGrad.Rotation = ShaderState.FallbackReticleRot
            ring.Size = UDim2.fromOffset(drawR * 2, drawR * 2)
            ShaderState.FallbackReticleStroke.Transparency = (styleIdx == 1) and 0.55 or 0.15
            local showArms = (styleIdx == 1)
            root.Rotation = showArms and ShaderState.FallbackReticleRot or 0
            local arms = ShaderState.FallbackReticleArms
            if showArms then
                local armLen = math.max(4, math.floor(drawR * 0.6 + 0.5))
                local armOff = math.floor(drawR * 0.8 + 0.5)
                arms[1].Position = UDim2.fromOffset(0, -armOff); arms[1].Size = UDim2.fromOffset(2, armLen)
                arms[2].Position = UDim2.fromOffset(0, armOff); arms[2].Size = UDim2.fromOffset(2, armLen)
                arms[3].Position = UDim2.fromOffset(-armOff, 0); arms[3].Size = UDim2.fromOffset(armLen, 2)
                arms[4].Position = UDim2.fromOffset(armOff, 0); arms[4].Size = UDim2.fromOffset(armLen, 2)
                for i = 1, 4 do arms[i].Visible = true end
            elseif fc.retShowArms then for i = 1, 4 do arms[i].Visible = false end end
            fc.retShowArms = showArms
        else ShaderState.DisableFallbackReticle() end
    else ShaderState.DisableFallbackReticle() end

    if getFlag("WorldEnabled", false) then
        captureWorldDefaults(); WorldState.Applied = true
        local targetTime = tonumber(getFlag("WorldClockTime", 23.5)) or 14
        local targetBright = tonumber(getFlag("WorldBrightness", 1.4)) or 2
        local targetAmbient = getColorFlag("WorldAmbient", Color3.fromRGB(28, 34, 64))
        local targetOutdoor = getColorFlag("WorldOutdoorAmbient", Color3.fromRGB(52, 68, 120))
        if math.abs(Lighting.ClockTime - targetTime) > 0.001 then Lighting.ClockTime = targetTime end
        if math.abs(Lighting.Brightness - targetBright) > 0.001 then Lighting.Brightness = targetBright end
        if Lighting.Ambient ~= targetAmbient then Lighting.Ambient = targetAmbient end
        if Lighting.OutdoorAmbient ~= targetOutdoor then Lighting.OutdoorAmbient = targetOutdoor end
        if getFlag("WorldNoFog", true) then
            if Lighting.FogEnd ~= 100000 then Lighting.FogEnd = 100000 end
            if Lighting.FogStart ~= 100000 then Lighting.FogStart = 100000 end
            local atmo = WorldState.SavedAtmosphere and WorldState.SavedAtmosphere.Instance
            if atmo and atmo.Parent then
                if atmo.Density ~= 0 then atmo.Density = 0 end
                if atmo.Haze ~= 0 then atmo.Haze = 0 end
            end
        elseif WorldState.Saved then
            if Lighting.FogEnd ~= WorldState.Saved.FogEnd then Lighting.FogEnd = WorldState.Saved.FogEnd end
            if Lighting.FogStart ~= WorldState.Saved.FogStart then Lighting.FogStart = WorldState.Saved.FogStart end
            local atmo = WorldState.SavedAtmosphere and WorldState.SavedAtmosphere.Instance
            if atmo and atmo.Parent then
                if atmo.Density ~= WorldState.SavedAtmosphere.Density then atmo.Density = WorldState.SavedAtmosphere.Density end
                if atmo.Haze ~= WorldState.SavedAtmosphere.Haze then atmo.Haze = WorldState.SavedAtmosphere.Haze end
            end
        end
        if getFlag("WorldBloom", true) then
            if not WorldState.CreatedBloom or not WorldState.CreatedBloom.Parent then
                local bloom = Instance.new("BloomEffect"); bloom.Name = "\0"; bloom.Threshold = 0.88; bloom.Size = 24; bloom.Parent = Lighting
                WorldState.CreatedBloom = bloom
            end
            local targetIntensity = tonumber(getFlag("WorldBloomIntensity", 1.1)) or 1.1
            if not WorldState.CreatedBloom.Enabled then WorldState.CreatedBloom.Enabled = true end
            if math.abs(WorldState.CreatedBloom.Intensity - targetIntensity) > 0.001 then WorldState.CreatedBloom.Intensity = targetIntensity end
        elseif WorldState.CreatedBloom and WorldState.CreatedBloom.Enabled then WorldState.CreatedBloom.Enabled = false end
    else restoreWorldDefaults() end
end
--#endregion

--#region Camera & Crosshair
local CamState = { FovBound = false, AspectBound = false, OriginalFov = nil, CurrentAspect = 1 }
local CAM_FOV_BIND = "cam_fov_override"
local CAM_ASPECT_BIND = "cam_aspect_ratio"
local CAM_PRIORITY = Enum.RenderPriority.Camera.Value + 1

local function updateCameraAndAspect(dt)
    if not EspState.Active then return end
    local camera = Workspace.CurrentCamera
    if getFlag("CamOverrideFov", false) then
        if CamState.OriginalFov == nil and camera then CamState.OriginalFov = camera.FieldOfView end
        if not CamState.FovBound then
            CamState.FovBound = true
            RunService:BindToRenderStep(CAM_FOV_BIND, CAM_PRIORITY, function()
                local cam = Workspace.CurrentCamera
                if cam and getFlag("CamOverrideFov", false) then
                    cam.FieldOfView = math.clamp(tonumber(getFlag("CamFovValue", 90)) or 90, 30, 120)
                end
            end)
        end
    else
        if CamState.FovBound then pcall(function() RunService:UnbindFromRenderStep(CAM_FOV_BIND) end); CamState.FovBound = false end
        if CamState.OriginalFov ~= nil and camera then camera.FieldOfView = CamState.OriginalFov; CamState.OriginalFov = nil end
    end
    local targetAspect = getFlag("CamAspectEnable", false) and (math.clamp(tonumber(getFlag("CamAspectStretch", 75)) or 75, 25, 150) / 100) or 1
    CamState.CurrentAspect = CamState.CurrentAspect + (targetAspect - CamState.CurrentAspect) * (1 - math.exp(-dt * 14))
    if math.abs(CamState.CurrentAspect - 1) > 0.002 then
        if not CamState.AspectBound then
            CamState.AspectBound = true
            RunService:BindToRenderStep(CAM_ASPECT_BIND, CAM_PRIORITY, function()
                local cam = Workspace.CurrentCamera
                if cam and math.abs(CamState.CurrentAspect - 1) > 0.002 then
                    cam.CFrame = cam.CFrame * CFrame.new(0, 0, 0, 1, 0, 0, 0, CamState.CurrentAspect, 0, 0, 0, 1)
                end
            end)
        end
    elseif CamState.AspectBound then pcall(function() RunService:UnbindFromRenderStep(CAM_ASPECT_BIND) end); CamState.AspectBound = false end
end

local function destroyCameraAndAspect()
    if CamState.FovBound then pcall(function() RunService:UnbindFromRenderStep(CAM_FOV_BIND) end); CamState.FovBound = false end
    if CamState.AspectBound then pcall(function() RunService:UnbindFromRenderStep(CAM_ASPECT_BIND) end); CamState.AspectBound = false end
    CamState.CurrentAspect = 1
    local camera = Workspace.CurrentCamera
    if CamState.OriginalFov ~= nil and camera then camera.FieldOfView = CamState.OriginalFov; CamState.OriginalFov = nil end
end

local CrossState = {
    Gui = nil, Container = nil, Spinner = nil, Scale = nil, Arms = {}, Dot = nil, Strokes = {},
    PosX = 0, PosY = 0, HasPos = false, StartTime = os.clock(), Angle = 0,
    SpinPhase = 0, EffectPhase = 0, Cache = {},
}

local function ensureCrosshair()
    if CrossState.Gui and CrossState.Gui.Parent then return end
    local gui = Instance.new("ScreenGui")
    gui.Name = "\0"; gui.IgnoreGuiInset = true; gui.ResetOnSpawn = false
    gui.ZIndexBehavior = Enum.ZIndexBehavior.Sibling; gui.DisplayOrder = 9; gui.Parent = gethui()
    local container = Instance.new("Frame")
    container.Name = "\0"; container.AnchorPoint = Vector2.new(0.5, 0.5); container.Position = UDim2.fromScale(0.5, 0.5)
    container.Size = UDim2.fromOffset(0, 0); container.BackgroundTransparency = 1; container.Parent = gui
    local scale = Instance.new("UIScale"); scale.Scale = 1; scale.Parent = container
    local spinner = Instance.new("Frame")
    spinner.Name = "\0"; spinner.AnchorPoint = Vector2.new(0.5, 0.5); spinner.Position = UDim2.fromScale(0.5, 0.5)
    spinner.Size = UDim2.fromOffset(0, 0); spinner.BackgroundTransparency = 1; spinner.Parent = container
    local arms = {}; local strokes = {}
    for i = 1, 4 do
        local arm = Instance.new("Frame"); arm.Name = "\0"; arm.BorderSizePixel = 0; arm.Parent = spinner
        local s = Instance.new("UIStroke"); s.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
        s.LineJoinMode = Enum.LineJoinMode.Miter; s.Thickness = 1; s.Parent = arm
        arms[i] = arm; strokes[i] = s
    end
    local dot = Instance.new("Frame"); dot.Name = "\0"; dot.BorderSizePixel = 0; dot.Parent = container
    local dotStroke = Instance.new("UIStroke"); dotStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
    dotStroke.LineJoinMode = Enum.LineJoinMode.Miter; dotStroke.Thickness = 1; dotStroke.Parent = dot
    strokes[5] = dotStroke
    CrossState.Gui = gui; CrossState.Container = container; CrossState.Spinner = spinner; CrossState.Scale = scale
    CrossState.Arms = arms; CrossState.Dot = dot; CrossState.Strokes = strokes
end

local function destroyCrosshair()
    if CrossState.Gui then
        pcall(function() CrossState.Gui:Destroy() end)
        CrossState.Gui = nil; CrossState.Container = nil; CrossState.Spinner = nil; CrossState.Scale = nil
        CrossState.Arms = {}; CrossState.Dot = nil; CrossState.Strokes = {}
    end
    CrossState.HasPos = false; CrossState.Angle = 0; CrossState.SpinPhase = 0; CrossState.EffectPhase = 0; CrossState.Cache = {}
end

local function updateCrosshair(dt)
    if not EspState.Active then return end
    if not getFlag("CrosshairEnabled", false) then
        if CrossState.Gui and CrossState.Gui.Enabled then CrossState.Gui.Enabled = false end
        CrossState.HasPos = false; return
    end
    ensureCrosshair()
    if not CrossState.Gui.Enabled then CrossState.Gui.Enabled = true; CrossState.Cache = {} end
    local cache = CrossState.Cache
    local camera = Workspace.CurrentCamera
    if camera then
        local vp = camera.ViewportSize
        local originMode = getFlag("CrosshairOrigin", "Center")
        if cache.originMode ~= originMode then CrossState.HasPos = false; cache.originMode = originMode end
        local tx, ty = vp.X * 0.5, vp.Y * 0.5; local instant = true
        if originMode == "Mouse" or originMode == "Mouse Cursor" then
            local ml = UserInputService:GetMouseLocation(); tx, ty = ml.X, ml.Y
        elseif (originMode == "Target" or originMode == "Aimbot Target") and AimState.TargetPart and AimState.TargetPart.Parent then
            local sp = camera:WorldToViewportPoint(AimState.TargetPart.Position)
            if sp.Z > 0 then tx, ty = sp.X, sp.Y; instant = false end
        end
        if not CrossState.HasPos or instant then CrossState.PosX, CrossState.PosY = tx, ty; CrossState.HasPos = true
        else
            local blend = 1 - math.exp(-dt * 22)
            CrossState.PosX = CrossState.PosX + (tx - CrossState.PosX) * blend
            CrossState.PosY = CrossState.PosY + (ty - CrossState.PosY) * blend
        end
        local px = math.floor(CrossState.PosX + 0.5); local py = math.floor(CrossState.PosY + 0.5)
        if cache.px ~= px or cache.py ~= py then CrossState.Container.Position = UDim2.fromOffset(px, py); cache.px, cache.py = px, py end
    end
    local len = math.floor(tonumber(getFlag("CrosshairLength", 5)) or 5)
    local thick = math.floor(tonumber(getFlag("CrosshairThickness", 1)) or 1)
    local gap = math.floor(tonumber(getFlag("CrosshairGap", 3)) or 3)
    local col, alpha = getColorFlag("CrosshairColor", Color3.fromRGB(255, 255, 255))
    local outOn = getFlag("CrosshairOutline", true)
    local outCol, outAlpha = getColorFlag("CrosshairOutlineColor", Color3.fromRGB(0, 0, 0))
    local showDot = getFlag("CrosshairDot", true)
    local geomChanged = (cache.len ~= len or cache.thick ~= thick or cache.gap ~= gap)
    local colChanged = (cache.col ~= col or cache.alpha ~= alpha)
    local outChanged = (cache.outOn ~= outOn or cache.outCol ~= outCol or cache.outAlpha ~= outAlpha)
    local dotChanged = (cache.showDot ~= showDot)
    if geomChanged or colChanged or outChanged then
        local half = math.floor(thick * 0.5); local far = gap + len
        local rects = { { -half, -far, thick, len }, { -half, gap, thick, len }, { -far, -half, len, thick }, { gap, -half, len, thick } }
        for i = 1, 4 do
            local arm = CrossState.Arms[i]
            if geomChanged then local r = rects[i]; arm.Position = UDim2.fromOffset(r[1], r[2]); arm.Size = UDim2.fromOffset(r[3], r[4]) end
            if colChanged then arm.BackgroundColor3 = col; arm.BackgroundTransparency = 1 - alpha end
            if outChanged then
                CrossState.Strokes[i].Enabled = outOn; CrossState.Strokes[i].Color = outCol; CrossState.Strokes[i].Transparency = 1 - outAlpha
            end
        end
    end
    if dotChanged or (showDot and (geomChanged or colChanged or outChanged)) then
        CrossState.Dot.Visible = showDot
        if showDot then
            if geomChanged or dotChanged then
                local dotSz = math.max(2, thick); local dHalf = math.floor(dotSz * 0.5)
                CrossState.Dot.Position = UDim2.fromOffset(-dHalf, -dHalf); CrossState.Dot.Size = UDim2.fromOffset(dotSz, dotSz)
            end
            if colChanged or dotChanged then CrossState.Dot.BackgroundColor3 = col; CrossState.Dot.BackgroundTransparency = 1 - alpha end
            if outChanged or dotChanged then
                CrossState.Strokes[5].Enabled = outOn; CrossState.Strokes[5].Color = outCol; CrossState.Strokes[5].Transparency = 1 - outAlpha
            end
        end
    end
    cache.len, cache.thick, cache.gap = len, thick, gap
    cache.col, cache.alpha = col, alpha
    cache.outOn, cache.outCol, cache.outAlpha = outOn, outCol, outAlpha
    cache.showDot = showDot
    local spinMode = getFlag("CrosshairSpin", "None")
    local effectMode = getFlag("CrosshairEffect", "None")
    local speed = tonumber(getFlag("CrosshairSpeed", 1.5)) or 1.5
    local rot = 0
    if spinMode == "Linear" then CrossState.Angle = (CrossState.Angle + dt * speed * 140) % 360; rot = CrossState.Angle
    elseif spinMode == "Smooth" then
        CrossState.SpinPhase = (CrossState.SpinPhase + dt * speed) % 18
        local cycle = CrossState.SpinPhase
        rot = ((cycle - math.sin(cycle * math.pi * 2) / (math.pi * 2)) * 140) % 360
    else CrossState.Angle = 0; CrossState.SpinPhase = 0 end
    if cache.rot ~= rot then CrossState.Spinner.Rotation = rot; cache.rot = rot end
    local sc = 1
    if effectMode == "Pulse" then
        CrossState.EffectPhase = (CrossState.EffectPhase + dt * speed) % 2
        sc = 1 + 0.22 * math.sin(CrossState.EffectPhase * math.pi * 2)
    elseif effectMode == "Bounce" then
        CrossState.EffectPhase = (CrossState.EffectPhase + dt * speed) % 2
        sc = 1 + 0.32 * (math.abs(math.sin(CrossState.EffectPhase * math.pi)) ^ 0.6)
    else CrossState.EffectPhase = 0 end
    if cache.sc ~= sc then CrossState.Scale.Scale = sc; cache.sc = sc end
end
--#endregion

--#region Movement
local NoclipState = { Active = false, SavedParts = {}, CachedChar = nil, CachedParts = {}, CharConns = {} }
function NoclipState.GetRoot(character, humanoid)
    if not character then return nil end
    return (humanoid and humanoid.RootPart) or character:FindFirstChild("HumanoidRootPart") or character.PrimaryPart
end
function NoclipState.ClearCharCache()
    for i = #NoclipState.CharConns, 1, -1 do safeDisconnect(NoclipState.CharConns[i]); NoclipState.CharConns[i] = nil end
    table.clear(NoclipState.CachedParts); NoclipState.CachedChar = nil
end
function NoclipState.BindCharacter(character)
    NoclipState.ClearCharCache(); NoclipState.CachedChar = character
    if not character then return end
    for _, desc in ipairs(character:GetDescendants()) do
        if desc:IsA("BasePart") then NoclipState.CachedParts[desc] = true end
    end
    table.insert(NoclipState.CharConns, Library._internal.connect(character.DescendantAdded, function(desc)
        if desc:IsA("BasePart") then NoclipState.CachedParts[desc] = true end
    end))
    table.insert(NoclipState.CharConns, Library._internal.connect(character.DescendantRemoving, function(desc)
        NoclipState.CachedParts[desc] = nil
    end))
end

local function restoreNoclip()
    NoclipState.ClearCharCache()
    if not NoclipState.Active and not next(NoclipState.SavedParts) then return end
    NoclipState.Active = false
    for part, saved in pairs(NoclipState.SavedParts) do
        if part and part.Parent then
            pcall(function() part.CanCollide = saved.CanCollide; part.CanTouch = saved.CanTouch end)
        end
        NoclipState.SavedParts[part] = nil
    end
end

local function updateNoclip(_, dt)
    if not EspState.Active then return end
    if not getFlag("NoclipEnabled", false) then
        if NoclipState.Active then restoreNoclip() end
        return
    end
    local character = LocalPlayer and LocalPlayer.Character
    if not character then NoclipState.ClearCharCache(); return end
    if NoclipState.CachedChar ~= character then
        for part in pairs(NoclipState.SavedParts) do
            if not part or not part.Parent then NoclipState.SavedParts[part] = nil end
        end
        NoclipState.BindCharacter(character)
    end
    NoclipState.Active = true
    local method = getFlag("NoclipMethod", "Stepped")
    local noTouch = method == "Stepped + NoTouch"
    for desc in pairs(NoclipState.CachedParts) do
        if not desc or not desc.Parent then
            NoclipState.CachedParts[desc] = nil; NoclipState.SavedParts[desc] = nil; continue
        end
        local saved = NoclipState.SavedParts[desc]
        if not saved then
            saved = { CanCollide = desc.CanCollide, CanTouch = desc.CanTouch }
            NoclipState.SavedParts[desc] = saved
        end
        if desc.CanCollide then desc.CanCollide = false end
        if noTouch then
            if desc.CanTouch then desc.CanTouch = false end
        elseif desc.CanTouch ~= saved.CanTouch then desc.CanTouch = saved.CanTouch end
    end
    if method == "Phase CFrame" and not UserInputService:GetFocusedTextBox() then
        local humanoid = character:FindFirstChildOfClass("Humanoid")
        local root = NoclipState.GetRoot(character, humanoid)
        if root and humanoid and humanoid.MoveDirection.Magnitude > 0.05 then
            local dir = humanoid.MoveDirection.Unit
            local step = math.clamp(humanoid.WalkSpeed * math.min(dt, 0.05) * 0.45, 0.05, 0.65)
            root.CFrame = root.CFrame + dir * step
        end
    end
end

local FlyState = { Active = false, Method = nil, Character = nil, Attachment = nil, LinearVel = nil, AlignOrient = nil, BodyVel = nil, BodyGyro = nil }

local function destroyFlyConstraints(resetStand)
    if FlyState.LinearVel then pcall(function() FlyState.LinearVel:Destroy() end); FlyState.LinearVel = nil end
    if FlyState.AlignOrient then pcall(function() FlyState.AlignOrient:Destroy() end); FlyState.AlignOrient = nil end
    if FlyState.Attachment then pcall(function() FlyState.Attachment:Destroy() end); FlyState.Attachment = nil end
    if FlyState.BodyVel then pcall(function() FlyState.BodyVel:Destroy() end); FlyState.BodyVel = nil end
    if FlyState.BodyGyro then pcall(function() FlyState.BodyGyro:Destroy() end); FlyState.BodyGyro = nil end
    if resetStand and FlyState.Character and FlyState.Character.Parent then
        local hum = FlyState.Character:FindFirstChildOfClass("Humanoid")
        if hum then hum.PlatformStand = false end
    end
    FlyState.Method = nil; FlyState.Character = nil; FlyState.Active = false
end

local function getFlyInputVector(camera, hSpeed, vSpeed)
    if UserInputService:GetFocusedTextBox() then return Vector3.new(0, 0, 0) end
    local cf = camera.CFrame; local look = cf.LookVector; local right = cf.RightVector
    local move = Vector3.new(0, 0, 0)
    if UserInputService:IsKeyDown(Enum.KeyCode.W) then move = move + look end
    if UserInputService:IsKeyDown(Enum.KeyCode.S) then move = move - look end
    if UserInputService:IsKeyDown(Enum.KeyCode.D) then move = move + right end
    if UserInputService:IsKeyDown(Enum.KeyCode.A) then move = move - right end
    local vert = 0
    if UserInputService:IsKeyDown(Enum.KeyCode.Space) or UserInputService:IsKeyDown(Enum.KeyCode.E) then vert = vert + 1 end
    if UserInputService:IsKeyDown(Enum.KeyCode.LeftControl) or UserInputService:IsKeyDown(Enum.KeyCode.Q) then vert = vert - 1 end
    local horiz = move.Magnitude > 0.001 and (move.Unit * hSpeed) or Vector3.new(0, 0, 0)
    return horiz + Vector3.new(0, vert * vSpeed, 0)
end

local function updateFly(dt)
    if not EspState.Active then return end
    if not getFlag("FlyEnabled", false) then
        if FlyState.Active then destroyFlyConstraints(true) end
        return
    end
    local camera = Workspace.CurrentCamera
    local character = LocalPlayer and LocalPlayer.Character
    local humanoid = character and character:FindFirstChildOfClass("Humanoid")
    local root = NoclipState.GetRoot(character, humanoid)
    if not camera or not character or not root or not humanoid or humanoid.Health <= 0 then
        if FlyState.Active then destroyFlyConstraints(true) end
        return
    end
    local method = getFlag("FlyMethod", "LinearVelocity")
    if FlyState.Method ~= method or FlyState.Character ~= character then
        destroyFlyConstraints(true); FlyState.Method = method; FlyState.Character = character
    end
    FlyState.Active = true
    local hSpeed = math.max(1, tonumber(getFlag("FlySpeed", 55)) or 55)
    local vSpeed = math.max(1, tonumber(getFlag("FlyVertSpeed", 45)) or 45)
    local velVec = getFlyInputVector(camera, hSpeed, vSpeed)
    if method == "LinearVelocity" then
        humanoid.PlatformStand = true
        if not FlyState.Attachment or not FlyState.Attachment.Parent then
            local att = Instance.new("Attachment"); att.Name = "\0"; att.Parent = root; FlyState.Attachment = att
        end
        if not FlyState.LinearVel or not FlyState.LinearVel.Parent then
            local lv = Instance.new("LinearVelocity"); lv.Name = "\0"; lv.Attachment0 = FlyState.Attachment
            lv.MaxForce = math.huge; lv.RelativeTo = Enum.ActuatorRelativeTo.World; lv.Parent = root; FlyState.LinearVel = lv
        end
        if not FlyState.AlignOrient or not FlyState.AlignOrient.Parent then
            local ao = Instance.new("AlignOrientation"); ao.Name = "\0"; ao.Mode = Enum.OrientationAlignmentMode.OneAttachment
            ao.Attachment0 = FlyState.Attachment; ao.MaxTorque = math.huge; ao.Responsiveness = 50; ao.Parent = root; FlyState.AlignOrient = ao
        end
        FlyState.LinearVel.VectorVelocity = velVec
        FlyState.AlignOrient.CFrame = CFrame.lookAt(root.Position, root.Position + camera.CFrame.LookVector, camera.CFrame.UpVector)
    elseif method == "BodyVelocity" then
        humanoid.PlatformStand = true
        if not FlyState.BodyVel or not FlyState.BodyVel.Parent then
            local bv = Instance.new("BodyVelocity"); bv.Name = "\0"; bv.MaxForce = Vector3.new(math.huge, math.huge, math.huge); bv.P = 9000; bv.Parent = root; FlyState.BodyVel = bv
        end
        if not FlyState.BodyGyro or not FlyState.BodyGyro.Parent then
            local bg = Instance.new("BodyGyro"); bg.Name = "\0"; bg.MaxTorque = Vector3.new(math.huge, math.huge, math.huge); bg.P = 9000; bg.D = 500; bg.Parent = root; FlyState.BodyGyro = bg
        end
        FlyState.BodyVel.Velocity = velVec
        FlyState.BodyGyro.CFrame = CFrame.lookAt(root.Position, root.Position + camera.CFrame.LookVector, camera.CFrame.UpVector)
    elseif method == "CFrame" then
        humanoid.PlatformStand = false
        root.AssemblyLinearVelocity = Vector3.new(0, Workspace.Gravity * math.min(dt, 0.05) * 0.5, 0)
        root.AssemblyAngularVelocity = Vector3.new(0, 0, 0)
        if velVec.Magnitude > 0.01 then
            local pos = root.Position + velVec * math.min(dt, 0.08)
            local look = camera.CFrame.LookVector
            local flatLook = Vector3.new(look.X, 0, look.Z)
            if flatLook.Magnitude > 0.01 then root.CFrame = CFrame.lookAt(pos, pos + flatLook)
            else root.CFrame = CFrame.new(pos) * root.CFrame.Rotation end
        end
    elseif method == "Velocity" then
        humanoid.PlatformStand = false
        root.AssemblyLinearVelocity = velVec + Vector3.new(0, Workspace.Gravity * math.min(dt, 0.05) * 0.5, 0)
    else
        humanoid.PlatformStand = true
        root.AssemblyLinearVelocity = velVec; root.AssemblyAngularVelocity = Vector3.new(0, 0, 0)
        local pos = root.Position
        root.CFrame = CFrame.lookAt(pos, pos + camera.CFrame.LookVector, camera.CFrame.UpVector)
    end
end

local SpeedState = { Active = false, TrackedHumanoid = nil, OriginalWalkSpeed = nil, FilterChar = nil }

local function restoreSpeed()
    if SpeedState.TrackedHumanoid and SpeedState.TrackedHumanoid.Parent and SpeedState.OriginalWalkSpeed ~= nil then
        pcall(function() SpeedState.TrackedHumanoid.WalkSpeed = SpeedState.OriginalWalkSpeed end)
    end
    SpeedState.TrackedHumanoid = nil; SpeedState.OriginalWalkSpeed = nil; SpeedState.FilterChar = nil; SpeedState.Active = false
end

local speedRayParams = RaycastParams.new()
speedRayParams.FilterType = Enum.RaycastFilterType.Exclude
speedRayParams.IgnoreWater = true
speedRayParams.RespectCanCollide = true

local function updateSpeed(dt)
    if not EspState.Active then return end
    if not getFlag("SpeedEnabled", false) or getFlag("FlyEnabled", false) then
        if SpeedState.Active then restoreSpeed() end; return
    end
    local character = LocalPlayer and LocalPlayer.Character
    local humanoid = character and character:FindFirstChildOfClass("Humanoid")
    local root = NoclipState.GetRoot(character, humanoid)
    if not character or not root or not humanoid or humanoid.Health <= 0 then return end
    SpeedState.Active = true
    local method = getFlag("SpeedMethod", "Humanoid")
    local targetSpeed = math.max(1, tonumber(getFlag("SpeedValue", 32)) or 32)
    if method == "Humanoid" then
        if SpeedState.TrackedHumanoid ~= humanoid then
            if SpeedState.TrackedHumanoid and SpeedState.OriginalWalkSpeed ~= nil and SpeedState.TrackedHumanoid.Parent then
                pcall(function() SpeedState.TrackedHumanoid.WalkSpeed = SpeedState.OriginalWalkSpeed end)
            end
            SpeedState.TrackedHumanoid = humanoid; SpeedState.OriginalWalkSpeed = humanoid.WalkSpeed
        end
        if math.abs(humanoid.WalkSpeed - targetSpeed) > 0.01 then humanoid.WalkSpeed = targetSpeed end
    else
        if SpeedState.TrackedHumanoid and SpeedState.OriginalWalkSpeed ~= nil then
            if SpeedState.TrackedHumanoid.Parent then pcall(function() SpeedState.TrackedHumanoid.WalkSpeed = SpeedState.OriginalWalkSpeed end) end
            SpeedState.TrackedHumanoid = nil; SpeedState.OriginalWalkSpeed = nil
        end
        local moveDir = humanoid.MoveDirection
        if moveDir.Magnitude <= 0.01 then return end
        local flatDir = Vector3.new(moveDir.X, 0, moveDir.Z)
        if flatDir.Magnitude <= 0.01 then return end
        flatDir = flatDir.Unit
        if method == "CFrame" then
            local extra = math.max(0, targetSpeed - humanoid.WalkSpeed)
            if extra > 0 then root.CFrame = root.CFrame + flatDir * extra * math.min(dt, 0.08) end
        elseif method == "Velocity" then
            local curVel = root.AssemblyLinearVelocity
            root.AssemblyLinearVelocity = Vector3.new(flatDir.X * targetSpeed, curVel.Y, flatDir.Z * targetSpeed)
        elseif method == "TP Step" then
            local extra = math.max(0, targetSpeed - humanoid.WalkSpeed)
            if extra > 0 then
                local stepDist = extra * math.min(dt, 0.08)
                if SpeedState.FilterChar ~= character then speedRayParams.FilterDescendantsInstances = { character }; SpeedState.FilterChar = character end
                local hit = Workspace:Raycast(root.Position, flatDir * (stepDist + 1.5), speedRayParams)
                if not hit then root.CFrame = root.CFrame + flatDir * stepDist
                else
                    local safe = math.max(0, hit.Distance - 1.5)
                    if safe > 0.01 then root.CFrame = root.CFrame + flatDir * safe end
                end
            end
        end
    end
end
--#endregion

--#region Silent Aim
local SilentState = {
    Target = nil, TargetPart = nil, TargetPos = nil, RawTargetPos = nil,
    SmoothedVel = Vector3.new(0, 0, 0), HasVel = false,
    HooksInstalled = false, HooksActive = false, OrigNamecall = nil, OrigIndex = nil,
    HookedFuncs = {}, ToolConn = nil, CharConn = nil,
    RawMouse = LocalPlayer and LocalPlayer:GetMouse() or nil,
    LastMethod = nil,
    ModeFlags = { all = true, fastcast = true, raycast = true, findray = true, shapecast = true, mouse = true, camray = true, teleport = false },
    FastCastScanned = false, SeenToolNames = {}, LastGcScan = 0,
    ScratchBones = {}, RandomBoneName = nil, RandomBoneTime = 0,
    InNamecall = false, InFastCast = false, FrameId = 0,
    MouseRollFrame = -1, MouseRollPass = true,
    LastFovVis = false, LastFovStyle = nil, LastFovX = nil, LastFovY = nil, LastFovR = nil,
    LastFovCol = nil, LastFovCol2 = nil, LastFovThick = nil, LastFovOutT = nil, LastFovFillT = nil,
    FovSeq = nil, FovRot = 0, LastFovRot = nil, LastSnapVis = false,
    GuiCircle = nil, GuiStroke = nil, GuiOutStroke = nil, GuiFillGrad = nil, GuiStrokeGrad = nil,
    GuiSnapOutline = nil, GuiSnapLine = nil,
    LastGuiFovX = nil, LastGuiFovY = nil, LastGuiFovR = nil, LastGuiFovCol = nil,
    FOVOutline = hasDrawing and newDrawing("Circle", { Visible = false, Filled = false, Color = Color3.new(0, 0, 0), Thickness = 3, NumSides = 64, Transparency = 0.45, ZIndex = 16 }) or nil,
    FOVCircle = hasDrawing and newDrawing("Circle", { Visible = false, Filled = false, Color = Color3.fromRGB(220, 220, 220), Thickness = 1, NumSides = 64, Transparency = 0.75, ZIndex = 17 }) or nil,
    SnapOutline = hasDrawing and newDrawing("Line", { Visible = false, Color = Color3.new(0, 0, 0), Thickness = 3, Transparency = 0.6, ZIndex = 16 }) or nil,
    SnapLine = hasDrawing and newDrawing("Line", { Visible = false, Color = Color3.fromRGB(255, 255, 255), Thickness = 1, Transparency = 0.85, ZIndex = 17 }) or nil,
}

local function isSilentTeammate(player) return AimState.IsTeammate(player, "SilentTeamCheck") end
local function isSilentPartVisible(camera, character, part) return AimState.IsPartVisible(camera, character, part, "SilentVisibleCheck") end

local function resolveSilentBone(character, camera, aimOrigin, cache)
    local mode = getFlag("SilentBone", "Head")
    if mode == "Random" then
        local now = os.clock()
        if SilentState.RandomBoneName and (now - SilentState.RandomBoneTime) < 0.25 then
            local stickyPart = character:FindFirstChild(SilentState.RandomBoneName)
            if stickyPart and stickyPart:IsA("BasePart") then
                local sp = camera:WorldToViewportPoint(stickyPart.Position)
                return stickyPart, sp
            end
        end
        local chosen, sp = AimState.ResolveBone(character, cache, "Random", camera, aimOrigin, SilentState.ScratchBones)
        if chosen then SilentState.RandomBoneName = chosen.Name; SilentState.RandomBoneTime = now end
        return chosen, sp
    end
    return AimState.ResolveBone(character, cache, mode, camera, aimOrigin, nil)
end

local function pickSilentTarget(camera, aimOrigin, fov)
    local priority = getFlag("SilentPriority", "Crosshair")
    local maxDist = tonumber(getFlag("SilentMaxDistance", 1000)) or 1000
    if maxDist ~= maxDist then maxDist = 1000 end
    local boneMode = getFlag("SilentBone", "Head")
    local bestPlayer, bestPart = nil, nil; local bestScore = math.huge
    for player, entry in pairs(EspState.Entries) do
        local character, humanoid, root, cache = AimState.GetTargetData(player, entry, "SilentTeamCheck")
        if not character then continue end
        local worldDist = (root.Position - camera.CFrame.Position).Magnitude
        if worldDist > maxDist then continue end
        local part, sp, knownFovDist
        if boneMode == "Random" and player ~= SilentState.Target then
            local probe = (cache and cache.Head) or root
            sp = camera:WorldToViewportPoint(probe.Position); part = probe
        else part, sp, knownFovDist = resolveSilentBone(character, camera, aimOrigin, cache) end
        if not part or not sp or sp.Z <= 0 then continue end
        local fovDist = knownFovDist or (Vector2.new(sp.X, sp.Y) - aimOrigin).Magnitude
        if fovDist > fov then continue end
        if not isSilentPartVisible(camera, character, part) then continue end
        local score = fovDist
        if priority == "Distance" then score = worldDist
        elseif priority == "Health" then score = humanoid.Health end
        if score < bestScore then bestScore = score; bestPlayer = player; bestPart = part end
    end
    if bestPlayer and boneMode == "Random" and bestPlayer ~= SilentState.Target then
        SilentState.RandomBoneName = nil
        local bestChar = bestPlayer.Character
        local bestEntry = EspState.Entries[bestPlayer]
        local bestCache = bestChar and bestEntry and EspState.RefreshCharacterCache(bestEntry, bestChar) or nil
        if bestChar then
            local randPart = resolveSilentBone(bestChar, camera, aimOrigin, bestCache)
            if randPart and isSilentPartVisible(camera, bestChar, randPart) then bestPart = randPart end
        end
    end
    return bestPlayer, bestPart
end

local function rollSilentChance()
    local chance = tonumber(getFlag("SilentHitChance", 100)) or 100
    return chance >= 100 or math.random(1, 100) <= chance
end

SilentState.RollMouseChance = function()
    if SilentState.MouseRollFrame ~= SilentState.FrameId then
        SilentState.MouseRollFrame = SilentState.FrameId
        SilentState.MouseRollPass = rollSilentChance()
    end
    return SilentState.MouseRollPass
end

local function getSilentModeFlags()
    local mode = Library.Flags["SilentMethod"] or "All"
    if SilentState.LastMethod ~= mode then
        SilentState.LastMethod = mode
        local mf = SilentState.ModeFlags
        local all = (mode == "All" or mode == "Universal (All)")
        mf.all = all
        mf.fastcast = all or mode == "FastCast" or mode == "FireWithBlacklist (FastCast)"
        mf.raycast = all or mode == "Raycast" or mode == "Bullet Teleport"
        mf.findray = all or mode == "FindPartOnRay" or mode == "Bullet Teleport"
        mf.shapecast = all or mode == "Shapecast" or mode == "Spherecast / Blockcast"
        mf.mouse = all or mode == "Mouse.Hit"
        mf.camray = all or mode == "Camera.Ray"
        mf.teleport = mode == "Bullet Teleport"
    end
    return SilentState.ModeFlags
end

local function hookSingleFunc(fn, wrapperFactory)
    if type(fn) ~= "function" or SilentState.HookedFuncs[fn] then return false end
    if typeof(hookfunction) ~= "function" or typeof(newcclosure) ~= "function" then return false end
    local ok, orig = pcall(function()
        local capturedOrig
        capturedOrig = hookfunction(fn, newcclosure(wrapperFactory(function() return capturedOrig end)))
        return capturedOrig
    end)
    if ok and type(orig) == "function" then SilentState.HookedFuncs[fn] = orig; return true end
    return false
end

local function scanFastCastCasters()
    if typeof(getgc) ~= "function" or typeof(hookfunction) ~= "function" or typeof(newcclosure) ~= "function" then return 0 end
    SilentState.FastCastScanned = true; SilentState.LastGcScan = os.clock()
    local hookedCount = 0
    local ok, gc = pcall(getgc, true)
    if not ok or type(gc) ~= "table" then return 0 end
    for _, obj in ipairs(gc) do
        if type(obj) == "table" then
            local fBl = rawget(obj, "FireWithBlacklist"); local fWl = rawget(obj, "FireWithWhitelist"); local fFire = rawget(obj, "Fire")
            local isFastCast = (type(fBl) == "function" or type(fWl) == "function")
                or (type(fFire) == "function" and (rawget(obj, "RayHit") ~= nil or rawget(obj, "LengthChanged") ~= nil or rawget(obj, "CastTerminating") ~= nil or rawget(obj, "WorldRoot") ~= nil or type(rawget(obj, "NewBehavior")) == "function"))
            if isFastCast then
                for _, methodName in ipairs({ "FireWithBlacklist", "FireWithWhitelist", "Fire" }) do
                    local fn = rawget(obj, methodName)
                    if type(fn) == "function" and not SilentState.HookedFuncs[fn] then
                        local hooked = hookSingleFunc(fn, function(getOrig)
                            return function(self, origin, direction, ...)
                                local targetPos = SilentState.TargetPos
                                if SilentState.HooksActive and targetPos and not SilentState.InFastCast and not checkcaller() and not Library.WindowOpenState then
                                    local mf = getSilentModeFlags()
                                    if mf.fastcast and typeof(origin) == "Vector3" and typeof(direction) == "Vector3" then
                                        SilentState.InFastCast = true
                                        local res
                                        if rollSilentChance() then
                                            local toTarget = targetPos - origin
                                            if toTarget.Magnitude > 0.001 then
                                                local mag = direction.Magnitude
                                                local newDir = toTarget.Unit * (mag > 0.001 and mag or 1)
                                                res = table.pack(pcall(getOrig(), self, origin, newDir, ...))
                                            else res = table.pack(pcall(getOrig(), self, origin, direction, ...)) end
                                        else res = table.pack(pcall(getOrig(), self, origin, direction, ...)) end
                                        SilentState.InFastCast = false
                                        if res[1] then return table.unpack(res, 2, res.n) end
                                        error(res[2], 0)
                                    end
                                end
                                return getOrig()(self, origin, direction, ...)
                            end
                        end)
                        if hooked then hookedCount = hookedCount + 1 end
                    end
                end
            end
        end
    end
    return hookedCount
end
scanFastCastRef = scanFastCastCasters

local function installWorkspaceDotHooks()
    if typeof(hookfunction) ~= "function" then return end
    local rayMethods = { "Raycast", "FindPartOnRay", "FindPartOnRayWithIgnoreList", "FindPartOnRayWithWhitelist", "Spherecast", "Blockcast" }
    for _, mName in ipairs(rayMethods) do
        local ok, fn = pcall(function() return Workspace[mName] end)
        if ok and type(fn) == "function" and not SilentState.HookedFuncs[fn] then
            hookSingleFunc(fn, function(getOrig)
                return function(self, a1, a2, a3, ...)
                    local targetPos = SilentState.TargetPos
                    if SilentState.HooksActive and targetPos and not SilentState.InNamecall and self == Workspace and not checkcaller() and not Library.WindowOpenState then
                        local mf = getSilentModeFlags()
                        if mName == "Raycast" and mf.raycast and typeof(a1) == "Vector3" and typeof(a2) == "Vector3" and a2.Magnitude > 0.01 and rollSilentChance() then
                            if mf.teleport then
                                local tp = SilentState.RawTargetPos or targetPos
                                local toTarget = tp - a1
                                local unit = toTarget.Magnitude > 0.001 and toTarget.Unit or a2.Unit
                                return getOrig()(self, tp - unit * 2, unit * 2.5, a3, ...)
                            end
                            local toTarget = targetPos - a1
                            if toTarget.Magnitude > 0.001 then return getOrig()(self, a1, toTarget.Unit * a2.Magnitude, a3, ...) end
                        elseif (mName == "FindPartOnRay" or mName == "FindPartOnRayWithIgnoreList" or mName == "FindPartOnRayWithWhitelist") and mf.findray and typeof(a1) == "Ray" and a1.Direction.Magnitude > 0.01 and rollSilentChance() then
                            local newRay = a1
                            if mf.teleport then
                                local tp = SilentState.RawTargetPos or targetPos
                                local toTarget = tp - a1.Origin
                                local unit = toTarget.Magnitude > 0.001 and toTarget.Unit or a1.Direction.Unit
                                newRay = Ray.new(tp - unit * 2, unit * 2.5)
                            else
                                local toTarget = targetPos - a1.Origin
                                if toTarget.Magnitude > 0.001 then newRay = Ray.new(a1.Origin, toTarget.Unit * a1.Direction.Magnitude) end
                            end
                            return getOrig()(self, newRay, a2, a3, ...)
                        elseif mName == "Spherecast" and mf.shapecast and typeof(a1) == "Vector3" and typeof(a3) == "Vector3" and a3.Magnitude > 0.01 and rollSilentChance() then
                            local toTarget = targetPos - a1
                            if toTarget.Magnitude > 0.001 then return getOrig()(self, a1, a2, toTarget.Unit * a3.Magnitude, ...) end
                        elseif mName == "Blockcast" and mf.shapecast and typeof(a1) == "CFrame" and typeof(a3) == "Vector3" and a3.Magnitude > 0.01 and rollSilentChance() then
                            local toTarget = targetPos - a1.Position
                            if toTarget.Magnitude > 0.001 then return getOrig()(self, a1, a2, toTarget.Unit * a3.Magnitude, ...) end
                        end
                    end
                    return getOrig()(self, a1, a2, a3, ...)
                end
            end)
        end
    end
end

local function bindFastCastToolWatcher()
    if SilentState.ToolConn then safeDisconnect(SilentState.ToolConn); SilentState.ToolConn = nil end
    if SilentState.CharConn then safeDisconnect(SilentState.CharConn); SilentState.CharConn = nil end
    local function watchChar(char)
        if SilentState.ToolConn then safeDisconnect(SilentState.ToolConn); SilentState.ToolConn = nil end
        if not char then return end
        SilentState.ToolConn = char.ChildAdded:Connect(function(child)
            if child:IsA("Tool") and SilentState.HooksActive then
                local mf = getSilentModeFlags()
                local toolKey = child.Name
                if mf.fastcast and not SilentState.SeenToolNames[toolKey] and (os.clock() - SilentState.LastGcScan) > 1.5 then
                    SilentState.SeenToolNames[toolKey] = true
                    task.delay(0.15, function()
                        if EspState.Active and SilentState.HooksActive then scanFastCastCasters() end
                    end)
                end
            end
        end)
    end
    if LocalPlayer then
        watchChar(LocalPlayer.Character)
        SilentState.CharConn = LocalPlayer.CharacterAdded:Connect(watchChar)
    end
end

local function installSilentHooks()
    if SilentState.HooksInstalled then SilentState.HooksActive = true; return end
    if typeof(hookmetamethod) ~= "function" or typeof(getnamecallmethod) ~= "function" or typeof(newcclosure) ~= "function" or typeof(checkcaller) ~= "function" then
        Notify("Silent aim unavailable (no hookmetamethod)", 3.5, Library._internal.theme().accent); return
    end
    SilentState.RawMouse = LocalPlayer and LocalPlayer:GetMouse() or SilentState.RawMouse
    local ok, err = pcall(function()
        local origNamecall
        local function callOrigWorkspace(self, ...)
            SilentState.InNamecall = true
            local callOk, r1, r2, r3, r4 = pcall(origNamecall, self, ...)
            SilentState.InNamecall = false
            if not callOk then error(r1, 0) end
            return r1, r2, r3, r4
        end
        local function handleRaycast(self, targetPos, mf, origin, dir, ...)
            if typeof(origin) == "Vector3" and typeof(dir) == "Vector3" and dir.Magnitude > 0.01 and rollSilentChance() then
                if mf.teleport then
                    local tp = SilentState.RawTargetPos or targetPos
                    local toTarget = tp - origin
                    local unit = toTarget.Magnitude > 0.001 and toTarget.Unit or dir.Unit
                    return callOrigWorkspace(self, tp - unit * 2, unit * 2.5, ...)
                end
                local toTarget = targetPos - origin
                if toTarget.Magnitude > 0.001 then return callOrigWorkspace(self, origin, toTarget.Unit * dir.Magnitude, ...) end
            end
            return callOrigWorkspace(self, origin, dir, ...)
        end
        local function handleFindRay(self, targetPos, mf, ray, ...)
            if typeof(ray) == "Ray" and ray.Direction.Magnitude > 0.01 and rollSilentChance() then
                if mf.teleport then
                    local tp = SilentState.RawTargetPos or targetPos
                    local toTarget = tp - ray.Origin
                    local unit = toTarget.Magnitude > 0.001 and toTarget.Unit or ray.Direction.Unit
                    return callOrigWorkspace(self, Ray.new(tp - unit * 2, unit * 2.5), ...)
                end
                local toTarget = targetPos - ray.Origin
                if toTarget.Magnitude > 0.001 then return callOrigWorkspace(self, Ray.new(ray.Origin, toTarget.Unit * ray.Direction.Magnitude), ...) end
            end
            return callOrigWorkspace(self, ray, ...)
        end
        local function handleShapecast(self, targetPos, isBlock, originOrCf, sizeOrRadius, dir, ...)
            if typeof(dir) == "Vector3" and dir.Magnitude > 0.01 then
                local originPos = isBlock and (typeof(originOrCf) == "CFrame" and originOrCf.Position or nil) or (typeof(originOrCf) == "Vector3" and originOrCf or nil)
                if originPos and rollSilentChance() then
                    local toTarget = targetPos - originPos
                    if toTarget.Magnitude > 0.001 then return callOrigWorkspace(self, originOrCf, sizeOrRadius, toTarget.Unit * dir.Magnitude, ...) end
                end
            end
            return callOrigWorkspace(self, originOrCf, sizeOrRadius, dir, ...)
        end
        local function handleFastCastNamecall(self, targetPos, origin, dir, ...)
            if typeof(origin) == "Vector3" and typeof(dir) == "Vector3" and rollSilentChance() then
                local toTarget = targetPos - origin
                if toTarget.Magnitude > 0.001 then return origNamecall(self, origin, toTarget.Unit * (dir.Magnitude > 0.001 and dir.Magnitude or 1), ...) end
            end
            return origNamecall(self, origin, dir, ...)
        end
        origNamecall = hookmetamethod(game, "__namecall", newcclosure(function(self, ...)
            local targetPos = SilentState.TargetPos
            if SilentState.HooksActive and targetPos then
                local method = getnamecallmethod()
                if self == Workspace then
                    if (method == "Raycast" or method == "FindPartOnRay" or method == "FindPartOnRayWithIgnoreList" or method == "FindPartOnRayWithWhitelist" or method == "Spherecast" or method == "Blockcast") and not checkcaller() and not Library.WindowOpenState then
                        local mf = getSilentModeFlags()
                        if method == "Raycast" and mf.raycast then return handleRaycast(self, targetPos, mf, ...)
                        elseif (method == "FindPartOnRay" or method == "FindPartOnRayWithIgnoreList" or method == "FindPartOnRayWithWhitelist") and mf.findray then return handleFindRay(self, targetPos, mf, ...)
                        elseif method == "Spherecast" and mf.shapecast then return handleShapecast(self, targetPos, false, ...)
                        elseif method == "Blockcast" and mf.shapecast then return handleShapecast(self, targetPos, true, ...) end
                    end
                elseif (method == "ViewportPointToRay" or method == "ScreenPointToRay") and self == Workspace.CurrentCamera and not checkcaller() and not Library.WindowOpenState then
                    local mf = getSilentModeFlags()
                    if mf.camray and rollSilentChance() then
                        local realRay = origNamecall(self, ...)
                        if typeof(realRay) == "Ray" then
                            local delta = targetPos - realRay.Origin
                            if delta.Magnitude > 0.001 then return Ray.new(realRay.Origin, delta.Unit) end
                        end
                        return realRay
                    end
                elseif (method == "FireWithBlacklist" or method == "FireWithWhitelist" or method == "CastWithBlacklist") and not checkcaller() and not Library.WindowOpenState then
                    local mf = getSilentModeFlags()
                    if mf.fastcast then return handleFastCastNamecall(self, targetPos, ...) end
                end
            end
            return origNamecall(self, ...)
        end))
        SilentState.OrigNamecall = origNamecall
        local origIndex
        origIndex = hookmetamethod(game, "__index", newcclosure(function(self, key)
            local targetPos = SilentState.TargetPos
            if SilentState.HooksActive and targetPos and (key == "Hit" or key == "Target" or key == "UnitRay" or key == "Origin") then
                if (self == Mouse or (SilentState.RawMouse and self == SilentState.RawMouse)) and not checkcaller() and not Library.WindowOpenState then
                    local mf = getSilentModeFlags()
                    if mf.mouse then
                        local targetPart = SilentState.TargetPart
                        if key == "Target" then
                            if targetPart and targetPart.Parent and SilentState.RollMouseChance() then return targetPart end
                        elseif SilentState.RollMouseChance() then
                            local cam = Workspace.CurrentCamera
                            local orig = cam and cam.CFrame.Position or Vector3.new(0, 0, 0)
                            local delta = targetPos - orig
                            if delta.Magnitude > 0.001 then
                                local unit = delta.Unit
                                if key == "Hit" then return CFrame.lookAt(targetPos, targetPos + unit)
                                elseif key == "UnitRay" then return Ray.new(orig, unit)
                                elseif key == "Origin" then return CFrame.lookAt(orig, targetPos) end
                            elseif key == "Hit" then return CFrame.new(targetPos) end
                        end
                    end
                end
            end
            return origIndex(self, key)
        end))
        SilentState.OrigIndex = origIndex; SilentState.HooksInstalled = true; SilentState.HooksActive = true
    end)
    if ok then
        installWorkspaceDotHooks()
        local mf = getSilentModeFlags()
        if mf.fastcast then scanFastCastCasters() end
        bindFastCastToolWatcher()
    else warn("[veil.cc] Silent Aim hook error: " .. tostring(err)) end
end

local function uninstallSilentHooks()
    SilentState.HooksActive = false; SilentState.Target = nil; SilentState.TargetPart = nil
    SilentState.TargetPos = nil; SilentState.RawTargetPos = nil; SilentState.HasVel = false
    if SilentState.ToolConn then safeDisconnect(SilentState.ToolConn); SilentState.ToolConn = nil end
    if SilentState.CharConn then safeDisconnect(SilentState.CharConn); SilentState.CharConn = nil end
    for fn, orig in pairs(SilentState.HookedFuncs) do
        pcall(function()
            if typeof(restorefunction) == "function" then restorefunction(fn)
            elseif typeof(hookfunction) == "function" then hookfunction(fn, orig) end
        end)
        SilentState.HookedFuncs[fn] = nil
    end
    if typeof(hookmetamethod) == "function" then
        pcall(function()
            if SilentState.OrigNamecall then hookmetamethod(game, "__namecall", SilentState.OrigNamecall) end
            if SilentState.OrigIndex then hookmetamethod(game, "__index", SilentState.OrigIndex) end
        end)
        SilentState.OrigNamecall = nil; SilentState.OrigIndex = nil; SilentState.HooksInstalled = false
    end
end

SilentState.EnsureGui = function()
    ensureFovGui()
    local gui = FOVState.Gui
    if not SilentState.GuiCircle or SilentState.GuiCircle.Parent ~= gui then
        if SilentState.GuiCircle then pcall(function() SilentState.GuiCircle:Destroy() end) end
        if SilentState.GuiSnapOutline then pcall(function() SilentState.GuiSnapOutline:Destroy() end) end
        if SilentState.GuiSnapLine then pcall(function() SilentState.GuiSnapLine:Destroy() end) end
        local circle = Instance.new("Frame")
        circle.Name = "\0"; circle.AnchorPoint = Vector2.new(0.5, 0.5); circle.BackgroundColor3 = Color3.new(1, 1, 1)
        circle.BackgroundTransparency = 1; circle.BorderSizePixel = 0; circle.ZIndex = 2; circle.Visible = false; circle.Parent = gui
        local outCorner = Instance.new("UICorner"); outCorner.CornerRadius = UDim.new(1, 0); outCorner.Parent = circle
        local fillGrad = Instance.new("UIGradient"); fillGrad.Enabled = false; fillGrad.Parent = circle
        local outStroke = Instance.new("UIStroke"); outStroke.Color = Color3.new(0, 0, 0); outStroke.Thickness = 3
        outStroke.Transparency = 0.55; outStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; outStroke.Parent = circle
        local inner = Instance.new("Frame"); inner.Name = "\0"; inner.Size = UDim2.fromScale(1, 1); inner.BackgroundTransparency = 1
        inner.BorderSizePixel = 0; inner.ZIndex = 3; inner.Parent = circle
        local inCorner = Instance.new("UICorner"); inCorner.CornerRadius = UDim.new(1, 0); inCorner.Parent = inner
        local inStroke = Instance.new("UIStroke"); inStroke.Color = Color3.fromRGB(220, 220, 220); inStroke.Thickness = 1
        inStroke.Transparency = 0.25; inStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border; inStroke.Parent = inner
        local strokeGrad = Instance.new("UIGradient"); strokeGrad.Enabled = false; strokeGrad.Parent = inStroke
        local snapOut = Instance.new("Frame"); snapOut.Name = "\0"; snapOut.AnchorPoint = Vector2.new(0.5, 0.5); snapOut.BorderSizePixel = 0
        snapOut.BackgroundColor3 = Color3.new(0, 0, 0); snapOut.BackgroundTransparency = 0.4; snapOut.ZIndex = 1
        snapOut.Visible = false; snapOut.Parent = gui
        local snapLine = Instance.new("Frame"); snapLine.Name = "\0"; snapLine.AnchorPoint = Vector2.new(0.5, 0.5); snapLine.BorderSizePixel = 0
        snapLine.BackgroundTransparency = 0.15; snapLine.ZIndex = 2; snapLine.Visible = false; snapLine.Parent = gui
        SilentState.GuiCircle = circle; SilentState.GuiOutStroke = outStroke; SilentState.GuiStroke = inStroke
        SilentState.GuiFillGrad = fillGrad; SilentState.GuiStrokeGrad = strokeGrad
        SilentState.GuiSnapOutline = snapOut; SilentState.GuiSnapLine = snapLine
        SilentState.LastFovStyle = nil; SilentState.LastFovCol = nil; SilentState.LastFovCol2 = nil
        SilentState.LastFovThick = nil; SilentState.LastFovOutT = nil; SilentState.LastFovFillT = nil
        SilentState.FovSeq = nil; SilentState.LastFovRot = nil
        SilentState.LastGuiFovX = nil; SilentState.LastGuiFovY = nil; SilentState.LastGuiFovR = nil; SilentState.LastGuiFovCol = nil
    end
end

SilentState.HideGui = function()
    if SilentState.GuiCircle and SilentState.GuiCircle.Visible then SilentState.GuiCircle.Visible = false end
    if SilentState.GuiSnapLine and SilentState.GuiSnapLine.Visible then SilentState.GuiSnapLine.Visible = false end
    if SilentState.GuiSnapOutline and SilentState.GuiSnapOutline.Visible then SilentState.GuiSnapOutline.Visible = false end
    SilentState.LastFovStyle = nil; FOVState.SilentVis = false; FOVState.SyncGuiEnabled()
end

SilentState.DestroyGui = function()
    if SilentState.GuiCircle then pcall(function() SilentState.GuiCircle:Destroy() end) end
    if SilentState.GuiSnapOutline then pcall(function() SilentState.GuiSnapOutline:Destroy() end) end
    if SilentState.GuiSnapLine then pcall(function() SilentState.GuiSnapLine:Destroy() end) end
    SilentState.GuiCircle = nil; SilentState.GuiStroke = nil; SilentState.GuiOutStroke = nil
    SilentState.GuiFillGrad = nil; SilentState.GuiStrokeGrad = nil; SilentState.GuiSnapOutline = nil; SilentState.GuiSnapLine = nil
    SilentState.LastFovStyle = nil; SilentState.LastFovCol = nil; SilentState.LastFovCol2 = nil
    SilentState.LastFovThick = nil; SilentState.LastFovOutT = nil; SilentState.LastFovFillT = nil
    SilentState.FovSeq = nil; SilentState.LastFovRot = nil
    SilentState.LastGuiFovX = nil; SilentState.LastGuiFovY = nil; SilentState.LastGuiFovR = nil; SilentState.LastGuiFovCol = nil
    FOVState.SilentVis = false; FOVState.SyncGuiEnabled()
end

local function getEffectiveSilentFovPx(camera)
    local raw = tonumber(getFlag("SilentFOV", 150)) or 150
    if raw ~= raw then raw = 150 end
    local fm = getFlag("SilentFOVMode", "Pixels")
    if fm == "Degrees" or fm == "Angular (Deg)" then
        local vp = camera.ViewportSize; local maxPx = math.max(vp.X, vp.Y) * 2
        return math.clamp(fovToPixels(camera, math.clamp(raw, 1, 179)), 4, math.max(4, maxPx))
    end
    return math.max(4, raw)
end

local function updateSilentAim(dt)
    local dtSafe = math.min(math.max(dt or 0, 0.0001), 0.1)
    SilentState.FrameId = SilentState.FrameId + 1
    local camera = Workspace.CurrentCamera
    if not EspState.Active or not camera then
        SilentState.Target = nil; SilentState.TargetPart = nil; SilentState.TargetPos = nil; SilentState.RawTargetPos = nil
        SilentState.SmoothedVel = Vector3.new(0, 0, 0); SilentState.HasVel = false; SilentState.HooksActive = false
        if SilentState.LastFovVis then
            if SilentState.FOVCircle then SilentState.FOVCircle.Visible = false end
            if SilentState.FOVOutline then SilentState.FOVOutline.Visible = false end
            SilentState.LastFovVis = false
        end
        if SilentState.LastSnapVis then
            if SilentState.SnapLine then SilentState.SnapLine.Visible = false end
            if SilentState.SnapOutline then SilentState.SnapOutline.Visible = false end
            SilentState.LastSnapVis = false
        end
        SilentState.HideGui(); return
    end
    local enabled = getFlag("SilentEnabled", false)
    local aimOrigin = getAimOrigin(camera, false)
    local ox, oy = math.floor(aimOrigin.X + 0.5), math.floor(aimOrigin.Y + 0.5)
    local snappedOrigin = Vector2.new(ox, oy)
    local fov = getEffectiveSilentFovPx(camera)
    local fovR = math.max(4, math.floor(fov + 0.5))
    local menuVisible = Library.IsMenuGuiVisible and Library.IsMenuGuiVisible()
    local useGui = menuVisible or not hasDrawing
    local silentGuiVis = false
    local showFov = getFlag("SilentShowFOV", false)
    if showFov then
        local fovStyle = getFlag("SilentFOVStyle", "Solid")
        local col1 = getColorFlag("SilentFOVColor", Color3.fromRGB(220, 220, 220))
        local col2 = getColorFlag("SilentFOVColor2", Color3.fromRGB(130, 160, 225))
        local fillTrans = math.clamp(tonumber(getFlag("SilentFOVFillTrans", 1)) or 1, 0, 1)
        local outTrans = math.clamp(tonumber(getFlag("SilentFOVOutlineTrans", 0.25)) or 0.25, 0, 1)
        local fovThick = math.max(1, math.floor(math.clamp(tonumber(getFlag("SilentFOVThickness", 1)) or 1, 1, 5) + 0.5))
        local spinSpeed = tonumber(getFlag("SilentFOVSpin", 0)) or 0
        local isGrad = (fovStyle == "Gradient" or fovStyle == "Gradient Ring")
        local useGuiFov = isGrad or fillTrans < 0.999 or useGui or not (SilentState.FOVCircle and SilentState.FOVOutline)
        if useGuiFov then
            if SilentState.LastFovVis then
                if SilentState.FOVCircle then SilentState.FOVCircle.Visible = false end
                if SilentState.FOVOutline then SilentState.FOVOutline.Visible = false end
                SilentState.LastFovVis = false
            end
            SilentState.EnsureGui()
            local targetStyle = isGrad and "Gradient" or "GuiSolid"
            local styleChanged = (SilentState.LastFovStyle ~= targetStyle)
            SilentState.LastFovStyle = targetStyle
            if isGrad then
                if styleChanged then
                    SilentState.GuiFillGrad.Enabled = true; SilentState.GuiStrokeGrad.Enabled = true
                    SilentState.GuiOutStroke.Enabled = false
                    SilentState.GuiCircle.BackgroundColor3 = Color3.new(1, 1, 1); SilentState.GuiStroke.Color = Color3.new(1, 1, 1)
                    SilentState.LastFovFillT = nil; SilentState.LastFovOutT = nil; SilentState.LastFovThick = nil
                    SilentState.LastFovCol = nil; SilentState.LastFovCol2 = nil
                end
                if spinSpeed ~= 0 then SilentState.FovRot = (SilentState.FovRot + spinSpeed * dtSafe) % 360 end
                if not SilentState.FovSeq or SilentState.LastFovCol ~= col1 or SilentState.LastFovCol2 ~= col2 then
                    SilentState.LastFovCol = col1; SilentState.LastFovCol2 = col2
                    SilentState.FovSeq = ColorSequence.new({
                        ColorSequenceKeypoint.new(0, col1), ColorSequenceKeypoint.new(1, col2),
                    })
                    SilentState.GuiFillGrad.Color = SilentState.FovSeq; SilentState.GuiStrokeGrad.Color = SilentState.FovSeq
                end
                if SilentState.LastFovRot ~= SilentState.FovRot then
                    SilentState.LastFovRot = SilentState.FovRot
                    SilentState.GuiFillGrad.Rotation = SilentState.FovRot; SilentState.GuiStrokeGrad.Rotation = SilentState.FovRot
                end
            else
                if styleChanged then
                    SilentState.GuiFillGrad.Enabled = false; SilentState.GuiStrokeGrad.Enabled = false
                    SilentState.GuiOutStroke.Enabled = true; SilentState.LastGuiFovCol = nil
                    SilentState.LastFovFillT = nil; SilentState.LastFovOutT = nil; SilentState.LastFovThick = nil
                end
                if SilentState.LastGuiFovCol ~= col1 then
                    SilentState.LastGuiFovCol = col1; SilentState.GuiStroke.Color = col1; SilentState.GuiCircle.BackgroundColor3 = col1
                end
            end
            if styleChanged or SilentState.LastFovFillT ~= fillTrans then
                SilentState.LastFovFillT = fillTrans; SilentState.GuiCircle.BackgroundTransparency = fillTrans
            end
            if styleChanged or SilentState.LastGuiFovX ~= ox or SilentState.LastGuiFovY ~= oy then
                SilentState.LastGuiFovX = ox; SilentState.LastGuiFovY = oy; SilentState.GuiCircle.Position = UDim2.fromOffset(ox, oy)
            end
            if styleChanged or SilentState.LastGuiFovR ~= fovR then
                SilentState.LastGuiFovR = fovR; SilentState.GuiCircle.Size = UDim2.fromOffset(fovR * 2, fovR * 2)
            end
            if styleChanged or SilentState.LastFovThick ~= fovThick then
                SilentState.LastFovThick = fovThick; SilentState.GuiStroke.Thickness = fovThick; SilentState.GuiOutStroke.Thickness = fovThick + 2
            end
            if styleChanged or SilentState.LastFovOutT ~= outTrans then
                SilentState.LastFovOutT = outTrans; SilentState.GuiStroke.Transparency = outTrans
                SilentState.GuiOutStroke.Transparency = math.clamp(1 - (1 - outTrans) * 0.55, 0, 1)
            end
            if not SilentState.GuiCircle.Visible then SilentState.GuiCircle.Visible = true end
            silentGuiVis = true
        else
            if SilentState.GuiCircle and SilentState.GuiCircle.Visible then SilentState.GuiCircle.Visible = false end
            local styleChanged = (SilentState.LastFovStyle ~= "Drawing")
            SilentState.LastFovStyle = "Drawing"
            if styleChanged or not SilentState.LastFovVis or SilentState.LastFovX ~= ox or SilentState.LastFovY ~= oy then
                SilentState.LastFovX = ox; SilentState.LastFovY = oy
                SilentState.FOVCircle.Position = snappedOrigin; SilentState.FOVOutline.Position = snappedOrigin
            end
            if styleChanged or not SilentState.LastFovVis or SilentState.LastFovR ~= fovR then
                SilentState.LastFovR = fovR; SilentState.FOVCircle.Radius = fovR; SilentState.FOVOutline.Radius = fovR
            end
            if styleChanged or not SilentState.LastFovVis or SilentState.LastFovCol ~= col1 then
                SilentState.LastFovCol = col1; SilentState.FOVCircle.Color = col1
            end
            if styleChanged or not SilentState.LastFovVis or SilentState.LastFovThick ~= fovThick then
                SilentState.LastFovThick = fovThick; SilentState.FOVCircle.Thickness = fovThick; SilentState.FOVOutline.Thickness = fovThick + 2
            end
            if styleChanged or not SilentState.LastFovVis or SilentState.LastFovOutT ~= outTrans then
                SilentState.LastFovOutT = outTrans
                local drawAlpha = 1 - outTrans
                SilentState.FOVCircle.Transparency = drawAlpha; SilentState.FOVOutline.Transparency = drawAlpha * 0.55
            end
            if not SilentState.LastFovVis then
                SilentState.FOVCircle.Visible = true; SilentState.FOVOutline.Visible = true; SilentState.LastFovVis = true
            end
        end
    else
        if SilentState.LastFovVis then
            if SilentState.FOVCircle then SilentState.FOVCircle.Visible = false end
            if SilentState.FOVOutline then SilentState.FOVOutline.Visible = false end
            SilentState.LastFovVis = false
        end
        if SilentState.GuiCircle and SilentState.GuiCircle.Visible then SilentState.GuiCircle.Visible = false end
        SilentState.LastFovStyle = nil
    end

    if not enabled then
        SilentState.Target = nil; SilentState.TargetPart = nil; SilentState.TargetPos = nil; SilentState.RawTargetPos = nil
        SilentState.SmoothedVel = Vector3.new(0, 0, 0); SilentState.HasVel = false; SilentState.HooksActive = false
        if SilentState.LastSnapVis then
            if SilentState.SnapLine then SilentState.SnapLine.Visible = false end
            if SilentState.SnapOutline then SilentState.SnapOutline.Visible = false end
            SilentState.LastSnapVis = false
        end
        if SilentState.GuiSnapLine and SilentState.GuiSnapLine.Visible then SilentState.GuiSnapLine.Visible = false end
        if SilentState.GuiSnapOutline and SilentState.GuiSnapOutline.Visible then SilentState.GuiSnapOutline.Visible = false end
        FOVState.SilentVis = silentGuiVis; FOVState.SyncGuiEnabled(); return
    end
    if not SilentState.HooksInstalled then installSilentHooks()
    else
        SilentState.HooksActive = true
        local mf = getSilentModeFlags()
        if mf.fastcast and not SilentState.FastCastScanned then scanFastCastCasters() end
    end
    if Library.WindowOpenState then
        SilentState.Target = nil; SilentState.TargetPart = nil; SilentState.TargetPos = nil; SilentState.RawTargetPos = nil
        SilentState.SmoothedVel = Vector3.new(0, 0, 0); SilentState.HasVel = false
        if SilentState.LastSnapVis then
            if SilentState.SnapLine then SilentState.SnapLine.Visible = false end
            if SilentState.SnapOutline then SilentState.SnapOutline.Visible = false end
            SilentState.LastSnapVis = false
        end
        if SilentState.GuiSnapLine and SilentState.GuiSnapLine.Visible then SilentState.GuiSnapLine.Visible = false end
        if SilentState.GuiSnapOutline and SilentState.GuiSnapOutline.Visible then SilentState.GuiSnapOutline.Visible = false end
        FOVState.SilentVis = silentGuiVis; FOVState.SyncGuiEnabled(); return
    end
    local target, part = pickSilentTarget(camera, aimOrigin, fov)
    if not target or not part then
        SilentState.Target = nil; SilentState.TargetPart = nil; SilentState.TargetPos = nil; SilentState.RawTargetPos = nil
        SilentState.SmoothedVel = Vector3.new(0, 0, 0); SilentState.HasVel = false
        if SilentState.LastSnapVis then
            if SilentState.SnapLine then SilentState.SnapLine.Visible = false end
            if SilentState.SnapOutline then SilentState.SnapOutline.Visible = false end
            SilentState.LastSnapVis = false
        end
        if SilentState.GuiSnapLine and SilentState.GuiSnapLine.Visible then SilentState.GuiSnapLine.Visible = false end
        if SilentState.GuiSnapOutline and SilentState.GuiSnapOutline.Visible then SilentState.GuiSnapOutline.Visible = false end
        FOVState.SilentVis = silentGuiVis; FOVState.SyncGuiEnabled(); return
    end
    if target ~= SilentState.Target then SilentState.SmoothedVel = Vector3.new(0, 0, 0); SilentState.HasVel = false end
    SilentState.Target = target; SilentState.TargetPart = part; SilentState.RawTargetPos = part.Position
    local pos = getPredictedPosition(target, part, dtSafe, SilentState, "SilentPrediction", "SilentPredictionScale")
    SilentState.TargetPos = pos
    if getFlag("SilentSnapline", false) then
        local sp = camera:WorldToViewportPoint(pos)
        if sp.Z > 0 then
            local col = getColorFlag("SilentSnaplineColor", Color3.fromRGB(255, 255, 255))
            local dx, dy = math.floor(sp.X + 0.5), math.floor(sp.Y + 0.5)
            if useGui or not (SilentState.SnapLine and SilentState.SnapOutline) then
                if SilentState.LastSnapVis then
                    if SilentState.SnapLine then SilentState.SnapLine.Visible = false end
                    if SilentState.SnapOutline then SilentState.SnapOutline.Visible = false end
                    SilentState.LastSnapVis = false
                end
                SilentState.EnsureGui()
                local vp = camera.ViewportSize
                local okSnap, sx0, sy0, sx1, sy1 = EspState.ClipScreenSegment(ox, oy, dx, dy, 0, 0, vp.X, vp.Y)
                if okSnap then
                    EspState.SetLine(SilentState.GuiSnapLine, true, sx0, sy0, sx1, sy1, col, 1, 0.85)
                    EspState.SetLine(SilentState.GuiSnapOutline, true, sx0, sy0, sx1, sy1, Color3.new(0, 0, 0), 3, 0.6)
                    silentGuiVis = true
                else SilentState.GuiSnapLine.Visible = false; SilentState.GuiSnapOutline.Visible = false end
            else
                if SilentState.GuiSnapLine and SilentState.GuiSnapLine.Visible then SilentState.GuiSnapLine.Visible = false end
                if SilentState.GuiSnapOutline and SilentState.GuiSnapOutline.Visible then SilentState.GuiSnapOutline.Visible = false end
                local dest = Vector2.new(dx, dy)
                SilentState.SnapLine.From = snappedOrigin; SilentState.SnapLine.To = dest
                SilentState.SnapLine.Color = col; SilentState.SnapLine.Visible = true
                SilentState.SnapOutline.From = snappedOrigin; SilentState.SnapOutline.To = dest
                SilentState.SnapOutline.Visible = true; SilentState.LastSnapVis = true
            end
        else
            if SilentState.LastSnapVis then
                if SilentState.SnapLine then SilentState.SnapLine.Visible = false end
                if SilentState.SnapOutline then SilentState.SnapOutline.Visible = false end
                SilentState.LastSnapVis = false
            end
            if SilentState.GuiSnapLine and SilentState.GuiSnapLine.Visible then SilentState.GuiSnapLine.Visible = false end
            if SilentState.GuiSnapOutline and SilentState.GuiSnapOutline.Visible then SilentState.GuiSnapOutline.Visible = false end
        end
    else
        if SilentState.LastSnapVis then
            if SilentState.SnapLine then SilentState.SnapLine.Visible = false end
            if SilentState.SnapOutline then SilentState.SnapOutline.Visible = false end
            SilentState.LastSnapVis = false
        end
        if SilentState.GuiSnapLine and SilentState.GuiSnapLine.Visible then SilentState.GuiSnapLine.Visible = false end
        if SilentState.GuiSnapOutline and SilentState.GuiSnapOutline.Visible then SilentState.GuiSnapOutline.Visible = false end
    end
    FOVState.SilentVis = silentGuiVis; FOVState.SyncGuiEnabled()
end
--#endregion

--#region ESP Preview overlay
local PREVIEW_FONT_MAP = {
    ["Smallest Pixel"] = Library.Font,
    ["Tahoma"] = Library.TahomaFont or safeFontEnum(Enum.Font.SourceSans),
    ["Gotham Bold"] = safeFontEnum(Enum.Font.GothamBold),
}

local PreviewState = {
    Overlay = nil, Hint = nil, BoxFill = nil, BoxBorder = nil, BoxInner = nil,
    BoxInnerOut = nil, BoxOutline = nil, Box3DLines = {}, Corners = {}, CornerOuts = {},
    HpBg = nil, HpFill = nil, HpText = nil, NameLbl = nil, InfoLbl = nil, DistLbl = nil,
    DistStroke = nil, FlagsLbl = nil, HeadDot = nil, SkelLines = {}, Hits = {},
    LastKey = nil,
}

local function ensurePreviewOverlay()
    if PreviewState.Overlay and PreviewState.Overlay.Parent then return end
    if not ESPPreview or not ESPPreview.Background then return end
    local ov = Instance.new("Frame")
    ov.Name = "\0"; ov.Size = UDim2.fromScale(1, 1); ov.BackgroundTransparency = 1; ov.ClipsDescendants = true
    ov.ZIndex = 4; ov.Parent = ESPPreview.Background
    local boxFill = Instance.new("Frame"); boxFill.BorderSizePixel = 0; boxFill.ZIndex = 4; boxFill.Parent = ov
    local boxBorder = Instance.new("Frame"); boxBorder.BackgroundTransparency = 1; boxBorder.BorderSizePixel = 0
    boxBorder.ZIndex = 5; boxBorder.Parent = ov
    local boxOutStroke = Instance.new("UIStroke"); boxOutStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
    boxOutStroke.LineJoinMode = Enum.LineJoinMode.Miter; boxOutStroke.Color = Color3.new(0, 0, 0); boxOutStroke.Thickness = 1; boxOutStroke.Parent = boxBorder
    local boxInner = Instance.new("Frame"); boxInner.BackgroundTransparency = 1; boxInner.BorderSizePixel = 0
    boxInner.ZIndex = 5; boxInner.Parent = boxBorder
    local boxStroke = Instance.new("UIStroke"); boxStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
    boxStroke.LineJoinMode = Enum.LineJoinMode.Miter; boxStroke.Parent = boxInner
    local boxInnerOut = Instance.new("Frame"); boxInnerOut.BackgroundTransparency = 1; boxInnerOut.BorderSizePixel = 0
    boxInnerOut.ZIndex = 5; boxInnerOut.Parent = boxBorder
    local boxInnerOutStroke = Instance.new("UIStroke"); boxInnerOutStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
    boxInnerOutStroke.LineJoinMode = Enum.LineJoinMode.Miter; boxInnerOutStroke.Color = Color3.new(0, 0, 0)
    boxInnerOutStroke.Thickness = 1; boxInnerOutStroke.Parent = boxInnerOut
    for i = 1, 12 do
        local ln3d = Instance.new("Frame"); ln3d.AnchorPoint = Vector2.new(0.5, 0.5); ln3d.BorderSizePixel = 0
        ln3d.ZIndex = 5; ln3d.Visible = false; ln3d.Parent = ov; PreviewState.Box3DLines[i] = ln3d
    end
    for i = 1, 8 do
        local out = Instance.new("Frame"); out.BorderSizePixel = 0; out.BackgroundColor3 = Color3.new(0, 0, 0)
        out.ZIndex = 5; out.Parent = ov; PreviewState.CornerOuts[i] = out
        local seg = Instance.new("Frame"); seg.BorderSizePixel = 0; seg.ZIndex = 6; seg.Parent = ov; PreviewState.Corners[i] = seg
    end
    local hpBg = Instance.new("Frame"); hpBg.BorderSizePixel = 0; hpBg.BackgroundColor3 = Color3.new(0, 0, 0)
    hpBg.ZIndex = 5; hpBg.Parent = ov
    local hpFill = Instance.new("Frame"); hpFill.BorderSizePixel = 0; hpFill.ZIndex = 6; hpFill.Parent = hpBg
    local hpText = Instance.new("TextLabel"); hpText.BackgroundTransparency = 1; hpText.Size = UDim2.fromOffset(0, 0)
    hpText.AutomaticSize = Enum.AutomaticSize.XY; hpText.ZIndex = 6; hpText.Parent = ov
    local hpTextStroke = Instance.new("UIStroke"); hpTextStroke.Color = Color3.new(0, 0, 0); hpTextStroke.Thickness = 1; hpTextStroke.Parent = hpText
    local nameLbl = Instance.new("TextLabel"); nameLbl.BackgroundTransparency = 1; nameLbl.Size = UDim2.fromOffset(0, 0)
    nameLbl.AutomaticSize = Enum.AutomaticSize.XY; nameLbl.AnchorPoint = Vector2.new(0.5, 1); nameLbl.ZIndex = 6; nameLbl.Parent = ov
    local nameStroke = Instance.new("UIStroke"); nameStroke.Color = Color3.new(0, 0, 0); nameStroke.Thickness = 1; nameStroke.Parent = nameLbl
    local infoLbl = Instance.new("TextLabel"); infoLbl.BackgroundTransparency = 1; infoLbl.Size = UDim2.fromOffset(0, 0)
    infoLbl.AutomaticSize = Enum.AutomaticSize.XY; infoLbl.AnchorPoint = Vector2.new(0.5, 0); infoLbl.ZIndex = 6; infoLbl.Parent = ov
    local infoStroke = Instance.new("UIStroke"); infoStroke.Color = Color3.new(0, 0, 0); infoStroke.Thickness = 1; infoStroke.Parent = infoLbl
    local distLbl = Instance.new("TextLabel"); distLbl.BackgroundTransparency = 1; distLbl.Size = UDim2.fromOffset(0, 0)
    distLbl.AutomaticSize = Enum.AutomaticSize.XY; distLbl.AnchorPoint = Vector2.new(0.5, 0); distLbl.ZIndex = 6; distLbl.Parent = ov
    local distStroke = Instance.new("UIStroke"); distStroke.Color = Color3.new(0, 0, 0); distStroke.Thickness = 1; distStroke.Parent = distLbl
    local flagsLbl = Instance.new("TextLabel"); flagsLbl.BackgroundTransparency = 1; flagsLbl.Size = UDim2.fromOffset(0, 0)
    flagsLbl.AutomaticSize = Enum.AutomaticSize.XY; flagsLbl.TextXAlignment = Enum.TextXAlignment.Left
    flagsLbl.TextYAlignment = Enum.TextYAlignment.Top; flagsLbl.ZIndex = 6; flagsLbl.Parent = ov
    local flagsStroke = Instance.new("UIStroke"); flagsStroke.Color = Color3.new(0, 0, 0); flagsStroke.Thickness = 1; flagsStroke.Parent = flagsLbl
    local headDot = Instance.new("Frame"); headDot.AnchorPoint = Vector2.new(0.5, 0.5); headDot.Size = UDim2.fromOffset(8, 8)
    headDot.BorderSizePixel = 0; headDot.ZIndex = 6; headDot.Parent = ov
    local hdCorner = Instance.new("UICorner"); hdCorner.CornerRadius = UDim.new(1, 0); hdCorner.Parent = headDot
    local hdStroke = Instance.new("UIStroke"); hdStroke.Color = Color3.new(0, 0, 0); hdStroke.Thickness = 1; hdStroke.Parent = headDot
    for i = 1, #R15_BONES do
        local ln = Instance.new("Frame"); ln.AnchorPoint = Vector2.new(0.5, 0.5); ln.BorderSizePixel = 0
        ln.ZIndex = 5; ln.Visible = false; ln.Parent = ov; PreviewState.SkelLines[i] = ln
    end
    local hint = Instance.new("TextLabel"); hint.Size = UDim2.new(1, -8, 0, 14); hint.Position = UDim2.new(0, 4, 1, -16)
    hint.BackgroundTransparency = 1; hint.FontFace = Library.Font; hint.TextSize = Library._internal.FONT.Size or 13
    hint.TextColor3 = Library._internal.theme().sub; hint.Text = "RMB element to edit"; hint.ZIndex = 6; hint.Parent = ov
    PreviewState.Overlay = ov; PreviewState.Hint = hint; PreviewState.BoxFill = boxFill; PreviewState.BoxBorder = boxBorder
    PreviewState.BoxInner = boxInner; PreviewState.BoxInnerOut = boxInnerOut; PreviewState.BoxStroke = boxStroke
    PreviewState.BoxOutStroke = boxOutStroke; PreviewState.BoxInnerOutStroke = boxInnerOutStroke
    PreviewState.HpBg = hpBg; PreviewState.HpFill = hpFill; PreviewState.HpText = hpText; PreviewState.HpTextStroke = hpTextStroke
    PreviewState.NameLbl = nameLbl; PreviewState.NameStroke = nameStroke; PreviewState.InfoLbl = infoLbl; PreviewState.InfoStroke = infoStroke
    PreviewState.DistLbl = distLbl; PreviewState.DistStroke = distStroke; PreviewState.FlagsLbl = flagsLbl; PreviewState.FlagsStroke = flagsStroke
    PreviewState.HeadDot = headDot
end

local function updatePreviewOverlay()
    if not EspState.Active or not ESPPreview or not ESPPreview.WindowFrame then return end
    if not ESPPreview.WindowFrame.Visible then return end
    ensurePreviewOverlay()
    local ov = PreviewState.Overlay; if not ov then return end
    local sz = ov.AbsoluteSize; if sz.X <= 10 or sz.Y <= 10 then return end
    local vm = ESPPreview.GetViewmodel and ESPPreview.GetViewmodel() or nil
    local pCam = ESPPreview.Camera
    local root = vm and (vm:FindFirstChild("HumanoidRootPart") or vm.PrimaryPart) or nil
    local headPart = vm and vm:FindFirstChild("Head") or nil
    if not vm or not pCam or not root then
        PreviewState.BoxBorder.Visible = false
        return
    end
    -- Project body corners (same as veil)
    local szX, szY = sz.X, sz.Y
    local project = makeProjector(pCam, sz)
    local headPos2D, headRad = nil, 4
    local minX, minY = math.huge, math.huge; local maxX, maxY = -math.huge, -math.huge
    local rootCF = root.CFrame
    local rMinX, rMinY, rMinZ = math.huge, math.huge, math.huge
    local rMaxX, rMaxY, rMaxZ = -math.huge, -math.huge, -math.huge
    local count = 0
    for _, child in ipairs(vm:GetChildren()) do
        if child:IsA("BasePart") and BODY_PART_NAMES[child.Name] then
            local pSize = child.Size
            if not (child.Transparency >= 0.99 and math.max(pSize.X, pSize.Y, pSize.Z) > 8) and pSize.Magnitude > 0.001 then
                count = count + 1
                local pCF = child.CFrame
                for i = 1, 8 do
                    local wc = pCF:PointToWorldSpace(BOX_CORNERS[i] * pSize)
                    local sp = project(wc)
                    if sp.Z > 0.001 then
                        if sp.X < minX then minX = sp.X end; if sp.Y < minY then minY = sp.Y end
                        if sp.X > maxX then maxX = sp.X end; if sp.Y > maxY then maxY = sp.Y end
                    end
                end
                local hx, hy, hz = pSize.X * 0.5, pSize.Y * 0.5, pSize.Z * 0.5
                local cr = rootCF:PointToObjectSpace(pCF.Position)
                local arX = rootCF:VectorToObjectSpace(pCF.RightVector * hx)
                local arY = rootCF:VectorToObjectSpace(pCF.UpVector * hy)
                local arZ = rootCF:VectorToObjectSpace(pCF.LookVector * hz)
                local ex = math.abs(arX.X) + math.abs(arY.X) + math.abs(arZ.X)
                local ey = math.abs(arX.Y) + math.abs(arY.Y) + math.abs(arZ.Y)
                local ez = math.abs(arX.Z) + math.abs(arY.Z) + math.abs(arZ.Z)
                if cr.X - ex < rMinX then rMinX = cr.X - ex end; if cr.Y - ey < rMinY then rMinY = cr.Y - ey end
                if cr.Z - ez < rMinZ then rMinZ = cr.Z - ez end
                if cr.X + ex > rMaxX then rMaxX = cr.X + ex end; if cr.Y + ey > rMaxY then rMaxY = cr.Y + ey end
                if cr.Z + ez > rMaxZ then rMaxZ = cr.Z + ez end
            end
        end
    end
    if headPart and headPart:IsA("BasePart") then
        local hs = project(headPart.Position)
        if hs.Z > 0.001 then
            headPos2D = Vector2.new(math.floor(hs.X + 0.5), math.floor(hs.Y + 0.5))
            local halfFov = math.rad(math.clamp(pCam.FieldOfView * 0.5, 0.5, 89.5))
            local focalY = (szY * 0.5) / math.tan(halfFov)
            local invH = focalY / math.max(hs.Z, 0.1)
            headRad = math.clamp(math.floor(headPart.Size.Y * invH * 0.22 + 0.5), 2, 6)
        end
    end
    if count == 0 or minX >= maxX then
        PreviewState.BoxBorder.Visible = false; return
    end
    local pad = 2
    local bx = math.floor(minX - pad + 0.5); local by = math.floor(minY - pad + 0.5)
    local bw = math.max(2, math.floor(maxX + pad + 0.5) - bx); local bh = math.max(2, math.floor(maxY + pad + 0.5) - by)
    if not headPos2D then headPos2D = Vector2.new(bx + math.floor(bw * 0.5), by + math.floor(bh * 0.14 + 0.5)) end

    local boxCol = getColorFlag("ESPBoxColor", Color3.fromRGB(255, 255, 255))
    local fillCol, fillAlpha = getColorFlag("ESPBoxFillColor", Color3.fromRGB(15, 17, 22), 0.85)
    local boxStyle = getFlag("ESPBoxStyle", "Full")
    local boxThick = math.max(1, math.floor(math.clamp(tonumber(getFlag("ESPBoxThickness", 1)) or 1, 1, 4) + 0.5))
    local boxOutline = getFlag("ESPBoxOutline", true)
    local boxOn = getFlag("ESPBox", true)
    local boxFillOn = getFlag("ESPBoxFill", false) and boxStyle ~= "3D"
    local cornerPct = math.clamp(tonumber(getFlag("ESPCornerLength", 22)) or 22, 10, 50) / 100
    local t = math.max(1, math.floor(boxThick + 0.5))
    local fillInset = (boxOn and boxStyle ~= "3D") and t or 0
    PreviewState.BoxFill.Position = UDim2.fromOffset(bx + fillInset, by + fillInset)
    PreviewState.BoxFill.Size = UDim2.fromOffset(math.max(1, bw - 2 * fillInset), math.max(1, bh - 2 * fillInset))
    PreviewState.BoxFill.BackgroundColor3 = fillCol; PreviewState.BoxFill.BackgroundTransparency = 1 - fillAlpha
    PreviewState.BoxFill.Visible = boxFillOn
    local drawn3D = false
    if boxOn and boxStyle == "3D" then
        drawn3D = EspState.ProjectPreview3D(vm, pCam, szX, szY, PreviewState.Box3DLines, boxCol, boxThick)
    end
    if not drawn3D then for i = 1, 12 do if PreviewState.Box3DLines[i].Visible then PreviewState.Box3DLines[i].Visible = false end end end
    local showFullRect = boxOn and (boxStyle == "Full" or (boxStyle == "3D" and not drawn3D))
    PreviewState.BoxBorder.Position = UDim2.fromOffset(bx, by); PreviewState.BoxBorder.Size = UDim2.fromOffset(bw, bh)
    PreviewState.BoxBorder.Visible = showFullRect
    PreviewState.BoxOutStroke.Enabled = boxOutline
    PreviewState.BoxInner.Position = UDim2.fromOffset(t, t); PreviewState.BoxInner.Size = UDim2.fromOffset(math.max(1, bw - 2 * t), math.max(1, bh - 2 * t))
    PreviewState.BoxStroke.Color = boxCol; PreviewState.BoxStroke.Thickness = t
    PreviewState.BoxInnerOut.Position = UDim2.fromOffset(t + 1, t + 1); PreviewState.BoxInnerOut.Size = UDim2.fromOffset(math.max(1, bw - 2 * t - 2), math.max(1, bh - 2 * t - 2))
    PreviewState.BoxInnerOut.Visible = boxOutline and bw > (2 * t + 2) and bh > (2 * t + 2)
    local showCorners = boxOn and boxStyle == "Corners"
    if showCorners then
        local maxLenX = math.max(1, math.floor(bw * 0.5)); local maxLenY = math.max(1, math.floor(bh * 0.5))
        local lx = math.min(maxLenX, math.max(math.min(maxLenX, 4), math.floor(bw * cornerPct + 0.5)))
        local ly = math.min(maxLenY, math.max(math.min(maxLenY, 4), math.floor(bh * cornerPct + 0.5)))
        local vLen = math.max(0, ly - t)
        local function setCornerRect(idx, rx, ry, rw, rh, ox2, oy2, ow, oh)
            local seg = PreviewState.Corners[idx]; local out = PreviewState.CornerOuts[idx]
            if rw <= 0 or rh <= 0 then seg.Visible = false; out.Visible = false; return end
            seg.Position = UDim2.fromOffset(rx, ry); seg.Size = UDim2.fromOffset(rw, rh)
            seg.BackgroundColor3 = boxCol; seg.Visible = true
            out.Position = UDim2.fromOffset(ox2, oy2); out.Size = UDim2.fromOffset(ow, oh); out.Visible = boxOutline
        end
        setCornerRect(1, bx, by, lx, t, bx - 1, by - 1, lx + 2, t + 2)
        setCornerRect(2, bx, by + t, t, vLen, bx - 1, by + t + 1, t + 2, vLen)
        setCornerRect(3, bx + bw - lx, by, lx, t, bx + bw - lx - 1, by - 1, lx + 2, t + 2)
        setCornerRect(4, bx + bw - t, by + t, t, vLen, bx + bw - t - 1, by + t + 1, t + 2, vLen)
        setCornerRect(5, bx, by + bh - t, lx, t, bx - 1, by + bh - t - 1, lx + 2, t + 2)
        setCornerRect(6, bx, by + bh - ly, t, vLen, bx - 1, by + bh - ly - 1, t + 2, vLen)
        setCornerRect(7, bx + bw - lx, by + bh - t, lx, t, bx + bw - lx - 1, by + bh - t - 1, lx + 2, t + 2)
        setCornerRect(8, bx + bw - t, by + bh - ly, t, vLen, bx + bw - t - 1, by + bh - ly - 1, t + 2, vLen)
    else
        for i = 1, 8 do PreviewState.Corners[i].Visible = false; PreviewState.CornerOuts[i].Visible = false end
    end
    local demoRatio = 0.84
    local hpCol = getHealthColor(demoRatio)
    local hpOn = getFlag("ESPHealthBar", true)
    local hpSide = getFlag("ESPHealthSide", "Left")
    local barW = math.clamp(tonumber(getFlag("ESPHealthWidth", 2)) or 2, 1, 5)
    local hpTextOn = getFlag("ESPHealthText", true)
    local infoSize = math.clamp(tonumber(getFlag("ESPInfoSize", 9)) or 9, 7, 24)
    local hpTextSize = math.max(7, infoSize - 1)
    PreviewState.HpText.Visible = hpOn and hpTextOn
    PreviewState.HpText.Text = "84"; PreviewState.HpText.FontFace = Library.Font; PreviewState.HpText.TextSize = hpTextSize
    PreviewState.HpText.TextColor3 = Color3.fromRGB(255, 255, 255)
    PreviewState.HpTextStroke.Enabled = getFlag("ESPTextOutline", true)
    local hpBounds = PreviewState.HpText.TextBounds
    local htW = (hpBounds and hpBounds.X > 0) and hpBounds.X or (2 * hpTextSize * 0.55)
    local htH = (hpBounds and hpBounds.Y > 0) and hpBounds.Y or hpTextSize
    PreviewState.HpBg.Visible = hpOn; PreviewState.HpFill.Visible = hpOn; PreviewState.HpFill.BackgroundColor3 = hpCol
    local fillH = math.clamp(math.floor(bh * demoRatio + 0.5), 1, bh)
    local fillW = math.clamp(math.floor(bw * demoRatio + 0.5), 1, bw)
    local hx, hy, hw, hh
    if hpSide == "Left" then
        local barX = bx - 3 - barW; hx, hy, hw, hh = barX - 1, by - 1, barW + 2, bh + 2
        PreviewState.HpFill.Position = UDim2.fromOffset(1, 1 + (bh - fillH)); PreviewState.HpFill.Size = UDim2.fromOffset(barW, fillH)
        PreviewState.HpText.AnchorPoint = Vector2.new(1, 0)
        PreviewState.HpText.Position = UDim2.fromOffset(barX - 3, math.clamp(by + (bh - fillH) - math.floor(htH * 0.5), by - 1, math.max(by - 1, by + bh - htH + 1)))
    elseif hpSide == "Right" then
        local barX = bx + bw + 3; hx, hy, hw, hh = barX - 1, by - 1, barW + 2, bh + 2
        PreviewState.HpFill.Position = UDim2.fromOffset(1, 1 + (bh - fillH)); PreviewState.HpFill.Size = UDim2.fromOffset(barW, fillH)
        PreviewState.HpText.AnchorPoint = Vector2.new(0, 0)
        PreviewState.HpText.Position = UDim2.fromOffset(barX + barW + 3, math.clamp(by + (bh - fillH) - math.floor(htH * 0.5), by - 1, math.max(by - 1, by + bh - htH + 1)))
    else
        local barY = by + bh + 3; hx, hy, hw, hh = bx - 1, barY - 1, bw + 2, barW + 2
        PreviewState.HpFill.Position = UDim2.fromOffset(1, 1); PreviewState.HpFill.Size = UDim2.fromOffset(fillW, barW)
        PreviewState.HpText.AnchorPoint = Vector2.new(0.5, 0)
        PreviewState.HpText.Position = UDim2.fromOffset(bx + math.floor(bw * 0.5), barY + barW + 2)
    end
    PreviewState.HpBg.Position = UDim2.fromOffset(hx, hy); PreviewState.HpBg.Size = UDim2.fromOffset(hw, hh)
    local centerX = bx + math.floor(bw * 0.5)
    -- Name
    local nameOn = getFlag("ESPName", true)
    local nameSize = math.clamp(tonumber(getFlag("ESPNameSize", 10)) or 10, 7, 24)
    local nameCol = getColorFlag("ESPNameColor", Color3.fromRGB(255, 255, 255))
    local nameMode = getFlag("ESPNameMode", "DisplayName")
    local sampleName = LocalPlayer and ((nameMode == "DisplayName" and LocalPlayer.DisplayName ~= "") and LocalPlayer.DisplayName or LocalPlayer.Name) or "Player"
    PreviewState.NameLbl.Visible = nameOn; PreviewState.NameLbl.Text = sampleName
    PreviewState.NameLbl.FontFace = PREVIEW_FONT_MAP[normalizeEspFont(getFlag("ESPNameFont", "Smallest Pixel"))] or Library.Font
    PreviewState.NameLbl.TextSize = nameSize; PreviewState.NameLbl.TextColor3 = nameCol
    PreviewState.NameLbl.Position = UDim2.fromOffset(centerX, by - 3)
    PreviewState.NameStroke.Enabled = getFlag("ESPTextOutline", true)
    -- Info (weapon + distance)
    local wepOn = getFlag("ESPWeapon", true); local distOn = getFlag("ESPDistance", true)
    local infoCol = getColorFlag("ESPWeaponColor", Color3.fromRGB(230, 230, 230))
    local infoFontFace = PREVIEW_FONT_MAP[normalizeEspFont(getFlag("ESPInfoFont", "Smallest Pixel"))] or Library.Font
    local extraY = 3
    if hpOn and hpSide == "Bottom" then extraY = barW + ((hpOn and hpTextOn) and (hpTextSize + 8) or 6) end
    local curY = by + bh + extraY
    PreviewState.InfoLbl.Visible = wepOn; PreviewState.InfoLbl.Text = "AK-47"
    PreviewState.InfoLbl.FontFace = infoFontFace; PreviewState.InfoLbl.TextSize = infoSize
    PreviewState.InfoLbl.TextColor3 = infoCol; PreviewState.InfoLbl.Position = UDim2.fromOffset(centerX, curY)
    PreviewState.InfoStroke.Enabled = getFlag("ESPTextOutline", true)
    local wepH = (PreviewState.InfoLbl.TextBounds and PreviewState.InfoLbl.TextBounds.Y > 0) and PreviewState.InfoLbl.TextBounds.Y or infoSize
    if wepOn then curY = curY + math.floor(wepH + 0.5) + 1 end
    PreviewState.DistLbl.Visible = distOn; PreviewState.DistLbl.Text = "42m"
    PreviewState.DistLbl.FontFace = infoFontFace; PreviewState.DistLbl.TextSize = infoSize
    PreviewState.DistLbl.TextColor3 = Color3.fromRGB(185, 185, 185); PreviewState.DistLbl.Position = UDim2.fromOffset(centerX, curY)
    PreviewState.DistStroke.Enabled = getFlag("ESPTextOutline", true)
    -- Flags
    local flagsOn = getFlag("ESPFlags", false)
    local flagsSize = math.clamp(tonumber(getFlag("ESPFlagsSize", 9)) or 9, 7, 24)
    local fx = (hpOn and hpSide == "Right") and (bx + bw + 3 + barW + ((hpOn and hpTextOn) and (3 + math.floor(htW + 0.5) + 3) or 4)) or (bx + bw + 3)
    PreviewState.FlagsLbl.Visible = flagsOn; PreviewState.FlagsLbl.Text = "VIS\nAIR"
    PreviewState.FlagsLbl.FontFace = PREVIEW_FONT_MAP[normalizeEspFont(getFlag("ESPFlagsFont", "Smallest Pixel"))] or Library.Font
    PreviewState.FlagsLbl.TextSize = flagsSize; PreviewState.FlagsLbl.TextColor3 = Color3.fromRGB(220, 220, 220)
    PreviewState.FlagsLbl.Position = UDim2.fromOffset(fx, by)
    PreviewState.FlagsStroke.Enabled = getFlag("ESPTextOutline", true)
    -- Head dot
    local hdOn = getFlag("ESPHeadDot", false)
    local hdCol = getColorFlag("ESPHeadDotColor", Color3.fromRGB(255, 100, 100))
    PreviewState.HeadDot.Visible = hdOn; PreviewState.HeadDot.BackgroundColor3 = hdCol
    PreviewState.HeadDot.Size = UDim2.fromOffset(headRad * 2, headRad * 2)
    PreviewState.HeadDot.Position = UDim2.fromOffset(headPos2D.X, headPos2D.Y)
    -- Skeleton
    local skelOn = getFlag("ESPSkeleton", false)
    local skelCol = getColorFlag("ESPSkeletonColor", Color3.fromRGB(255, 255, 255))
    if skelOn then
        local hum = vm:FindFirstChildOfClass("Humanoid")
        local bones = (hum and hum.RigType == Enum.HumanoidRigType.R6) and R6_BONES or R15_BONES
        for i = 1, #PreviewState.SkelLines do
            local pair = bones[i]; local ln = PreviewState.SkelLines[i]
            local p0 = pair and vm:FindFirstChild(pair[1]); local p1 = pair and vm:FindFirstChild(pair[2])
            if p0 and p1 and p0:IsA("BasePart") and p1:IsA("BasePart") then
                local s0 = project(EspState.BoneWorldPos(p0, pair[3])); local s1 = project(EspState.BoneWorldPos(p1, pair[4]))
                if s0.Z > 0.001 and s1.Z > 0.001 then
                    local okSeg, sx0, sy0, sx1, sy1 = EspState.ClipScreenSegment(s0.X, s0.Y, s1.X, s1.Y, 0, 0, szX, szY)
                    if okSeg then
                        local ldx = sx1 - sx0; local ldy = sy1 - sy0
                        local dist = math.sqrt(ldx * ldx + ldy * ldy)
                        ln.Position = UDim2.fromOffset(math.floor((sx0 + sx1) * 0.5 + 0.5), math.floor((sy0 + sy1) * 0.5 + 0.5))
                        ln.Size = UDim2.fromOffset(math.max(1, math.floor(dist + 0.5)), 1)
                        ln.Rotation = math.deg(math.atan2(ldy, ldx))
                        ln.BackgroundColor3 = skelCol; ln.Visible = true
                    else ln.Visible = false end
                else ln.Visible = false end
            else ln.Visible = false end
        end
    else for i = 1, #PreviewState.SkelLines do if PreviewState.SkelLines[i].Visible then PreviewState.SkelLines[i].Visible = false end end end
end
--#endregion

--#region Destroy + wiring
local function destroyEsp()
    if not EspState.Active then return end
    EspState.Active = false
    for i = #EspState.Connections, 1, -1 do safeDisconnect(EspState.Connections[i]); EspState.Connections[i] = nil end
    uninstallSilentHooks()
    SilentState.DestroyGui()
    safeRemoveDrawing(SilentState.FOVCircle); safeRemoveDrawing(SilentState.FOVOutline)
    safeRemoveDrawing(SilentState.SnapLine); safeRemoveDrawing(SilentState.SnapOutline)
    SilentState.FOVCircle = nil; SilentState.FOVOutline = nil; SilentState.SnapLine = nil; SilentState.SnapOutline = nil
    SilentState.RawMouse = nil
    restoreNoclip(); destroyFlyConstraints(true); restoreSpeed()
    safeRemoveDrawing(FOVCircle); safeRemoveDrawing(FOVOutline)
    FOVCircle = nil; FOVOutline = nil
    destroyFovGui(); destroyCameraAndAspect(); destroyCrosshair()
    safeRemoveDrawing(ShaderState.Scene); safeRemoveDrawing(ShaderState.Reticle)
    ShaderState.DestroyFallback(); restoreWorldDefaults()
    if PreviewState.Overlay then pcall(function() PreviewState.Overlay:Destroy() end); PreviewState.Overlay = nil end
    for player in pairs(EspState.Entries) do releasePlayer(player) end
    table.clear(EspState.ChamCandidates); table.clear(EspState.HudRects); EspState.HudRectCount = 0
    EspState.ExcludeList[1] = nil; EspState.ExcludeList[2] = nil; EspState.ExcludeList[3] = nil
    if EspState.TextGui then pcall(function() EspState.TextGui:Destroy() end); EspState.TextGui = nil end
    if EspState.AdornFolder then pcall(function() EspState.AdornFolder:Destroy() end); EspState.AdornFolder = nil end
end
Library:OnExit(destroyEsp)

for _, player in ipairs(Players:GetPlayers()) do registerPlayer(player) end
table.insert(EspState.Connections, Players.PlayerAdded:Connect(registerPlayer))
table.insert(EspState.Connections, Players.PlayerRemoving:Connect(releasePlayer))
table.insert(EspState.Connections, RunService.RenderStepped:Connect(updateFrame))
table.insert(EspState.Connections, RunService.RenderStepped:Connect(updateAimbot))
table.insert(EspState.Connections, RunService.RenderStepped:Connect(updateSilentAim))
table.insert(EspState.Connections, RunService.RenderStepped:Connect(updatePreviewOverlay))
table.insert(EspState.Connections, RunService.RenderStepped:Connect(updateShadersAndWorld))
table.insert(EspState.Connections, RunService.RenderStepped:Connect(updateCrosshair))
table.insert(EspState.Connections, RunService.RenderStepped:Connect(updateCameraAndAspect))
table.insert(EspState.Connections, RunService.Stepped:Connect(updateNoclip))
table.insert(EspState.Connections, RunService.Heartbeat:Connect(updateFly))
table.insert(EspState.Connections, RunService.Heartbeat:Connect(updateSpeed))

local OriginalDestroy = Library.Destroy
Library.Destroy = function(Self)
    destroyEsp()
    return OriginalDestroy(Self)
end
Library.Exit = Library.Destroy

Notify("veil.cc loaded", 3, Library._internal.theme().accent)

return {
    Library = Library,
    Destroy = function()
        if getgenv().Library and getgenv().Library.Destroy then
            getgenv().Library:Destroy()
        else destroyEsp() end
    end,
}
--#endregion
