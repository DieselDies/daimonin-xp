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

#ifndef __OBJECT_H
#define __OBJECT_H

/* OBJECT_HEAD() is a convenience macro which outputs the 'head' of its input,
 * an object_t *. This is either the actual ->head where O is a body part of a
 * multipart or O itself where O is a singlepart / the head of a multipart. */
#define OBJECT_HEAD(_O_) \
    (((_O_)->head) ? (_O_)->head : (_O_))

/* Calculates the weight of _WHAT_ including any contents.
 *
 * _WHAT_ may be a container of holding (containers do not stack) or any other
 * object (which may or may not be stacked). */
#define WEIGHT_OVERALL(_WHAT_) \
    ((_WHAT_)->type == CONTAINER && \
     (_WHAT_)->weapon_speed != 1.0) ? \
    ((_WHAT_)->damage_round_tag + (_WHAT_)->weight) : \
    (((_WHAT_)->weight * (((_WHAT_)->nrof > 0) ? (_WHAT_)->nrof : 1)) + \
     (_WHAT_)->carrying)

#define TAG(_O_) (((_O_)) ? (_O_)->count : 0)

/* There are technically three possible types of invisibility: system, gmaster,
 * and normal.
 *
 * In fact, system is a very special case. This is tested by
 * querying FLAG_SYS_OBJECT on the object. System objects are used by the
 * server to maintain the gameworld. Players *never* interact with them
 * directly (the exception here is that SAs can see/examine/pick up/drop them).
 *
 * Gmaster is an invisibility available to GMs and SAs only. *Only* SAs can see
 * such invisibility.
 *
 * Normal is the sort of everyday invisibility you get through magic and so on.
 * Any object can have this sort of invisibility (it can be combined with
 * gmaster). Equally anyone can acquire the ability to see through it (and SAs
 * always can). */
#define IS_GMASTER_INVIS_TO(_WHO_, _WHOM_) \
    (!(GET_GMASTER_MODE((_WHOM_)) & GMASTER_MODE_SA) && \
     IS_GMASTER_INVIS((_WHO_)))

#define IS_NORMAL_INVIS_TO(_WHAT_, _WHO_) \
    (!(GET_GMASTER_MODE((_WHO_)) & GMASTER_MODE_SA) && \
     QUERY_FLAG((_WHAT_), FLAG_IS_INVISIBLE) && \
     !QUERY_FLAG((_WHO_), FLAG_SEE_INVISIBLE))

/* i disabled slow penalty ATM */
#define SLOW_PENALTY(_O_)   0
#define SET_SLOW_PENALTY(_O_, _V_)    (_O_)->stats.exp = (int32_t)((_V_) * 1000.0)
#define EXIT_PATH(_O_)         (_O_)->slaying
#define EXIT_DST_PATH(_O_)     (_O_)->race
#define EXIT_POS_FIX(_O_)      (_O_)->last_heal
#define EXIT_POS_RANDOM(_O_)   (_O_)->last_sp
#define EXIT_POS_FREE(_O_)     (_O_)->last_grace
#define EXIT_STATUS(_O_)   (_O_)->last_eat
#define EXIT_LEVEL(_O_)    (_O_)->stats.food
#define EXIT_X(_O_)        (_O_)->stats.hp
#define EXIT_Y(_O_)        (_O_)->stats.sp

#define D_LOCK(_O_) (_O_)->contr->freeze_inv=(_O_)->contr->freeze_look=1;
#define D_UNLOCK(_O_)   (_O_)->contr->freeze_inv=(_O_)->contr->freeze_look=0;

/* i sorted the members of this struct in 4 byte (32 bit) groups. This will help compiler
 * and cpu to make aligned access of the members, and can (and will) make things smaller
 * and faster - but this depends on compiler & system too.
 */

/* This prevents object stacks from being "too big". When an object stack is
 * larger than this it will cause some problems. */
/* TODO: Over time, add code to check against this (i.e. prevent /create-ing
 * stacks larger). */
// #define MAX_OBJ_NROF 2147483647
/* This is MAX_LONG which bears little resemblence to object.nrof (currently a
 * uint32_t). In any case it is vastly larger than ever needed (eg, even turning
 * a stack of mith into copper only yields 10000000 copper per mith so we'd
 * need 215 mith to exceed this limit in this highly contrived scenario.
 *
 * So, the max value for uint32_t is (2^32-1=)4294967295, an outrageously huge
 * number. It is useful to have some leeway so lets round it down (and still
 * have nearly double the old value) to: */
#define MAX_OBJ_NROF 4290000000

