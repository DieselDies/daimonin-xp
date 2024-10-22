-- function to get players real level
function getRealLevel(player)
  local drain = player:PresentArchInOb("_drain")
  if drain ~= nil then
    return player.level + drain.level
  else
    return player.level
  end
end