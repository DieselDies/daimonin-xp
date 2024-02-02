%{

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
#include <global.h>
#include <loader.h>
#include <newserver.h>
#include <sproto.h>

#define YY_NO_UNPUT
#define YY_NO_TOP_STATE

/* got a stupid signedess problem in line
 * for ( n = 0; n < (size_t) max_size
 * because the missing (size_t) cast. If you experience
 * problems with this definition, disable this macro here,
 * flex will fallback to its original
 */
#ifdef LINUX
#define YY_INPUT(buf,result,max_size) \
    if ( YY_CURRENT_BUFFER_LVALUE->yy_is_interactive ) \
        { \
        int c = '*'; \
        size_t n; \
        for ( n = 0; n < (size_t) max_size && \
                 (c = getc( yyin )) != EOF && c != '\n'; ++n ) \
            buf[n] = (char) c; \
        if ( c == '\n' ) \
            buf[n++] = (char) c; \
        if ( c == EOF && ferror( yyin ) ) \
            YY_FATAL_ERROR( "input in flex scanner failed" ); \
        result = n; \
        } \
    else \
        { \
        errno=0; \
        while ( (result = fread(buf, 1, max_size, yyin))==0 && ferror(yyin)) \
            { \
            if( errno != EINTR) \
                { \
                YY_FATAL_ERROR( "input in flex scanner failed" ); \
                break; \
                } \
            errno=0; \
            clearerr(yyin); \
            } \
        }\
\
#else
#define YY_NO_UNISTD_H
#endif

#define YY_DECL int lex_load(object_t *op, int mapflags)
static char *yval();
static object_t *singularity;
static artifact_t *amask_art;

static void *cur_buffer; /* thats needed to track the used buffers for recursive calling */
static int object_load_flag;
static int msg_flag;
static char msgbuf[HUGE_BUF*5];

#define IVAL    atoi(yval())
#define FVAL    (float) atof(yval())

%}

LF    \x0A
CR    \x0D
NL    ({LF}|{CR}{LF}?)

S    [ \t]+.+{NL}?
WS    [ \t]*{NL}?

%x MESSAGE

/* Don't have to link with -lfl with this */
%option noyywrap

/* need yy_push_state, yy_pop_state */
%option stack

%%

%{
    /* Declare some local variables */
    int mpart = LL_NORMAL;
%}

^arch{S}         {     /* If op->arch has been set, then this new object
             * must be part of the inventory.  So process
             * appropriately.
             */
             /* i changed here copy_object() to copy_object() - we have no idea what with the
              * next commands to speed & speed_left - so its redundant and very likely a bug
              * to adjust here speed.
              */
            if (op->arch)
            {
                artifact_t *tmp_art;
                object_t *tmp = NULL;
                float old_sleft,old_speed;
                char *yv = yval();

                tmp=get_object();
                tmp_art = amask_art;
                amask_art = NULL;

                if ((tmp->arch = find_archetype(yv)))
                {
                    copy_object_data(&tmp->arch->clone,tmp);
                        strcpy(msgbuf, "");
                }
                else
                {
                    tmp = create_singularity(yv);
                    sprintf(msgbuf, ">>>>%s<<<<\n", yytext);
                    SHSTR_FREE_AND_ADD_STRING(tmp->msg, msgbuf); // possibly done twice
                }

                old_sleft = tmp->speed_left;
                old_speed = tmp->speed;
                lex_load(tmp, mapflags);

                /* If we mustn't (or fail to) insert tmp in op it's garbage so
                 * no need for any further processing. */
                if (!QUERY_FLAG(op, FLAG_NO_INVENTORY) &&
                    insert_ob_in_ob(tmp, op))
                {
                    amask_art = tmp_art;

                    /* we set here AND in load_object the material real values.
                       * we do: If item_quality == 0 AND material defines a base
                       * material, then use material_real to set quality & condition.
                       * So, we don't set it for floor or walls or some else objects
                       * were we don't need it.
                       */
                    if(tmp->material && !tmp->item_quality && tmp->material_real>=0)
                    {
                        tmp->item_quality = material_real[tmp->material_real].quality;
                    }

                    if (!tmp->item_condition)
                    {
                        tmp->item_condition = 100;
                    }

                    /* artificate the item */
                    if(amask_art)
                        give_artifact_abilities(tmp, amask_art);

                    if (tmp->type == CONTAINER) /* do some safety for containers */
                    {
                        tmp->attacked_by = NULL; /* used for containers as link to players viewing it */
                        tmp->attacked_by_count = 0;
                    }

                    if(tmp->inv && !QUERY_FLAG(tmp,FLAG_SYS_OBJECT))
                        tmp->carrying = sum_weight(tmp);            /* ensure right weight for inventories */
                    else
                        tmp->carrying = 0; /* sanity setting... this means too - NO double use of ->carrying! */

                    if (!(mapflags & MAP_STATUS_STYLE))
                    {
                        /* first adjust speed */
                        /* ok - ONLY change something when we
                         * a.) don't have fix set speed_left in the loading
                         * b.) we have negative speed
                         */
                        if(old_sleft==tmp->speed_left && tmp->speed<0.0f)
                        {
                            /* if we have now a negative speed - use default arch
                             * speed left for new random set
                             */
                            if(tmp->speed<0.0f)
                                tmp->speed_left=tmp->arch->clone.speed_left+(float)(RANDOM()%90)/100.0f;
                        }
                        if(tmp->speed)
                            update_ob_speed(tmp); /* kick it now on active list*/

                        if(object_initializers[tmp->type] != NULL)
                            object_initializers[tmp->type](tmp);

                        if (op->buffed && op->inv)
                        {
                            buff_fix_stats(op);
                        }
                    }
                }
            }
            /* This is the actual archetype definition then */
            else
            {
                op->arch=find_archetype(yval());
                if (op->arch)
                    copy_object_data(&op->arch->clone,op);
                else
                    singularity = create_singularity(yval());
                /* note: speed will handled in load_object() for this */
            }
            }

^object{S}        {    char *yv=yval();

            if (*yv=='\0') {
                LOG(llevError,"Object lacks name.\n");
                return LL_IGNORED;
            }
            if (op->arch!=NULL)
                        {
                SHSTR_FREE_AND_ADD_STRING(op->arch->name, yv);
                        }
            SHSTR_FREE_AND_ADD_STRING(op->name, yv);
            object_load_flag = 1; /* ok - now we know the pre speed values are valid */
            }

^msg{WS}        {    BEGIN( MESSAGE ); /*msgbuf[0]='\0';*/ msg_flag=0;}
<MESSAGE>^endmsg{WS} {    BEGIN( INITIAL );
                if (strlen(msgbuf) > HUGE_BUF-16 )
                    LOG(llevMapbug, "\n\tMAPBUG: SKIPPED msg/endmsg -> buffer overflow!! (obj: %s) %d (max allowed=%d)\n",
                                STRING_OBJ_NAME(op), (int)strlen(msgbuf), HUGE_BUF - 16);
                else
                {
                    SHSTR_FREE_AND_ADD_STRING(op->msg, msgbuf);
                }
                }
            /*<MESSAGE>.*        {if(msg_flag)strcat(msgbuf,"\n");msg_flag=1;strcat(msgbuf, yytext); }*/
<MESSAGE>.*{WS}    strcat(msgbuf, yytext);

^name{S}        {    char *yv=yval();
            if (*yv=='\0') LOG(llevError,"Name without val\n");
            else
                        {
                             SHSTR_FREE_AND_ADD_STRING(op->name, yv);

                            if (op->egomode > 0 &&
                                !op->egoname)
                            {
                                egoitem_old_to_new(op);
                            }
                        }
            }
^race{S}            {
                        SHSTR_FREE_AND_ADD_STRING(op->race,yval());
                    }
^slaying{S}         {
                        SHSTR_FREE_AND_ADD_STRING(op->slaying, yval());
                    }

^other_arch{S}        op->other_arch=find_archetype(yval());
^animation{S}        {
            if (strcmp (yval(), "NONE") == 0)
                op->animation_id = 0;
            else
                op->animation_id = find_animation (yval());
            }
^inv_animation{S}        {
            if (strcmp (yval(), "NONE") == 0)
                op->inv_animation_id = 0;
            else
                op->inv_animation_id = find_animation (yval());
            }

^object_int1{S}        op->enemy_count = IVAL;
^object_int2{S}        op->attacked_by_count = IVAL;
^object_int3{S}        op->owner_count = IVAL;
^last_heal{S}          op->last_heal = IVAL;
^\+last_heal{S}        op->last_heal += IVAL;
^\%last_heal{S}        op->last_heal += (int)(FVAL * op->last_heal);
^last_sp{S}            op->last_sp = IVAL;
^last_sp_add{S}        op->last_sp += IVAL;
^\+last_sp{S}          op->last_sp += IVAL;
^\%last_sp{S}          op->last_sp += (int)(FVAL * op->last_sp);
^last_grace{S}         op->last_grace = IVAL;
^\+last_grace{S}       op->last_grace += IVAL;
^\%last_grace{S}       op->last_grace += (int)(FVAL * op->last_grace);
^last_eat{S}           op->last_eat = IVAL;
^\+last_eat{S}         op->last_eat += IVAL;
^\%last_eat{S}         op->last_eat += (int)(FVAL * op->last_eat);
^speed{S}              op->speed = FVAL;
^\+speed{S}            op->speed += FVAL;
^\%speed{S}            op->speed += FVAL * op->speed;
^deflect_castable{S}   op->deflect_castable = IVAL;
^\+deflect_castable{S} op->deflect_castable += IVAL;
^\%deflect_castable{S} op->deflect_castable += (int)(FVAL * op->deflect_castable);
^deflect_missile{S}    op->deflect_missile = IVAL;
^\+deflect_missile{S}  op->deflect_missile += IVAL;
^\%deflect_missile{S}  op->deflect_missile += (int)(FVAL * op->deflect_missile);

^speed_left{S}         op->speed_left = FVAL;
^amask{S}        {
                    if(!(amask_art = find_artifact(yval())))
                        LOG(llevMapbug,"MAPBUG: amask->find_artifact(): unknown artifact %s.\n", STRING_SAFE(yval()));
                }
^face{S}        {
                    register int _face_ = FindFace(yval(), 0);
                    op->face = &new_faces[_face_ ];

                    if(!_face_)
                        LOG(llevMapbug,"MAPBUG: Object %s - can't find face %s.\n",
                            op->arch?(op->arch->name?op->arch->name:"<no arch name>"):"<no ->arch>",yval());
                }