/* Values for the article parameter of query_name() -- see that function for
 * further explanation. */
#define ARTICLE_NONE       0
#define ARTICLE_INDEFINITE 1
#define ARTICLE_DEFINITE   2
#define ARTICLE_POSSESSIVE (MAX_OBJ_NROF + 1)

/* QUERY_SHORT_NAME() does query_name() with the appropriate article and no
 * status. It's just a quick'n'easy macro. But note that it's not always
 * appropriate, depending on context. */
#define QUERY_SHORT_NAME(_WHAT_, _WHO_) \
    query_name((_WHAT_), (_WHO_), \
        ((_WHAT_)->nrof > 1 || \
         (_WHAT_)->type == PLAYER || \
         (_WHAT_)->type == MONSTER) \
        ? ARTICLE_DEFINITE : ARTICLE_INDEFINITE, 0)

#define CONTR(ob) ((player_t *)((ob)->custom_attrset))

/* Used by update_object to know if the object being passed is
 * being added or removed.
 */
#define UP_OBJ_INSERT   1   /* object was inserted in a map */
#define UP_OBJ_REMOVE   2   /* object was removed from a map tile */
#define UP_OBJ_FLAGS    3   /* critical object flags has been changed, rebuild tile flags but NOT increase tile counter */
#define UP_OBJ_FACE     4   /* Only thing that changed was the face */
#define UP_OBJ_FLAGFACE 5   /* update flags & face (means increase tile update counter */
#define UP_OBJ_SLICE    6   /* object layer was changed, rebuild layer systen - used from invisible for example */
#define UP_OBJ_ALL      7   /* force full update */

/* OBJECT_FREE() tests if the input is in the free list. O must be a pointer
 * to object_t. Importantly this is not compared to NULL so it is the caller's
 * responsibility to test for a NULL pointer first. The output is 1 if the
 * input is on the free list, or 0 if not. */
/* FIXME: today I'm not entirely sure why we don't compare to NULL here. It
 * just shifts the burden to all other code.
 *
 * -- Smacky 20190608 */
#define OBJECT_FREE(_O_) \
    ((_O_)->count == 0 && \
     CHUNK_FREE((_O_)))

/* OBJECT_INPLAY() tests if the input is inplay (not a NULL pointer, not in
 * the free list, and not removed). O must be a pointer to object_t. The
 * output is 1 if the input is inplay, or 0 if not. */
/* FIXME: I'm not entirely happy with removed test. Object's are briefly
 * removed all the time (for example, necessarily before every insertion). Do
 * we really consider such objects not inplay?
 *
 * -- Smacky 20190608 */
#define OBJECT_INPLAY(_O_) \
    ((_O_) != NULL && \
     !OBJECT_FREE((_O_)) && \
     !QUERY_FLAG((_O_), FLAG_REMOVED))

/* OBJECT_VALID() tests if the input is valid (inplay and T matches O->count).
 * O must be a pointer to object_t. T must be an integer. The output is 1 if
 * the input is valid, or 0 if not. */
#define OBJECT_VALID(_O_, _T_) \
    (OBJECT_INPLAY((_O_)) && \
     (_O_)->count == (uint32_t)(_T_))

/* OBJECT_VALID_OR_REMOVED() is similar to OBJECT_VALID() but without a
 * removed test. */
#define OBJECT_VALID_OR_REMOVED(_O_, _T_) \
    ((_O_) != NULL && \
     !OBJECT_FREE((_O_)) && \
     (_O_)->count == (uint32_t)(_T_))

/* These are flags passed to insert_ob_in_map() and insert_ob_in_ob(). */
#define INS_NO_MERGE       (1 << 0)
#define INS_NO_WALK_ON     (1 << 1)
#define INS_TAIL_MARKER    (1 << 2) // used intern from insert_xx to track multiarch problems - don't use!
#define INS_BELOW          (1 << 3) // insert_ob_in_map() insert in lowest position instead of highest position in their layers

/* Waypoint macros */
#define WP_MOVE_TRIES 4 /* number of retries to get closer to (local) target before giving up */

/*find_next_object modes */
#define FNO_MODE_INV_ONLY   0
#define FNO_MODE_CONTAINERS 1
#define FNO_MODE_ALL        2

/* Goes through I's /full/ inv. At the end O either is the last item in the inv
 * or NULL if I has no inv. */
#define GET_INV_BOTTOM(I, O) \
        for ((O) = (I)->inv; (O) && (O)->below; (O) = (O)->below)

