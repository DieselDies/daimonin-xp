-- waypoints_apply.lua
-- using "/talk @count:message" protocol
-- todo this is currently visible for players
-- would be better to keep scripts clean and do all the protocol handling outside script layer

-- this is self learning logic. a mapper only need to add an object with an apply event targeting this script
-- at the moment the first player applies a new waypoint, it's stored in global waypoint list
-- if a map maker moves his waypoint to a different position, logic updates this also when waypoint is targeted by a player
-- if a map maker wants to remove a waypoint, someone need to delete this waypoint from global list
-- can be done in text file directly or by using the sa delete waypoint option from this script

-- todo at some point we need a logic, when it comes to too much waypoints, gui communication interface is limited in max lines
-- could be also interesting to add waypoint grouping, so a waypoint can only be targeted from waypoints of same group

local pl = event.activator
local gmaster_mode = pl:GetGmasterMode()

local me = event.me -- is not the event object, its the apply object with the lua event in

-- this is great, someone forgot, that it could be perhaps interesting to know what event number we are
-- subtype is event number on real event object, but not on this lua sided event object
-- this is limited in data, also when coming to lua the CFP.Value[0] = &eventnr; is no more targetable here
-- eventnr is non existent on lua side
-- we could hardcode eventnr here, we know this script is targeted by an apply event
-- eventnr = 1 -- PLUGIN_EVENT_OBJECT_APPLY 1 (plugin.h)
-- we could send this to interface builder and interface builder could do the nessessary protocol changes
-- but I don't want touch interface builder, better would be to have a clean protocol between client/server
-- I keep all nessessary logics to build the apply talk syntax in script here
-- scripters must use prep_for_apply_talk() function to build the syntax for links, side links, selects and buttons

-- To have it nice and clean a waypoint should be defined with name "Waypoint" and title is the waypoint name used by teleport
-- This way an examine of this object shows "Waypoint X", but we don't need to store "Waypoint " for each waypoint for each player
local waypoint_name = me.title -- so here is our teleport name in

local count = me.count -- is the count of the applied object, in this case the waypoint
-- print (me.count)

-- atm scripters need this, if they want use interface builder link logics for their apply events
-- todo this is really better done in client with a clean protocol there.
local function prep_for_apply_talk(data)
   return "@" .. count .. ":".. data
end

-- Mark this as our single action for this tick
-- So server didn't additionally process on our waypoint like "I don't now how to apply an obelisk."
event.returnvalue = 1

if waypoint_name == nil or waypoint_name == "" then
  game:Log(game.LOG_INFO, "waypoint_apply.lua: Error: Waypoint has no name!")
  return
end

local waypoint_map = me.map
if waypoint_map == nil then -- should not happen
  game:Log(game.LOG_INFO, "waypoint_apply.lua: Error: Waypoint has no pointer to map!")
  return
end

-- path is real path -- orig_path is file path
-- we need to check if a waypoint is on a instanced map_path /dynamic generated map
-- if yes we can't store this waypoint
-- TODO perhaps we can allow a one direction only waypoint on such maps

if waypoint_map.path == nil then -- should not happen
  game:Log(game.LOG_INFO, "waypoint_apply.lua: Error: Waypoint map has no pointer to a path!")
  return
end

if waypoint_map.path ~= waypoint_map.orig_path then
  game:Log(game.LOG_INFO, "waypoint_apply.lua: Error: Waypoint could be in a player instanced map!")
  return
end

local waypoint_x = me.x
local waypoint_y = me.y
-- we don't check for valid x,y here

local ds = DataStore("waypoints_global")
local waypoints = ds:Get("waypoints_global")

-- we have no waypoints?, we declare an empty waypoint array
if not waypoints then
  waypoints = {}
end

-- we need to check, if current waypoint is stored in waypoints_global
local found = false
for what, data in waypoints do
  if data.waypoint == waypoint_name then
    -- we also check if waypoint is still at the same map at same x and y position
    if data.x ~= waypoint_x or data.y ~= waypoint_y or data.map_path ~= waypoint_map.path then
      -- update the array
      data.x = waypoint_x
      data.y = waypoint_y
      data.map_path = waypoint_map.path
      -- update the DataStore
      ds:Set("waypoints_global", waypoints)
      end
    found = true
    break -- found waypoint in global list
  end
end
-- if waypoint not found we insert it
if found == false then
  -- waypoint is not in list, we need to write new waypoint to DataStore
  local waypoint_to_insert = {waypoint = waypoint_name, x = waypoint_x, y = waypoint_y, map_path = waypoint_map.path}
  table.insert(waypoints, waypoint_to_insert)
  ds:Set("waypoints_global", waypoints)
end

-- now check the player waypoint list, player waypoint list needs only to store the waypoint name
local ds_player = DataStore("waypoints_player", pl)
local waypoints_player = ds_player:Get("waypoints_player")

if not waypoints_player then
  waypoints_player = {}
end

-- check if current waypoint is stored in waypoints_player
local found = false
for what, data in waypoints_player do
  if data.waypoint == waypoint_name then
    found = true
    break -- found waypoint in player list
  end
end

