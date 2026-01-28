-- example14.lua
-- Clickable Selects (interactive) and Icons (visual only).

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetTitle("Hello")

    ib:SetMsg(string.format(
[[
|%s welcomes you|.

'Hi, what's up %s?

You said ~'%s'~ to me.

You wanna see my ^shop^?]],
        npc.name,
        player.name,
        message
    ))

    ib:AddLink("Yes", "shop")

    -- AddIcon is for non-interactive visual display.
    -- NOTE: Despite accepting a 'command' parameter, AddIcon is NOT clickable.
    -- The command parameter is dead code and should be set to nil.
    -- Mode "G" (colored)
    ib:AddIcon(npc.name .. "'s Shop", nil, npc:GetFace(), "We only sell the best things here.", 0, "G")
    -- Mode "g" (grayscale)
    ib:AddIcon("Preview", nil, "sk_005.101", "This is just a preview icon.", 1, "g")
    -- note: also AddLink is used before AddIcon, the client shows the icon before the link.
end

local function topicShop()
    ib:SetTitle("Shop")
    ib:SetMsg("This is my stock.")

    -- *** CRITICAL CLIENT CRASH BUG *** (January 2026)
    -- If you use BOTH Icons and Selects in the same topic:
    -- You MUST call at least one AddIcon() BEFORE the first AddSelect().
    -- Defining a Select first while Icons follow will crash the client.
    ib:AddIcon("Store Header", nil, "sk_005.101", "Stock available below:", 0, "G")
    -- Icons are ALWAYS showed before the selects.

    -- Simple loop to demonstrate multi AddSelect and to build dynamic commands.
    for i = 1, 10, 1 do
        -- AddSelect Signature: title, command, face, body, quantity, mode
        -- The mode (nil or "S") determines clickability and color.
        ib:AddSelect(	"Item " .. i ,	"item " .. i , "sk_005.101",  "We have this item " .. i .. " times in stock.", i, "S")
    end

    -- Grayscale/Disabled Select (Mode "s"): Renders in gray and becomes NON-CLICKABLE.
    ib:AddSelect("Locked Item", nil, "sk_005.101", "You cannot buy this yet.", 0, "s")
end

local function topicItem(item)
    ib:SetTitle("Item")
    ib:SetMsg("You choosed item : " .. item)
    ib:SetLHSButton("Back", "shop")
end

local topicList = {
    {"shop", topicShop},
    {"item (%d+)", topicItem}
}

local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- *** TECHNICAL NOTES: ICONS VS. SELECTS ***

-- | Element | Function | Interactivity | Mode Effect |
-- | :--- | :--- | :--- | :--- |
-- | **AddIcon** | Visual Display | Never Clickable | modes : "G" / "g"|
-- | **AddSelect** | Selection Menu | Clickable | modes : "S" / "s" |

-- --- PARAMETER BREAKDOWN ---
-- 1. title:    Large text (top right of icon).
-- 2. command:  The /talk command sent when clicked (Select only).
-- 3. face:     Graphic(Face) string (e.g., "sk_005.101").
-- 4. body:     Small description text (bottom right of icon).
-- 5. quantity: Number overlay (Green = positive, Red = negative, 0 = not shown).
-- 6. mode:     Special display flag (Greyscale/Disable logic).

-- PRO TIP: Always use 'AddSelect' when you expect the player to interact with
-- the entry. Use 'AddIcon' for purely decorative elements or item previews
-- that shouldn't trigger a new dialog topic.

-- *** THE MODE PARAMETER (Visual & Logic States) ***
-- The mode determines if an element is interactable and how it's colored.

-- | Mode  | Appearance | Interactivity | Logic Note |
-- | :---  | :---       | :---          | :---       |
-- | nil   | Colored    | Active        | The standard for interactive elements. |
-- -> the InterfaceBuilder wraps this in relation to global mode and build type(normal/quest).
-- | "s"/"g" | Grayscale  | DISABLED |
-- | "S"/"G" | Colored    | ENABLED |

-- *** GLOBAL ICON CONTROL (ActiveIcons) ***
-- You can globally override the state of ALL Icons and Selects in your interface.
-- This is useful for "locking" a whole page.

-- ib:ActiveIcons(false) -> Forces ALL elements to grayscale/inactive ('g'/'s').
-- ib:ActiveIcons(true)  -> Forces ALL elements to color/active ('G'/'S').
-- ib:ActiveIcons(nil)   -> Default. Uses the individual 'mode' set in AddIcon/AddSelect.

-- BEST PRACTICE:
-- Use ActiveIcons(nil) and control individual elements via the 'mode' parameter.
-- in AddSelect (e.g., "s" for a locked item, nil for an available one).

-- NOTE: When building quest descriptions using the InterfaceBuilder Quest Build Mode icons and selects are ALWAYS grey and non clickable.
