--[[
    LumenUI: single-file glass UI library for Roblox Luau
    Themes: "White", "Dark", "Liquid Glass", "Frosted Glass", "blossom.cc"
    One window per loaded library. Re-running a window with the same Title replaces the old one.
]]

local RUN_DEMO = true -- set to false when loading this file as a library

local Players = game:GetService("Players")
local TweenService = game:GetService("TweenService")
local UserInputService = game:GetService("UserInputService")
local RunService = game:GetService("RunService")
local Lighting = game:GetService("Lighting")

local Library = {}

local RADIUS = { Window = 16, Card = 10, Control = 7, Pill = 999 }
local TOPBAR, SIDEBAR = 52, 144
local FONT, MEDIUM, BOLD = Enum.Font.Gotham, Enum.Font.GothamMedium, Enum.Font.GothamBold
local rgb = Color3.fromRGB

-- Alpha values are Roblox transparency (0 = solid, 1 = invisible)
local THEMES = {
    ["White"] = {
        bg = rgb(244, 246, 250), side = rgb(232, 236, 244), card = rgb(255, 255, 255), control = rgb(224, 229, 239),
        text = rgb(24, 28, 40), sub = rgb(98, 107, 126), stroke = rgb(55, 68, 100), accent = rgb(52, 104, 232),
        bgA = 0, sideA = 0, cardA = 0, controlA = 0, strokeA = 0.72, sheenA = 1, edgeA = 1, glowA = 0.987,
        shade = 0.97, glassScale = 0.35,
    },
    ["Dark"] = {
        bg = rgb(23, 26, 34), side = rgb(18, 21, 28), card = rgb(32, 36, 48), control = rgb(48, 54, 70),
        text = rgb(232, 236, 245), sub = rgb(145, 153, 172), stroke = rgb(165, 182, 218), accent = rgb(98, 138, 250),
        bgA = 0, sideA = 0, cardA = 0, controlA = 0, strokeA = 0.74, sheenA = 1, edgeA = 1, glowA = 0.986,
        shade = 0.92, glassScale = 0.35,
    },
    ["Liquid Glass"] = {
        bg = rgb(34, 46, 74), side = rgb(255, 255, 255), card = rgb(255, 255, 255), control = rgb(255, 255, 255),
        text = rgb(248, 250, 255), sub = rgb(190, 203, 230), stroke = rgb(255, 255, 255), accent = rgb(78, 166, 255),
        bgA = 0.16, sideA = 0.95, cardA = 0.9, controlA = 0.83, strokeA = 0.42, sheenA = 0.82, edgeA = 0.86, glowA = 0.978,
        shade = 0.82, glassScale = 1,
    },
    ["Frosted Glass"] = {
        bg = rgb(92, 106, 132), side = rgb(52, 62, 84), card = rgb(255, 255, 255), control = rgb(255, 255, 255),
        text = rgb(255, 255, 255), sub = rgb(215, 222, 236), stroke = rgb(232, 240, 255), accent = rgb(66, 122, 238),
        bgA = 0.2, sideA = 0.7, cardA = 0.87, controlA = 0.8, strokeA = 0.6, sheenA = 0.93, edgeA = 0.7, glowA = 0.983,
        shade = 0.94, glassScale = 0.9,
    },
    ["blossom.cc"] = {
        bg = rgb(34, 19, 27), side = rgb(26, 14, 21), card = rgb(50, 28, 40), control = rgb(76, 42, 58),
        text = rgb(255, 237, 243), sub = rgb(206, 156, 174), stroke = rgb(255, 164, 192), accent = rgb(232, 82, 128),
        bgA = 0.04, sideA = 0.04, cardA = 0.02, controlA = 0, strokeA = 0.68, sheenA = 0.95, edgeA = 0.88, glowA = 0.982,
        shade = 0.9, glassScale = 0.5,
    },
}

Library.Themes = { "White", "Dark", "Liquid Glass", "Frosted Glass", "blossom.cc" }
Library.ThemeName = "Dark"
Library.GlassTransparency = 0.25

local styles, connections = {}, {}

----------------------------------------------------------------------------- helpers

local function theme()
    return THEMES[Library.ThemeName]
end

-- Applies the glass slider to a theme's base transparency
local function alpha(base, strength)
    return math.clamp(base + (1 - base) * Library.GlassTransparency * strength * theme().glassScale, 0, 1)
end