#define BUFF_ADD_SUCCESS      1  // Nothing went wrong.
#define BUFF_ADD_EXISTS       2  // The buff exists, but that does not mean it failed.
#define BUFF_ADD_LIMITED      4  // Too many of the same buff.
#define BUFF_ADD_MAX_EXCEEDED 8  // item->max_buffs exceeded.
#define BUFF_ADD_BAD_PARAMS   16 // item or buff == NULL
#define BUFF_ADD_NO_INSERT    32 // Something went wrong in insert_ob_in_ob

#define MODE_INVENTORY    0
#define MODE_NO_INVENTORY 1

/* OBJECT_TURN() causes O, an object_t *, to update its ->facing and
 * ->direction to D, an appropriate integer (it is the caller's responsibility
 * to run this through absdir() if needed first). */
#define OBJECT_TURN(_O_, _D_) \
    (_O_)->facing = (_O_)->direction = (int8_t)(_D_); \
    if (QUERY_FLAG((_O_), FLAG_IS_TURNABLE) && \
        GET_ANIM_ID((_O_))) \
    { \
        SET_ANIMATION((_O_), (NUM_ANIMATIONS((_O_)) / NUM_FACINGS((_O_))) * (_D_)); \
        OBJECT_UPDATE_UPD((_O_), UPD_ANIM); \
    }

/* The OBJECT_UPDATE_*() macros are intended to make the process of updating
 * the server and/or relevant clients as simple, foolproof, and fast as
 * possible.
 *
 * These macros operate on single objects only. So for a multipart it is the
 * caller's responsibility to work over the head and body as necessary by, for
 * example, embedding the macro in a FOREACH_PART_OF_OBJECT() loop. Remember
 * that multiparts in envs are decapitated anyway and see the UPD comment
 * below. */
/* OBJECT_UPDATE_INS() is used only when an object is (re)inserted into a map
 * or env as by insert_ob_in_map() and insert_ob_in_ob(). As such only the
 * choice to send client data is handled in the macro. */
#define OBJECT_UPDATE_INS(_O_) \
    if (!QUERY_FLAG((_O_), FLAG_NO_SEND)) \
    { \
        esrv_send_item((_O_)); \
    }

/* OBJECT_UPDATE_REM() is used only when an object is removed from a map or env
 * as by remove_ob(). As such only the choice to delete client data is handled
 * in the macro. */
#define OBJECT_UPDATE_REM(_O_) \
    if (!QUERY_FLAG((_O_), FLAG_NO_SEND)) \
    { \
        esrv_del_item((_O_)); \
    }

/* OBJECT_UPDATE_VIS() is used when an object changes some form of visibility.
 * The server handling, while not complicated, is a bit trick to pin down to
 * consistent code. As such only the choice to send client data is handled in
 * the macro. */
#define OBJECT_UPDATE_VIS(_O_) \
    if (!QUERY_FLAG((_O_), FLAG_NO_SEND)) \
    { \
        esrv_send_or_del_item((_O_)); \
    }

/* OBJECT_UPDATE_UPD() is used when an object changes in some way (other than
 * visibility). _F_ is some combination of the UPD_* flags. These manage which
 * data is updated to the client.
 *
 * In at least MOST cases only the head of multiparts needs updating */
#define OBJECT_UPDATE_UPD(_O_, _F_) \
    if (!QUERY_FLAG((_O_), FLAG_NO_SEND)) \
    { \
        esrv_update_item(((_F_) & ~UPD_SERVERFLAGS), (_O_)); \
    }

