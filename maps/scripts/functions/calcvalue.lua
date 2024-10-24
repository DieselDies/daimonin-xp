-- function to calculate a price with all fee/discounts

-- to be consistent with floor shops we use the function GetItemCost()
-- if we call with no price we use object value
-- if we call with script defined price we use this
-- if we call with no object we use dummy item. makes only sense if we have a price
-- flag is one of game.COST_TRUE (default) , game.COST_BUY or game.COST_SELL
-- if flag is nil, we send game.COST_TRUE
-- game.COST_TRUE is real price
-- game.COST_BUY add the %shop buy fee, but grants all the other discounts. We don't add the fee, if we have a price definition
-- game.COST_SELL would sub the %shop sell fee, but grants all the other discounts
function calcValue(player, ob, flag, price)

  if flag == nil then
    flag = game.COST_TRUE
  end

  if ob == nil then
    ob = game:CreateObject("key_ring", game.IDENTIFIED, 1) -- dummy item, only used, so we can call GetItemCost()
  end

  local temp
  if price ~= nil then
    temp = ob.value
    ob.value = price -- temporary overwrite value, so we can use GetItemCost()
  end

  local value = player:GetItemCost(ob, flag)

  if price ~= nil then
    ob.value = temp --restore originally value

    if flag == game.COST_BUY then
      -- c core logic query_cost() adds 55% buy fee when using game.COST_BUY
      -- when we want the discounts but not this fee for our real prices we remove this here after the call
      -- this is not the best logic, also if we change c core fee, we will need to change this here too
      value = value - 0.55 * price
    end
  end

  return value
end
