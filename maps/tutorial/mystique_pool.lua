-- Player self-examination via mystical pool.
-- Workaround: We call pl:Examine(pl) directly because the C-side implementation
-- automatically prints to the status window and cannot be silenced yet.
-- To avoid duplicate output in the UI, we don't use the return value of Examine().
local pl = event.activator
pl:Write("You look into the mystical pool and see a reflection of your true self:\n")
pl:Examine(pl)
event.returnvalue = 1
