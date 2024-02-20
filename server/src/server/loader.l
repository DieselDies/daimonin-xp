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
    /*   4 */ NULL, // "is_eating"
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
    /*  37 */ NULL, // "fix_player"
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
    /*  59 */ NULL, // "in_activelist"
    /*  60 */ "has_ready_bow",
    /*  61 */ "xrays",
    /*  62 */ NULL, // "no_apply"
    /*  63 */ "can_stack",
    /*  64 */ "lifesave",
    /*  65 */ "is_magical",
    /*  66 */ "sentient",
    /*  67 */ "stand_still",
    /*  68 */ "random_move",
    /*  69 */ "only_attack",
    /*  70 */ "no_send",
    /*  71 */ "stealth",
    /*  72 */ NULL, // "is_giving"
    /*  73 */ NULL, // "is_linked"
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
    /* 111 */ NULL, // "homeless_mob"
    /* 112 */ "unpaid",
    /* 113 */ "is_aged",
    /* 114 */ "make_invisible" ,
    /* 115 */ "make_ethereal",
    /* 116 */ NULL, // "spawn_immune"
    /* 117 */ "is_named",
    /* 118 */ NULL, // "spawn_mob"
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
    /* 140 */ NULL, // "is_initialized"
    /* 141 */ "flying",
    /* 142 */ "lifelinked",
    /* 143 */ "friendly",
    /* 144 */ NULL, // "is_removed"
    /* 145 */ "been_applied",
    /* 146 */ NULL, // "inserted"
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
        val = sprintf(pos, "abilities ");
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

// --- new loader ---
// later this should be transferred to loader.c (when flex is removed)

typedef struct _flags
{
    char *const name;
    int index;
}_flags;

// at some point we should define these flags somehow only once, atm we have at least 3 definitions for global init, for loader and for saver

// global flag array is using NUM_FLAGS to define MAX
// this is different from our array, atm we use a "NULL", 0 definition to mark the end
// global flag array has also NULL entries and has only one flag each index

struct _flags flags[] =
{
    { "sleep"                , FLAG_SLEEP }, // LOG(llevDebug," Warning: Object %s has sleep set in arch.\n",op->name)
    { "confused"             , FLAG_CONFUSED },
    { "paralyzed"            , FLAG_PARALYZED },
    { "scared"               , FLAG_SCARED },
    { "is_invisible"         , FLAG_IS_INVISIBLE },
    { "is_ethereal"          , FLAG_IS_ETHEREAL },
    { "is_blind"             , FLAG_BLIND },
    { "no_pick"              , FLAG_NO_PICK },
    { "walk_on"              , FLAG_WALK_ON },
    { "no_pass"              , FLAG_NO_PASS },
    { "is_animated"          , FLAG_ANIMATE }, // see end fixes
    { "flying"               , FLAG_FLYING },
    { "friendly"             , FLAG_FRIENDLY },
    { "been_applied"         , FLAG_BEEN_APPLIED },
    { "unidentifiable"       , FLAG_UNIDENTIFIABLE },
    { "is_neutral"           , FLAG_IS_NEUTRAL },
    { "see_invisible"        , FLAG_SEE_INVISIBLE },
    { "can_roll"             , FLAG_CAN_ROLL },
    { "obscuresview"         , FLAG_OBSCURESVIEW },
    { "is_turnable"          , FLAG_IS_TURNABLE },
    { "walk_off"             , FLAG_WALK_OFF },
    { "fly_on"               , FLAG_FLY_ON },
    { "fly_off"              , FLAG_FLY_OFF },
    { "is_used_up"           , FLAG_IS_USED_UP },
    { "identified"           , FLAG_IDENTIFIED },
    { "reflecting"           , FLAG_REFLECTING },
    { "changing"             , FLAG_CHANGING },
    { "splitting"            , FLAG_SPLITTING },
    { "hitback"              , FLAG_HITBACK },
    { "allowsview"           , FLAG_ALLOWSVIEW },
    { "blocksview"           , FLAG_BLOCKSVIEW },
    { "undead"               , FLAG_UNDEAD },
    { "unaggressive"         , FLAG_UNAGGRESSIVE },
    { "reflect_missile"      , FLAG_REFL_MISSILE }, // deprecated, use can_reflect_missile
    { "can_reflect_missile"  , FLAG_REFL_MISSILE },
    { "reflect_spell"        , FLAG_REFL_CASTABLE }, // deprecated, use can_reflect_castable
    { "can_reflect_spell"    , FLAG_REFL_CASTABLE }, // deprecated, use can_reflect_castable
    { "can_reflect_castable" , FLAG_REFL_CASTABLE },
    { "no_spells"            , FLAG_NO_SPELLS },
    { "no_fix_player"        , FLAG_NO_FIX_PLAYER },
    { "is_evil"              , FLAG_IS_EVIL },
    { "tear_down"            , FLAG_TEAR_DOWN },
    { "pass_thru"            , FLAG_PASS_THRU },
    { "can_pass_thru"        , FLAG_CAN_PASS_THRU },
    { "feared"               , FLAG_FEARED },
    { "is_good"              , FLAG_IS_GOOD },
    { "no_drop"              , FLAG_NO_DROP },
    { "reg_f"                , FLAG_FIGHT_HPREG },
    { "has_ready_spell"      , FLAG_READY_SPELL },
    { "surrendered"          , FLAG_SURRENDERED },
    { "rooted"               , FLAG_ROOTED },
    { "slowed"               , FLAG_SLOWED },
    { "can_use_armour"       , FLAG_USE_ARMOUR },
    { "can_use_weapon"       , FLAG_USE_WEAPON },
    { "can_use_ring"         , FLAG_USE_RING },
    { "has_ready_bow"        , FLAG_READY_BOW },
    { "xrays"                , FLAG_XRAYS },
    { "can_stack"            , FLAG_CAN_STACK }, // see end fixes
    { "lifesave"             , FLAG_LIFESAVE },
    { "is_magical"           , FLAG_IS_MAGICAL },
    { "alive"                , FLAG_SENTIENT }, // deprecated, use sentient
    { "sentient"             , FLAG_SENTIENT },
    { "stand_still"          , FLAG_STAND_STILL },
    { "random_move"          , FLAG_RANDOM_MOVE },
    { "only_attack"          , FLAG_ONLY_ATTACK },
    { "no_send"              , FLAG_NO_SEND },
    { "stealth"              , FLAG_STEALTH },
    { "cursed"               , FLAG_CURSED },
    { "damned"               , FLAG_DAMNED },
    { "see_anywhere"         , FLAG_SEE_ANYWHERE },
    { "known_magical"        , FLAG_KNOWN_MAGICAL },
    { "known_cursed"         , FLAG_KNOWN_CURSED },
    { "can_open_door"        , FLAG_CAN_OPEN_DOOR },
    { "is_thrown"            , FLAG_IS_THROWN },
    { "egolock"              , FLAG_EGOLOCK },  // we don't use this, we could deprecate this
    { "is_male"              , FLAG_IS_MALE },
    { "is_female"            , FLAG_IS_FEMALE },
    { "applied"              , FLAG_APPLIED },
    { "inv_locked"           , FLAG_INV_LOCKED },
    { "is_wooded"            , FLAG_IS_WOODED },
    { "is_hilly"             , FLAG_IS_HILLY },
    { "levitate"             , FLAG_LEVITATE },
    { "has_ready_weapon"     , FLAG_READY_WEAPON }, // internal player only flag
    { "use_dmg_info"         , FLAG_USE_DMG_INFO },
    { "can_see_in_dark"      , FLAG_SEE_IN_DARK },
    { "is_cauldron"          , FLAG_IS_CAULDRON },
    { "is_dust"              , FLAG_DUST },
    { "no_steal"             , FLAG_NO_STEAL },
    { "one_hit"              , FLAG_ONE_HIT },
    { "berserk"              , FLAG_BERSERK },
    { "no_attack"            , FLAG_NO_ATTACK },
    { "invulnerable"         , FLAG_INVULNERABLE },
    { "quest_item"           , FLAG_QUEST_ITEM },
    { "is_traped"            , FLAG_IS_TRAPED },
    { "proof_phy"            , FLAG_PROOF_PHYSICAL },
    { "proof_ele"            , FLAG_PROOF_ELEMENTAL },
    { "proof_mag"            , FLAG_PROOF_MAGICAL },
    { "proof_sph"            , FLAG_PROOF_SPHERICAL },
    { "no_inv"               , FLAG_NO_INVENTORY },
    { "is_donation"          , FLAG_DONATION_ITEM },
    { "sys_object"           , FLAG_SYS_OBJECT }, // see end fixes
    { "unpaid"               , FLAG_UNPAID },
    { "is_aged"              , FLAG_IS_AGED },
    { "make_invisible"       , FLAG_MAKE_INVISIBLE },
    { "make_ethereal"        , FLAG_MAKE_ETHEREAL },
    { "is_named"             , FLAG_IS_NAMED },
    { "no_teleport"          , FLAG_NO_TELEPORT },
    { "corpse"               , FLAG_CORPSE },
    { "corpse_forced"        , FLAG_CORPSE_FORCED },
    { "player_only"          , FLAG_PLAYER_ONLY },
    { "no_prayers"           , FLAG_NO_PRAYERS },
    { "one_drop"             , FLAG_ONE_DROP },
    { "cursed_perm"          , FLAG_PERM_CURSED }, // see end fixes
    { "damned_perm"          , FLAG_PERM_DAMNED }, // see end fixes
    { "door_closed"          , FLAG_DOOR_CLOSED },
    { "was_reflected"        , FLAG_WAS_REFLECTED },
    { "is_missile"           , FLAG_IS_MISSILE },
    { "is_assassin"          , FLAG_IS_ASSASSINATION },
    { "no_save"              , FLAG_NO_SAVE },
    { "pass_ethereal"        , FLAG_PASS_ETHEREAL },
    { NULL                   , 0 }
};