-- if waypoint not found we insert it
if found == false then
  pl:Write("Found new waypoint " .. waypoint_name)
  pl:Sound(0, 0, game.SOUND_LEARN_SPELL)
  -- waypoint is not in list, we need to write new waypoint to DataStore
  local waypoint_to_insert = {waypoint = waypoint_name}
  table.insert(waypoints_player, waypoint_to_insert)
  ds_player:Set("waypoints_player", waypoints_player)
end

require("interface_builder")
local ib = InterfaceBuilder()

-- nil check for target we do outside before the call here
-- waypoint_target comes from message via talk command from interface builder
-- and someone has decided to lower case the whole string before it goes out.
-- so we need to compare such input with string.lower()
local function teleport_to_waypoint(waypoint_target)
  if waypoint_target ~= "" then
    -- search first if player has the waypoint
    for player_index, player_data in waypoints_player do
      if string.lower(player_data.waypoint) == waypoint_target then
        -- when player knows the waypoint, check if server knows it too
        for what, data in waypoints do
          if string.lower(data.waypoint) == waypoint_target then
            pl:Write("A strong force teleports you away.", 0)
            pl:Sound(pl.x, pl.y, game.SOUND_TELEPORT)
            -- OVERLAY_FIXED on waypoints we want to force the teleport on exactly this waypoint position, this looks best.
            -- OVERLAY_RANDOM when fixed make trouble we can also try to teleport to the next free positions, but this looks more ugly to teleport near a free waypoint and not on it
            pl:SetPosition(game:ReadyMap(data.map_path), data.x, data.y, game.OVERLAY_FIXED) -- OVERLAY_RANDOM -- OVERLAY_FIXED
            return
          end -- if string ..
        end -- for what ..
        -- when we are here, player has waypoint, which is not (no more) definied in global waypoints
        -- remove this waypoint from player data
        table.remove(waypoints_player, player_index)
        pl:Write("This waypoint is no more activ!")
        pl:Sound(pl.x, pl.y, game.SOUND_FUMBLE_SPELL)
        return
      end -- if string..
    end -- for what ..
    pl:Write("You didn't know a waypoint " .. waypoint_target)
    return
  end
  pl:Write("You wisper the teleport command without a target and nothing happens.")
end

-- plugin sends not a nil for an empty message, instead we get a "", but to be save I check also for nil here
local message = event.message
if message ~= nil and string.sub(event.message, 1, 9) == "waypoint " then
	teleport_to_waypoint(string.sub(message, 10))
  ib:ShowSENTInce(0) -- close old SENTInce dialog if necessary
	return
end

ib:SetLHSButton("exit", "")
ib:SetRHSButton("exit", "")

local function topic_default()
  ib:SetTitle("Waypoint")
  ib:SetMsg("\nThis is waypoint ".. waypoint_name ..".\n")

  if gmaster_mode == game.GMASTER_MODE_SA then
    ib:AddLink("show global waypoints", prep_for_apply_talk("global waypoint"))
  end
  -- todo we need to watch this, if we get to much waypoints, we need to group them
  for what, data in waypoints_player do
    ib:AddLink(data.waypoint, prep_for_apply_talk("waypoint " .. data.waypoint));
  end
end

local function topic_global_waypoint()
  ib:SetTitle("Global Waypoints")
  ib:SetLHSButton("back", prep_for_apply_talk(""))

  for what, data in waypoints do
    ib:AddLink("delete waypoint " .. data.waypoint, prep_for_apply_talk("delete " .. data.waypoint))
  end
end

local function topic_remove_global_waypoint(waypoint_delete)
  ib:SetTitle("Delete Global Waypoint")
  ib:SetLHSButton("back", prep_for_apply_talk(""))

  for what, data in waypoints do
    if string.lower(data.waypoint) == waypoint_delete then
      ib:AddMsg("\nDelete global waypoint " .. data.waypoint .. "?\n")
      ib:AddMsg("Are you sure?")
      ib:AddLink("commit delete waypoint " .. data.waypoint, prep_for_apply_talk("commit delete " .. data.waypoint))
      return
    end
  end
  ib:AddMsg("\nThere is no global waypoint with this name : " .. waypoint_delete)
end

local function topic_commit_remove_global_waypoint(waypoint_delete)
  ib:SetTitle("Commit Delete Global Waypoint")
  ib:SetLHSButton("back", prep_for_apply_talk(""))

  for index, data in waypoints do
    if string.lower(data.waypoint) == waypoint_delete then
      table.remove(waypoints, index)
      ib:AddMsg("\nWaypoint " .. data.waypoint .. " has been removed!")
      return
    end
  end
  ib:AddMsg("\nThere is no global waypoint with this name : " .. waypoint_delete)
end

require("topic_list")

local tl = TopicList()
tl:SetDefault(topic_default)

if gmaster_mode == game.GMASTER_MODE_SA then
  tl:AddTopics("global waypoint", topic_global_waypoint)
  tl:AddTopics("delete (.*)", topic_remove_global_waypoint)
  tl:AddTopics("commit delete (.*)", topic_commit_remove_global_waypoint)
end
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))