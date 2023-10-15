local npc = event.me
local player = event.activator
local pinfo_tag = "BANK_GENERAL"

require("interface_builder")
local ib = InterfaceBuilder()

function getBalance(who)
    local pinfo = who:GetPlayerInfo(pinfo_tag)
    if pinfo == nil or pinfo.value == 0 then
        return player.name .. ", you have no money in your account.\n\n", 0
    else
        return player.name .. ",  your balance is " .. player:ShowCost(pinfo.value) .. ".\n\n", pinfo.value
    end
end

function topicDefault()
    ib:SetHeader("st_001", npc)
    local bmsg, balance = getBalance(player)
    local onhand = player:GetMoney()
    ib:SetTitle("At the bank")
    ib:SetMsg("Hello! I am " .. npc.name .. ", the Banker.\n")
    ib:AddMsg("What can i do for you?\n\n")
    ib:AddMsg(bmsg)
    if onhand > 0 then
        ib:AddMsg("You have on hand " .. player:ShowCost(onhand) .. ".\n\n")
    else
        ib:AddMsg("You have no money to deposit.\n\n")
    end
    ib:AddMsg("Would you like to ")
    if balance > 0 then ib:AddLink("make a withdrawal?", "withdrawal") end
    if onhand > 0 then ib:AddLink("make a deposit?", "deposit") end
end

function topicDepositDialog()
    ib:SetHeader("st_005", npc)
    local onhand = player:GetMoney()
    ib:SetTitle("Deposit money")
    ib:SetMsg(getBalance(player))
    if onhand > 0 then
        ib:AddMsg("You have on hand ~" .. player:ShowCost(onhand) .. "~.\n\n")
        ib:AddMsg(
[[
Enter the amount of money you want to deposit.
For example you can enter ~deposit 4 gold, 2 silver, 1 copper~
or simply ~deposit all~ to deposit all your money.
]])
        ib:AddLink("deposit all", "deposit all")
        ib:SetTextfield("deposit ")
    else
        ib:AddMsg("You have no money to deposit.\n\n")
    end
    ib:SetButton("Back", "hi")
end

-- The actual deposit handler
function topicDeposit(what)
    ib:SetHeader("st_005", npc)
    ib:SetTitle( "Deposit - New Balance" )
    local pinfo = player:GetPlayerInfo(pinfo_tag)
    if pinfo == nil then
        pinfo = player:CreatePlayerInfo(pinfo_tag)
    end
    local oldbalance = pinfo.value
    local dpose = player:Deposit(pinfo, what)
    if type(dpose) == "number" then
        if dpose == -1 then
            dpose = player:Deposit(pinfo, "deposit " .. what)
        end
        -- Did player deposit 5m or more? If so, log it.
        if pinfo.value - oldbalance >= 5 * 100 * 100 * 1000 then
            game:Log(game.LOG_INFO, "BANKINFO: player >" .. player:GetName() .. "< deposited an amount of " .. oldbalance - pinfo.value ..
                        ", which leaves: " .. pinfo.value .. " in account.")
        end
        if dpose == 1 then
            ib:SetMsg( "You deposit ~" .. what .. "~.\n\n" )
            ib:AddMsg("Your new balance is ~" .. player:ShowCost(pinfo.value) .. "~.\n\n")
            ib:SetButton("Ok", "hi")
        elseif dpose == 0 then
            ib:SetMsg( "You try to deposit ~" .. what .. "~.\n\n" )
            ib:AddMsg("But you don't have that much money!\n\n")
            ib:SetButton("Back", "deposit")
        end
    else
        if dpose == nil then
            ib:SetMsg("|[Specify an amount like 'deposit 3 gold, 2 silver' " ..
                "or 'deposit all'.]|\n\n")
            ib:SetButton("Back", "deposit")
        elseif dpose == true then
            -- Did player deposit 5m or more? If so, log it.
            if pinfo.value - oldbalance >= 5 * 100 * 100 * 1000 then
                game:Log(game.LOG_INFO, "BANKINFO: player >" .. player:GetName() ..
                    "< deposited an amount of " .. oldbalance - pinfo.value ..
                    ", which leaves: " .. pinfo.value .. " in account.")
            end
            ib:SetMsg( "You deposit ~" .. what .. "~.\n\n" )
            ib:AddMsg("Your new balance is ~" .. player:ShowCost(pinfo.value) .. "~.\n\n")
            ib:SetButton("Ok", "hi")
        elseif dpose == false then
            ib:SetMsg( "You try to deposit ~" .. what .. "~.\n\n" )
            ib:AddMsg("But you don't have that much money!\n\n")
            ib:SetButton("Back", "deposit")
        end
    end
    ib:AddMsg("You have on hand ~" .. player:ShowCost(player:GetMoney()) .. "~.\n")