typedef struct _attack_resists_types
{
    char *const name;
    int index;
}_attack_resists_types;

#define ATTACK_RESISTS_TYPES_MAX 32
struct _attack_resists_types attack_resists_types[ATTACK_RESISTS_TYPES_MAX] =
{
    { "impact"       , ATNR_IMPACT },
    { "fire"         , ATNR_FIRE },
    { "electricity"  , ATNR_ELECTRICITY },
    { "cold"         , ATNR_COLD },
    { "confusion"    , ATNR_CONFUSION },
    { "acid"         , ATNR_ACID },
    { "drain"        , ATNR_DRAIN },
    { "weaponmagic"  , ATNR_WEAPONMAGIC },
    { "poison"       , ATNR_POISON },
    { "slow"         , ATNR_SLOW },
    { "paralyze"     , ATNR_PARALYZE },
    { "fear"         , ATNR_FEAR },
    { "cancellation" , ATNR_CANCELLATION },
    { "depletion"    , ATNR_DEPLETION },
    { "death"        , ATNR_DEATH },
    { "chaos"        , ATNR_CHAOS },
    { "countermagic" , ATNR_COUNTERMAGIC },
    { "godpower"     , ATNR_GODPOWER },
    { "internal"     , ATNR_INTERNAL },
    { "lifesteal"    , ATNR_LIFESTEAL },
    { "slash"        , ATNR_SLASH },
    { "cleave"       , ATNR_CLEAVE },
    { "pierce"       , ATNR_PIERCE },
    { "nether"       , ATNR_NETHER },
    { "sonic"        , ATNR_SONIC },
    { "psionic"      , ATNR_PSIONIC },
    { "light"        , ATNR_LIGHT },
    { "channelling"  , ATNR_CHANNELLING },
    { "aether"       , ATNR_AETHER },
    { "snare"        , ATNR_SNARE },
    { "shadow"       , ATNR_SHADOW },
    { "corruption"   , ATNR_CORRUPTION }
};

// instead of global variables, we have an extended object structure during loader processing
// so each object has his own work environment, we only need to pass a pointer to this structure from function to function
// this is still not optimal, but allow theoretically "endless" recursions
// some values are used to pass info to load_object call, some are only used inside parsing,
// some are needed to send back values to the outside
// we could optimize here much more, this is mainly a first step to clean/remove old loader logics around flex
struct _obX
{
  char *sp; // pointer to a memory string we want parse
  FILE *fp; // pointer to an (open) file we want to parse

  int fix; // set to 1 when we want the special fix after object load
  artifact_t *amask_art; // pointer to an artifact, we want to parse in as an amask after "end" of object
  int object_load_flag; // 1 object mode, only used around speed fixing
  int mpart; // 0 singlepart detected, 1 multipart detected
  int mapflags; // used for some fixing, see fix_after_load_special
  float old_sleft; // used for some fixing, see fix_after_load_special
};

// todo this should go other place later
extern int load_objectX(object_t *ob, struct _obX *obX);

// we do this always when reaching "end"
int fix_after_load_always(object_t *ob, struct _obX *obX)
{
        // parsing extensionally amask should really be done only once and at the right place,
        // thinking of this like we parse more lines in our object, this can undo ALL fixes we done before.
        // so I think this should be able to undo all previous parsed lines from our object,
        // but should not be able to undo fixes after text parsing.
        if (obX->amask_art)
        {
            // todo
            // here we parse in more lines in our object and we trigger another "end"
            // so we have unnecessary redundant fixing calls for our object
            give_artifact_abilities(ob, obX->amask_art);
        }

        if (ob->egomode > 0 && !ob->egoname)
        {
            egoitem_old_to_new(ob);
        }

        // missing op->name, we take name from op->arch->name, see parse_cmd "object"
        if (!ob->name)
        {
            // we can only do this, if we have a linked arch
            if (ob->arch && ob->arch->name)
            {
                // LOG(llevInfo, "INFO: fix_after_load_always: no name, fix to %s\n", op->arch->name);
                SHSTR_FREE_AND_ADD_STRING(ob->name, ob->arch->name);
            }
        }

        // now we have perhaps a container object with FLAG_NO_INVENTORY and a ton of items in ...
        // we break this, this could also happen when we have a missing "end" between objects
        if (ob->inv && QUERY_FLAG(ob, FLAG_NO_INVENTORY))
        {
            if (ob->type == CONTAINER)
            {
                LOG(llevError, "ERROR: fix_after_load(): Container object %s with inventory flagged with FLAG_NO_INVENTORY\n", ob->name);
                return -1;
            }

            if (ob->buffed) // temporary log this
            {
                 LOG(llevInfo, "INFO: fix_after_load(): buffed Object %s with FLAG_NO_INVENTORY\n", ob->name);
            }
            // ignore other possible ob->inv situations
            // I think FLAG_NO_INVENTORY should only forbid ob->inv for containers?
        }

        if (QUERY_FLAG(ob, FLAG_SYS_OBJECT))
        {
            /* FIXME: All system objects should be unidentifiable but these are (and
             * must be) distinct flags. Eventually I will add 'unidentifiable 1' as
             * appropriate to arches, etc. But for now this will do.
             *
             * -- Smacky 20200816 */
             // todo, we could simplify this, go in identify logics and make a check there for system objects?
             // but looks like we have also redundant extra checks for this at other places
            SET_FLAG(ob, FLAG_UNIDENTIFIABLE);
        }

        if (QUERY_FLAG(ob, FLAG_CAN_STACK))
        {
            if (ob->nrof == 0) ob->nrof = 1;
        }

        if (QUERY_FLAG(ob, FLAG_PERM_CURSED))
        {
            SET_FLAG(ob, FLAG_CURSED);
        }

        if (QUERY_FLAG(ob, FLAG_PERM_DAMNED))
        {
            SET_FLAG(ob, FLAG_DAMNED);
        }

        // debug feature if needed (is this still working?)
        /*if (QUERY_FLAG(ob, FLAG_ANIMATE))
        {
            SET_FLAG(ob, FLAG_CLIENT_SENT);
        }*/

        // we still need to remember this codeline?
        /*if (QUERY_FLAG(ob, FLAG_SLEEP))
        {
            //(LOG(llevDebug," Warning: Object %s has sleep set in arch.\n", ob->name);
        }*/
}