^inv_face{S}    {
                    register int _face_ = FindFace(yval(), 0);
                    op->inv_face = &new_faces[_face_ ];

                    if(!_face_)
                        LOG(llevMapbug,"MAPBUG: Object %s - can't find inv_face %s.\n",
                            op->arch?(op->arch->name?op->arch->name:"<no arch name>"):"<no ->arch>",yval());
                }

^str{S}            op->stats.Str = IVAL;
^\+str{S}          op->stats.Str += IVAL;
^\%str{S}          op->stats.Str += (int)(FVAL * op->stats.Str);
^dex{S}            op->stats.Dex = IVAL;
^\+dex{S}          op->stats.Dex += IVAL;
^\%dex{S}          op->stats.Dex += (int)(FVAL * op->stats.Dex);
^con{S}            op->stats.Con = IVAL;
^\+con{S}          op->stats.Con += IVAL;
^\%con{S}          op->stats.Con += (int)(FVAL * op->stats.Con);
^wis{S}            op->stats.Wis = IVAL;
^\+wis{S}          op->stats.Wis += IVAL;
^\%wis{S}          op->stats.Wis += (int)(FVAL * op->stats.Wis);
^cha{S}            op->stats.Cha = IVAL;
^\+cha{S}          op->stats.Cha += IVAL;
^\%cha{S}          op->stats.Cha += (int)(FVAL * op->stats.Cha);
^int{S}            op->stats.Int = IVAL;
^\+int{S}          op->stats.Int += IVAL;
^\%int{S}          op->stats.Int += (int)(FVAL * op->stats.Int);
^pow{S}            op->stats.Pow = IVAL;
^\+pow{S}          op->stats.Pow += IVAL;
^\%pow{S}          op->stats.Pow += (int)(FVAL * op->stats.Pow);
^hp{S}             op->stats.hp = IVAL;
^\+hp{S}           op->stats.hp += IVAL;
^\%hp{S}           op->stats.hp += (int)(FVAL * op->stats.hp);
^maxhp{S}          op->stats.maxhp = IVAL;
^\+maxhp{S}        op->stats.maxhp += IVAL;
^\%maxhp{S}        op->stats.maxhp += (int)(FVAL * op->stats.maxhp);
^sp{S}             op->stats.sp = IVAL;
^\+sp{S}           op->stats.sp += IVAL;
^\%sp{S}           op->stats.sp += (int)(FVAL * op->stats.sp);
^maxsp{S}          op->stats.maxsp = IVAL;
^\+maxsp{S}        op->stats.maxsp += IVAL;
^\%maxsp{S}        op->stats.maxsp += (int)(FVAL * op->stats.maxsp);
^grace{S}          op->stats.grace = IVAL;
^\+grace{S}        op->stats.grace += IVAL;
^\%grace{S}        op->stats.grace += (int)(FVAL * op->stats.grace);
^maxgrace{S}       op->stats.maxgrace = IVAL;
^\+maxgrace{S}     op->stats.maxgrace += IVAL;
^\%maxgrace{S}     op->stats.maxgrace += (int)(FVAL * op->stats.maxgrace);
^exp{S}            op->stats.exp = atol(yval());
^\+exp{S}          op->stats.exp += atol(yval());
^\%exp{S}          op->stats.exp += (long)(FVAL * op->stats.exp);
^food{S}           op->stats.food = IVAL;
^\+food{S}         op->stats.food += IVAL;
^\%food{S}         op->stats.food += (int)(FVAL * op->stats.food);
^dam{S}            op->stats.dam = IVAL;
^dam_add{S}        op->stats.dam += IVAL;
^\+dam{S}          op->stats.dam += IVAL;
^\%dam{S}          op->stats.dam += (int)(FVAL * op->stats.dam);
^wc{S}             op->stats.wc = IVAL;
^wc_add{S}         op->stats.wc += IVAL;
^\+wc{S}           op->stats.wc += IVAL;
^\%wc{S}           op->stats.wc += (int)(FVAL * op->stats.wc);
^ac{S}             op->stats.ac = IVAL;
^ac_add{S}         op->stats.ac += IVAL;
^\+ac{S}           op->stats.ac += IVAL;
^\%ac{S}           op->stats.ac += (int)(FVAL * op->stats.ac);
^thac0{S}          op->stats.thac0 = IVAL;
^\+thac0{S}        op->stats.thac0 += IVAL;
^\%thac0{S}        op->stats.thac0 += (int)(FVAL * op->stats.thac0);
^thacm{S}          op->stats.thacm = IVAL;
^\+thacm{S}           op->stats.thacm += IVAL;
^\%thacm{S}           op->stats.thacm += (int)(FVAL * op->stats.thacm);

^x{S}        {op->x = IVAL;
#ifdef POSITION_DEBUG
op->ox= op->x;
#endif
}
^y{S}        {op->y = IVAL;
#ifdef POSITION_DEBUG
op->oy= op->y;
#endif
}
^z{S}        {
#ifdef USE_TILESTRETCHER
op->z = IVAL;
#ifdef POSITION_DEBUG
op->oz= op->z;
#endif
#endif
}
^can_stack{S}                {
                        if (IVAL && !op->nrof)
                            op->nrof = 1;
                        SET_OR_CLEAR_FLAG(op, FLAG_CAN_STACK, IVAL);
                    }
^max_buffs{S}               op->max_buffs = IVAL;
^buffed{S}                    op->buffed = IVAL;
^nrof{S}                    op->nrof= atol(yval());
^level{S}                    op->level = IVAL;
^direction{S}                op->facing=op->anim_last_facing =op->direction = (IVAL%9);
^type{S}                    op->type = IVAL;
^material{S}                op->material = IVAL;
^value{S}                    op->value = atoll(yval());
^weight{S}                    op->weight = atol(yval());
^path_attuned{S}            op->path_attuned = IVAL;
^path_repelled{S}            op->path_repelled = IVAL;
^path_denied{S}                op->path_denied = IVAL;
^magic{S}                    op->magic = IVAL;
^state{S}                    op->state = IVAL;
^layer{S}                    op->layer = IVAL;
^ego{S} {
    /* deprecated, use egomode */
    if (op->egomode == 0 &&
        IVAL != 0)
    {
        op->egomode = EGOITEM_MODE_UNBOUND;
    }
}
^egobound{S} {
    /* deprecated, use egomode */
    if (op->egomode <= 0 &&
        IVAL != 0)
    {
        op->egomode = EGOITEM_MODE_PLAYER;

        if (op->name &&
            !op->egoname)
        {
            egoitem_old_to_new(op);
        }
    }
}
^egoclan{S} {
    /* deprecated, use egomode */
    if (IVAL != 0)
    {
        op->egomode = EGOITEM_MODE_CLAN;
    }
}
^egomode{S}                op->egomode = IVAL;
^egoname{S}                    {
                                    SHSTR_FREE_AND_ADD_STRING(op->egoname, yval());
                                }
^egolock{S}                SET_OR_CLEAR_FLAG(op, FLAG_EGOLOCK, IVAL);
^no_inv{S}                    SET_OR_CLEAR_FLAG(op, FLAG_NO_INVENTORY, IVAL);
^door_closed{S}                SET_OR_CLEAR_FLAG(op, FLAG_DOOR_CLOSED, IVAL);
^one_drop{S}                SET_OR_CLEAR_FLAG(op, FLAG_ONE_DROP, IVAL);
^is_traped{S}                SET_OR_CLEAR_FLAG(op, FLAG_IS_TRAPED, IVAL);
^quest_item{S}                SET_OR_CLEAR_FLAG(op, FLAG_QUEST_ITEM, IVAL);
^player_only{S}                SET_OR_CLEAR_FLAG(op, FLAG_PLAYER_ONLY, IVAL);
^is_named{S}                SET_OR_CLEAR_FLAG(op, FLAG_IS_NAMED, IVAL);
^is_aged{S}                    SET_OR_CLEAR_FLAG(op, FLAG_IS_AGED, IVAL);
^unidentifiable{S} SET_OR_CLEAR_FLAG(op, FLAG_UNIDENTIFIABLE, IVAL);
^is_magical{S}     SET_OR_CLEAR_FLAG(op, FLAG_IS_MAGICAL, IVAL);
^known_magical{S}  SET_OR_CLEAR_FLAG(op, FLAG_KNOWN_MAGICAL, IVAL);
^cursed{S}         SET_OR_CLEAR_FLAG(op, FLAG_CURSED, IVAL);
^damned{S}         SET_OR_CLEAR_FLAG(op, FLAG_DAMNED, IVAL);
^cursed_perm{S}    {
    SET_OR_CLEAR_FLAG(op, FLAG_PERM_CURSED, IVAL);
    if (IVAL != 0)
    {
        SET_FLAG(op, FLAG_CURSED);
    }
}
^damned_perm{S}    {
    SET_OR_CLEAR_FLAG(op, FLAG_PERM_DAMNED, IVAL);
    if (IVAL != 0)
    {
        SET_FLAG(op, FLAG_DAMNED);
    }
}
^known_cursed{S}   SET_OR_CLEAR_FLAG(op, FLAG_KNOWN_CURSED, IVAL);
^identified{S}     SET_OR_CLEAR_FLAG(op, FLAG_IDENTIFIED, IVAL);
^sys_object{S}     {
    /* FIXME: All system objects should be unidentifiable but these are (and
     * must be) distinct flags. Eventually I will add 'unidentifiable 1' as
     * appropriate to arches, etc. But for now this will do.
     *
     * -- Smacky 20200816 */
    if (IVAL != 0)
    {
        SET_FLAG(op, FLAG_SYS_OBJECT);
        SET_FLAG(op, FLAG_UNIDENTIFIABLE);
    }
    else
    {
        CLEAR_FLAG(op, FLAG_SYS_OBJECT);
    }
}
^is_thrown{S}                SET_OR_CLEAR_FLAG(op, FLAG_IS_THROWN, IVAL);
^was_reflected{S}            SET_OR_CLEAR_FLAG(op, FLAG_WAS_REFLECTED, IVAL);
^is_assassin{S}                SET_OR_CLEAR_FLAG(op, FLAG_IS_ASSASSINATION, IVAL);
^is_missile{S}                SET_OR_CLEAR_FLAG(op, FLAG_IS_MISSILE, IVAL);
^see_invisible{S}            SET_OR_CLEAR_FLAG(op, FLAG_SEE_INVISIBLE, IVAL);
^make_invisible{S}            SET_OR_CLEAR_FLAG(op, FLAG_MAKE_INVISIBLE, IVAL);
^make_ethereal{S}            SET_OR_CLEAR_FLAG(op, FLAG_MAKE_ETHEREAL, IVAL);
^can_roll{S}                 SET_OR_CLEAR_FLAG(op, FLAG_CAN_ROLL, IVAL);
^obscuresview{S}            SET_OR_CLEAR_FLAG(op, FLAG_OBSCURESVIEW, IVAL);
^is_turnable{S}                SET_OR_CLEAR_FLAG(op, FLAG_IS_TURNABLE, IVAL);
^is_used_up{S}                SET_OR_CLEAR_FLAG(op, FLAG_IS_USED_UP, IVAL);
^is_invisible{S}            SET_OR_CLEAR_FLAG(op, FLAG_IS_INVISIBLE, IVAL);
^alive{S}          {
    /* deprecated, use sentient */
    SET_OR_CLEAR_FLAG(op, FLAG_SENTIENT, IVAL);
}
^sentient{S}       {
    SET_OR_CLEAR_FLAG(op, FLAG_SENTIENT, IVAL);
}
^applied{S}                    SET_OR_CLEAR_FLAG(op, FLAG_APPLIED, IVAL);
^unpaid{S}                    SET_OR_CLEAR_FLAG(op, FLAG_UNPAID, IVAL);
^no_pick{S}                    SET_OR_CLEAR_FLAG(op, FLAG_NO_PICK, IVAL);
^no_pass{S}                    SET_OR_CLEAR_FLAG(op, FLAG_NO_PASS, IVAL);
^no_teleport{S}                SET_OR_CLEAR_FLAG(op, FLAG_NO_TELEPORT, IVAL);
^corpse{S}                    SET_OR_CLEAR_FLAG(op, FLAG_CORPSE, IVAL);
^corpse_forced{S}            SET_OR_CLEAR_FLAG(op, FLAG_CORPSE_FORCED, IVAL);