end

function topicWithdrawDialog()
    ib:SetHeader("st_005", npc)
    ib:SetTitle("Withdraw money")
    local bmsg, balance = getBalance(player)
    ib:SetTitle("Withdraw money")
    ib:SetMsg(bmsg)
    ib:AddMsg("You have on hand ~" .. player:ShowCost(player:GetMoney()) .. "~.\n\n")
    if balance > 0 then
        ib:AddMsg(
[[
Enter the amount of money you want to withdraw.
For example you can enter ~withdraw 4 silver, 2 gold~ or
simply ~withdraw all~ to withdraw all your money.
]])
        ib:AddLink("withdraw all", "withdraw all")
        ib:SetTextfield("withdraw ")
    else
        ib:AddMsg("There is no money to withdraw.\n\n")
    end
    ib:SetButton("Back", "hi")
end

-- The actual withdraw handler
function topicWithdraw(what)
    ib:SetHeader("st_005", npc)
    ib:SetTitle( "Withdraw - New Balance" )
    local pinfo = player:GetPlayerInfo(pinfo_tag)
    local old_balance = 0
    if pinfo == nil then
        ib:SetMsg(player.name .. ", you have no money in your account.")
        ib:SetButton("Back", "hi")
    else
        oldbalance = pinfo.value
        local wdraw = player:Withdraw(pinfo, what)
        if type(wdraw) == "number" then
            if wdraw == -1 then
                wdraw = player:Withdraw(pinfo, "withdraw " .. what)
            end
            if wdraw == 1 then
                ib:SetMsg( "You withdraw ~" .. what .. "~.\n\n" )
                ib:AddMsg("Your new balance is ~~" .. player:ShowCost(pinfo.value) .. "~.\n\n")
                ib:SetButton("Ok", "hi")

                -- Did player withdraw 5m or more? If so, log it.
                if oldbalance - pinfo.value  >= 5 * 100 * 100 * 1000 then
                    game:Log(game.LOG_INFO, "BANKINFO: player >" .. player:GetName() .. "< withdraw an amount of " .. oldbalance - pinfo.value ..
                                ", which leaves: " .. pinfo.value .. " left.")
                end
            elseif wdraw == 0 then
                ib:SetMsg( "You try to withdraw ~" .. what .. "~.\n\n" )
                ib:AddMsg("You can't withdraw that amount of money.\n\n")
                ib:AddMsg("Your balance is ~" .. player:ShowCost(pinfo.value) .. "~.\n\n")
                ib:SetButton("Back", "withdrawal")
            end
        else
            if wdraw == nil then
                ib:SetMsg("|[Specify an amount like 'withdraw 3 gold, 2 silver' " ..
                    "or 'withdraw all'.]|\n\n")
                ib:SetButton("Back", "withdraw")
            elseif wdraw == true then
                -- Did player withdraw 5m or more? If so, log it.
                if oldbalance - pinfo.value >= 5 * 100 * 100 * 1000 then
                    game:Log(game.LOG_INFO, "BANKINFO: player >" .. player:GetName() ..
                        "< withdrew an amount of " .. oldbalance - pinfo.value ..
                        ", which leaves: " .. pinfo.value .. " in account.")
                end
                ib:SetMsg( "You withdraw ~" .. what .. "~.\n\n" )
                ib:AddMsg("Your new balance is ~" .. player:ShowCost(pinfo.value) .. "~.\n\n")
                ib:SetButton("Ok", "hi")
            elseif wdraw == false then
                ib:SetMsg( "You try to withdraw ~" .. what .. "~.\n\n" )
                ib:AddMsg("But you can't withdraw that much money!\n\n")
                ib:AddMsg("Your balance is ~" .. player:ShowCost(pinfo.value) .. "~.\n\n")
                ib:SetButton("Back", "withdrawal")
            end
        end
    end
    ib:AddMsg("You have on hand ~" .. player:ShowCost(player:GetMoney()) .. "~.\n")
end

require("topic_list")
tl = TopicList()
tl:AddGreeting(nil, topicDefault)
tl:SetDefault(topicDefault)
tl:AddTopics("deposit", topicDepositDialog)
tl:AddTopics("withdrawal", topicWithdrawDialog)
tl:AddTopics("deposit (.*)", topicDeposit)
tl:AddTopics("withdraw (.*)", topicWithdraw)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