// this was only done in old loader when we were in mode LO_REPEAT, LO_MEMORYMODE and not in mode LO_LINEMODE
void fix_after_load_special(object_t *ob, struct _obX *obX)
{
    // when item_quality is 0, take the material_real quality value when there is one
    if (ob->material && !ob->item_quality && ob->material_real >= 0)
    {
        ob->item_quality = material_real[ob->material_real].quality;
    }

    // when item_condition is 0, adjust it to 100
    if (!ob->item_condition)
    {
        ob->item_condition = 100;
    }

    /* ok... now we have our old speed values and our new ones. */
    if (!(obX->mapflags & MAP_STATUS_STYLE))
    {
        /* if set, our old speed values comes from a valid source (arches?) outside. */
        if (obX->object_load_flag)
        {
            /* ok - ONLY change something when we
             * a.) don't have fix set speed_left in the loading
             * b.) we have negative speed
             */
            if (obX->old_sleft==ob->speed_left && ob->speed<0.0f)
            {
                /* if we have now a negative speed - use default arch speed left for new random set */
                if (ob->speed < 0.0f)
                    ob->speed_left = ob->speed_left + (float)(RANDOM() % 90) / 100.0f;
            }
        }
        else /* arch load... perhaps a map */
        {
            /* only do this when we have not loaded a fix speed_left and speed is <0 */
            if (ob->speed < 0.0f && ob->speed_left == ob->arch->clone.speed_left)
                ob->speed_left = ob->speed_left + (float)(RANDOM() % 90) / 100.0f;
        }

        // I think this should be done for sure earlier and only once in fix_after_load_always
        // this could undo all our necessary fixes we made before, I don't think this is right place here
        /*if(obX.amask_art)
            give_artifact_abilities(op, opX.amask_art);*/

        update_ob_speed(ob);

        // what is this line ???
        if (object_initializers[ob->type] != NULL)
            object_initializers[ob->type](ob);

        if (ob->buffed && ob->inv)
        {
            buff_fix_stats(ob);
        }
    }
}