^walk_on{S}                    SET_OR_CLEAR_FLAG(op, FLAG_WALK_ON, IVAL);
^walk_off{S}                SET_OR_CLEAR_FLAG(op, FLAG_WALK_OFF, IVAL);
^fly_on{S}                    SET_OR_CLEAR_FLAG(op, FLAG_FLY_ON, IVAL);
^fly_off{S}                    SET_OR_CLEAR_FLAG(op, FLAG_FLY_OFF, IVAL);
^is_animated{S}                {
                                SET_OR_CLEAR_FLAG(op, FLAG_ANIMATE, IVAL);
                                /*SET_FLAG(op,FLAG_CLIENT_SENT);*/ /* we using this flag for debugging - ignore */
                            }
^flying{S}                    SET_OR_CLEAR_FLAG(op, FLAG_FLYING, IVAL);
^levitate{S}                SET_OR_CLEAR_FLAG(op, FLAG_LEVITATE, IVAL);
^no_attack{S}                SET_OR_CLEAR_FLAG(op, FLAG_NO_ATTACK, IVAL);
^invulnerable{S}            SET_OR_CLEAR_FLAG(op, FLAG_INVULNERABLE, IVAL);
^friendly{S}                SET_OR_CLEAR_FLAG(op, FLAG_FRIENDLY, IVAL);
^reflecting{S}        SET_OR_CLEAR_FLAG(op, FLAG_REFLECTING, IVAL);
^changing{S}         SET_OR_CLEAR_FLAG(op, FLAG_CHANGING, IVAL);
^splitting{S}        SET_OR_CLEAR_FLAG(op, FLAG_SPLITTING, IVAL);
^hitback{S}          SET_OR_CLEAR_FLAG(op, FLAG_HITBACK, IVAL);
^allowsview{S}        SET_OR_CLEAR_FLAG(op, FLAG_ALLOWSVIEW, IVAL);
^blocksview{S}        SET_OR_CLEAR_FLAG(op, FLAG_BLOCKSVIEW, IVAL);
^undead{S}          SET_OR_CLEAR_FLAG(op, FLAG_UNDEAD, IVAL);
^scared{S}          SET_OR_CLEAR_FLAG(op, FLAG_SCARED, IVAL);
^surrendered{S}      SET_OR_CLEAR_FLAG(op, FLAG_SURRENDERED, IVAL);
^unaggressive{S}    SET_OR_CLEAR_FLAG(op, FLAG_UNAGGRESSIVE, IVAL);
^reflect_missile{S} SET_OR_CLEAR_FLAG(op, FLAG_REFL_MISSILE, IVAL); // Deprecated, use can_reflect_missile
^reflect_spell{S}   SET_OR_CLEAR_FLAG(op, FLAG_REFL_CASTABLE, IVAL); // Deprecated, use can_reflect_castable
^can_reflect_spell{S}   SET_OR_CLEAR_FLAG(op, FLAG_REFL_CASTABLE, IVAL); // Deprecated, use can_reflect_castable
^can_reflect_missile{S} SET_OR_CLEAR_FLAG(op, FLAG_REFL_MISSILE, IVAL);
^can_reflect_castable{S}   SET_OR_CLEAR_FLAG(op, FLAG_REFL_CASTABLE, IVAL);
^use_dmg_info{S}    SET_OR_CLEAR_FLAG(op, FLAG_USE_DMG_INFO, IVAL);
^no_spells{S}         SET_OR_CLEAR_FLAG(op, FLAG_NO_SPELLS, IVAL);
^no_prayers{S}         SET_OR_CLEAR_FLAG(op, FLAG_NO_PRAYERS, IVAL);
^no_fix_player{S}   SET_OR_CLEAR_FLAG(op, FLAG_NO_FIX_PLAYER, IVAL);
^tear_down{S}        SET_OR_CLEAR_FLAG(op, FLAG_TEAR_DOWN, IVAL);
^run_away{S}        op->run_away = IVAL;
^pass_thru{S}        SET_OR_CLEAR_FLAG(op, FLAG_PASS_THRU, IVAL);
^pass_ethereal{S}        SET_OR_CLEAR_FLAG(op, FLAG_PASS_ETHEREAL, IVAL);
^can_pass_thru{S}   SET_OR_CLEAR_FLAG(op, FLAG_CAN_PASS_THRU, IVAL);
^anim_speed{S}        op->anim_speed = IVAL;
^container{S}        op->weight_limit = IVAL;
^no_drop{S}        SET_OR_CLEAR_FLAG(op, FLAG_NO_DROP, IVAL);
^is_ethereal{S}            SET_OR_CLEAR_FLAG(op, FLAG_IS_ETHEREAL, IVAL);
^can_open_door{S}        SET_OR_CLEAR_FLAG(op, FLAG_CAN_OPEN_DOOR, IVAL);
^has_ready_bow{S}        SET_OR_CLEAR_FLAG(op, FLAG_READY_BOW, IVAL);
^has_ready_spell{S}        SET_OR_CLEAR_FLAG(op, FLAG_READY_SPELL, IVAL);
^can_use_armour{S}        SET_OR_CLEAR_FLAG(op, FLAG_USE_ARMOUR, IVAL);
^can_use_weapon{S}        SET_OR_CLEAR_FLAG(op, FLAG_USE_WEAPON, IVAL);
^can_use_ring{S}        SET_OR_CLEAR_FLAG(op, FLAG_USE_RING, IVAL);
^xrays{S}        SET_OR_CLEAR_FLAG(op, FLAG_XRAYS, IVAL);
^no_save{S}            SET_OR_CLEAR_FLAG(op, FLAG_NO_SAVE, IVAL);
^is_male{S}           SET_OR_CLEAR_FLAG(op, FLAG_IS_MALE, IVAL);
^is_female{S}       SET_OR_CLEAR_FLAG(op, FLAG_IS_FEMALE, IVAL);
^is_evil{S}           SET_OR_CLEAR_FLAG(op, FLAG_IS_EVIL, IVAL);
^is_good{S}           SET_OR_CLEAR_FLAG(op, FLAG_IS_GOOD, IVAL);
^is_neutral{S}       SET_OR_CLEAR_FLAG(op, FLAG_IS_NEUTRAL, IVAL);
^lifesave{S}        SET_OR_CLEAR_FLAG(op, FLAG_LIFESAVE, IVAL);
^reg_f{S}            SET_OR_CLEAR_FLAG(op, FLAG_FIGHT_HPREG, IVAL);
^sleep{S}        {
            SET_OR_CLEAR_FLAG(op, FLAG_SLEEP, IVAL);
            /*(LOG(llevDebug," Warning: Object %s has sleep set in arch.\n",op->name);*/
            }
^stand_still{S}        SET_OR_CLEAR_FLAG(op, FLAG_STAND_STILL, IVAL);
^random_move{S}        SET_OR_CLEAR_FLAG(op, FLAG_RANDOM_MOVE, IVAL);
^only_attack{S}        SET_OR_CLEAR_FLAG(op, FLAG_ONLY_ATTACK, IVAL);
^berserk{S}        SET_OR_CLEAR_FLAG(op, FLAG_BERSERK, IVAL);
^is_donation{S}        SET_OR_CLEAR_FLAG(op, FLAG_DONATION_ITEM, IVAL);

    /* Start of various attacktypes */