extern object_t *merge_ob(object_t *op, object_t *tmp);
extern int32_t    sum_weight(object_t *op);
extern object_t *is_player_inv(object_t *op);
extern void      dump_object2(const object_t *op);
extern void      dump_object(const object_t *op);
extern void      dump_me(object_t *op, char *outstr, size_t bufsize);
extern void      dump_all_objects(void);
extern void      free_all_object_data(void);
extern object_t *get_owner(object_t *op);
extern void      clear_owner(object_t *op);
extern void      set_owner(object_t * const op, object_t * const owner);
extern void      copy_owner(object_t *op, object_t *clone);
extern void      initialize_object(object_t *op);
extern object_t *copy_object(object_t *from, object_t *to);
extern object_t *copy_object_data(object_t *from, object_t *to);
extern object_t *get_object(void);
extern void      activelist_insert(object_t *op);
extern void      activelist_remove(object_t *op);
extern void      update_ob_speed(object_t *op);
extern void      destroy_object(object_t *ob);
extern void      free_object_data(object_t *ob, int free_static_data);
extern int       count_free(void);
extern int       count_used(void);
extern void      remove_ob(object_t *op);
extern void      remove_ob_inv(object_t *op);
extern object_t *kill_object(object_t *victim, object_t *killer, const char *headline, const char *detail);
extern object_t *insert_ob_in_map(object_t *const op, map_t *m, object_t *const originator, const int flag);
extern void      replace_insert_ob_in_map(char *arch_string, object_t *op);
extern object_t *get_split_ob(object_t *orig_ob, uint32_t nr);
extern object_t *decrease_ob_nr(object_t *op, uint32_t i);
extern object_t *insert_ob_in_ob(object_t *op, object_t *where);
extern object_t *present_arch(archetype_t *at, map_t *m, int16_t x, int16_t y);
extern object_t *present(unsigned char type, map_t *m, int16_t x, int16_t y);
extern object_t *present_in_ob(unsigned char type, object_t *op);
extern object_t *present_arch_in_ob(archetype_t *at, object_t *op);
extern object_t *present_arch_in_ob_temp(archetype_t *at, object_t *op);
extern int       find_dir_2(int x, int y);
extern int       absdir(int d);
extern int       dirdiff(int dir1, int dir2);
extern object_t *clone_object(object_t *original, uint8_t type, uint8_t mode);
extern object_t *load_object_str(char *obstr);
extern void      object_gc();
extern object_t *locate_beacon(shstr_t *id);
extern void      init_object_initializers();
extern object_t *find_next_object(object_t *op, uint8_t type, uint8_t mode, object_t *root);
extern void      buff_set_original_stats(object_t *item);
extern void      buff_fix_stats(object_t *item);
extern object_t *buff_check_exists(object_t *item, const char *name);
extern int       buff_add(object_t *item, object_t *buff, short just_checking);
extern int       buff_remove(object_t *item, char *name, uint32_t nrof);
extern char     *query_name(object_t *what, object_t *who, uint32_t nrof, uint8_t mode);
extern map_t    *parent_map(object_t *what);

#endif /* ifndef __OBJECT_H */

#ifndef __MOVE_H
#define __MOVE_H

/* MOVE_FLAG_* are flags which may be passed to move_check_off/on() and
 * indicate the type of move being made.
 *
 * VANISHED is of particular importance. This indicates that the moving object
 * has simply disappeared. Broadly, a vanished object applies map connected
 * objects but avoids any effects on the vanished object itself.
 *
 * Otherwise there are two movement types, flying and walking. For several
 * reasons Daimonin has a quite simple system where objects are either airborne
 * (flying or levitating) or they're not (walking). The off/on indicates
 * whether the object is moving off of or on to  a square. */
/* TODO: For now it is easier to treat flying and levitating as the same,
 * but in future they should be subtly different (ie, with different actual
 * effects, not just messages) -- Smacky 20080926 */
#define MOVE_FLAG_VANISHED (1 << 0)
#define MOVE_FLAG_FLY_OFF  (1 << 1)
#define MOVE_FLAG_FLY_ON   (1 << 2)
#define MOVE_FLAG_WALK_OFF (1 << 3)
#define MOVE_FLAG_WALK_ON  (1 << 4)

/* MOVE_SET_OFF_FLAGS() correctly sets the MOVE_FLAGs for _O_ according to its
 * airborne status. These flags may then be passed to move_check_off(). */
#define MOVE_SET_OFF_FLAGS(_O_, _F_) \
    (_F_) &= ~(MOVE_FLAG_WALK_ON | MOVE_FLAG_FLY_ON); \
    if (IS_AIRBORNE((_O_))) \
    { \
        (_F_) |= MOVE_FLAG_FLY_OFF; \
        (_F_) &= ~MOVE_FLAG_WALK_OFF; \
    } \
    else \
    { \
        (_F_) |= MOVE_FLAG_WALK_OFF; \
        (_F_) &= ~MOVE_FLAG_FLY_OFF; \
    }

/* MOVE_SET_ON_FLAGS() correctly sets the MOVE_FLAGs for _O_ according to its
 * airborne status. These flags may then be passed to move_check_on(). */
#define MOVE_SET_ON_FLAGS(_O_, _F_) \
    (_F_) &= ~(MOVE_FLAG_VANISHED | MOVE_FLAG_WALK_OFF | MOVE_FLAG_FLY_OFF); \
    if (IS_AIRBORNE((_O_))) \
    { \
        (_F_) |= MOVE_FLAG_FLY_ON; \
        (_F_) &= ~MOVE_FLAG_WALK_ON; \
    } \
    else \
    { \
        (_F_) |= MOVE_FLAG_WALK_ON; \
        (_F_) &= ~MOVE_FLAG_FLY_ON; \
    }