// we return 1 when we have a valid end
// for "More" we have now opX.mpart we can toogle to 1 for multipart
// we return 0, when we have other valid cmd or we want to ignore a non valid cmd
// we return -1 for errors
// handling all around msg and endmsg is done in parse_line
// parse_line don't send empty cmd or empty val, if they are not NULL, they have at least one non \0 char in
int parse_cmd(char *cmd, char *val, object_t *ob, struct _obX *obX)
{
#define CMD(x) (strcmp(cmd, x) == 0)
#define VAL(x) (strcmp(val, x) == 0)
#define IVAL atoi(val) // atoi(NULL) or atoi("") should lead to 0
#define LVAL atol(val) // same here
#define FVAL (float) atof(val) // and here

    // LOG(llevInfo, "---INFO_CMD: %s %s\n", cmd?cmd:"NULL", val?val:"NULL");
    if (!cmd)
    {
        LOG(llevError, "ERROR: parse_cmd(): called with no cmd.\n");
        return -1;
    }
    else if (CMD("end"))  // if (strcmp(cmd, "end") == 0)
    {
        if (val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): invalid chars behind end: %s\n", val);
        }

        // A full object has been successfully read in.
        // we do now all extensional adjustments after a full object load (reaching "end")
        // doing this here, means some additionally if checks, but leads to a cleaner loader logic.
        fix_after_load_always(ob, obX);

        // old loader doesn't triggered this in LO_LINEMODE
        if (obX->fix)
        {
            fix_after_load_special(ob, obX);
        }
        return 1; // we have a valid "end"
    }
    else if (CMD("More"))
    {
        if (val)
        {
            LOG(llevInfo, "INFO: parse_cmd: invalid chars behind more: %s\n", val);
        }

        if (obX->mpart)
        {
            LOG(llevError, "ERROR: parse_cmd: previous not finished more definition.\n");
            return -1;
        }
        obX->mpart = 1;
    }
    else if (CMD("arch"))
    {
        if (ob->arch) // this is probably start of a new object we need to put in ob->inv (inventory/buffed item)
        {
            if (!val)
            {
                LOG(llevError, "ERROR: parse_cmd(): arch without name.\n");
                return -1;
            }

            // to go recursive we need a new object and a new obX environment
            object_t *tmp = NULL;
            tmp = get_object();

            if ((tmp->arch = find_archetype(val)))
            {
                copy_object_data(&tmp->arch->clone, tmp);
            }
            else
            {
                tmp = create_singularity(val); // we start with our fail save arch definition
            }

            struct _obX tmp_obX = { obX->sp, obX->fp, obX->fix, NULL, 0, 0, obX->mapflags, 0.0f };
            // todo send 0.0f for non speed_left ???

            // start recursion
            // !after starting the recursion, we can't use cmd and val pointers any more
            // both pointers target the static line_buffer, we use for all recursion same
            if (load_objectX(tmp, &tmp_obX) == 1)
            {
                // we could forbid or log this, but could be, the type definition of parent object
                // is behind the child definitions, then we would fail here to find this
                /* if (tmp->type == CONTAINER && ob->type == CONTAINER)
                {
                    LOG(llevMapbug, "INFO: parse_cmd(): insert container %s in container %s.\n", STRING_SAFE(tmp->name), STRING_SAFE(ob->name));
                }*/

                if (!insert_ob_in_ob(tmp, ob))
                {
                    LOG(llevInfo, "INFO: parse_cmd(): insert object %s in object %s failed.\n", STRING_SAFE(tmp->name), STRING_SAFE(ob->name));
                }

                // to check at this place for FLAG_NO_INVENTORY is unlogic.
                // if someone defines this flag in parent object after the inventory object block,
                // then the inventory object would be inserted before logic could react on FLAG_NO_INVENTORY!
                // this is reason we must do such checks at the "end" of the parent object
                // see fix_after_load_always
            }
            // update the outer string pointer if necessary
            if (obX->sp)
            {
                obX->sp = tmp_obX.sp;
            }
        }
        else // archetype definition for the current object
        {
            ob->arch = find_archetype(val);
            if (ob->arch)
                copy_object_data(&ob->arch->clone, ob);
            else
            {
                // we can't create singularity direct to ob pointer,
                // because create_singularity would create a new object, where old object would be lost in memory
                object_t *tmp;
                tmp = create_singularity(val);
                copy_object_data(tmp, ob); // copy_object_data re(initialize) ob before copying
            }
        }
    }
    else if (CMD("Object"))
    {
        // when parsing "artifacts" we have "Object" definitions without values, so this must be handled for sure outside in artifact loader
        if (val == NULL)
        {
            LOG(llevError, "ERROR: parse_cmd(): Object lacks name\n");
            return -1;
        }

        // if we have ob->name we refuse to parse
        // this would lead only to trouble, because this could mean multiply "Object" commands, (double used or missing "end")
        // or a possible "name" command before our "object" command
        // theoretically this could also mean an object in an object, but our current design don't support this
        // for this we use "arch" command to load items in container items
        // old loader has not this check, if this leads to loader problems we must remove this additionally check
        if (ob->name)
        {
            LOG(llevError, "ERROR: parse_cmd(): Object is already named by %s, cancel %s %s\n", ob->name, cmd, val );
            return -1;
        }

        // to be compatible to old loader we must set the arch name here.
        // this means first object definition is used for arch name.
        // -> this happens, when we read in "archetypes", where "object" marks the start of the object block
        if (ob->arch != NULL)
        {
            SHSTR_FREE_AND_ADD_STRING(ob->arch->name, val);
        }

        // I removed setting ob->name
        // Setting ob->name here, allows to create objects without additionally "name" definitions.
        // I found a lot "object" and "name" definitions with same values in archetypes file
        // this was leading to a unnecessary redundant setting of ob->name
        // old logic also prevented the possibility to locate double "name" definitions
        // I change this to the following rule:
        // We don't set the name here and instead check for this in fix_after_load_always when we reached "end"
        // If we have no ob->name we copy ob->arch->name to ob->name, if this is possible
        // If this leads to compatible problems, we need undo this
        // SHSTR_FREE_AND_ADD_STRING(ob->name, val);

        obX->object_load_flag = 1; // this is only used to toggle the speed_fix to "fix_speed for object if necessary"
    }
    else if (CMD("amask"))
    {
        if (val == NULL)
        {
            LOG(llevMapbug, "MAPBUG: parse_cmd(): amask without val.\n");
            return 0;
        }

        if (obX->amask_art)
        {
            LOG(llevMapbug, "MAPBUG: parse_cmd(): amask is already set, cancel %s %s.\n", cmd, val );
            return 0;
        }

        if (!(obX->amask_art = find_artifact(val)))
            LOG(llevMapbug, "MAPBUG: parse_cmd(): amask->find_artifact(): unknown artifact %s.\n", val);
    }
    else if (CMD("name"))
    {
        if (val == NULL)
        {
            LOG(llevMapbug, "MAPBUG: parse_cmd(): name without val.\n");
            return 0;
        }

        // when loading maps, we could have a lot items, named first to default arches and then replaced by unique names
        /* if (ob->name)
        {
            LOG(llevInfo, "INFO: parse_cmd(): name is already %s, overwriting to %s.\n", ob->name, val);
        }*/

        SHSTR_FREE_AND_ADD_STRING(ob->name, val);
        // we don't handle old egoitems here anymore, we do this when we reach "end" in fix_after_load_always
    }
    else if (CMD("title"))
    {
        if (val == NULL)
        {
            LOG(llevMapbug, "MAPBUG: parse_cmd(): title without value.\n");
            return 0;
        }
        SHSTR_FREE_AND_ADD_STRING(ob->title, val);
    }
    else if (CMD("race"))
    {
        SHSTR_FREE_AND_ADD_STRING(ob->race, val);
    }
    else if (CMD("slaying"))
    {
        SHSTR_FREE_AND_ADD_STRING(ob->slaying, val);
    }
    else if (CMD("other_arch"))
    {
        ob->other_arch = find_archetype(val);
    }
    else if (CMD("animation"))
    {
        ob->animation_id = VAL("NONE")?0:find_animation (val);
        /*if (VAL("NONE"))
            ob->animation_id = 0;
        else
            ob->animation_id = find_animation (val);*/
    }
    else if (CMD("inv_animation"))
    {
        ob->inv_animation_id = VAL("NONE")?0:find_animation (val);
        /*if (VAL("NONE"))
            ob->inv_animation_id = 0;
        else
            ob->inv_animation_id = find_animation (val);*/
    }
    else if (CMD("object_int1"))
    {
        ob->enemy_count = IVAL;
    }
    else if (CMD("object_int2"))
    {
        ob->attacked_by_count = IVAL;
    }
    else if (CMD("object_int3"))
    {
        ob->owner_count = IVAL;
    }
    else if (CMD("last_heal"))
    {
        ob->last_heal = IVAL;
    }
    else if (CMD("+last_heal"))
    {
        ob->last_heal += IVAL;
    }
    else if (CMD("%last_heal"))
    {
        ob->last_heal += (int)(FVAL * ob->last_heal);
    }
    else if (CMD("last_sp"))
    {
        ob->last_sp = IVAL;
    }
    else if (CMD("+last_sp") || CMD("last_sp_add")) // we should choose one syntax and deprecate the other
    {
        ob->last_sp += IVAL;
    }
    else if (CMD("%last_sp"))
    {
        ob->last_sp += (int)(FVAL * ob->last_sp);
    }
    else if (CMD("last_grace"))
    {
        ob->last_grace = IVAL;
    }
    else if (CMD("+last_grace"))
    {
        ob->last_grace += IVAL;
    }
    else if (CMD("%last_grace"))
    {
        ob->last_grace += (int)(FVAL * ob->last_grace);
    }
    else if (CMD("last_eat"))
    {
        ob->last_eat = IVAL;
    }
    else if (CMD("+last_eat"))
    {
        ob->last_eat += IVAL;
    }
    else if (CMD("%last_eat"))
    {
        ob->last_eat += (int)(FVAL * ob->last_eat);
    }
    else if (CMD("speed"))
    {
        ob->speed = FVAL;
    }
    else if (CMD("+speed"))
    {
        ob->speed += FVAL;
    }
    else if (CMD("%speed"))
    {
        ob->speed += FVAL * ob->speed;
    }
    else if (CMD("deflect_spell")) // deprecated, use deflect_castable
    {
        ob->deflect_castable = IVAL;
    }
    else if (CMD("deflect_castable"))
    {
        ob->deflect_castable = IVAL;
    }
    else if (CMD("+deflect_castable"))
    {
        ob->deflect_castable += IVAL;
    }
    else if (CMD("%deflect_castable"))
    {
        ob->deflect_castable += (int)(FVAL * ob->deflect_castable);
    }
    else if (CMD("deflect_missile"))
    {
        ob->deflect_missile = IVAL;
    }
    else if (CMD("+deflect_missile"))
    {
        ob->deflect_missile += IVAL;
    }
    else if (CMD("%deflect_missile"))
    {
        ob->deflect_missile += (int)(FVAL * ob->deflect_missile);
    }
    else if (CMD("speed_left"))
    {
        ob->speed_left = FVAL;
    }
    else if (CMD("face"))
    {
        // we really need register here?
        register int _face_ = FindFace(val, 0);
        ob->face = &new_faces[_face_ ];

        if(!_face_)
            LOG(llevMapbug,"MAPBUG: Object %s - can't find face %s.\n",
                ob->arch?(ob->arch->name?ob->arch->name:"<no arch name>"):"<no ->arch>", val);
    }
    else if (CMD("inv_face"))
    {
        // we really need register here?
        register int _face_ = FindFace(val, 0);
        ob->inv_face = &new_faces[_face_ ];

        if (!_face_)
            LOG(llevMapbug,"MAPBUG: Object %s - can't find inv_face %s.\n",
                ob->arch?(ob->arch->name?ob->arch->name:"<no arch name>"):"<no ->arch>" , val);
    }
    else if (CMD("str"))
    {
        ob->stats.Str = IVAL;
    }
    else if (CMD("+str"))
    {
        ob->stats.Str += IVAL;
    }
    else if (CMD("%str"))
    {
        ob->stats.Str += (int)(FVAL * ob->stats.Str);
    }
    else if (CMD("dex"))
    {
        ob->stats.Dex = IVAL;
    }
    else if (CMD("+dex"))
    {
        ob->stats.Dex += IVAL;
    }
    else if (CMD("%dex"))
    {
        ob->stats.Dex += (int)(FVAL * ob->stats.Dex);
    }
    else if (CMD("con"))
    {
        ob->stats.Con = IVAL;
    }
    else if (CMD("+con"))
    {
        ob->stats.Con += IVAL;
    }
    else if (CMD("%con"))
    {
        ob->stats.Con += (int)(FVAL * ob->stats.Con);
    }
    else if (CMD("wis"))
    {
        ob->stats.Wis = IVAL;
    }
    else if (CMD("+wis"))
    {
        ob->stats.Wis += IVAL;
    }
    else if (CMD("%wis"))
    {
        ob->stats.Wis += (int)(FVAL * ob->stats.Wis);
    }
    else if (CMD("cha"))
    {
        ob->stats.Cha = IVAL;
    }
    else if (CMD("+cha"))
    {
        ob->stats.Cha += IVAL;
    }
    else if (CMD("%cha"))
    {
        ob->stats.Cha += (int)(FVAL * ob->stats.Cha);
    }
    else if (CMD("int"))
    {
        ob->stats.Int = IVAL;
    }
    else if (CMD("+int"))
    {
        ob->stats.Int += IVAL;
    }
    else if (CMD("%int"))
    {
        ob->stats.Int += (int)(FVAL * ob->stats.Int);
    }
    else if (CMD("pow"))
    {
        ob->stats.Pow = IVAL;
    }
    else if (CMD("+pow"))
    {
        ob->stats.Pow += IVAL;
    }
    else if (CMD("%pow"))
    {
        ob->stats.Pow += (int)(FVAL * ob->stats.Pow);
    }
    else if (CMD("hp"))
    {
        ob->stats.hp = IVAL;
    }
    else if (CMD("+hp"))
    {
        ob->stats.hp += IVAL;
    }
    else if (CMD("%hp"))
    {
        ob->stats.hp += (int)(FVAL * ob->stats.hp);
    }
    else if (CMD("maxhp"))
    {
        ob->stats.maxhp = IVAL;
    }
    else if (CMD("+maxhp"))
    {
        ob->stats.maxhp += IVAL;
    }
    else if (CMD("%maxhp"))
    {
        ob->stats.maxhp += (int)(FVAL * ob->stats.maxhp);
    }
    else if (CMD("sp"))
    {
        ob->stats.sp = IVAL;
    }
    else if (CMD("+sp"))
    {
        ob->stats.sp += IVAL;
    }
    else if (CMD("%sp"))
    {
        ob->stats.sp += (int)(FVAL * ob->stats.sp);
    }
    else if (CMD("maxsp"))
    {
        ob->stats.maxsp = IVAL;
    }
    else if (CMD("+maxsp"))
    {
        ob->stats.maxsp += IVAL;
    }
    else if (CMD("%maxsp"))
    {
        ob->stats.maxsp += (int)(FVAL * ob->stats.maxsp);
    }
    else if (CMD("grace"))
    {
        ob->stats.grace = IVAL;
    }
    else if (CMD("+grace"))
    {
        ob->stats.grace += IVAL;
    }
    else if (CMD("%grace"))
    {
        ob->stats.grace += (int)(FVAL * ob->stats.grace);
    }
    else if (CMD("maxgrace"))
    {
        ob->stats.maxgrace = IVAL;
    }
    else if (CMD("+maxgrace"))
    {
        ob->stats.maxgrace += IVAL;
    }
    else if (CMD("%maxgrace"))
    {
        ob->stats.maxgrace += (int)(FVAL * ob->stats.maxgrace);
    }
    else if (CMD("exp"))
    {
        ob->stats.exp = IVAL;
    }
    else if (CMD("+exp"))
    {
        ob->stats.exp += IVAL;
    }
    else if (CMD("%exp"))
    {
        ob->stats.exp += (int)(FVAL * ob->stats.exp);
    }
    else if (CMD("food"))
    {
        ob->stats.food = IVAL;
    }
    else if (CMD("+food"))
    {
        ob->stats.food += IVAL;
    }
    else if (CMD("%food"))
    {
        ob->stats.food += (int)(FVAL * ob->stats.food);
    }
    else if (CMD("dam"))
    {
        ob->stats.dam = IVAL;
    }
    else if (CMD("+dam") || CMD("dam_add"))  // we should choose one syntax and deprecate the other
    {
        ob->stats.dam += IVAL;
    }
    else if (CMD("%dam"))
    {
        ob->stats.dam += (int)(FVAL * ob->stats.dam);
    }
    else if (CMD("wc"))
    {
        ob->stats.wc = IVAL;
    }
    else if (CMD("+wc") || CMD("wc_add"))  // we should choose one syntax and deprecate the other
    {
        ob->stats.wc += IVAL;
    }
    else if (CMD("%wc"))
    {
        ob->stats.wc += (int)(FVAL * ob->stats.wc);
    }
    else if (CMD("ac"))
    {
        ob->stats.ac = IVAL;
    }
    else if (CMD("+ac") || CMD("ac_add"))  // we should choose one syntax and deprecate the other
    {
        ob->stats.ac += IVAL;
    }
    else if (CMD("%ac"))
    {
        ob->stats.ac += (int)(FVAL * ob->stats.ac);
    }
    else if (CMD("thac0"))
    {
        ob->stats.thac0 = IVAL;
    }
    else if (CMD("+thac0"))
    {
        ob->stats.thac0 += IVAL;
    }
    else if (CMD("%thac0"))
    {
        ob->stats.thac0 += (int)(FVAL * ob->stats.thac0);
    }
    else if (CMD("thacm"))
    {
        ob->stats.thacm = IVAL;
    }
    else if (CMD("+thacm"))
    {
        ob->stats.thacm += IVAL;
    }
    else if (CMD("%thacm"))
    {
        ob->stats.thacm += (int)(FVAL * ob->stats.thacm);
    }
    else if (CMD("x"))
    {
        ob->x = IVAL;
#ifdef POSITION_DEBUG
        ob->ox = ob->x;
#endif
    }
    else if (CMD("y"))
    {
        ob->y = IVAL;
#ifdef POSITION_DEBUG
        ob->oy= ob->y;
#endif
    }
    else if (CMD("z"))
    {
#ifdef USE_TILESTRETCHER
        ob->z = IVAL;
#ifdef POSITION_DEBUG
        ob->oz= ob->z;
#endif
#endif
    }
    else if (CMD("max_buffs"))
    {
        ob->max_buffs = IVAL;
    }
    else if (CMD("buffed"))
    {
        ob->buffed = IVAL;
    }
    else if (CMD("nrof"))
    {
        ob->nrof = LVAL;
    }
    else if (CMD("level"))
    {
        ob->level = IVAL;
    }
    else if (CMD("direction"))
    {
        ob->facing = ob->anim_last_facing = ob->direction = IVAL % 9;
    }
    else if (CMD("type"))
    {
        ob->type = IVAL;
    }
    else if (CMD("material"))
    {
        ob->material = IVAL;
    }
    else if (CMD("value"))
    {
        ob->value = FVAL;
    }
    else if (CMD("weight"))
    {
        ob->weight = FVAL;
    }
    else if (CMD("path_attuned"))
    {
        ob->path_attuned = IVAL;
    }
    else if (CMD("path_repelled"))
    {
        ob->path_repelled = IVAL;
    }
    else if (CMD("path_denied"))
    {
        ob->path_denied = IVAL;
    }
    else if (CMD("magic"))
    {
        ob->magic = IVAL;
    }
    else if (CMD("state"))
    {
        ob->state = IVAL;
    }
    else if (CMD("layer"))
    {
        ob->layer = IVAL;
    }
    else if (CMD("ego")) // deprecated, use egomode
    {
        if (ob->egomode == 0 && IVAL != 0)
        {
            ob->egomode = EGOITEM_MODE_UNBOUND;
        }
    }
    else if (CMD("egobound")) // deprecated, use egomode
    {
        if (ob->egomode <= 0 && IVAL != 0)
        {
            ob->egomode = EGOITEM_MODE_PLAYER;

            if (ob->name && !ob->egoname)
            {
                egoitem_old_to_new(ob);
            }
        }
    }
    else if (CMD("egoclan")) // deprecated, use egomode
    {
        if (IVAL != 0)
        {
            ob->egomode = EGOITEM_MODE_CLAN;
        }
    }
    else if (CMD("egomode"))
    {
        ob->egomode = IVAL;
    }
    else if (CMD("egoname"))
    {
        SHSTR_FREE_AND_ADD_STRING(ob->egoname, val);
    }
    else if (CMD("run_away"))
    {
        ob->run_away = IVAL;
    }
    else if (CMD("anim_speed"))
    {
        ob->anim_speed = IVAL;
    }
    else if (CMD("container"))
    {
        ob->weight_limit = IVAL;
    }
    else if (CMD("connected"))
    {
        add_button_links(ob, ob->map, val);
    }
    else if (CMD("glow_radius"))
    {
        ob->glow_radius = IVAL;
    }
    else if (CMD("randomitems"))
    {
        ob->randomitems = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
    }
    else if (CMD("+randomitems"))
    {
        ob->randomitems = link_treasurelists(ob->randomitems, val, OBJLNK_FLAG_REF);
    }
    else if (CMD("abilities"))
    {
        ob->abilities = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
    }
    else if (CMD("+abilities"))
    {
        ob->abilities = link_treasurelists(ob->abilities, val, OBJLNK_FLAG_REF);
    }
    else if (CMD("masks"))
    {
        ob->masks = load_mask_list(val);
    }
    else if (CMD("editor_folder"))
    {
        // this is needed for editor only, we ignore this here
    }
    else if (CMD("sub_type") || CMD("subtype")) // sub_type deprecated, use subtype
    {
        ob->subtype = IVAL;
    }
    else if (CMD("terrain_flag"))
    {
        ob->terrain_flag = IVAL;
    }
    else if (CMD("terrain_type"))
    {
        ob->terrain_type = IVAL;
    }
    else if (CMD("block_movement"))
    {
        ob->block_movement = IVAL;
    }
    else if (CMD("item_quality"))
    {
        ob->item_quality = IVAL;
    }
    else if (CMD("item_condition"))
    {
        ob->item_condition = IVAL;
    }
    else if (CMD("item_race"))
    {
        ob->item_race = IVAL;
    }
    else if (CMD("item_skill"))
    {
        ob->item_skill = IVAL;
    }
    else if (CMD("item_level"))
    {
        ob->item_level = IVAL;
    }
    else if (CMD("item_level_art"))
    {
         /* artifact list token - NEVER USE IN REAL ARCHES OR MAPS */
         int ival_tmp = IVAL;
         /* when we have a artifact which has a min. use level of 10
         * but we give it a mithril armour of default use level 50,
         * we will create artifact mithril armour usable for level 10!
         * this command prevent it
         */
         // ! this is messy, using this also needs define item_level before item_level_art
         if (ival_tmp <= 0 ) // this is forcing the value!
             ob->item_level = -ival_tmp;
         else if (ival_tmp > ob->item_level)
             ob->item_level = ival_tmp;
    }
    else if (CMD("material_real"))
    {
        ob->material_real = IVAL;
    }
    else if (CMD("mpart_id"))
    {
        ob->quick_pos |= (((char)IVAL)<<4);
    }
    else if (CMD("mpart_nr"))
    {
        ob->quick_pos |= (char)IVAL;
    }
    else if (CMD("weapon_speed"))
    {
        ob->weapon_speed = FVAL;
        ob->weapon_speed_left = 0; // doing this here is not best place
    }
    else
    {
        // parsing flags, some flags need special handling, this will be done after full object is loaded, when we reach end command
        int i;
        for (i = 0; flags[i].name != NULL; i++)
        {
            if (strcmp(cmd, flags[i].name) == 0)
            {
                SET_OR_CLEAR_FLAG(ob, flags[i].index, IVAL);
                return 0;
            }
        }

        // parsing attack/resists
        if (strncmp(cmd, "attack_", 7) == 0)
        {
            char *tmp;
            tmp = cmd + 7;
            for (i = 0; i < ATTACK_RESISTS_TYPES_MAX; i++)
            {
                if (strcmp(tmp, attack_resists_types[i].name) == 0)
                {
                    ob->attack[attack_resists_types[i].index] = IVAL;
                    return 0;
                }
            }
        }

        if (strncmp(cmd, "+attack_", 8) == 0)
        {
            char *tmp;
            tmp = cmd + 8;
            for (i = 0; i < ATTACK_RESISTS_TYPES_MAX; i++)
            {
                if (strcmp(tmp, attack_resists_types[i].name) == 0)
                {
                    ob->attack[attack_resists_types[i].index] += IVAL;
                    return 0;
                }
            }
        }

        if (strncmp(cmd, "resist_", 7) == 0)
        {
            char *tmp;
            tmp = cmd + 7;
            for (i = 0; i < ATTACK_RESISTS_TYPES_MAX; i++)
            {
                if (strcmp(tmp, attack_resists_types[i].name) == 0)
                {
                    ob->resist[attack_resists_types[i].index] = IVAL;
                    return 0;
                }
            }
        }

        if (strncmp(cmd, "+resist_", 8) == 0)
        {
            char *tmp;
            tmp = cmd + 8;
            for (i = 0; i < ATTACK_RESISTS_TYPES_MAX; i++)
            {
                if (strcmp(tmp, attack_resists_types[i].name) == 0)
                {
                    ob->attack[attack_resists_types[i].index] += IVAL;
                    return 0;
                }
            }
        }
        // if we can't parse a cmd, we give info and ignore this line
        LOG(llevInfo, "INFO: parse_cmd: unknown command: %s %s\n", cmd, STRING_SAFE(val)); // cmd can't be NULL, but val
    }
    return 0;
}