^attack_impact{S}    op->attack[ATNR_IMPACT] = IVAL;
^attack_fire{S}        op->attack[ATNR_FIRE] = IVAL;
^attack_electricity{S}    op->attack[ATNR_ELECTRICITY] = IVAL;
^attack_cold{S}        op->attack[ATNR_COLD] = IVAL;
^attack_confusion{S}    op->attack[ATNR_CONFUSION] = IVAL;
^attack_acid{S}        op->attack[ATNR_ACID] = IVAL;
^attack_drain{S}    op->attack[ATNR_DRAIN] = IVAL;
^attack_weaponmagic{S}    op->attack[ATNR_WEAPONMAGIC] = IVAL;
^attack_poison{S}    op->attack[ATNR_POISON] = IVAL;
^attack_slow{S}        op->attack[ATNR_SLOW] = IVAL;
^attack_paralyze{S}    op->attack[ATNR_PARALYZE] = IVAL;
^attack_fear{S}        op->attack[ATNR_FEAR] = IVAL;
^attack_cancellation{S}    op->attack[ATNR_CANCELLATION] = IVAL;
^attack_depletion{S}    op->attack[ATNR_DEPLETION] = IVAL;
^attack_death{S}    op->attack[ATNR_DEATH] = IVAL;
^attack_chaos{S}    op->attack[ATNR_CHAOS] = IVAL;
^attack_countermagic{S}    op->attack[ATNR_COUNTERMAGIC] = IVAL;
^attack_godpower{S}    op->attack[ATNR_GODPOWER] = IVAL;
^attack_internal{S}    op->attack[ATNR_INTERNAL] = IVAL;
^attack_lifesteal{S}    op->attack[ATNR_LIFESTEAL] = IVAL;
^attack_slash{S}    op->attack[ATNR_SLASH] = IVAL;
^attack_cleave{S}    op->attack[ATNR_CLEAVE] = IVAL;
^attack_pierce{S}    op->attack[ATNR_PIERCE] = IVAL;
^attack_nether{S}    op->attack[ATNR_NETHER] = IVAL;
^attack_sonic{S}    op->attack[ATNR_SONIC] = IVAL;
^attack_psionic{S}    op->attack[ATNR_PSIONIC] = IVAL;
^attack_light{S}    op->attack[ATNR_LIGHT] = IVAL;
^attack_channelling{S}    op->attack[ATNR_CHANNELLING] = IVAL;
^attack_aether{S}    op->attack[ATNR_AETHER] = IVAL;
^attack_snare{S}        op->attack[ATNR_SNARE] = IVAL;
^attack_shadow{S}        op->attack[ATNR_SHADOW] = IVAL;
^attack_corruption{S}    op->attack[ATNR_CORRUPTION] = IVAL;

^\+attack_impact{S}    op->attack[ATNR_IMPACT] += IVAL;
^\+attack_fire{S}        op->attack[ATNR_FIRE] += IVAL;
^\+attack_electricity{S}    op->attack[ATNR_ELECTRICITY] += IVAL;
^\+attack_cold{S}        op->attack[ATNR_COLD] += IVAL;
^\+attack_confusion{S}    op->attack[ATNR_CONFUSION] += IVAL;
^\+attack_acid{S}        op->attack[ATNR_ACID] += IVAL;
^\+attack_drain{S}    op->attack[ATNR_DRAIN] += IVAL;
^\+attack_weaponmagic{S}    op->attack[ATNR_WEAPONMAGIC] += IVAL;
^\+attack_poison{S}    op->attack[ATNR_POISON] += IVAL;
^\+attack_slow{S}        op->attack[ATNR_SLOW] += IVAL;
^\+attack_paralyze{S}    op->attack[ATNR_PARALYZE] += IVAL;
^\+attack_fear{S}        op->attack[ATNR_FEAR] += IVAL;
^\+attack_cancellation{S}    op->attack[ATNR_CANCELLATION] += IVAL;
^\+attack_depletion{S}    op->attack[ATNR_DEPLETION] += IVAL;
^\+attack_death{S}    op->attack[ATNR_DEATH] += IVAL;
^\+attack_chaos{S}    op->attack[ATNR_CHAOS] += IVAL;
^\+attack_countermagic{S}    op->attack[ATNR_COUNTERMAGIC] += IVAL;
^\+attack_godpower{S}    op->attack[ATNR_GODPOWER] += IVAL;
^\+attack_internal{S}    op->attack[ATNR_INTERNAL] += IVAL;
^\+attack_lifesteal{S}    op->attack[ATNR_LIFESTEAL] += IVAL;
^\+attack_slash{S}    op->attack[ATNR_SLASH] += IVAL;
^\+attack_cleave{S}    op->attack[ATNR_CLEAVE] += IVAL;
^\+attack_pierce{S}    op->attack[ATNR_PIERCE] += IVAL;
^\+attack_nether{S}    op->attack[ATNR_NETHER] += IVAL;
^\+attack_sonic{S}    op->attack[ATNR_SONIC] += IVAL;
^\+attack_psionic{S}    op->attack[ATNR_PSIONIC] += IVAL;
^\+attack_light{S}    op->attack[ATNR_LIGHT] += IVAL;
^\+attack_channelling{S}    op->attack[ATNR_CHANNELLING] += IVAL;
^\+attack_aether{S}    op->attack[ATNR_AETHER] += IVAL;
^\+attack_snare{S}        op->attack[ATNR_SNARE] += IVAL;
^\+attack_shadow{S}        op->attack[ATNR_SHADOW] += IVAL;
^\+attack_corruption{S}    op->attack[ATNR_CORRUPTION] += IVAL;

    /* Start of various resisttypes */
^resist_impact{S}    op->resist[ATNR_IMPACT] = IVAL;
^resist_fire{S}        op->resist[ATNR_FIRE] = IVAL;
^resist_electricity{S}    op->resist[ATNR_ELECTRICITY] = IVAL;
^resist_cold{S}        op->resist[ATNR_COLD] = IVAL;
^resist_confusion{S}    op->resist[ATNR_CONFUSION] = IVAL;
^resist_acid{S}        op->resist[ATNR_ACID] = IVAL;
^resist_drain{S}    op->resist[ATNR_DRAIN] = IVAL;
^resist_weaponmagic{S}    op->resist[ATNR_WEAPONMAGIC] = IVAL;
^resist_poison{S}    op->resist[ATNR_POISON] = IVAL;
^resist_slow{S}        op->resist[ATNR_SLOW] = IVAL;
^resist_paralyze{S}    op->resist[ATNR_PARALYZE] = IVAL;
^resist_fear{S}        op->resist[ATNR_FEAR] = IVAL;
^resist_cancellation{S}    op->resist[ATNR_CANCELLATION] = IVAL;
^resist_depletion{S}    op->resist[ATNR_DEPLETION] = IVAL;
^resist_death{S}    op->resist[ATNR_DEATH] = IVAL;
^resist_chaos{S}    op->resist[ATNR_CHAOS] = IVAL;
^resist_countermagic{S}    op->resist[ATNR_COUNTERMAGIC] = IVAL;
^resist_godpower{S}    op->resist[ATNR_GODPOWER] = IVAL;
^resist_internal{S}    op->resist[ATNR_INTERNAL] = IVAL;
^resist_lifesteal{S}    op->resist[ATNR_LIFESTEAL] = IVAL;
^resist_slash{S}    op->resist[ATNR_SLASH] = IVAL;
^resist_cleave{S}    op->resist[ATNR_CLEAVE] = IVAL;
^resist_pierce{S}    op->resist[ATNR_PIERCE] = IVAL;
^resist_nether{S}    op->resist[ATNR_NETHER] = IVAL;
^resist_sonic{S}    op->resist[ATNR_SONIC] = IVAL;
^resist_psionic{S}    op->resist[ATNR_PSIONIC] = IVAL;
^resist_light{S}    op->resist[ATNR_LIGHT] = IVAL;
^resist_channelling{S}    op->resist[ATNR_CHANNELLING] = IVAL;
^resist_aether{S}    op->resist[ATNR_AETHER] = IVAL;
^resist_shadow{S}    op->resist[ATNR_SHADOW] = IVAL;
^resist_snare{S}        op->resist[ATNR_SNARE] = IVAL;
^resist_corruption{S}    op->resist[ATNR_CORRUPTION] = IVAL;

^\+resist_impact{S}    op->resist[ATNR_IMPACT] += IVAL;
^\+resist_fire{S}        op->resist[ATNR_FIRE] += IVAL;
^\+resist_electricity{S}    op->resist[ATNR_ELECTRICITY] += IVAL;
^\+resist_cold{S}        op->resist[ATNR_COLD] += IVAL;
^\+resist_confusion{S}    op->resist[ATNR_CONFUSION] += IVAL;
^\+resist_acid{S}        op->resist[ATNR_ACID] += IVAL;
^\+resist_drain{S}    op->resist[ATNR_DRAIN] += IVAL;
^\+resist_weaponmagic{S}    op->resist[ATNR_WEAPONMAGIC] += IVAL;
^\+resist_poison{S}    op->resist[ATNR_POISON] += IVAL;
^\+resist_slow{S}        op->resist[ATNR_SLOW] += IVAL;
^\+resist_paralyze{S}    op->resist[ATNR_PARALYZE] += IVAL;
^\+resist_fear{S}        op->resist[ATNR_FEAR] += IVAL;
^\+resist_cancellation{S}    op->resist[ATNR_CANCELLATION] += IVAL;
^\+resist_depletion{S}    op->resist[ATNR_DEPLETION] += IVAL;
^\+resist_death{S}    op->resist[ATNR_DEATH] += IVAL;
^\+resist_chaos{S}    op->resist[ATNR_CHAOS] += IVAL;
^\+resist_countermagic{S}    op->resist[ATNR_COUNTERMAGIC] += IVAL;
^\+resist_godpower{S}    op->resist[ATNR_GODPOWER] += IVAL;
^\+resist_internal{S}    op->resist[ATNR_INTERNAL] += IVAL;
^\+resist_lifesteal{S}    op->resist[ATNR_LIFESTEAL] += IVAL;
^\+resist_slash{S}    op->resist[ATNR_SLASH] += IVAL;
^\+resist_cleave{S}    op->resist[ATNR_CLEAVE] += IVAL;
^\+resist_pierce{S}    op->resist[ATNR_PIERCE] += IVAL;
^\+resist_nether{S}    op->resist[ATNR_NETHER] += IVAL;
^\+resist_sonic{S}    op->resist[ATNR_SONIC] += IVAL;
^\+resist_psionic{S}    op->resist[ATNR_PSIONIC] += IVAL;
^\+resist_light{S}    op->resist[ATNR_LIGHT] += IVAL;
^\+resist_channelling{S}    op->resist[ATNR_CHANNELLING] += IVAL;
^\+resist_aether{S}    op->resist[ATNR_AETHER] += IVAL;
^\+resist_shadow{S}    op->resist[ATNR_SHADOW] += IVAL;
^\+resist_snare{S}        op->resist[ATNR_SNARE] += IVAL;
^\+resist_corruption{S}    op->resist[ATNR_CORRUPTION] += IVAL;

