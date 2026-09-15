-- QuestAPI.lua
-- Comprehensive Quest Management API for NPCs
-- Supports multi-questing, automatic progress tracking, and UI integration.

-- how to use this api
-- local ib = InterfaceBuilder()
-- questList = { }
-- local qa = QuestAPI(ib, questList)

-- then link it directly to the TopicManager, means default handler "hello" is directly connected to topic "quest"
-- local tm = TopicManager(qa)

-- or keep you own default handler and connect the quest topic, so "hello" triggers topicDefault, where "quest" triggers quest topic suportet via questAPI
-- local tm = TopicManager(topicDefault)
-- qa:RegisterTopics(tm)

-- for more examples see /maps/scripts/examples/..

QuestAPI = {}

-- build constructor function, instance the api, derive the parameters to QuestAPI:New
setmetatable(QuestAPI, {
    __call = function(...)
        local t = {}
        setmetatable(t, {__index = QuestAPI})
        table.remove(arg, 1) -- first arg is the table, we discard this
        t:New(unpack(arg)) -- and sent the rest as parameters to QuestAPI:New
        return t
    end
})

-- function stores handle to interface builder and questlist
function QuestAPI:New(ib_handle, questList)
    self.ib = ib_handle
    self.quests = questList
    self.isQuestAPI = true -- TopicManager can check for

    -- bind function topicQuest() to instance via self.handle and give over arguments
    -- this can be called by TopicManager to call topicQuest
    self.handle = function(match_arg) -- match_arg is coming from TopicManager
        self:topicQuest(event.activator, match_arg) -- hand over instance (colon notation), player und match_arg
    end
end

-- function to hook in "quest" topic
function QuestAPI:RegisterTopics(tm)
    if not tm or type(tm.AddTopic) ~= "function" then
        game:Log(game.LOG_DEBUG, "QuestAPI Error: arg#1 is not a valid TopicManager!")
        return
    end
    tm:AddTopic("quest%s*(.-)", self.handle)
end

-- helper function to count a table
-- need a clean index from 1 to x with no missing steps
local function _getTableSize(t)
    if not t or type(t) ~= 'table' then return 0 end

    local count = 0
    while t[count + 1] ~= nil do
        count = count + 1
    end
    return count
end

-- helper function to get a skill group name
local function _get_skillgroup_name(skillgroup)
    local SKILLGROUP_NAME = {
        [game.SKILLGROUP_AGILITY] = "agility",
        [game.SKILLGROUP_PERSONALITY] = "personality",
        [game.SKILLGROUP_MENTAL] = "mental",
        [game.SKILLGROUP_PHYSIQUE] = "physical",
        [game.SKILLGROUP_MAGIC] = "magic",
        [game.SKILLGROUP_WISDOM] = "wisdom",
        [game.SKILLGROUP_MISC] = "misc" -- we don't have a MISC skillgroup, but it's defined in daimonin_game.c
    }
    return SKILLGROUP_NAME[skillgroup]
end

-- Helper to get localized or formatted QSTAT labels
local function _get_status_label(qstat)
    local labels =
    {
        [game.QSTAT_UNKNOWN] = "(New)",
        [game.QSTAT_NO]      = "(Repeatable)",
        [game.QSTAT_ACTIVE]  = "(Active)",
        [game.QSTAT_SOLVED]  = "(Complete)",
        [game.QSTAT_DONE]    = "(Done)",
        [game.QSTAT_DISALLOW] = "(Disallow)" -- this is implemented, but not used
    }
    return labels[qstat] or ""
end