// function to compare a memory area with a string (used from parse_line)
// mem_end should be point on ending char \n or \0 we DON't compare
int mem_str_cmp(char* mem_start, char *mem_end, char *string_to_compare)
{
     char *mem_pos;
     char *str_pos;
     str_pos = string_to_compare;
     mem_pos = mem_start;
     while (mem_pos < mem_end)
     {
         if (*str_pos == '\0') return 0; // we are longer
         if (*mem_pos != *str_pos) return 0; // we are not equal
         mem_pos++;
         str_pos++;
     }
     if (*str_pos != '\0') return 0; // we are shorter
     return 1; // we are equal
}

// try to parse a line to get command and value
// we don't use extra buffer strings for our cmd and our val
// we use mem_str_cmp to compare for cmd inside line buffer string
// parsing messages is done here, we don't call parse_cmd
// messages are not used recursive, a message in a message makes no sense
// so should be enough to handle this static global
// we return same way, as parse_cmd (-1 error, 0 parsed a line, 1 parsed an end line)
static int msg_end = -1; // we use msg_len -1 also as flag and we can check for buffer overflow before we produce one
#define PARSE_MESSAGE_BUFFER_MAX (HUGE_BUF * 5)
static char msg_buffer[PARSE_MESSAGE_BUFFER_MAX];