^confused{S}        SET_OR_CLEAR_FLAG(op, FLAG_CONFUSED, IVAL);
^paralyzed{S}        SET_OR_CLEAR_FLAG(op, FLAG_PARALYZED, IVAL);
^feared{S}            SET_OR_CLEAR_FLAG(op, FLAG_FEARED, IVAL);
^rooted{S}            SET_OR_CLEAR_FLAG(op, FLAG_ROOTED, IVAL);
^slowed{S}            SET_OR_CLEAR_FLAG(op, FLAG_SLOWED, IVAL);
^no_send{S}        SET_OR_CLEAR_FLAG(op, FLAG_NO_SEND, IVAL);
^stealth{S}            SET_OR_CLEAR_FLAG(op, FLAG_STEALTH, IVAL);
^connected{S}        add_button_links(op, op->map, yval());
^see_anywhere{S}    SET_OR_CLEAR_FLAG(op, FLAG_SEE_ANYWHERE, IVAL);
^been_applied{S}    SET_OR_CLEAR_FLAG(op, FLAG_BEEN_APPLIED, IVAL);
^title{S}        {    char *y=yval();
            if (*y=='\0') LOG(llevMapbug,"MAPBUG: loader(): Title without value. op=%s\n", STRING_OBJ_NAME(op));
            else
                        {
                            SHSTR_FREE_AND_ADD_STRING(op->title, y);
                        }
            }
^inv_locked{S}        SET_OR_CLEAR_FLAG(op, FLAG_INV_LOCKED, IVAL);
^is_wooded{S}        SET_OR_CLEAR_FLAG(op, FLAG_IS_WOODED, IVAL);
^is_hilly{S}        SET_OR_CLEAR_FLAG(op, FLAG_IS_HILLY, IVAL);
^has_ready_weapon{S}    SET_OR_CLEAR_FLAG(op, FLAG_READY_WEAPON, IVAL); /* internal player only flag */
^glow_radius{S}        op->glow_radius = IVAL;
^is_blind{S}        SET_OR_CLEAR_FLAG(op, FLAG_BLIND, IVAL);
^can_see_in_dark{S}    SET_OR_CLEAR_FLAG(op, FLAG_SEE_IN_DARK, IVAL);
^is_cauldron{S}        SET_OR_CLEAR_FLAG(op, FLAG_IS_CAULDRON, IVAL);
^randomitems{S}        op->randomitems = link_treasurelists(NULL, yval(), OBJLNK_FLAG_REF);
^\+randomitems{S}      op->randomitems = link_treasurelists(op->randomitems, yval(), OBJLNK_FLAG_REF);
^abilities{S}          op->abilities = link_treasurelists(NULL, yval(), OBJLNK_FLAG_REF);
^\+abilities{S}        op->abilities = link_treasurelists(op->abilities, yval(), OBJLNK_FLAG_REF);
^masks{S}              op->masks = load_mask_list(yval());
^is_dust{S}        SET_OR_CLEAR_FLAG(op, FLAG_DUST, IVAL);
^no_steal{S}        SET_OR_CLEAR_FLAG(op, FLAG_NO_STEAL, IVAL);
^one_hit{S}        SET_OR_CLEAR_FLAG(op, FLAG_ONE_HIT, IVAL);

^proof_phy{S}        SET_OR_CLEAR_FLAG(op, FLAG_PROOF_PHYSICAL, IVAL);
^proof_ele{S}        SET_OR_CLEAR_FLAG(op, FLAG_PROOF_ELEMENTAL, IVAL);
^proof_mag{S}        SET_OR_CLEAR_FLAG(op, FLAG_PROOF_MAGICAL, IVAL);
^proof_sph{S}        SET_OR_CLEAR_FLAG(op, FLAG_PROOF_SPHERICAL, IVAL);


^editor_folder{S}    { }
^sub_type{S} {
    /* deprecated, use subtype */
    op->subtype = IVAL;
}
^subtype{S}        op->subtype = IVAL;
^terrain_flag{S}    op->terrain_flag = IVAL;
^terrain_type{S}    op->terrain_type = IVAL;
^block_movement{S}    op->block_movement = IVAL;
^item_quality{S}    op->item_quality = IVAL;
^item_condition{S}    op->item_condition = IVAL;
^item_race{S}        op->item_race = IVAL;
^item_skill{S}        op->item_skill = IVAL;
^item_level{S}        op->item_level = IVAL;
^item_level_art{S}    { /* artifact list token - NEVER USE IN REAL ARCHES OR MAPS */
                    int ival_tmp = IVAL;
                    /* when we have a artifact which has a min. use level of 10
                     * but we give it a mithril armour of default use level 50,
                     * we will create artifact mithril armour usable for level 10!
                     * this command prevent it
                     */
                    if(ival_tmp <=0 ) /* this is forcing the value! */
                        op->item_level = -ival_tmp;
                    else if(ival_tmp >op->item_level)
                        op->item_level = ival_tmp;
                    }
^material_real{S}    op->material_real = IVAL;
^mpart_id{S}        op->quick_pos |= (((char)IVAL)<<4);
^mpart_nr{S}        op->quick_pos |= (char)IVAL;
^weapon_speed{S}    {
                        op->weapon_speed = FVAL;
                        op->weapon_speed_left = 0;
                    }

^more{WS} {
    /* mpart is by default LL_NORMAL and indicates that the parsed object is a
     * singlepart. The 'more' keyword changes this to LL_MORE and indicates
     * that the parsed object is a multipart. */
    mpart = LL_MORE;
}
^end{WS} {
    if(amask_art)
    {
        give_artifact_abilities(op, amask_art);
    }

    /* A full object has been successfully parsed (TODO: actually it's not
     * this trivial) so return. */
    return mpart;
}

<*>(^{WS})|{NL}    {/* ignore empty lines, newlines we don't do above */}
#.*{NL}            {}

<<EOF>> return LL_EOF;

.* {
    /* Unrecognized patterns are logged because it's useful info and might
     * indicate a content bug, but no further action is taken because -- with
     * a little care -- this is a legitimate way to progress the lexicon. */
    LOG(llevInfo, "INFO:: lex_load(): Unrecognized string (%s)\n",
        yytext);
}

%%

/* Our save file syntax is very simple, so we can use a very simple
 * processing mechanism here instead using something like bison
 * This skips over the space and returns the value, or "" if no value
 * is found.  Modified 4/26/2000 to also strip spaces at end of
 * line
 */
static char *yval()
{
    static char *em="";
    char *cp,*end;

    /* First skip over start of line, like animation or name */
   for (cp=yytext; *cp!=' '; cp++) {
    if (*cp=='\0') {
        return em;
    }
   }

    /* Skip over whitespace */
    for (; *cp==' '; cp++) {
    if (*cp=='\0') {
        return em;
    }
    }
    /* Got last character before null and strip
     * off tailing whitespace
     */
    for (end=cp+strlen(cp)-1; *end==' ' || *end == 0x0A || *end==0x0D; end--) {
    if (end==cp) return em;
    *end='\0';
    }
    return cp;
}

/* buffer functions - needed to make load_object()
 * recursive save.
 */
void delete_loader_buffer(void *buffer)
{
    if(buffer)
        yy_delete_buffer(buffer);
    else
        yy_delete_buffer(YY_CURRENT_BUFFER);
    cur_buffer = NULL;
}

void *create_loader_buffer(void *fp)
{
    cur_buffer = yy_create_buffer(fp, YY_BUF_SIZE);
    yy_switch_to_buffer(cur_buffer);
    return cur_buffer;
}


/*
 * Loads an object from the given file-pointer.
 * Variables will be read and parsed and patched into the object
 * until the string "end" is reached, or the end of the file.
 *
 * bufstat is used to determine various file attributes:
 *  LO_REPEAT (0): We are reading from the same buffer as the last call.
 *  LO_LINEMODE (1): file that is being read from is multi purpose (ie, other functions
 *    will also be reading from this (treasure file, artifacts.)
 *  LO_NEWFILE (2): disabled
 *  LO_NOREAD (3): disabled
 *  LO_MEMORYMODE (4): read from a memory buffer instead of a file.
 */
/* load_object() is now recursive safe - this kind of call can happens when a multi
 * arch is expanded after loading in a map and out_of_map() triggers a map loading for
 * parts in a different map. Because we don't need any order of objects when we load a map,
 * this will work fine.
 * Note: load_object can be called with fp = FILE * and fp = char * - so we have here void used
 */
