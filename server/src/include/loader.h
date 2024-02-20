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

/* see loader.l for more details on this */
#define LO_REPEAT   0
#define LO_LINEMODE 1
#define LO_NEWFILE  2
#define LO_NOREAD   3
#define LO_MEMORYMODE 4

extern int  nroffiles, nrofpixmaps;

extern int   lex_load(object_t *op, int mapflags);
extern void  yyrestart(FILE *input_file);
extern void  yy_load_buffer_state(void);
extern int   yyerror(char *s);
extern void  delete_loader_buffer(void *buffer);
extern void *create_loader_buffer(void *fp);
extern int   load_object(void *fp, object_t *op, void *mybuffer, int bufstate, int mapflags); // todo remove this later
extern int   load_object_(void *fp, object_t *op, int bufstate, int mapflags); // todo rename this later
extern int   set_variable(object_t *op, char *buf);
extern void  save_double(char *buf, char *name, double v);
extern void  init_vars(void);
extern char *get_ob_diff(const object_t *op, const object_t *op2);
extern void  save_object(FILE *fp, object_t *op, int flag);

#endif /* ifndef __LOADER_H */