// LARGE_BUF(1024) is to small, demon_plane.art has a 1351 char line, let's try HUGE_BUF(4096)
#define PARSE_LINE_BUFFER_MAX HUGE_BUF
static char line_buffer[PARSE_LINE_BUFFER_MAX];
// we work with static line_buffer, we don't need this buffer to work recursive, but ...
// ... at the moment we start a recursion in parse_cmd "arch", we can't use parent line, cmd, val pointers any more
// so all debug messages behind our call to parse_line and parse_cmd should not target line_buffer any more

// we return same as parse_cmd (-1 ERROR, 0 parsed/ignored, 1 END)
int parse_line(char *line, object_t *ob, struct _obX *obX)
{
    if (!line)
    {
        LOG(llevError, "ERROR: parse_line: line is NULL.\n");
        return -1;
    }
    // LOG(llevInfo, "---INFO_LINE: %s\n", line);

    char *cmd = NULL; // pointer to start of command in our line
    char *val = NULL; // pointer to start of value in our line

    // we use this as flags and to know the end of our non null terminated cmd and val here
    char *cmd_end = NULL; // pointer to end of command in our line
    char *val_end = NULL; // pointer to end of value in our line

    char *i;
    for (i = line; ; i++) // we have no break condition in here, we break inside the loop
    {
        if (*i == '\0') // handling endline
        {
            if (cmd_end == NULL)
            {
                if (cmd != NULL)
                {
                    cmd_end = i; // we have a command without value line
                    if (msg_end >= 0)
                    {
                        // this is one extra check, but reduces line parsing for message lines to necessary limit
                        // in message mode we only need to scan for "endmsg"
                        // everything else is a message line we can break line parsing
                        if (!mem_str_cmp(cmd, cmd_end, "endmsg")) break;
                    }
                }
            }
            else if (val_end == NULL)
            {
                if (val != NULL)
                {
                    val_end = i; // we have a command with value line
                }
            }
            break;
        }

        if (*i == ' '  || *i == '\t') // check for separators like space or tab and react
        {
            if (cmd == NULL) continue; // ignore line leading space/tabs

            if (cmd_end == NULL) // mark end of cmd
            {
                cmd_end = i;
                if (msg_end >= 0)
                {
                    if (!mem_str_cmp(cmd, cmd_end, "endmsg")) break;
                }
                continue;
            }

            if (val == NULL) continue; // ignore space/tabs between cmd and val

            if (val_end == NULL)
            {
                val_end = i;
            }
            continue;
        }
        else if (*i == '#') // this is nearly same than handling space/tabs, except we don't continue line parsing after finding a #
        {
            if (cmd == NULL) break;

            if (cmd_end == NULL)
            {
                cmd_end = i;
            }
            if (val == NULL) break;

            if (val_end == NULL)
            {
                val_end = i;
            }
            break;
        }
        else // all other chars
        {
            if (cmd == NULL) // no cmd?
            {
                cmd = i; // then set cmd pointer to this position
            }
            else if (cmd_end == NULL)
            {
                continue; // this char belongs to our command
            }
            else if (val == NULL) // no value?
            {
                val = i; // then set val pointer to this position
            }
            else if (val_end == NULL)
            {
                continue; // this char belongs to our value
            }
            else
            {
                // some commands allow val with multiply spaces in
                // we undo the end mark and continue read in
                val_end = NULL;
                continue;
            }
        }
    }

    // in message mode, we need to check for endmsg first, before we handle message lines
    if (cmd && mem_str_cmp(cmd, cmd_end, "endmsg"))
    {
        if (val)
        {
            LOG(llevInfo, "INFO: parse_line: invalid chars behind endmsg\n");
        }

        if (msg_end < 0)
        {
            LOG(llevError, "ERROR: parse_line: endmsg without msg block.\n");
            return -1;
        }

        SHSTR_FREE_AND_ADD_STRING(ob->msg, msg_buffer);

        msg_end = -1;
        return 0;
    }

    // we are in message mode
    if (msg_end >= 0)
    {
        // copy line to buffer, if buffer is big enough
        int len = strlen(line);
        if (len + msg_end + 1 > PARSE_MESSAGE_BUFFER_MAX) // +1 for \n
        {
              LOG(llevError, "ERROR: parse_line: message buffer overflow\n");
              return -1;
        }
        else
        {
            // we have another line, we write a \n first
            msg_buffer[msg_end] = '\n';

            char *j;
            for (j = line; ; j++)
            {
              msg_end++;
              msg_buffer[msg_end] = *j;
              if (*j == '\0') break;
            }
            return 0;
        }
    }

    if (mem_str_cmp(cmd, cmd_end, "msg"))
    {
        if (val)
        {
            LOG(llevInfo, "INFO: parse_line: invalid chars behind msg\n");
        }

        if (msg_end >= 0)
        {
             LOG(llevError, "ERROR: parse_line: previous msg without endmsg block\n");
             return -1;
        }

        msg_end = 0; // toggle message mode on (>=0) and init to 0
        *msg_buffer = '\0'; // till now we have an empty message
        return 0;
    }

    // handle all in relation to no messages
    if (cmd)
    {
        if (cmd) *cmd_end = '\0';
        if (val) *val_end = '\0';

        return (parse_cmd(cmd, val, ob, obX)); // val could be NULL for single commands like "end"
    }

    return 0; // cmd == NULL means empty lines, or space/comment lines, we ignore outside message mode
}