int load_object(void *fp, object_t *op, void *mybuffer, int bufstate, int mapflags) {
    int retval = 0;
    float old_speed, old_sleft;
    char inbuf[MEDIUM_BUF];

    /* note: at this point we have perhaps a "arch" parse or a "object"
     * parse - we don't know. "arch" parse means, arches are loaded - we
     * hit a arch command and pre-load our object data - then we go on and
     * parse the difference in. If we hit a "object" command, we had outside
     * this function pre-loaded the arch. in the first case, the next 2
     * values are undefined - in the last case, these values are the arch
     * pre sets. We need to track this down to adjust for the "real ingame"
     * object the right speed & speed_left.
     */
    singularity = NULL;
    amask_art = NULL;
    old_speed=op->speed;
    old_sleft=op->speed_left;
    object_load_flag = 0; /* we assume a "arch" load as default */

    *msgbuf='\0';

    if (bufstate==LO_REPEAT)
    {
        if(cur_buffer != mybuffer) /* be sure we work on the right buffer */
        {
            cur_buffer = mybuffer;
            yy_switch_to_buffer(mybuffer);
        }
        retval=lex_load(op, mapflags);
    }
    else if (bufstate==LO_MEMORYMODE)
    {
        char *strptr = (char*)fp;
        YY_BUFFER_STATE  yybufstate;
        int lcount=0;
        object_load_flag = 1; /* we are object load but object is not called */
        while (1) /* we can be sure this will work - InitArtifact has tested this before */
        {
            strptr +=lcount;
            lcount = strlen(strptr)+1; /*we can even put this value at string start to save the strlen */
            yybufstate=yy_scan_string(strptr);
            retval=lex_load(op, mapflags); /* hopefully we have here a "end" - or we stay in this while a bit */
            yy_delete_buffer(yybufstate);
            if (retval==LL_NORMAL)
                break;
        }
        if(cur_buffer) /* be sure we work on the right buffer */
            yy_switch_to_buffer(cur_buffer);
    }
    else /* if (bufstate==LO_LINEMODE) */
    {
        YY_BUFFER_STATE  yybufstate;
        while (fgets(inbuf, MEDIUM_BUF-3, (FILE *)fp))
        {
            yybufstate=yy_scan_string(inbuf);
            retval=lex_load(op, mapflags);
            yy_delete_buffer(yybufstate);
            if (retval==LL_NORMAL)
            {
                if(cur_buffer) /* be sure we work on the right buffer */
                    yy_switch_to_buffer(cur_buffer);
                return retval;
            }
        }
        LOG(llevMapbug,"MAPBUG: Got eof while scanning strings (%d)\n",retval);
        if(cur_buffer) /* be sure we work on the right buffer */
            yy_switch_to_buffer(cur_buffer);
        return LL_EOF;
    }

    if(singularity) /* we have a singularity - create one (new NEED the op->arch set after load_object()! */
    {
        singularity->x = op->x; /* we want them on the right map spot so we can watch them in DM mode */
        singularity->y = op->y;
        copy_object_data(singularity,op); /* yep, this is right - op is a reference from outside */
    }

    /* we set here the material real values.
     * we do: If item_quality == 0 AND material defines a base
     * material, then use material_real to set quality.
     * So, we don't set it for floor or walls or some else objects
     * were we don't need it.
     */
    if(op->material && !op->item_quality && op->material_real >= 0)
    {
        op->item_quality = material_real[op->material_real].quality;
    }

    if (!op->item_condition)
    {
        op->item_condition = 100;
    }

    /* ok... now we have our old speed values and our new ones.
     */
    if (!(mapflags & MAP_STATUS_STYLE))
    {
        /* if set, our old speed values comes from a valid source (arches?) outside. */
        if(object_load_flag)
        {
            /* ok - ONLY change something when we
             * a.) don't have fix set speed_left in the loading
             * b.) we have negative speed
             */
            if(old_sleft==op->speed_left && op->speed<0.0f)
            {
                /* if we have now a negative speed - use default arch
                 * speed left for new random set
                 */
                if(op->speed<0.0f)
                    op->speed_left=op->speed_left+(float)(RANDOM()%90)/100.0f;
            }
        }
        else /* arch load... perhaps a map */
        {
            /* only do this when we have not loaded a fix speed_left and speed is <0 */
            if(op->speed<0.0f && op->speed_left==op->arch->clone.speed_left)
                op->speed_left=op->speed_left+(float)(RANDOM()%90)/100.0f;
        }

        if(amask_art)
            give_artifact_abilities(op, amask_art);

        update_ob_speed(op);

        if(object_initializers[op->type] != NULL)
            object_initializers[op->type](op);

        if (op->buffed && op->inv)
        {
            buff_fix_stats(op);
        }
    }

    /*LOG(llevDebug," load completed, object=%s %s (%d - %d)\n",op->name,op->title, op->item_quality, op->item_condition);*/
    return retval;
}


/* This takes a buffer, scans it for variables, and sets those variables
 * as appropriate in op.
 *
 * This function appears to be used in only 2 places - in crossedit to
 * override values and in c_wiz to mutate values.
 */
int set_variable(object_t *op,char *buf) {
    YY_BUFFER_STATE  yybufstate,yycurbuf=YY_CURRENT_BUFFER;
    int retval;

    strcpy(msgbuf, "");
    yy_push_state(INITIAL);
    yybufstate=yy_scan_string(buf);
    retval=lex_load(op,0);
    if(yycurbuf)
        yy_switch_to_buffer(yycurbuf);
    yy_delete_buffer(yybufstate);
    yy_pop_state();
    return retval;
}


/* This is a list of pointers that correspond to the FLAG_.. values.
 * This is a simple 1:1 mapping - if FLAG_FRIENDLY is 15, then
 * the 15'th element of this array should match that name.
 * If an entry is NULL, that is a flag not to loaded/saved. */
static const char *flag_names[NUM_FLAGS + 1] =
{
    /*   0 */ "sleep",
    /*   1 */ "confused",
    /*   2 */ "paralyzed",
    /*   3 */ "scared",
    /*   4 */ NULL, // FLAG_EATING
    /*   5 */ "is_invisible",
    /*   6 */ "is_ethereal",
    /*   7 */ "is_blind",
    /*   8 */ NULL, // FFLAG_PROBE - not a real server flag either
    /*   9 */ NULL, // free
    /*  10 */ NULL, // free
    /*  11 */ NULL, // free
    /*  12 */ NULL, // free
    /*  13 */ NULL, // free
    /*  14 */ NULL, // free
    /*  15 */ NULL, // free
    /*  16 */ NULL, // free
    /*  17 */ NULL, // free
    /*  18 */ NULL, // free
    /*  19 */ NULL, // free
    /*  20 */ NULL, // free
    /*  21 */ NULL, // free
    /*  22 */ NULL, // free
    /*  23 */ NULL, // free
    /*  24 */ NULL, // free
    /*  25 */ NULL, // free
    /*  26 */ NULL, // free
    /*  27 */ NULL, // free
    /*  28 */ NULL, // free
    /*  29 */ NULL, // free
    /*  30 */ NULL, // free
    /*  31 */ NULL, // free
    /*  32 */ "splitting",
    /*  33 */ "hitback",
    /*  34 */ "allowsview",
    /*  35 */ "blocksview",
    /*  36 */ "undead",
    /*  37 */ NULL, // FLAG_FIX_PLAYER
    /*  38 */ "unaggressive",
    /*  39 */ "can_reflect_missile",
    /*  40 */ "can_reflect_castable",
    /*  41 */ "no_spells",
    /*  42 */ "no_fix_player",
    /*  43 */ "is_evil",
    /*  44 */ "tear_down",
    /*  45 */ "run_away",
    /*  46 */ "pass_thru",
    /*  47 */ "can_pass_thru",
    /*  48 */ "feared",
    /*  49 */ "is_good",
    /*  50 */ "no_drop",
    /*  51 */ "reg_f",
    /*  52 */ "has_ready_spell",
    /*  53 */ "surrendered",
    /*  54 */ "rooted",
    /*  55 */ "slowed",
    /*  56 */ "can_use_armour",
    /*  57 */ "can_use_weapon",
    /*  58 */ "can_use_ring",
    /*  59 */ NULL, // FLAG_IN_ACTIVELIST
    /*  60 */ "has_ready_bow",
    /*  61 */ "xrays",
    /*  62 */ NULL, // FLAG_NO_APPLY
    /*  63 */ "can_stack",
    /*  64 */ "lifesave",
    /*  65 */ "is_magical",
    /*  66 */ "sentient",
    /*  67 */ "stand_still",
    /*  68 */ "random_move",
    /*  69 */ "only_attack",
    /*  70 */ "no_send",
    /*  71 */ "stealth",
    /*  72 */ NULL, // FLAG_IS_GIVING
    /*  73 */ NULL, // FLAG_IS_LINKED
    /*  74 */ "cursed",
    /*  75 */ "damned",
    /*  76 */ "see_anywhere",
    /*  77 */ "known_magical",
    /*  78 */ "known_cursed",
    /*  79 */ "can_open_door",
    /*  80 */ "is_thrown",
    /*  81 */ "egolock",
    /*  82 */ NULL, // free
    /*  83 */ "is_male",
    /*  84 */ "is_female",
    /*  85 */ "applied",
    /*  86 */ "inv_locked",
    /*  87 */ "is_wooded",
    /*  88 */ "is_hilly",
    /*  89 */ "levitate",
    /*  90 */ "has_ready_weapon",
    /*  91 */ NULL, // free
    /*  92 */ "use_dmg_info",
    /*  93 */ "can_see_in_dark",
    /*  94 */ "is_cauldron",
    /*  95 */ "is_dust",
    /*  96 */ "no_steal",
    /*  97 */ "one_hit",
    /*  98 */ NULL, // FLAG_CLIENT_SENT
    /*  99 */ "berserk",
    /* 100 */ "no_attack",
    /* 101 */ "invulnerable",
    /* 102 */ "quest_item",
    /* 103 */ "is_traped",
    /* 104 */ "proof_phy",
    /* 105 */ "proof_ele",
    /* 106 */ "proof_mag",
    /* 107 */ "proof_sph",
    /* 108 */ "no_inv",
    /* 109 */ "is_donation",
    /* 110 */ "sys_object",
    /* 111 */ NULL, // FLAG_HOMELESS_MOB
    /* 112 */ "unpaid",
    /* 113 */ "is_aged",
    /* 114 */ "make_invisible" ,
    /* 115 */ "make_ethereal",
    /* 116 */ NULL, // free
    /* 117 */ "is_named",
    /* 118 */ NULL, // FLAG_SPAWN_MOB
    /* 119 */ "no_teleport",
    /* 120 */ "corpse",
    /* 121 */ "corpse_forced",
    /* 122 */ "player_only",
    /* 123 */ "no_prayers",
    /* 124 */ "one_drop",
    /* 125 */ "cursed_perm",
    /* 126 */ "damned_perm",
    /* 127 */ "door_closed",
    /* 128 */ "was_reflected",
    /* 129 */ "is_missile",
    /* 130 */ NULL, // free
    /* 131 */ NULL, // free
    /* 132 */ "is_assassin",
    /* 133 */ NULL, // free
    /* 134 */ "no_save",
    /* 135 */ "pass_ethereal",
    /* 136 */ "no_pick",
    /* 137 */ "walk_on",
    /* 138 */ "no_pass",
    /* 139 */ "is_animated",
    /* 140 */ NULL, // FLAG_INITIALIZED
    /* 141 */ "flying",
    /* 142 */ NULL, // free
    /* 143 */ "friendly",
    /* 144 */ NULL, // FLAG_REMOVED
    /* 145 */ "been_applied",
    /* 146 */ NULL, // FLAG_INSERTED
    /* 147 */ "unidentifiable",
    /* 148 */ "is_neutral",
    /* 149 */ "see_invisible",
    /* 150 */ "can_roll",
    /* 151 */ "obscuresview",
    /* 152 */ "is_turnable",
    /* 153 */ "walk_off",
    /* 154 */ "fly_on",
    /* 155 */ "fly_off",
    /* 156 */ "is_used_up",
    /* 157 */ "identified",
    /* 158 */ "reflecting",
    /* 159 */ "changing",
};

void save_double(char *buf,char *name,double v)
{
  char tbuf[200];

  sprintf(tbuf,"%s %f\n",name,v);
  strcat(buf,tbuf);
}

/*
 * Initialises the array of variable-names.  Needed before any
 * objects can be loaded.  Called by init_library().
 */

void init_vars() {
}

/* Append a single-line string like name, title, race or slaying.
 * Makes sure no newlines makes it into the destination buffer.
 * Returns the new end of the destination buffer */