/* MOVE_TEST_OFF_MSP_AGAINST_FLAGS() tests the _MSP_ flags against _F_,
 * returning 1 if there is a match or 0 if there is not. */
#define MOVE_TEST_OFF_MSP_AGAINST_FLAGS(_MSP_, _F_) \
    ((((_F_) & MOVE_FLAG_FLY_OFF) && \
      ((_MSP_)->flags & MSP_FLAG_FLY_OFF)) || \
     (((_F_) & MOVE_FLAG_WALK_OFF) && \
      ((_MSP_)->flags & MSP_FLAG_WALK_OFF))) ? 1 : 0

/* MOVE_TEST_OFF_OBJECT_AGAINST_FLAGS() tests the _O_ flags against _F_,
 * returning 1 if there is a match or 0 if there is not. */
#define MOVE_TEST_OFF_OBJECT_AGAINST_FLAGS(_O_, _F_) \
    ((((_F_) & MOVE_FLAG_FLY_OFF) && \
      QUERY_FLAG((_O_), FLAG_FLY_OFF)) || \
     (((_F_) & MOVE_FLAG_WALK_OFF) && \
      QUERY_FLAG((_O_), FLAG_WALK_OFF))) ? 1 : 0

/* MOVE_TEST_ON_MSP_AGAINST_FLAGS() tests the _MSP_ flags against _F_,
 * returning 1 if there is a match or 0 if there is not. */
#define MOVE_TEST_ON_MSP_AGAINST_FLAGS(_MSP_, _F_) \
    ((((_F_) & MOVE_FLAG_FLY_ON) && \
      ((_MSP_)->flags & MSP_FLAG_FLY_ON)) || \
     (((_F_) & MOVE_FLAG_WALK_ON) && \
      ((_MSP_)->flags & MSP_FLAG_WALK_ON))) ? 1 : 0

/* MOVE_TEST_ON_OBJECT_AGAINST_FLAGS() tests the _O_ flags against _F_,
 * returning 1 if there is a match or 0 if there is not. */
#define MOVE_TEST_ON_OBJECT_AGAINST_FLAGS(_O_, _F_) \
    ((((_F_) & MOVE_FLAG_FLY_ON) && \
      QUERY_FLAG((_O_), FLAG_FLY_ON)) || \
     (((_F_) & MOVE_FLAG_WALK_ON) && \
      QUERY_FLAG((_O_), FLAG_WALK_ON))) ? 1 : 0

/* MOVE_RETURN_* Are possible return values of the move functions. */
#define MOVE_RETURN_SANITY           -1
#define MOVE_RETURN_SUCCESS           0
#define MOVE_RETURN_INSERTION_FAILED  1
#define MOVE_RETURN_DESTROYED         2
#define MOVE_RETURN_MOVED             3

extern int8_t move_ob(object_t *who, int8_t dir, object_t *originator);
extern int8_t move_check_off(object_t *who, object_t *originator, uint8_t flags);
extern int8_t move_check_on(object_t *who, object_t *originator, uint8_t flags);
extern int   teleport(object_t *teleporter, object_t *user);
extern int   push_roll_object(object_t * const op, int dir, const int flag);
extern int   missile_reflection_adjust(object_t *op, int flag);
extern int8_t enter_map(object_t *who, msp_t *msp, object_t *originator, uint8_t oflags, uint32_t iflags);
extern int8_t enter_map_by_name(object_t *who, shstr_t *path_sh, shstr_t *orig_path_sh, int16_t x, int16_t y, uint32_t mflags);
extern int8_t enter_map_by_exit(object_t *who, object_t *exit_ob);

#endif /* ifndef __MOVE_H */

#ifndef __PETS_H
#define __PETS_H

#define MAX_PETS 2      /* Maximum number of pets at any time */
#define MAX_PERMAPETS 2 /* Maximum number of non-temporary pets */

#define PET_VALID(pet_ol, _owner_) \
    (OBJECT_VALID((pet_ol)->objlink.ob, (pet_ol)->id) && \
     (pet_ol)->objlink.ob->owner == (_owner_) && (pet_ol)->objlink.ob->owner_count == (_owner_)->count)

extern int  add_pet(object_t *owner, object_t *pet, int mode);
extern void terminate_all_pets(object_t *owner);
extern void save_all_pets(FILE *fp, object_t *owner, int flag);
extern void save_pet(object_t *pet);
extern void remove_all_pets(map_t *map);
extern void pets_follow_owner(object_t *owner);
extern void pet_follow_owner(object_t *pet);

#endif /* ifndef __PETS_H */