-- Renders quest details, objectives, and dynamic links (Start/Cancel/Finish)
-- we are only called with qc not nil and qc.is_hidden == false
function QuestAPI._showDetails(self, player, qc)
    self.ib:SetTitle(qc.def.name)
    self.ib:SetLHSButton("Back", "quest")

    -- Hook: on_view (allows custom logic or suppression of the view)
    if qc.def.on_view == false then return end
    if type(qc.def.on_view) == "function" then
        if qc.def.on_view(self, player, qc.def) == false then return end
        self.ib:AddMsg("\n")
    end

    -- Header (Face and Title)
    if qc.def.head then
        self.ib:SetHeader(qc.def.head.face, qc.def.head.title)
    end

    -- Build Status and Requirements text
    local status_text = string.format("\n|Quest Status:| %s", _get_status_label(qc.stat))

    if qc.def.level and qc.def.level > 0 then
        status_text = status_text .. "\n|Requirements:| Level " .. qc.def.level
        if qc.def.skillgroup then
            status_text = status_text .. " in " .. _get_skillgroup_name(qc.def.skillgroup)
        end
    end

    -- Live Quest Progress from C-Object
    if qc.obj then
        -- Handle Repeatables
        if qc.obj.last_eat > 0 then
            status_text = status_text .. string.format("\n|Repeats:| %d / %d remaining", qc.obj.food + 1, qc.obj.last_eat + 1)
        end

        -- Detailed Objectives Loop
        if qc.obj.subtype == game.QUEST_KILL then
            local temp = qc.obj.inventory
            while temp do
                if temp.type ~= game.TYPE_QUEST_UPDATE then

                    status_text = status_text .. string.format("\n%s: ~%d~/~%d~", temp.name, temp.weight_limit, temp.last_sp)
                    if temp.weight_limit >= temp.last_sp then
                        status_text = status_text ..  " (complete)"
                    end
                end
                temp = temp.below
            end

        elseif qc.obj.subtype == game.QUEST_KILLITEM then
            local temp = qc.obj.inventory
            while temp do
                if temp.type ~= game.TYPE_QUEST_UPDATE and temp.inventory ~= nil then
                    local killitem = temp.inventory
                    local count = killitem:NrofQuestItem()

                    status_text = status_text .. string.format("\n%s: ~%d~/~%d~", killitem.name, count, killitem.quantity)
                    if count >= killitem.quantity then
                        status_text = status_text ..  " (complete)"
                    end
                end
                temp = temp.below
            end

        elseif qc.obj.subtype == game.QUEST_ITEM then
            local temp = qc.obj.inventory
            while temp do
                if temp.type ~= game.TYPE_QUEST_UPDATE then
                    local count = temp:NrofQuestItem()

                    status_text = status_text .. string.format("\n%s: ~%d~/~%d~", temp.name, count, temp.quantity)
                    if count >= temp.quantity then
                        status_text = status_text ..  " (complete)"
                    end

                end
                temp = temp.below
            end

        elseif qc.obj.subtype == game.QUEST_NORMAL then
            if qc.obj.state > 0 then
                status_text = status_text .. string.format("\nStep %d/%d\n", qc.obj.last_heal, qc.obj.state)
            end
        end

    end

    self.ib:AddMsg(status_text .. "\n")

    -- Description & Coins
    if qc.def.description then
        if type(qc.def.description) == "string" then
            self.ib:SetDesc(qc.def.description)
        else -- if type(qc.def.description) == "table" then -- tothink we skip this check?
            local d = qc.def.description
            self.ib:SetDesc(d.body, d.copper or 0, d.silver or 0, d.gold or 0, d.mithril or 0, d.titel)
        end
    end

    -- Icons and Selects
    if type(qc.def.icons) == "table" then
        for _, icon in ipairs(qc.def.icons) do
            self.ib:AddIcon(icon.title, icon.command, icon.face, icon.body, icon.quantity, "g")
        end
    end

    if type(qc.def.selects) == "table" then
        for _, icon in ipairs(qc.def.selects) do
            self.ib:AddSelect(icon.title, icon.command, icon.face, icon.body, icon.quantity, "s")
        end
    end

    -- normally we should not come here with a game.QSTAT_DONE

    -- dynamic links (Start / Cancel / Finish)
    if qc.stat == game.QSTAT_UNKNOWN or qc.stat == game.QSTAT_NO then
        if qc.def.on_start ~= false and not qc.locked then
            self.ib:AddLink("Start Quest", "quest " .. qc.index .. " start")
        end
    elseif qc.stat == game.QSTAT_SOLVED then
        if qc.def.on_finish ~= false then
            self.ib:AddLink("Finish Quest", "quest " .. qc.index .. " finish")
        end
    end

    if qc.stat == game.QSTAT_ACTIVE or qc.stat == game.QSTAT_SOLVED then
        if qc.def.on_start ~= false then
            self.ib:AddLink("Cancel Quest", "quest " .. qc.index .. " cancel")
        end
    end
end

