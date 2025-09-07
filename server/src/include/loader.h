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

#ifndef __LOADER_H
#define __LOADER_H

#define LL_IGNORED  -1
#define LL_EOF      0
#define LL_MORE     1
#define LL_NORMAL   2

#define PARSE_UNDEFINED   0
#define PARSE_ARCHETYPES  1
#define PARSE_ARTIFACTS   2
#define PARSE_PLAYER      3
#define PARSE_MAP         4
#define PARSE_INV_OBJECT  5
#define PARSE_OBJECT_STR  6
#define PARSE_ABILITIES   7

#define PARSE_NO_FIX      0
#define PARSE_FIX         1
#define PARSE_SPECIAL_FIX 2

extern int   nroffiles, nrofpixmaps;

EXTERN int   loader_is_active; // 0 not active, 1 active

extern int   load_object(object_t *ob, int parse_mode, char *sp, FILE *fp, int fix, int mapflags);
extern int   set_variable(char *cmd, char *val, object_t *ob);
extern char *get_ob_diff(const object_t *op, const object_t *op2);
extern void  save_object(FILE *fp, object_t *op, int flag);

extern void init_parse_cmd();
extern void free_parse_cmd();

#endif /* ifndef __LOADER_H */