// parse string is currently used from two calls
// load_object_str its mainly a full object in "arch...\nend" block
// give_artifact_abilities is mainly a full "...\nend" block without the leading "object" line
// we return -1 ERROR, 0 parsed to end of string without finding END, 1 END
// we update obX_sp here, so we can go recursive
int parse_string(object_t *ob, struct _obX *obX)
{
    if (!obX->sp || !ob)
    {
        LOG(llevError, "ERROR: parse_string: sanity failed.\n");
        return -1;
    }

    int i = 0; // index in line buffer and also len of this
    char *pos; // extensional pointer in line buffer to speed up the comparisons
    // -> where (i)ndex is increasing each loop to next index, pos pointer stays on last copied char
    char *pos_str; // position in string to parse
    int return_value = 0;

    while(1) // endless outer loop, we break when we reach 0 in our string
    {
        pos_str = obX->sp; // set pointer to next unread char in string
        i = 0; // (re)set to start of line buffer (index)
        pos = line_buffer; // .. and (pointer)

        while(1) // inner loop we break when we reach end of line, 0 or when buffer is full
        {
            if (i < PARSE_LINE_BUFFER_MAX)
            {
                line_buffer[i] = *pos_str;
                pos = line_buffer + i;
                pos_str++;

                // theoretically we could have 3 different line breaks \r \n and \r\n, here we don't handle \r and focus on \r\n and \n
                if (*pos == '\r') continue; // if we are sure, we have clean \n line breaks we could work without this line
                // but better use this check, risk is to high to handle files with windows line breaks
                // so we mainly ignore \r and don't increase i, wait for \n, 0 or EOF

                i++;
                if (*pos == '\n' || *pos == 0)
                {
                    break;
                }
            }
            else
            {
                LOG(llevError, "ERROR: parse_string: line to long for buffer.\n");
                return -1;
            }
        }

        if (*pos == '\n')
        {
            *pos = '\0';
            obX->sp = pos_str; // keep this pointer up to date, so recursion works
            int return_value = parse_line(line_buffer, ob, obX);

            if (return_value)
            {
                // we break on all, except 0
                // so we break on end, end(more), EOF and ERROR
                // so if parse_cmd wants us to continue parsing, when it got an invalid line to ignore it should better send 0
                return return_value;
            }
            continue; // try to get next line
        }
        else if (*pos == '\0')
        {
            obX->sp = NULL; // keep this pointer up to date, so recursion works
            return parse_line(line_buffer, ob, obX);  // stop file parsing
        }
        else
        {
            // this should not be reached
            LOG(llevError, "ERROR: parse_string:  unexpected error. stop file parsing.\n");
            return -1;
        }
    }
}

// getc() has a read-buffer filled by the I/O system.
// so no need to care about file buffering, we use getc till we find "\n", EOF or "\0"

// parse_file, needs a valid file pointer (obX.fp) to an open file
// handles \r\n and \n to call parse_line only with complete lines, function don't support \r end lines (old macs)
int parse_file(object_t *ob, struct _obX *obX)
{
    if (!obX->fp || !ob)
    {
        LOG(llevError, "ERROR: parse_file: sanity failed.\n");
        return -1;
    }

    int i = 0; // index in line buffer and also len of this
    char *pos; // extensional pointer in line buffer to speed up the comparisons
    // -> where (i)ndex is increasing each loop to next index, pos pointer stays on last copied char

    while(1) // outer loop we break when we reach EOF or 0 in our file
    {
        i = 0; // (re)set to start of line buffer (index)
        pos = line_buffer; // .. and (pointer)

        while(1) // inner loop we break when we reach end of line, EOF, 0 or when buffer is full
        {
            if (i < PARSE_LINE_BUFFER_MAX)
            {
                line_buffer[i] = getc(obX->fp);
                pos = line_buffer + i;

                // theoretically we could have 3 different line breaks \r \n and \r\n, here we don't handle \r and focus on \r\n and \n
                if (*pos == '\r') continue; // if we are sure, we have clean \n line breaks we could work without this line
                // but better use this check, risk is to high to handle files with windows line breaks
                // so we mainly ignore \r and don't increase i, wait for \n, 0 or EOF

                i++;
                if (*pos == '\n' || *pos < 1) // pos < 1 is EOF and "\0" check in once (I hope)
                {
                    break;
                }
            }
            else
            {
                LOG(llevError, "ERROR: parse_file: line to long for buffer.\n");
                return -1;
            }
        }

        if (*pos == '\n')
        {
            *pos = '\0';
            int return_value = parse_line(line_buffer, ob, obX);

            if (return_value)
            {
                // we break on all, except 0
                // so we break on end, end(more), EOF and ERROR
                // so if parse_cmd wants us to continue parsing, when it got an invalid line to ignore it should better send 0
                return return_value;
            }
            continue; // try to get next line
        }
        else if (*pos == EOF)
        {
            // reaching end of file, parse this line and stop here for sure
            *pos = '\0';
            return parse_line(line_buffer, ob, obX);
        }
        else if (*pos == '\0') // if last char is 0, we have an invalid text file
        {
            LOG(llevError, "ERROR: parse_file: found \\0 in file. stop file parsing\n");
            return -1;
        }
        else
        {
            // this should not be reached, but to be save we should do something here
            LOG(llevError, "ERROR: parse_file: unexpected error. stop file parsing\n");
            return -1;
        }
    }
}

// old comments load_object for some infos in relation to compatibility
/* Loads an object from the given file-pointer.
 * Variables will be read and parsed and patched into the object
 * until the string "end" is reached, or the end of the file. // TODO, how we handle error breaks
 *
 * bufstat is used to determine various file attributes:
 *  LO_REPEAT (0): We are reading from the same buffer as the last call.
 *  LO_LINEMODE (1): file that is being read from is multi purpose (ie, other functions
 *    will also be reading from this (treasure file, artifacts.)
 *  LO_MEMORYMODE (4): read from a memory buffer instead of a file.
 */

/* load_object() is now recursive safe - this kind of call can happens when a multi
 * arch is expanded after loading in a map and out_of_map() triggers a map loading for
 * parts in a different map. Because we don't need any order of objects when we load a map,
 * this will work fine.
 * Note: load_object can be called with fp = FILE * and fp = char * - so we have here void used
 */

