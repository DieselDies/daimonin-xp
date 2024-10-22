-- function to get players fame level
function getFame(player)
  local sk_fame = player:GetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME)
  if sk_fame == nil then
    return 0
  else
    return sk_fame.level
  end
end