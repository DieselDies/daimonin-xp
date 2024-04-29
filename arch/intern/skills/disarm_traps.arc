#changing this to "skill_disarm_traps" and "Disarm Traps" need to go in loader and change old player skills to new names there
Object skill_remove_trap
name Remove Trap
is_named 1
food 11
run_away 1
speed 0.5
msg
disarm a trap after it has been revealed.
The success of disarm depends on the skill level and the trap level.
If the level of the trap is too high the trap can backfire.
endmsg
type 43
subtype 1
face skill.101
inv_face sk_015.101
item_quality 100
item_condition 100
nrof 1
identified 1
known_magical 1
known_cursed 1
sys_object 1
no_drop 1
sp 15
last_eat 1
level 1
exp 0
end