/* note: at this point we have perhaps a "arch" parse or a "object"
 * parse - we don't know. "arch" parse means, arches are loaded - we
 * hit a arch command and pre-load our object data - then we go on and
 * parse the difference in. If we hit a "object" command, we had outside
 * this function pre-loaded the arch. in the first case, the next 2
 * values are undefined - in the last case, these values are the arch
 * pre sets. We need to track this down to adjust for the "real ingame"
 * object the right speed & speed_left.
 */

// old LO_REPEAT loops in flex_load, LO_LINEMODE loops in load_object
// -> unnecessary redundant logic, we loop both now in parse_file
// but LO_LINEMODE skips behind adjustments in load_object, where LO_REPEAT is doing this (we keep this logic for compatibility)

// compatible jump in, temporary jumpin to test new loader
// this should replace the loader.c load_object function
// at some point it would be better to jump in load_objectX, but this needs changes in the calling functions
int load_object_(void *fp, object_t *ob, int bufstate, int mapflags)
{
    // we replace bufstate by this logic
    // LO_MEMORYMODE sets obX.sp string pointer
    // LO_REPEAT and LO_LINEMODE sets obX.fp file pointer
    // when we call new load_objectX with both pointers non NULL, we prefer handling the string pointer first
    // we adjust obX.fix for LO_MEMORYMODE and LO_REPEAT, but not for LO_LINEMODE

    struct _obX obX = { NULL, NULL, 0, NULL, 0, 0, mapflags, ob->speed_left };
    // we replace static global with this structure, so we can go real recursive
    // we can keep msg_buffer and line_buffer static, they don't go recursive
    // obX.amask_art = NULL; // normally we should init this with NULL, but theoretically we could send also an amask from outside
    // obX.object_load_flag = 0; // 0=arch load (default) 1=object load
    // obX.mpart = 0; // we need to init this always 0
    // obX.mapflags = mapflags; // mapflags from outside
    // obX.old_sleft = op->speed_left; // see fix_after_load_special()

    if (bufstate == LO_MEMORYMODE)
    {
      obX.sp = (char*)fp;
      obX.fix = 1;
    }
    else if (bufstate == LO_REPEAT)
    {
      obX.fp = (FILE*)fp;
      obX.fix = 1;
    }
    else if (bufstate == LO_LINEMODE)
    {
      obX.fp = (FILE*)fp;
      obX.fix = 0;
    }
    else
    {
        LOG(llevError, "ERROR: load_object: call with not supported bufstate.\n");
        return 0; // we need to return 0 here, only 0 skips/undo outside logics
    }

    // temporary compatible return, later we want only return 0 or 1 for valid end, perhaps a -1 for errors
    int return_value = load_objectX(ob, &obX);
    // LOG(llevInfo," load completed, object=%s %s (%d - %d)\n", ob->name, ob->title, ob->item_quality, ob->item_condition);
    if (return_value > 0) // object with valid "end"
    {
        if (obX.mpart)
            return LL_MORE;
        else
            return LL_NORMAL;
    }
    else
    {
        // we handle all critical errors like 0, this is the only return value outside calling functions skip or undo
        // but we also LOG our errors, so server will shutdown on critical errors
        return 0;
    }
}

// object memory handling should be outside, also when calling this function recursive
// same for the obX structure, we want this outside, so we can go recursive and pass parameters from higher object to here
// so for sure, we want obX.sp and/or obX.fp from outside
// and obX.fix and obX.mapflags from outside
int load_objectX(object_t *ob, struct _obX *obX)
{
    // *msgbuf = '\0'; // with msg_end = -1 we don't need this buffer init anymore
    msg_end = -1; // to be save, init this for parse_line logic message parsing
    // msgbuf and msg_end are still static global, we have no messages in messages, so no problems with recursion

    // when we have sp and fp, we prefer parsing the string instead the file
    if (obX->sp)
    {
        return parse_string(ob, obX);
    }
    else if (obX->fp)
    {
        return parse_file(ob, obX);
    }
    else
    {
        LOG(llevError, "ERROR: load_objectX: nothing to parse.\n");
        return -1;
    }
}
/*
obX struct
char *sp; // pointer to a memory string we want parse
FILE *fp; // pointer to an (open) file we want to parse
int fix; // 1 when we want fix_after_load_special
artifact_t *amask_art; // pointer to an artifact should used to be as a mask (init NULL)
int object_load_flag; // goes 1, when we start reading the object, is needed for speed fixing only (init 0)
int mpart; // init 0, returns 1 when we are multipart
int mapflags; // comes from outside, used for special_fix
float old_sleft; // to store old values, when coming from artifacts parsing
very unclean code spread everywhere around speed fixing

=====================
loader targeted by functions in this order
---------------------
1. read in archetypes
---------------------
arch.c void first_arch_pass(FILE *fp)
-> all items here are non active items
-> this is first time we read in arches in our arch list
-> our arches are defined in "Object...\nend" blocks
-> normally we should not have an "arch" cmd in here
--> I don' think it makes sense to build arches here with container inv or buffed inv
-> singularity makes no sense here
-> amask makes no sense here

! we need for sure handle "More" here
! we do the special_fix (because old loader has done this here), but
-> both object and op->arch are starting default clean, so no need to fix speed values?
-> here we work with object_load_flag = 1 (this is toggled on when we reach the Object lines)
-> call a update_ob_speed makes only sense on active objects?, we are still preloading our arches here
!fix item_condition/item_quality : we do this (because old loader has done this here)

---------------------
1. read in artifacts
---------------------
artifact.c static void init_artifacts(FILE *fp)
-> all items here are non active items
-> we continue read in arches in our arch list
-> but the whole artifact is more a kind of mask, where we derive from previous load in arches
-> preparsing is done outside loader and is very strict in order of commands before reaching "object"
--> # comment lines fail with leading spaces and are not allowed behind commands, tabs are not supported
-> call to loader is after "object" so we load in with object_load_flag = 0
-> old loader also used LO_LINEMODE here, this means we totally skip special fixes
-> so no speed fixing, no buff items
-> normally called loader should not reach an "arch" cmd
--> "arch" is handled outside and we should not have inv/buff "arch" definition in here
-> this function only handle return 0 as an error, so it doesn't handle more
-> singularity makes no sense here
-> amask makes no sense here
--> but this is the place, where we build the art->parse_text string buffer
---> so using amask later makes only sense on artifacts and not on archetypes?

---------------------
3. give artifact abilities / handling amask
---------------------
artifact.c void give_artifact_abilities(object_t *op, artifact_t *art)
-> this is called first time, when we need to parse in an amask for artifacts
-> but is also called in several other situations
give artifact abilities is calling in LO_MEMORYMODE, -> using string pointer, allowing special fix
-> i don't think "more" makes sense here
-> i don't think loading recursive for inv items (containers/buffed items) makes sense
-> it don't know it it makes sense to make singularities

----------------------
// second_arch_pass(FILE *fp_start)
// uses own file scanner
// can not handle #(comments) at line ends, can not handle leading space before # lines
// can not handle tabs
// can not handle more than one space between variable(cmd) and argument(val)
// trims back spaces by overwriting all with \0
----------------------

---------------------
4. read in player
---------------------
login.c
addme_login_msg player_load(NewSocket *ns, const char *name)
-> no return value check, no loop around this, so we only load one item, perhaps with inventory?

---------------------
5. read in maps
---------------------
map.c
static void LoadObjects(map_t *m, FILE *fp, int mapflags)
while ((i = load_object(fp, op, mybuffer, LO_REPEAT, mapflags)))
skips more items (MAPBUG)
maps should have inventories and I think also buffed items

---------------------
6. read in objects by using "arch...\nend" strings
---------------------
object.c
object_t * load_object_str(char *obstr)
load_object_str is calling in LO_MEMORYMODE, -> using string pointer, allowing special fix
-> i don't think "more" makes sense here
-> loading recursive for inv and buff items could make sense
-> if we want create a container with a pile of gold in one string
-> could make sense to allow buffing

---------------------
singularity is mainly a kind of default arch we fall back for unknown archetypes, see arch.c create_singularity()
testing singularity
we get an arch "empty_archetype"
-> we could go here for an arch "singularity" later
overwriting title with "(singularity)" is not the best solution
-> when our item themselves has a title in, this would undo previous logic
-> also when we have no layer definitions in our created object, our singularity derives from layer 0
--> player visible items won't be recognized any more by players and players could think instead of a lost items

*/