static inline char *append_line(char *buf, const char *str)
{
    char c;
    while((c = *buf++ = *str++))
        if(c == '\n')
        {
            LOG(llevBug, "BUG: Detected (and replaced) '\\n' in basic object string while saving.\n");
            buf[-1] = ' ';
        }
    return buf-1;
}

/* Append a multi-line string like message.
 * Newlines are allowed, but not stand-alone "endmsg" strings.
 * Returns the new end of the destination buffer */
static inline char *append_multiline(char *buf, const char *str)
{
    char c;
    char first = *str;

    while((c = *buf++ = *str++))
    {
        if(c == '\n')
        {
            while(strncasecmp(str, "endmsg", 6) == 0)
            {
                LOG(llevBug, "BUG: Detected 'endmsg' in msg string.\n");
                str += 6; /* Just skip it... */
            }
        }
    }

    /* Mantis bug #000050 */
    /* Ensure there's a newline before endmsg */
    if(first == '\0' || buf[-2] != '\n') {
        buf[-1] = '\n'; /* Replace old null */
        *buf++ = '\0';
    }

    return buf-1;
}

/* Append any null-terminated string and return the new end of buf */
static inline char *append_simple(char *buf, const char *str)
{
    while((*buf++ = *str++))
        ;
    return buf-1;
}

/* Returns a pointer to a static string which contains all variables
 * which are different in the two given objects.  op is the what object
 * the different values will be taken from.  This function is
 * typically used to dump objects (op2=empty object), or to save objects
 * (op2 is the objects original archetype) */

// This is unsafe, but if our buffer is big enough we can keep this.
// Mainly books have highest impact here.
// I reduced this logic to use only one buffer and use all places inside this function sprintf to write.
// I use the return value from sprintf to adjust pos pointer to end of buffer for next write.
// %d or %i for signed integer, %u for unsigned
// uint8, uint16 we could also use %d or %i, because we have high enough range to not produce type over/underflows when saving
// sint64, uint64 we need special handling for different os, see below
char *get_ob_diff(const object_t *op, const object_t *op2)
{
    static char buf[HUGE_BUF * 7]; // our buffer
    char *pos; // position to write next text in buffer
    int val; // how many chars sprintf has written (-1 error, we ignore here)
    int tmp;

    buf[0]='\0';
    pos = buf;
    if (op->egoname && op->egoname != op2->egoname)
    {
        val = sprintf(pos, "egoname %s\n", op->egoname);
        if (val > 0 ) pos += val;
    }
    if (op->name && op->name != op2->name)
    {
        val = sprintf(pos, "name %s\n", op->name);
        if (val > 0 ) pos += val;
    }
    if (op->title && op->name != op2->title)
    {
        val = sprintf(pos, "title %s\n", op->title);
        if (val > 0 ) pos += val;
    }
    if (op->race && op->race != op2->race)
    {
        val = sprintf(pos, "race %s\n", op->race);
        if (val > 0 ) pos += val;
    }
    if (op->slaying && op->slaying != op2->slaying)
    {
        val = sprintf(pos, "slaying %s\n", op->slaying);
        if (val > 0 ) pos += val;
    }
    if (op->msg && op->msg != op2->msg)
    {
        val = sprintf(pos, "msg\n%s", op->msg);
        if (val > 0 ) pos += val;
        val = sprintf(pos, "%sendmsg\n", (pos[-1]=='\n')?"":"\n"); // Mantis bug #000050 - Ensure there's a newline before endmsg
        if (val > 0 ) pos += val;
    }
    if (op->other_arch && op->other_arch->name && op->other_arch != op2->other_arch )
    {
        val = sprintf(pos, "other_arch %s\n",op->other_arch->name);
        if (val > 0 ) pos += val;
    }
    if(op->face!=op2->face)
    {
        val = sprintf(pos, "face %s\n", op->face->name);
        if (val > 0 ) pos += val;
    }
    if (op->inv_face != op2->inv_face)
    {
        val = sprintf(pos, "inv_face %s\n", op->inv_face->name);
        if (val > 0 ) pos += val;
    }
    if (op->animation_id != op2->animation_id)
    {
        if (op->animation_id)
            val = sprintf(pos,"animation %s\n", animations[GET_ANIM_ID(op)].name);
        else
            val = sprintf (pos, "animation NONE\n");
        if (val > 0 ) pos += val;
    }
    if (op->inv_animation_id != op2->inv_animation_id)
    {
        if (op->inv_animation_id)
            val = sprintf(pos,"inv_animation %s\n", animations[GET_INV_ANIM_ID(op)].name);
        else
            val = sprintf (pos, "inv_animation NONE\n");
        if (val > 0 ) pos += val;
    }
    if (op->stats.Str != op2->stats.Str)
    {
        val = sprintf(pos, "str %d\n", op->stats.Str); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.Dex != op2->stats.Dex)
    {
        val = sprintf(pos, "dex %d\n", op->stats.Dex); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.Con != op2->stats.Con)
    {
        val = sprintf(pos, "con %d\n", op->stats.Con); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.Wis != op2->stats.Wis)
    {
        val = sprintf(pos, "wis %d\n", op->stats.Wis); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.Pow != op2->stats.Pow)
    {
        val = sprintf(pos, "pow %d\n", op->stats.Pow); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.Cha != op2->stats.Cha)
    {
        val = sprintf(pos, "cha %d\n", op->stats.Cha); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.Int != op2->stats.Int)
    {
        val = sprintf(pos, "int %d\n", op->stats.Int); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.hp != op2->stats.hp)
    {
        val = sprintf(pos, "hp %d\n", op->stats.hp); // sint32
        if (val > 0 ) pos += val;
    }
    if (op->stats.maxhp != op2->stats.maxhp)
    {
        val = sprintf(pos, "maxhp %d\n", op->stats.maxhp); // sint32
        if (val > 0 ) pos += val;
    }
    if (op->stats.sp != op2->stats.sp)
    {
        val = sprintf(pos, "sp %d\n", op->stats.sp); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.maxsp != op2->stats.maxsp)
    {
        val = sprintf(pos, "maxsp %d\n", op->stats.maxsp); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.grace != op2->stats.grace)
    {
        val = sprintf(pos, "grace %d\n", op->stats.grace); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.maxgrace != op2->stats.maxgrace)
    {
        val = sprintf(pos, "maxgrace %d\n", op->stats.maxgrace); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.exp != op2->stats.exp)
    {
        val=sprintf(pos, "exp %d\n", op->stats.exp);  // sint32
        if (val > 0 ) pos += val;
    }
    if (op->stats.food != op2->stats.food)
    {
        val = sprintf(pos, "food %d\n", op->stats.food); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.dam != op2->stats.dam)
    {
        val = sprintf(pos, "dam %d\n", op->stats.dam); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.wc != op2->stats.wc)
    {
        val = sprintf(pos, "wc %d\n", op->stats.wc); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.ac != op2->stats.ac)
    {
        val = sprintf(pos, "ac %d\n", op->stats.ac); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->stats.thac0 != op2->stats.thac0)
    {
        val = sprintf(pos, "thac0 %d\n", op->stats.thac0); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->stats.thacm != op2->stats.thacm)
    {
        val = sprintf(pos, "thacm %d\n", op->stats.thacm); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->x != op2->x)
    {
        val = sprintf(pos, "x %d\n", op->x); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->y != op2->y)
    {
        val = sprintf(pos, "y %d\n", op->y); // sint16
        if (val > 0 ) pos += val;
    }

#ifdef USE_TILESTRETCHER
    if (op->z != op2->z)
    {
        val = sprintf(pos, "z %d\n", op->z); // sint16
        if (val > 0 ) pos += val;
    }
#endif

    if (op->speed != op2->speed)
    {
        val = sprintf(pos, "speed %f\n", op->speed);
        if (val > 0 ) pos += val;
    }
    if (op->speed_left != op2->speed_left || op->speed_left) // is this correct here using or?
    {
        val = sprintf(pos, "speed_left %f\n", op->speed_left);
        if (val > 0 ) pos += val;
    }
    if (op->material_real != op2->material_real) // sint16
    {
        val = sprintf(pos, "material_real %d\n", op->material_real);
        if (val > 0 ) pos += val;
    }
    if (op->subtype != op2->subtype)
    {
        val = sprintf(pos, "subtype %d\n", op->subtype); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->terrain_flag != op2->terrain_flag)
    {
        val = sprintf(pos, "terrain_flag %d\n", op->terrain_flag); // uint16
        if (val > 0 ) pos += val;
    }
    if (op->terrain_type != op2->terrain_type)
    {
        val = sprintf(pos, "terrain_type %d\n", op->terrain_type); // uint16
        if (val > 0 ) pos += val;
    }
    if (op->block_movement != op2->block_movement)
    {
        val = sprintf(pos, "block_movement %d\n", op->block_movement); // uint16
        if (val > 0 ) pos += val;
    }
    if (op->item_quality != op2->item_quality)
    {
        val = sprintf(pos, "item_quality %d\n", op->item_quality); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->item_condition != op2->item_condition)
    {
        val = sprintf(pos, "item_condition %d\n", op->item_condition); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->item_race != op2->item_race)
    {
        val = sprintf(pos, "item_race %d\n", op->item_race); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->item_skill != op2->item_skill)
    {
        val = sprintf(pos, "item_skill %d\n", op->item_skill); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->item_level != op2->item_level)
    {
        val = sprintf(pos, "item_level %d\n", op->item_level); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->weapon_speed != op2->weapon_speed)
    {
        val = sprintf(pos, "weapon_speed %f\n", op->weapon_speed);
        if (val > 0 ) pos += val;
    }
    if (op->enemy_count != op2->enemy_count)
    {
        val = sprintf(pos, "object_int1 %d\n", op->enemy_count); // tag_t
        if (val > 0 ) pos += val;
    }
    if (op->attacked_by_count != op2->attacked_by_count)
    {
        val = sprintf(pos, "object_int2 %d\n", op->attacked_by_count); // tag_t
        if (val > 0 ) pos += val;
    }

    if (op->value != op2->value)
    {
#ifdef WIN32
        val = sprintf(pos,"value %I64d\n", op->value); // sint64
#else // LINUX and others
    #if SIZEOF_LONG == 8
        val = sprintf(pos, "value %ld\n", op->value); // sint64
    #else
        val = sprintf(pos, "value %lld\n", op->value); // sint64
    #endif
#endif
        if (val > 0 ) pos += val;
    }

    if (op->owner_count != op2->owner_count)
    {
        val = sprintf(pos, "object_int3 %d\n", op->owner_count); // tag_t
        if (val > 0 ) pos += val;
    }

    if (op->max_buffs != op2->max_buffs)
    {
        val = sprintf(pos, "max_buffs %d\n", op->max_buffs); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->buffed != op2->buffed)
    {
        val = sprintf(pos, "buffed %d\n", op->buffed); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->nrof != op2->nrof)
    {
        val = sprintf(pos, "nrof %u\n", op->nrof); // uint32 // !we need %u here
        if (val > 0 ) pos += val;
    }
    if (op->level != op2->level)
    {
        val = sprintf(pos, "level %d\n", op->level); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->direction != op2->direction)
    {
        val = sprintf(pos, "direction %d\n", op->direction); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->type != op2->type)
    {
        val = sprintf(pos, "type %d\n", op->type); // uint8
        if (val > 0 ) pos += val;
    }

    for (tmp=0; tmp < NROFATTACKS; tmp++)
    {
        if (op->resist[tmp] != op2->resist[tmp])
        {
            val = sprintf(pos, "resist_%s %d\n", attack_name[tmp].name, op->resist[tmp]);  // sint8
            if (val > 0 ) pos += val;
        }
    }
    for (tmp=0; tmp < NROFATTACKS; tmp++)
    {
        if (op->attack[tmp] != op2->attack[tmp])
        {
            val = sprintf(pos, "attack_%s %d\n", attack_name[tmp].name, op->attack[tmp]); // sint8
            if (val > 0 ) pos += val;
        }
    }

    if (op->egomode != op2->egomode)
    {
        val = sprintf(pos, "egomode %d\n", op->egomode); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->layer != op2->layer)
    {
        val = sprintf(pos, "layer %d\n", op->layer); // uint8
        if (val > 0 ) pos += val;
    }
    if(op->path_attuned != op2->path_attuned)
    {
        val = sprintf(pos, "path_attuned %d\n", op->path_attuned); // uint16
        if (val > 0 ) pos += val;
    }
    if(op->path_repelled != op2->path_repelled)
    {
        val = sprintf(pos, "path_repelled %d\n", op->path_repelled); // uint16
        if (val > 0 ) pos += val;
    }
    if(op->path_denied != op2->path_denied)
    {
        val = sprintf(pos, "path_denied %d\n", op->path_denied); // uint16
        if (val > 0 ) pos += val;
    }
    if(op->material != op2->material)
    {
        val = sprintf(pos, "material %d\n", op->material); // uint16
        if (val > 0 ) pos += val;
    }
    if(op->weight != op2->weight)
    {
        val = sprintf(pos, "weight %d\n", op->weight); // sint32
        if (val > 0 ) pos += val;
    }
    if(op->state != op2->state)
    {
        val = sprintf(pos, "state %d\n", op->state); // uint8
        if (val > 0 ) pos += val;
    }
    if(op->magic != op2->magic)
    {
        val = sprintf(pos, "magic %d\n", op->magic); // sint8
        if (val > 0 ) pos += val;
    }
    if(op->last_heal != op2->last_heal)
    {
        val = sprintf(pos, "last_heal %d\n", op->last_heal); // sint16
        if (val > 0 ) pos += val;
    }
    if(op->last_sp != op2->last_sp)
    {
        val = sprintf(pos, "last_sp %d\n", op->last_sp); // sint16
        if (val > 0 ) pos += val;
    }
    if(op->last_grace != op2->last_grace)
    {
        val = sprintf(pos, "last_grace %d\n", op->last_grace); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->last_eat != op2->last_eat)
    {
        val = sprintf(pos, "last_eat %d\n", op->last_eat); // sint16
        if (val > 0 ) pos += val;
    }
    if (op->deflect_castable != op2->deflect_castable)
    {
        val = sprintf(pos, "deflect_castable %d\n", op->deflect_castable); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->deflect_missile != op2->deflect_missile)
    {
        val = sprintf(pos, "deflect_missile %d\n", op->deflect_missile); // sint8
        if (val > 0 ) pos += val;
    }

    if (QUERY_FLAG(op, FLAG_IS_LINKED) && op->map)
    {
        // Generate comma separated list of links
        objectlink_t *obp;
        objectlink_t *ol;
        int foundone = 0;

        val = sprintf(pos, "connected ");
        if (val > 0 ) pos += val;
        for (obp = op->map->buttons; obp; obp = obp->next)
        {
            for (ol = obp->objlink.link; ol; ol = ol->next)
            {
                if (ol->objlink.ob == op && ol->id == op->count)
                {
#ifdef WIN32
                    val = sprintf(pos, "%s%I64d", foundone?",":"", obp->value); // sint64
#else // LINUX and others
    #if SIZEOF_LONG == 8
                    val = sprintf(pos, "%s%ld", foundone?",":"", obp->value); // sint64
    #else
                    val = sprintf(pos, "%s%lld", foundone?",":"", obp->value); // sint64
    #endif
#endif
                    if (val > 0 ) pos += val;
                    foundone = 1;
                }
            }
        }
        val = sprintf(pos, "\n");
        if (val > 0 ) pos += val;
    }
    if (op->glow_radius != op2->glow_radius)
    {
        val = sprintf(pos, "glow_radius %d\n", op->glow_radius); // sint8
        if (val > 0 ) pos += val;
    }
    if (op->randomitems != op2->randomitems)
    {
        val = sprintf(pos, "randomitems ");
        if (val > 0 ) pos += val;
        append_treasure_string(op->randomitems, pos);
        // we don't get a return from append_treasure_string, so we must re adjust pos by count length of buf
        pos = buf + strlen(buf);
        val = sprintf(pos, "\n");
        if (val > 0 ) pos += val;
    }

    if (op->abilities != op2->abilities)
    {
        val = sprintf(pos, "randomitems ");
        if (val > 0 ) pos += val;
        append_treasure_string(op->abilities, pos);
        // we don't get a return from append_treasure_string, so we must re adjust pos by count length of buf
        pos = buf + strlen(buf);
        val = sprintf(pos, "\n");
        if (val > 0 ) pos += val;
    }

    if (op->masks != op2->masks)
    {
        val = sprintf(pos, "masks ");
        if (val > 0 ) pos += val;

        if (!op->masks) // special case: masks was set to null by "none"
        {
            val = sprintf(pos, "none\n");
            if (val > 0 ) pos += val;
        }
        else // we have different lists - generate the "list1;list2;list3" string
        {
            objectlink_t *ol = op->masks;

            val = sprintf(pos, "%s", ol->objlink.art->name);
            if (val > 0 ) pos += val;

            ol = ol->next;
            for (; ol; ol = ol->next)
            {
                val = sprintf(pos, ";%s", ol->objlink.art->name);
                if (val > 0 ) pos += val;
            }
            val = sprintf(pos, "\n");
            if (val > 0 ) pos += val;
        }
    }

    if (op->run_away != op2->run_away)
    {
        val = sprintf(pos, "run_away %d\n", op->run_away); // uint8
        if (val > 0 ) pos += val;
    }
    if (op->weight_limit != op2->weight_limit)
    {
        val = sprintf(pos, "container %d\n", op->weight_limit); // sint32
        if (val > 0 ) pos += val;
    }
    if (op->anim_speed != op2->anim_speed)
    {
        val = sprintf(pos, "anim_speed %d\n", op->anim_speed); // uint8
        if (val > 0 ) pos += val;
    }

    for (tmp=0; tmp <= NUM_FLAGS; tmp++)
    {
        if (flag_names[tmp] && (QUERY_FLAG(op, tmp) != QUERY_FLAG(op2, tmp)))
        {
            if (QUERY_FLAG(op, tmp))
            {
                val = sprintf(pos, "%s 1\n", flag_names[tmp]);
            }
            else
            {
                val = sprintf(pos, "%s 0\n", flag_names[tmp]);
            }
            if (val > 0 ) pos += val;
        }
    }

  if (buf[0]=='\0') return NULL;
  return buf;
}

