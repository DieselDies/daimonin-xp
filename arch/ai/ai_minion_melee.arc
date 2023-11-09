Object ai_minion_melee
name Melee minion AI
msg
processes:
look_for_other_mobs
friendship
choose_enemy

moves:
move_towards_best_friend ignore_los=1 max_dist=3
move_towards_enemy
move_towards_enemy_last_known_pos
search_for_lost_enemy
move_randomly

actions:
melee_attack_enemy
endmsg
face ai.101
sys_object 1
type 126
end