-- helperfunction to register quest goals (items, targets, kill items)
local function _registerQuestTargets(quest, def)
    local q_type = def.type or game.QUEST_NORMAL

    -- Targets (only for QUEST_KILL und QUEST_KILLITEM)
    if def.targets and _getTableSize(def.targets) > 0 then
        if q_type ~= game.QUEST_KILL and q_type ~= game.QUEST_KILLITEM then
            print("QuestAPI Error: 'targets' defined but quest type is not KILL or KILLITEM in " .. (def.name or "missing def.name"))
        else
            for _, target in ipairs(def.targets) do
                local t_obj = quest:AddQuestTarget(
                    target.chance or 1, -- default 1 (100%)
                    target.nrof or 1,
                    target.arch,
                    target.name,
                    target.race,
                    target.title,
                    target.level
                )

                if t_obj then
                    -- Items (only for KILLITEM)
                    if q_type == game.QUEST_KILLITEM then

                        local item_data = nil

                        -- priotize item_id syntax (central template) before target included item (decentral template)
                        if target.item_id and def.kill_items and def.kill_items[target.item_id] then
                            item_data = def.kill_items[target.item_id]
                            --if target.item then
                            --    print("QuestAPI Warning: Target has item_id AND item table. Using item_id for " .. (quest.name)
                            --end
                        elseif target.item then
                           item_data = target.item
                        else
                            print("QuestAPI Error: item_id " .. target.item_id .. " not found in kill_items for " .. quest.name)
                        end

                        -- NOTE: New items added via AddQuestItem are prepended to the inventory chain.
                        -- Since the kill-trigger and the viewer only process the FIRST inventory object,
                        -- any subsequent call to AddQuestItem effectively invalidates previous items
                        -- while unnecessarily bloating the object's memory.

                        if item_data then
                            t_obj:AddQuestItem(
                                item_data.nrof or 1,
                                item_data.arch,
                                item_data.face,
                                item_data.name,
                                item_data.title
                            )
                        end
                    end
                end
            end
        end
    end

    -- Items (Only for QUEST_ITEM)
    if def.items then
        if _getTableSize(def.items) == 0 then
            game:Log(game.LOG_INFO, "QuestAPI Error: 'items' defined with invalid indexes for quest " .. (def.name) .. ".")
        elseif q_type ~= game.QUEST_ITEM then
            game:Log(game.LOG_INFO, "QuestAPI Error: 'items' defined but quest type is not ITEM for quest " .. (def.name) .. ".")
        else
            for _, item in ipairs(def.items) do
                quest:AddQuestItem(
                    item.nrof or 1,
                    item.arch,
                    item.face,
                    item.name,
                    item.title
                )
            end
        end
    end
end

function QuestAPI._buildQuestMessage(quest_def)
    -- todo quest api has no own require interfacebuilder
    local q_ib = InterfaceBuilder()

    -- Head
    if quest_def.head then
        local h = quest_def.head
        q_ib:SetHeader(h.face, h.title)
    end

    -- Description & Coins
    if quest_def.description then
        if type(quest_def.description) == "string" then
            q_ib:SetDesc(quest_def.description)
        elseif type(quest_def.description) == "table" then
            local d = quest_def.description
            q_ib:SetDesc(d.body, d.copper or 0, d.silver or 0, d.gold or 0, d.mithril or 0, d.titel)
        end
    end

    -- Icons and Selects

    if type(quest_def.icons) == "table" then
        for _, icon in ipairs(quest_def.icons) do
            q_ib:AddIcon(icon.title, icon.command, icon.face, icon.body, icon.quantity, icon.mode)
        end
    end

    if type(quest_def.selects) == "table" then
        for _, icon in ipairs(quest_def.selects) do
            q_ib:AddSelect(icon.title, icon.command, icon.face, icon.body, icon.quantity, icon.mode)
        end
    end

    return q_ib:Build(true)
end


-- start helper
-- only called when quest is startable
function QuestAPI._handleStart(self, player, state)
    local def = state.def

    self.ib:SetTitle(def.name)
    self.ib:SetLHSButton("Back", "quest")

    if state.stat ~= game.QSTAT_UNKNOWN and state.stat ~= game.QSTAT_NO then
        self.ib:SetMsg("Error: Quest is already in progress or completed.")
        return
    end

    if not player:CanAddQuest() then
        self.ib:SetMsg("Your quest log is full. Finish first other quests.")
        return
    end

    local remaining_repeats = 0

    if state.stat == game.QSTAT_NO then
        local old_trigger = state.obj
        remaining_repeats = old_trigger.food
        old_trigger:Remove()
    end

    local trigger = nil
    trigger = player:AddQuest(
        def.name,
        def.type,
        0, -- Start Step
        def.steps or 0,
        def.level or 0, -- req. main level or skillgroup level (if def.skillgroup > 0)
        def.skillgroup or 0,
        nil, -- we add msg after AddQuest call
        def.repeats or 1 -- default 1 means quest can be done once
    )

    if not trigger then
        self.ib:SetMsg("Error: player:AddQuest failed for unknown reason.")
        return
    end

    -- init the substep-bitmask (AddQuest doesn't support this init)
    trigger.last_sp = def.step_mask or 0

    trigger.message = QuestAPI._buildQuestMessage(def)

    if state.stat == game.QSTAT_NO then
        if remaining_repeats > trigger.last_eat then
            remaining_repeats = trigger.last_eat
        end
        if remaining_repeats < 0 then
            remaining_repeats = 0
        end
        trigger.food = remaining_repeats
    end

    _registerQuestTargets(trigger, state.def) -- ? todo catch errors ...

    if type(state.def.on_start) == "function" then
        if state.def.on_start(self, player, state.def, state.obj) == false then
            return
        end
    else
        if state.stat == game.QSTAT_NO then
            self.ib:SetMsg("Quest has been restarted!")
        else
            self.ib:SetMsg("Quest has been started!")
        end
    end

    self.ib:AddLink("View active status", "quest " .. state.index)
    player:Sound(0, 0, game.SOUND_LEARN_SPELL)
    player:Write("You start the quest '" .. def.name .. "'.", game.COLOR_GREEN)
end

-- finish helper
function QuestAPI._handleFinish(self, player, state)
    self.ib:SetTitle(state.def.name)
    self.ib:SetLHSButton("Back", "quest")

    if type(state.def.on_finish) == "function" then
        if state.def.on_finish(self, player, state.def, state.obj) == false then
            return
        end
    else
        self.ib:SetMsg("Quest finished.")
    end

    if player:FinishQuest(state.obj) then
        player:Sound(0, 0, game.SOUND_LEVEL_UP)
        player:Write("You finish the quest '" .. state.def.name .. "'.", game.COLOR_GREEN)
    else
        game:Log(game.LOG_INFO, "QuestAPI: _handleFinish failed in C-Core for: " .. state.def.name)
        player:Write("Error: Could not finalize quest state.", game.COLOR_RED)
    end
end

-- if scripters want manuelly finish a quest, e.g. for pick reward content
function QuestAPI:Finish(player, quest_name)
    local q_obj, q_stat = player:GetQuest(quest_name)

    if q_stat == game.QSTAT_SOLVED then -- when we get game.QSTAT_SOLVED, we also get a valid q_obj from GetQuest
        if player:FinishQuest(q_obj) then
            player:Sound(0, 0, game.SOUND_LEVEL_UP)
            player:Write("You finish the quest '" .. quest_name .. "'.", game.COLOR_GREEN)
            return true
        end
    end

    print("QuestAPI: Finish failed or already finished: " .. quest_name)
    return false
end

function QuestAPI._showCancel(self, player, state)
    self.ib:SetTitle(state.def.name)
    self.ib:SetLHSButton("Back", "quest " .. state.index)
    self.ib:SetMsg("Are you sure you want to cancel this quest?\n\n|All your progress for this quest will be lost!|")
    self.ib:AddLink("Yes, cancel this quest!", "quest " .. state.index .. " cancel yes")
end

-- helper to cancel a quest
function QuestAPI._handleCancel(self, player, state)
    self.ib:SetTitle(state.def.name)
    self.ib:SetLHSButton("Back", "quest")

    local success = player:CancelQuest(state.obj)
    if success then
        player:Write("Quest '" .. state.def.name .. "' has been cancelled.", game.COLOR_ORANGE)
        self.ib:SetMsg("The quest has been cancelled and removed from your quest list.")
    else
        self.ib:SetMsg("Error: player:CancelQuest failed: Please contact a dev.")
    end
end

-- helper to build a quest context object in relation to an index
-- return == nil means : invalid index or missing questname
function QuestAPI._getQuestContext(self, player, index)
    local quest_def = self.quests[index]

    if not quest_def then
        game:Log(game.LOG_INFO, "QuestAPI Error: _getQuestState : Invalid index " .. index .. ".")
        return nil
    end

    if not quest_def or type(quest_def.name) ~= "string" or quest_def.name == "" then
        game:Log(game.LOG_INFO, "QuestAPI Error: _getQuestState : index " .. index .. ": quest_def.name is missing or not a string.")
        return nil
    end

    -- check for an existing quest object in player inv
    local q_obj, q_stat = player:GetQuest(quest_def.name)

    local hidden = false
    local locked = false
    if q_stat ~= game.QSTAT_DONE then -- let bypass all QSTAT_DONE

        -- Check for NPC on_start handler
        if quest_def.on_start == false and (q_stat == game.QSTAT_UNKNOWN or q_stat == game.QSTAT_NO) then
            hidden = true
        -- Check Pre-Quests
        elseif quest_def.pre_quest then
             local pre_name = (type(quest_def.pre_quest) == "number")
                              and self.quests[quest_def.pre_quest].name
                              or quest_def.pre_quest
             local _, pre_stat = player:GetQuest(pre_name)
             if pre_stat ~= game.QSTAT_DONE then
                 hidden = true
             end
        end

        if quest_def.level and quest_def.level > 1 then
            local required_level = quest_def.level
            if quest_def.skillgroup then
                player_skillgroup = player:GetSkill(game.TYPE_SKILLGROUP, quest_def.skillgroup + 1) -- see daimonin_game.c why we need this +1 shift
                player_skilllevel = player_skillgroup.level or 0

                if required_level > player_skilllevel then
                    locked = true
                end
            else
                -- todo catch drained levels, atm i ignore this
                if required_level > player.level then
                    locked = true
                end
            end
        end
    end

    return {
        index = index,
        def = quest_def,
        obj = q_obj,
        stat = q_stat,
        hidden = hidden,
        locked = locked
    }
end

-- questAPI topic handler, if connected to "quest", it's the main "jump in" of the player visible quest handling
-- shows the npc quest list and redirecting to process COMMAND or DETAIL VIEW

-- looks like parameters is nil when coming from a "/talk hello" and get redirected to topic default
-- but parameters is "" when coming from a "/talk quest", thats a little unclean?

-- we get a clean trimmed parameters from topicManager giving us all behind "/talk quest" also with a clean end trimming
function QuestAPI:topicQuest(player, parameters)
    -- validate self.quests object
    if type(self.quests) ~= 'table' then
        game:Log(game.LOG_INFO, "QuestAPI Internal Error: Invalid quest list.")
        return
    end

    -- no parameters trigger LIST VIEW
    if parameters == nil or parameters == "" then
        self.ib:SetTitle("Quests")

        -- quest list summary to decide, if we can show a quest link
        -- this summary defines level restricted quests as clickable, we show any level requirements at quest view
        local summary = { total = 0, done = 0, visible = 0, hidden = 0, errors = 0 }

        for i, _ in ipairs(self.quests) do

            -- quest context object
            local qc = self:_getQuestContext(player, i)
            if qc then
                summary.total = summary.total + 1
                if qc.stat == game.QSTAT_DONE then
                    summary.done = summary.done + 1
                elseif qc.hidden then
                    summary.hidden = summary.hidden + 1
                else
                    summary.visible = summary.visible + 1
                    local label = string.format("%s %s", qc.def.name, _get_status_label(qc.stat))
                    self.ib:AddLink(label, "quest " .. i)
                end
            else
                summary.errors = summary.errors + 1
            end
        end

        if summary.errors > 0 then
            game:Log(game.LOG_INFO, "QuestAPI Internal Error: %d errors in questlist.", summary.errors)
        end

        if summary.visible == 0 then
            self.ib:SetMsg("\I currently have no quests for you.")
        end

        if summary.done > 0 then
            self.ib:AddMsg("\nQuests done : " .. summary.done)
        end
        if summary.hidden > 0 and player:GetGmasterMode() == game.GMASTER_MODE_SA then
            self.ib:AddMsg("\nQuests hidden : " .. summary.hidden)
        end

    else -- parameters triggers COMMAND or DETAIL VIEW

        -- event.message is always lowercase, quest_command_full is trimmed
        -- start and end trimming is done by topicManager dispatch, trimming between index and command is done here
        local quest_index_str, quest_command_full = string.match(parameters, "^(%d+)%s*(.-)$")
        -- quest_index_str is nil for non positive numbers
        local index = tonumber(quest_index_str)
        local qc = self:_getQuestContext(player, index)

        if not qc then
            self:topicQuest(player, nil) -- or self:topicQuest(player, "")
            -- this is logged in _getQuestContext
            return
        end

        if qc.hidden then
            game:Log(game.LOG_DEBUG, "QuestAPI: Ignoring to show quest |%s|, because its hidden.", qc.def.name)
            self:topicQuest(player, nil)
            return
        end

        if qc.stat == game.QSTAT_DONE then
            game:Log(game.LOG_DEBUG, "QuestAPI: Ignoring to show quest |%s|, because its done.", qc.def.name)
            self:topicQuest(player, nil)
        end
        -- todo? I am not sure if there is a need to show any quests which are done, if so we need to rework this logic

        local command = quest_command_full or ""
        if command == "" then
            -- except done and hidden, we show the player all quests, also the quests he miss the level requirements
            -- atm we do the level requirement check in showDetails
            QuestAPI._showDetails(self, player, qc)
        elseif command == "start" then
            -- we dont need to check here again for quest_def.on_start, cause this triggers a qc.is_hidden above
            -- but we redirect missing level requirements to a view
            if qc.locked then
                QuestAPI._showDetails(self, player, qc)
            else
                QuestAPI._handleStart(self, player, qc)
            end
        elseif command == "finish" then
            if qc.def.on_finish ~= false and qc.stat == game.QSTAT_SOLVED then
                QuestAPI._handleFinish(self, player, qc)
            else
                game:Log(game.LOG_DEBUG, "QuestAPI: Can't finish quest |%s|.", qc.def.name)
                self:topicQuest(player, nil)
            end
        elseif command == "cancel" then
            if qc.stat == game.QSTAT_ACTIVE or qc.stat == game.QSTAT_SOLVED then
                QuestAPI._showCancel(self, player, qc)
            else
                game:Log(game.LOG_DEBUG, "QuestAPI: Can't cancel quest |%s|.", qc.def.name)
                self:topicQuest(player, nil)
            end
        elseif command == "cancel yes" then
            if qc.stat == game.QSTAT_ACTIVE or qc.stat == game.QSTAT_SOLVED then
                QuestAPI._handleCancel(self, player, qc)
            else
                game:Log(game.LOG_DEBUG, "QuestAPI: Can't cancel quest |%s|.", qc.def.name)
                self:topicQuest(player, nil)
            end
        else
            game:Log(game.LOG_DEBUG, "QuestAPI: Unknown command |%s| for quest |%s|.", command, quest_def.name)
            self:topicQuest(player, nil)
        end
    end
end

-- Returns a summary table of all quests for this NPC
-- we always return a valid summary table, also on errors
function QuestAPI:GetSummary(player)
    -- summary object: handles counts for UI logic
    -- this summary object is different from the summary in topicQuest, it handles back a more complex summary table
    local summary = { total = 0, done = 0, solved = 0, active = 0, available = 0, locked = 0, hidden = 0, errors = 0 }

    -- validate self.quests object
    if type(self.quests) ~= 'table' then
        game:Log(game.LOG_INFO, "QuestAPI Internal Error: Invalid quest list.")
        return summary
    end

    for i, _ in ipairs(self.quests) do

        local qc = self:_getQuestContext(player, i)
        if not qc then
            game:Log(game.LOG_INFO, "QuestAPI Internal Error: Invalid quest list entry at index " .. i .. ".")
            summary.errors = summary.errors + 1
        else
            summary.total = summary.total + 1

            if qc.stat == game.QSTAT_DONE then
                summary.done = summary.done + 1
            elseif qc.hidden then
                summary.hidden = summary.hidden + 1
            elseif qc.stat == game.QSTAT_SOLVED then
                summary.solved = summary.solved + 1
            elseif qc.stat == game.QSTAT_ACTIVE then
                summary.active = summary.active + 1
            elseif qc.locked then
                summary.locked = summary.locked + 1
            else
                summary.available = summary.available + 1
            end
        end
    end
    return summary
end

-- Returns the full context (def, obj, stat) for a specific quest by name or index
function QuestAPI:GetStatus(player, id)

    local index = id
    if type(id) == "string" then
        for i, def in ipairs(self.quests) do
            if def.name == id then index = i break end
        end
    end

    if not index then return nil end
    return self:_getQuestContext(player, index)
end

-- Wrapper to get quest object and status via index (local) or directly via name (global)
function QuestAPI:GetQuest(player, id)

    if type(id) == "string" then
        return player:GetQuest(id)
    end

    if type(id) == "number" then
        local def = self.quests[id]
        if def and def.name then
            return player:GetQuest(def.name)
        end
    end

    return nil, nil
end