local function create(class, props, children)
    local inst = Instance.new(class)
    if inst:IsA("GuiObject") then
        inst.BorderSizePixel = 0
    end
    for key, value in pairs(props or {}) do
        inst[key] = value
    end
    for _, child in ipairs(children or {}) do
        child.Parent = inst
    end
    return inst
end

local function tween(inst, props, duration, easing)
    local t = TweenService:Create(inst, TweenInfo.new(duration or 0.25, easing or Enum.EasingStyle.Quint, Enum.EasingDirection.Out), props)
    t:Play()
    return t
end

local function render(inst, duration)
    if not styles[inst] then return end -- already unloaded
    local animated = {}
    for key, value in pairs(styles[inst](theme())) do
        local kind = typeof(value)
        if duration == 0 or kind == "ColorSequence" or kind == "NumberSequence" then
            inst[key] = value
        else
            animated[key] = value
        end
    end
    if next(animated) then
        tween(inst, animated, duration)
    end
end

local function style(inst, fn)
    styles[inst] = fn
    render(inst, 0)
    return inst
end

local function renderAll(duration)
    for inst in pairs(styles) do
        render(inst, duration)
    end
end

local function connect(signal, fn)
    local c = signal:Connect(fn)
    table.insert(connections, c)
    return c
end

local function fire(callback, ...)
    if not callback then return end
    local args = table.pack(...)
    task.spawn(function()
        local ok, err = pcall(callback, table.unpack(args, 1, args.n))
        if not ok then
            warn("[LumenUI] callback error: " .. tostring(err))
        end
    end)
end

local function isPress(input)
    return input.UserInputType == Enum.UserInputType.MouseButton1 or input.UserInputType == Enum.UserInputType.Touch
end

local function corner(radius)
    return create("UICorner", { CornerRadius = UDim.new(0, radius) })
end

local function stroke(parent, strength)
    local s = create("UIStroke", { Thickness = 1, ApplyStrokeMode = Enum.ApplyStrokeMode.Border, Parent = parent }, {
        create("UIGradient", {
            Rotation = 60,
            Transparency = NumberSequence.new({
                NumberSequenceKeypoint.new(0, 0),
                NumberSequenceKeypoint.new(0.5, 0.65),
                NumberSequenceKeypoint.new(1, 0.3),
            }),
        }),
    })
    return style(s, function(t)
        return { Color = t.stroke, Transparency = alpha(t.strokeA * (strength or 1), 0.35) }
    end)
end

local function label(parent, text, props, role)
    local l = create("TextLabel", {
        BackgroundTransparency = 1, Text = text, Font = MEDIUM, TextSize = 13,
        TextXAlignment = Enum.TextXAlignment.Left, TextTruncate = Enum.TextTruncate.AtEnd, Parent = parent,
    })
    for key, value in pairs(props or {}) do
        l[key] = value
    end
    return style(l, function(t)
        return { TextColor3 = t[role or "text"] }
    end)
end

local function overlayButton(parent, height)
    return create("TextButton", {
        BackgroundTransparency = 1, Text = "", AutoButtonColor = false,
        Size = height and UDim2.new(1, 0, 0, height) or UDim2.fromScale(1, 1), ZIndex = 5, Parent = parent,
    })
end

local function card(page, height)
    local frame = create("Frame", { Size = UDim2.new(1, 0, 0, height), Parent = page }, { corner(RADIUS.Card) })
    local gradient = create("UIGradient", { Rotation = 90, Parent = frame })
    style(gradient, function(t)
        return { Color = ColorSequence.new(Color3.new(1, 1, 1), Color3.new(t.shade, t.shade, t.shade)) }
    end)
    local state = { hover = false }
    style(frame, function(t)
        return { BackgroundColor3 = t.card, BackgroundTransparency = math.max(alpha(t.cardA, 0.5) - (state.hover and 0.05 or 0), 0) }
    end)
    stroke(frame)
    connect(frame.MouseEnter, function() state.hover = true; render(frame, 0.2) end)
    connect(frame.MouseLeave, function() state.hover = false; render(frame, 0.3) end)
    return frame
end

----------------------------------------------------------------------------- GUI mounting

local function mountGui(gui)
    pcall(function()
        local protect = (typeof(syn) == "table" and syn.protect_gui) or protect_gui
        if protect then protect(gui) end
    end)
    local ok = pcall(function()
        gui.Parent = (typeof(gethui) == "function" and gethui()) or game:GetService("CoreGui")
    end)
    if not ok or not gui.Parent then
        ok = pcall(function() gui.Parent = game:GetService("CoreGui") end)
    end
    if not ok or not gui.Parent then
        gui.Parent = Players.LocalPlayer:WaitForChild("PlayerGui") -- Studio testing fallback
    end
