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

#ifndef __INTERFACE_H
#define __INTERFACE_H

#include <stdint.h>

#define INTERFACE_NAME_LEN 8
#define INTERFACE_CONTROL_NAME_LEN 16
#define INTERFACE_CONTROL_VAL_LEN 32
#define INTERFACE_MAX_CONTROLS 16

// Used to store UI control info for eventual transmission to the client.
typedef struct _interface_control_t
{
    char        name[INTERFACE_CONTROL_NAME_LEN];
    char        type;
    // Value is always a string, which costs a tiny bit of packet size
    // for integer types but minimizes the server's role in interfaces.
    char        value[INTERFACE_CONTROL_VAL_LEN];
    uint16_t    length;

} interface_control_t;

struct interface_t
{
    interface_control_t controls[INTERFACE_MAX_CONTROLS];
    const char         *name;
    uint8_t             num_controls;
};

#define MAX_INTERFACE_SIZE sizeof(interface_control_t) * INTERFACE_MAX_CONTROLS + INTERFACE_NAME_LEN + 1

#endif // __INTERFACE_H
