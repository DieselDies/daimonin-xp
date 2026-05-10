/*
    Daimonin, the Massive Multiuser Online Role Playing Game
    Server Applicatiom

    Copyright (C) 2001 Michael Toennies

    A split from Crossfire, a Multiplayer game for X-windows.

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

    The author can be reached via e-mail to info@daimonin.org
*/

#ifndef __QUEST_H
#define __QUEST_H

/* how much open/pending quests a player can have at once (and which are listed in the quest list) */
#define QUESTS_PENDING_MAX 15

/* Quest status codes. */
#define QSTAT_UNKNOWN  0
#define QSTAT_NO       1
#define QSTAT_ACTIVE   2
#define QSTAT_SOLVED   3
#define QSTAT_DONE     4
#define QSTAT_DISALLOW 5

extern object_t *find_quests_type_normal(object_t *player, const char *quest_name);
extern int trigger_quest_item_all(object_t *player, object_t *quest, const char *msg);
extern int trigger_quest_item_specific(object_t *player, object_t *quest, object_t *list_to_match, const char *msg);
extern int trigger_quest_step(object_t *player, object_t *quest, int next_step, const char *msg, int trigger_mask, int next_step_mask);
extern void process_quest_trigger(object_t *player, object_t *quest_item);
extern void validate_add_container_quest_one_drop(player_t *pl);
extern void validate_add_container_quests_done(player_t *pl);
extern void validate_add_container_quests_type_kill(player_t *pl);
extern void validate_add_container_quests_type_normal(player_t *pl);
extern void add_quest_containers(object_t *player);
extern void add_quest_trigger(object_t *player, object_t *quest_trigger);
extern void cancel_quest(player_t *pl, object_t *quest_trigger);
extern int finish_quest(player_t *pl, object_t *quest_trigger);
extern void set_quest_status(object_t *quest_trigger, int quest_status, int quest_type);
extern int quest_get_active_status(player_t *pl, object_t *quest_trigger);
extern int update_quest(object_t *quest_trigger, uint8 subtype, object_t *info, char *msg);
extern void check_kill_quest_event(object_t *player, object_t *victim);
extern uint32 get_nrof_quest_item(const object_t *where, const char *arch_name, const char *name, const char *title);
extern object_t *quest_find_name(const object_t *player, const char *name);
extern int quest_count_pending(const object_t *player);
extern void send_quest_list(player_t *pl);
extern void quest_list_command(player_t *pl, char *cmd);

#endif /* ifndef __QUEST_H */