end

local function globalEnv()
    return (typeof(getgenv) == "function" and getgenv()) or shared
end

----------------------------------------------------------------------------- library API

function Library:SetTheme(name)
    if not THEMES[name] then
        warn("[LumenUI] unknown theme: " .. tostring(name))
        return
    end
    self.ThemeName = name
    renderAll(0.35)
    if self._updateBlur then self._updateBlur() end
end

function Library:SetGlassTransparency(value)
    self.GlassTransparency = math.clamp(tonumber(value) or 0, 0, 1)
    renderAll(0.15)
end

-- Lighting blur, only shown while Frosted Glass is active and the window is open
function Library:SetBlur(enabled)
    self.BlurEnabled = enabled == true
    if self._updateBlur then self._updateBlur() end
end

function Library:Destroy()
    for _, c in ipairs(connections) do
        c:Disconnect()
    end
    table.clear(connections)
    table.clear(styles)
    if self._blur then self._blur:Destroy() end
    if self._gui then self._gui:Destroy() end
    if self._key and globalEnv()[self._key] == self then
        globalEnv()[self._key] = nil
    end
    self._blur, self._gui, self._updateBlur, self._key = nil, nil, nil, nil
end

function Library:CreateWindow(options)
    options = options or {}
    local title = options.Title or "LumenUI"

    self:Destroy()
    local key = "LumenUI_" .. title
    local previous = globalEnv()[key]
    if previous then pcall(function() previous:Destroy() end) end
    globalEnv()[key] = self
    self._key = key

    self.ThemeName = THEMES[options.Theme] and options.Theme or "Dark"
    self.GlassTransparency = math.clamp(options.GlassTransparency or 0.25, 0, 1)
    self.BlurEnabled = options.Blur == true

    local size = options.Size or UDim2.fromOffset(600, 410)
    local camera = workspace.CurrentCamera
    local viewport = camera and camera.ViewportSize or Vector2.new(1280, 720)
    local width = size.X.Scale * viewport.X + size.X.Offset
    local height = size.Y.Scale * viewport.Y + size.Y.Offset

    local gui = create("ScreenGui", {
        Name = key, ResetOnSpawn = false, IgnoreGuiInset = true,
        ZIndexBehavior = Enum.ZIndexBehavior.Sibling, DisplayOrder = 999,
    })
    self._gui = gui
    mountGui(gui)

    -- CanvasGroup gives a clean fade and clips everything to the rounded corners
    local main = create("CanvasGroup", {
        AnchorPoint = Vector2.new(0.5, 0), Position = UDim2.new(0.5, 0, 0.5, -height / 2),
        Size = UDim2.fromOffset(width, height), GroupTransparency = 1, Active = true, Parent = gui,
    }, { corner(RADIUS.Window) })
    local scale = create("UIScale", { Scale = 0.94, Parent = main })
    style(main, function(t)
        return { BackgroundColor3 = t.bg, BackgroundTransparency = alpha(t.bgA, 0.75) }
    end)
    stroke(main)

    -- Layer 1: specular sheen
    local sheen = create("Frame", {
        Size = UDim2.fromScale(1, 1), BackgroundColor3 = Color3.new(1, 1, 1), ZIndex = 1, Parent = main,
    }, {
        corner(RADIUS.Window),
        create("UIGradient", {
            Rotation = 35,
            Transparency = NumberSequence.new({
                NumberSequenceKeypoint.new(0, 0),
                NumberSequenceKeypoint.new(0.28, 0.7),
                NumberSequenceKeypoint.new(0.52, 1),
                NumberSequenceKeypoint.new(0.8, 0.85),
                NumberSequenceKeypoint.new(1, 0.4),
            }),
        }),
    })
    style(sheen, function(t)
        return { BackgroundTransparency = alpha(t.sheenA, 0.5) }
    end)

    -- Layer 2: cursor light (stacked faint circles approximate a radial falloff)
    local glowLayer = create("Frame", {
        Size = UDim2.fromScale(1, 1), BackgroundTransparency = 1, ClipsDescendants = true,
        Active = false, ZIndex = 2, Parent = main,
    })
    local glow = create("Frame", {
        AnchorPoint = Vector2.new(0.5, 0.5), Size = UDim2.fromOffset(0, 0),
        BackgroundTransparency = 1, Active = false, Parent = glowLayer,
    })
    local RINGS = 14
    for i = 1, RINGS do
        local ring = create("Frame", {
            AnchorPoint = Vector2.new(0.5, 0.5), Active = false,
            Size = UDim2.fromOffset(i * 24, i * 24), Parent = glow,
        }, { create("UICorner", { CornerRadius = UDim.new(1, 0) }) })
        style(ring, function(t)
            return { BackgroundColor3 = t.accent:Lerp(Color3.new(1, 1, 1), 0.25), BackgroundTransparency = alpha(t.glowA, 0.2) }
        end)
    end

    -- Layer 4: frosted inner edge highlight
    local edge = create("Frame", {
        Position = UDim2.fromOffset(1, 1), Size = UDim2.new(1, -2, 1, -2),
        BackgroundTransparency = 1, Active = false, ZIndex = 4, Parent = main,
    }, { corner(RADIUS.Window - 1) })
    local edgeStroke = create("UIStroke", { Thickness = 1, Color = Color3.new(1, 1, 1), Parent = edge }, {
        create("UIGradient", {
            Rotation = 90,
            Transparency = NumberSequence.new({
                NumberSequenceKeypoint.new(0, 0),
                NumberSequenceKeypoint.new(0.35, 0.9),
                NumberSequenceKeypoint.new(1, 0.7),
            }),
        }),
    })
    style(edgeStroke, function(t)
        return { Transparency = alpha(t.edgeA, 0.4) }
    end)

    -- Layer 3: content
    local content = create("Frame", {
        Size = UDim2.fromScale(1, 1), BackgroundTransparency = 1, ZIndex = 3, Parent = main,
    })
    local topbar = create("Frame", {
        Size = UDim2.new(1, 0, 0, TOPBAR), BackgroundTransparency = 1, Active = true, Parent = content,
    })
    label(topbar, title, { Font = BOLD, TextSize = 16, Position = UDim2.fromOffset(16, 9), Size = UDim2.new(1, -110, 0, 18) })
    label(topbar, options.Subtitle or "", { Font = FONT, TextSize = 12, Position = UDim2.fromOffset(16, 28), Size = UDim2.new(1, -110, 0, 15) }, "sub")

    local function windowButton(text, offset)
        local b = create("TextButton", {
            AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, offset, 0.5, 0), Size = UDim2.fromOffset(28, 28),
            Text = text, Font = BOLD, TextSize = 15, AutoButtonColor = false, Parent = topbar,
        }, { corner(RADIUS.Control) })
        local hover = false
        style(b, function(t)
            return { TextColor3 = t.text, BackgroundColor3 = t.control, BackgroundTransparency = hover and alpha(t.controlA, 0.4) or 1 }
        end)
        connect(b.MouseEnter, function() hover = true; render(b, 0.2) end)
        connect(b.MouseLeave, function() hover = false; render(b, 0.3) end)
        return b
    end
    local closeButton = windowButton("×", -12)
    local minButton = windowButton("–", -44)

    local body = create("Frame", {
        Position = UDim2.fromOffset(0, TOPBAR), Size = UDim2.fromOffset(width, height - TOPBAR),
        BackgroundTransparency = 1, Parent = content,
    })
    local sidebar = create("ScrollingFrame", {
        Position = UDim2.fromOffset(10, 0), Size = UDim2.new(0, SIDEBAR - 10, 1, -10),
        ScrollBarThickness = 0, CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y,
        ScrollingDirection = Enum.ScrollingDirection.Y, Parent = body,
    }, {
        corner(RADIUS.Card),
        create("UIListLayout", { Padding = UDim.new(0, 4), SortOrder = Enum.SortOrder.LayoutOrder }),
        create("UIPadding", {
            PaddingTop = UDim.new(0, 6), PaddingBottom = UDim.new(0, 6),
            PaddingLeft = UDim.new(0, 6), PaddingRight = UDim.new(0, 6),
        }),
    })
    style(sidebar, function(t)
        return { BackgroundColor3 = t.side, BackgroundTransparency = alpha(t.sideA, 0.8) }
    end)
    local pages = create("Frame", {
        Position = UDim2.fromOffset(SIDEBAR + 8, 0), Size = UDim2.new(1, -SIDEBAR - 16, 1, -8),
        BackgroundTransparency = 1, ClipsDescendants = true, Parent = body,
    })

    ------------------------------------------------------------------------- window behaviour

    local Window = {}
    local visible, minimized, token = false, false, 0
    local tabs, activeTab = {}, nil

    self._updateBlur = function()
        local wanted = self.BlurEnabled and self.ThemeName == "Frosted Glass" and visible and not minimized
        if wanted and not self._blur then
            self._blur = create("BlurEffect", { Name = "LumenUIBlur", Size = 0, Parent = Lighting })
        end
        if self._blur then
            tween(self._blur, { Size = wanted and 14 or 0 }, 0.35)
        end
    end

    function Window:SetVisible(state)
        if state == visible then return end
        visible = state
        token += 1
        local current = token
        if state then
            main.Visible = true
            tween(main, { GroupTransparency = 0 }, 0.35)
            tween(scale, { Scale = 1 }, 0.45, Enum.EasingStyle.Exponential)
        else
            tween(main, { GroupTransparency = 1 }, 0.22)
            tween(scale, { Scale = 0.94 }, 0.25, Enum.EasingStyle.Quart)
            task.delay(0.25, function()
                if token == current then main.Visible = false end
            end)
        end
        Library._updateBlur()
    end

    function Window:Toggle()
        self:SetVisible(not visible)
    end

    function Window:SetMinimized(state)
        minimized = state
        minButton.Text = state and "+" or "–"
        if not state then body.Visible = true end
        tween(main, { Size = UDim2.fromOffset(width, state and TOPBAR or height) }, 0.4)
        task.delay(0.4, function()
            if minimized and body.Parent then body.Visible = false end
        end)
        Library._updateBlur()
    end

    connect(minButton.Activated, function() Window:SetMinimized(not minimized) end)
    connect(closeButton.Activated, function() Window:SetVisible(false) end) -- reopen with ToggleKey

    local toggleKey = options.ToggleKey or Enum.KeyCode.RightControl
    function Window:SetToggleKey(keyCode)
        toggleKey = keyCode
    end

    connect(UserInputService.InputBegan, function(input, processed)
        if not processed and not UserInputService:GetFocusedTextBox() and input.KeyCode == toggleKey then
            Window:Toggle()
        end
    end)

    -- Dragging
    local dragInput, dragStart, startPos
    connect(topbar.InputBegan, function(input)
        if isPress(input) then
            dragInput, dragStart, startPos = input, input.Position, main.Position
        end
    end)
    connect(UserInputService.InputChanged, function(input)
        if not dragInput then return end
        local isMouse = dragInput.UserInputType == Enum.UserInputType.MouseButton1 and input.UserInputType == Enum.UserInputType.MouseMovement
        if isMouse or input == dragInput then
            local delta = input.Position - dragStart
            tween(main, {
                Position = UDim2.new(startPos.X.Scale, startPos.X.Offset + delta.X, startPos.Y.Scale, startPos.Y.Offset + delta.Y),
            }, 0.12, Enum.EasingStyle.Quart)
        end
    end)
    connect(UserInputService.InputEnded, function(input)
        if isPress(input) then dragInput = nil end
    end)

    -- Cursor light tracking (frame-rate independent lerp)
    local glowPos = Vector2.new(width / 2, height / 2)
    connect(RunService.RenderStepped, function(dt)
        if not main.Visible then return end
        local target = (UserInputService:GetMouseLocation() - main.AbsolutePosition) / math.max(scale.Scale, 0.01)
        glowPos = glowPos:Lerp(target, 1 - math.exp(-12 * dt))
        glow.Position = UDim2.fromOffset(glowPos.X, glowPos.Y)
    end)

    ------------------------------------------------------------------------- tabs

    function Window:AddTab(info)
        info = info or {}
        local Tab = {}
        local order = 0

        local button = create("TextButton", {
            Size = UDim2.new(1, 0, 0, 34), Text = "", AutoButtonColor = false,
            LayoutOrder = #tabs + 1, Parent = sidebar,
        }, { corner(RADIUS.Control) })
        local hover = false
        style(button, function(t)
            local a = 1
            if activeTab == Tab then
                a = alpha(t.controlA, 0.4)
            elseif hover then
                a = (alpha(t.controlA, 0.4) + 1) / 2
            end
            return { BackgroundColor3 = t.control, BackgroundTransparency = a }
        end)
        local marker = create("Frame", {
            AnchorPoint = Vector2.new(0, 0.5), Position = UDim2.new(0, 4, 0.5, 0), Parent = button,
        }, { corner(RADIUS.Pill) })
        style(marker, function(t)
            local on = activeTab == Tab
            return { BackgroundColor3 = t.accent, BackgroundTransparency = on and 0 or 1, Size = UDim2.fromOffset(3, on and 16 or 0) }
        end)
        local text = (info.Icon and (info.Icon .. "  ") or "") .. (info.Name or "Tab")
        label(button, text, { Position = UDim2.fromOffset(14, 0), Size = UDim2.new(1, -18, 1, 0) })

        local page = create("ScrollingFrame", {
            Size = UDim2.fromScale(1, 1), BackgroundTransparency = 1, Visible = false,
            CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y,
            ScrollingDirection = Enum.ScrollingDirection.Y, ScrollBarThickness = 3, Parent = pages,
        }, {
            create("UIListLayout", { Padding = UDim.new(0, 8), SortOrder = Enum.SortOrder.LayoutOrder }),
            create("UIPadding", {
                PaddingTop = UDim.new(0, 2), PaddingBottom = UDim.new(0, 6),
                PaddingLeft = UDim.new(0, 2), PaddingRight = UDim.new(0, 9),
            }),
        })
        style(page, function(t)
            return { ScrollBarImageColor3 = t.sub }
        end)

        local function newCard(h)
            order += 1
            local c = card(page, h)
            c.LayoutOrder = order
            return c
        end

        function Tab:Select()
            if activeTab == Tab then return end
            activeTab = Tab
            for _, other in ipairs(tabs) do
                other.page.Visible = other.tab == Tab
                render(other.button, 0.25)
                render(other.marker, 0.3)
            end
            page.Position = UDim2.fromOffset(0, 16)
            tween(page, { Position = UDim2.new() }, 0.35)
        end

        function Tab:AddButton(o)
            local c = newCard(42)
            label(c, o.Name or "Button", { Position = UDim2.fromOffset(12, 0), Size = UDim2.new(1, -44, 1, 0) })
            label(c, "›", { AnchorPoint = Vector2.new(1, 0), Position = UDim2.new(1, -12, 0, -1), Size = UDim2.new(0, 14, 1, 0), TextSize = 20 }, "sub")
            local press = create("UIScale", { Parent = c })
            local hit = overlayButton(c)
            connect(hit.MouseButton1Down, function() tween(press, { Scale = 0.975 }, 0.12) end)
            connect(hit.MouseButton1Up, function() tween(press, { Scale = 1 }, 0.2) end)
            connect(hit.MouseLeave, function() tween(press, { Scale = 1 }, 0.2) end)
            connect(hit.Activated, function() fire(o.Callback) end)
            return { Fire = function() fire(o.Callback) end }
        end

        function Tab:AddToggle(o)
            local c = newCard(42)
            local value = o.Default == true
            label(c, o.Name or "Toggle", { Position = UDim2.fromOffset(12, 0), Size = UDim2.new(1, -70, 1, 0) })
            local pill = create("Frame", {
                AnchorPoint = Vector2.new(1, 0.5), Position = UDim2.new(1, -12, 0.5, 0), Size = UDim2.fromOffset(38, 20), Parent = c,
            }, { corner(RADIUS.Pill) })
            style(pill, function(t)
                return { BackgroundColor3 = value and t.accent or t.control, BackgroundTransparency = value and 0 or alpha(t.controlA, 0.4) }
            end)
            stroke(pill, 0.8)
            local knob = create("Frame", {
                AnchorPoint = Vector2.new(0, 0.5), Size = UDim2.fromOffset(14, 14), BackgroundColor3 = Color3.new(1, 1, 1), Parent = pill,
            }, { corner(RADIUS.Pill) })
            style(knob, function()
                return { Position = UDim2.new(0, value and 21 or 3, 0.5, 0) }
            end)

            local control = {}
            function control:Set(v, silent)
                value = v == true
                render(pill, 0.25)
                render(knob, 0.3)
                if not silent then fire(o.Callback, value) end
            end
            function control:Get()
                return value
            end
            connect(overlayButton(c).Activated, function() control:Set(not value) end)
            return control
        end

        function Tab:AddSlider(o)
            local min, max = o.Min or 0, o.Max or 100
            local decimals = o.Decimals or 0
            local factor = 10 ^ decimals
            local value
            local c = newCard(56)
            label(c, o.Name or "Slider", { Position = UDim2.fromOffset(12, 7), Size = UDim2.new(1, -90, 0, 20) })
            local readout = label(c, "", {
                AnchorPoint = Vector2.new(1, 0), Position = UDim2.new(1, -12, 0, 7), Size = UDim2.fromOffset(70, 20),
                TextXAlignment = Enum.TextXAlignment.Right,
            }, "sub")
            local track = create("Frame", { Position = UDim2.new(0, 12, 0, 37), Size = UDim2.new(1, -24, 0, 6), Parent = c }, { corner(RADIUS.Pill) })
            style(track, function(t)
                return { BackgroundColor3 = t.control, BackgroundTransparency = alpha(t.controlA, 0.4) }
            end)
            local fill = create("Frame", { Size = UDim2.fromScale(0, 1), Parent = track }, { corner(RADIUS.Pill) })
            style(fill, function(t)
                return { BackgroundColor3 = t.accent }
            end)
            create("Frame", {
                AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.fromScale(1, 0.5), Size = UDim2.fromOffset(13, 13),
                BackgroundColor3 = Color3.new(1, 1, 1), Parent = fill,
            }, { corner(RADIUS.Pill) })

            local control = {}
            function control:Set(v, silent)
                v = math.clamp(math.floor((tonumber(v) or min) * factor + 0.5) / factor, min, max)
                local changed = v ~= value
                value = v
                readout.Text = string.format("%." .. decimals .. "f", v)
                local ratio = max > min and (v - min) / (max - min) or 0
                tween(fill, { Size = UDim2.fromScale(ratio, 1) }, 0.15, Enum.EasingStyle.Quart)
                if changed and not silent then fire(o.Callback, v) end
            end
            function control:Get()
                return value
            end
            control:Set(o.Default or min, true)

            local active
            local function update(x)
                local ratio = math.clamp((x - track.AbsolutePosition.X) / math.max(track.AbsoluteSize.X, 1), 0, 1)
                control:Set(min + (max - min) * ratio)
            end
            local hit = overlayButton(c)
            hit.Position, hit.Size = UDim2.fromOffset(0, 26), UDim2.new(1, 0, 1, -26)
            connect(hit.InputBegan, function(input)
                if isPress(input) then
                    active = input
                    page.ScrollingEnabled = false
                    update(input.Position.X)
                end
            end)
            connect(UserInputService.InputChanged, function(input)
                if active and (input == active or input.UserInputType == Enum.UserInputType.MouseMovement) then
                    update(input.Position.X)
                end
            end)
            connect(UserInputService.InputEnded, function(input)
                if active and isPress(input) then
                    active = nil
                    page.ScrollingEnabled = true
                end
            end)
            return control
        end

        function Tab:AddDropdown(o)
            local HEADER, ROW = 42, 30
            local list = o.Options or {}
            local selected, open = {}, false
            local rows = {}

            local c = newCard(HEADER)
            c.ClipsDescendants = true
            label(c, o.Name or "Dropdown", { Position = UDim2.fromOffset(12, 0), Size = UDim2.new(0.45, -12, 0, HEADER) })
            local summary = label(c, "", {
                Position = UDim2.new(0.45, 0, 0, 0), Size = UDim2.new(0.55, -34, 0, HEADER),
                TextXAlignment = Enum.TextXAlignment.Right,
            }, "sub")
            local arrow = label(c, "⌄", {
                AnchorPoint = Vector2.new(0.5, 0.5), Position = UDim2.new(1, -18, 0, HEADER / 2 - 2), Size = UDim2.fromOffset(16, 16),
                TextXAlignment = Enum.TextXAlignment.Center, TextSize = 15,
            }, "sub")
            local listHeight = math.min(#list, 5) * (ROW + 3)
            local scroller = create("ScrollingFrame", {
                Position = UDim2.fromOffset(8, HEADER), Size = UDim2.new(1, -16, 0, listHeight),
                BackgroundTransparency = 1, CanvasSize = UDim2.new(), AutomaticCanvasSize = Enum.AutomaticSize.Y,
                ScrollingDirection = Enum.ScrollingDirection.Y, ScrollBarThickness = 2, Visible = false, Parent = c,
            }, {
                create("UIListLayout", { Padding = UDim.new(0, 3), SortOrder = Enum.SortOrder.LayoutOrder }),
                create("UIPadding", { PaddingRight = UDim.new(0, 4) }),
            })

            local control = {}

            function control:Get()
                local result = {}
                for _, option in ipairs(list) do
                    if selected[option] then table.insert(result, option) end
                end
                if o.Multi then return result end
                return result[1]
            end

            local function refresh()
                local current = control:Get()
                if o.Multi then
                    summary.Text = #current > 0 and table.concat(current, ", ") or "None"
                else
                    summary.Text = current and tostring(current) or "Select"
                end
                for _, row in ipairs(rows) do
                    render(row, 0.2)
                end
            end

            local function setOpen(state)
                open = state
                if state then scroller.Visible = true end
                tween(c, { Size = UDim2.new(1, 0, 0, state and HEADER + listHeight + 8 or HEADER) }, 0.35)
                tween(arrow, { Rotation = state and 180 or 0 }, 0.35)
                if not state then
                    task.delay(0.35, function()
                        if not open and scroller.Parent then scroller.Visible = false end
                    end)
                end
            end

            function control:Set(v, silent)
                table.clear(selected)
                if type(v) == "table" then
                    for _, item in ipairs(v) do
                        selected[item] = true
                        if not o.Multi then break end
                    end
                elseif v ~= nil then
                    selected[v] = true
                end
                refresh()
                if not silent then fire(o.Callback, control:Get()) end
            end

            for i, option in ipairs(list) do
                local row = create("TextButton", {
                    Size = UDim2.new(1, 0, 0, ROW), Text = tostring(option), Font = MEDIUM, TextSize = 12,
                    AutoButtonColor = false, LayoutOrder = i, Parent = scroller,
                }, { corner(RADIUS.Control) })
                local hover = false
                style(row, function(t)
                    local on = selected[option]
                    return {
                        BackgroundColor3 = on and t.accent or t.control,
                        BackgroundTransparency = on and 0 or math.clamp(alpha(t.controlA, 0.4) + (hover and 0 or 0.08), 0, 1),
                        TextColor3 = on and Color3.new(1, 1, 1) or t.text,
                    }
                end)
                table.insert(rows, row)
                connect(row.MouseEnter, function() hover = true; render(row, 0.15) end)
                connect(row.MouseLeave, function() hover = false; render(row, 0.25) end)
                connect(row.Activated, function()
                    if o.Multi then
                        selected[option] = not selected[option] or nil
                        refresh()
                        fire(o.Callback, control:Get())
                    else
                        control:Set(option)
                        setOpen(false)
                    end
                end)
            end

            connect(overlayButton(c, HEADER).Activated, function() setOpen(not open) end)
            control:Set(o.Default, true)
            return control
        end

        table.insert(tabs, { tab = Tab, page = page, button = button, marker = marker })
        connect(button.MouseEnter, function() hover = true; render(button, 0.2) end)
        connect(button.MouseLeave, function() hover = false; render(button, 0.3) end)
        connect(button.Activated, function() Tab:Select() end)
        if not activeTab then Tab:Select() end
        return Tab
    end

    Window:SetVisible(true)
    return Window
end

----------------------------------------------------------------------------- usage example

if RUN_DEMO then
    local Window = Library:CreateWindow({
        Title = "Lumen",
        Subtitle = "RightControl hides or shows this window",
        Theme = "Liquid Glass",
        GlassTransparency = 0.25,
        Size = UDim2.fromOffset(600, 410),
        ToggleKey = Enum.KeyCode.RightControl,
    })

    local Main = Window:AddTab({ Name = "Main", Icon = "◆" })
    Main:AddButton({ Name = "Print hello", Callback = function() print("Hello") end })
    Main:AddToggle({ Name = "Example toggle", Default = false, Callback = function(v) print("Toggle:", v) end })
    Main:AddSlider({ Name = "Volume", Min = 0, Max = 1, Default = 0.5, Decimals = 2, Callback = function(v) print("Volume:", v) end })
    Main:AddDropdown({ Name = "Mode", Options = { "Calm", "Normal", "Intense" }, Default = "Normal", Callback = function(v) print("Mode:", v) end })
    Main:AddDropdown({
        Name = "Effects", Options = { "Petals", "Sparkles", "Trails" }, Default = { "Petals" }, Multi = true,
        Callback = function(v) print("Effects:", table.concat(v, ", ")) end,
    })

    local Look = Window:AddTab({ Name = "Appearance", Icon = "◐" })
    Look:AddDropdown({
        Name = "Theme", Options = Library.Themes, Default = "Liquid Glass",
        Callback = function(name) Library:SetTheme(name) end,
    })
    Look:AddSlider({
        Name = "Glass transparency", Min = 0, Max = 1, Default = 0.25, Decimals = 2,
        Callback = function(v) Library:SetGlassTransparency(v) end,
    })
    Look:AddToggle({ Name = "Background blur (Frosted Glass)", Default = false, Callback = function(v) Library:SetBlur(v) end })
    Look:AddButton({ Name = "Unload UI", Callback = function() Library:Destroy() end })
end

return Library