/* Dumps all variables in an object to a file.
 * If bit 0 of flag is set, unpaid objects will be saved.  As of now,
 * the only place this is not set is when saving the player.
 * If bit 1 of flag is set, don't remove the object after save.  As of now,
 * all of the callers are setting this. */
void save_object(FILE *fp, object_t *op, int flag)
{
    archetype_t *at;
    char      *cp;

    /* Even if the object does have an owner, it would seem that we should
     * still save it.
     */
    /*if(op->owner!=NULL || fp == NULL) this will wreck item we throw - they get player as owner*/

    /* If it is unpaid and we don't want to save those, just return. */
    if (!fp ||
        QUERY_FLAG(op, FLAG_NO_SAVE) ||
        (!(flag & 1) &&
         (QUERY_FLAG(op, FLAG_UNPAID))))
    {
        return;
    }

    buff_set_original_stats(op);

    if (!(at = op->arch))
    {
        at = archetype_global._empty_archetype;
    }

    fprintf(fp, "arch %s\n", at->name);

    if ((cp = get_ob_diff(op, &at->clone)))
    {
        fputs(cp, fp); // really should do some status checking on this
    }

    if (op->inv && !QUERY_FLAG(op, FLAG_NO_INVENTORY))
    {
        object_t *this, *next;

        // saving in containers in maps, we need to save objects from end to start, to be consistent to map editor
        // if we don't do this, we twist map container content each time we load (ticket 149)
        // players have also op->map and op->inv pointer, but we don't want to twist player inventory so we check for player type.
        if (op->map && op->type != PLAYER)
        {
            // we have no pointer to end of list, so find last item first
            this = op->inv;
            while (this->below) this = this->below;

            while (this) // and loop from here back to start
            {
                next = this->above; // we remember this->above pointer, so save_object can delete this, if flag wants this
                save_object(fp, this, flag);
                this = next;
            }
        }
        else
        {
            this = op->inv;
            while (this)
            {
                next = this->below; // we remember this->below pointer, so save_object can delete this, if flag wants this
                save_object(fp, this, flag);
                this = next;
            }
        }
    }

    /* Save a player's pets */
    if (op->type == PLAYER)
    {
        save_all_pets(fp, op, flag);
    }

    if (!(flag & 2))
    {
        remove_ob(op);
    }

    fprintf(fp, "end\n");
}
