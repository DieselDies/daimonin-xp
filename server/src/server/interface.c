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

uint8_t interface_create(interface_t *ifc, const char *name)
{
    if (!ifc)
    {
        LOG(llevBug, "BUG: interface_create() called without interface!\n");
        return 1;
    }

    ifc->name = name;
    ifc->num_controls = 0;

    return 0;
}

uint8_t interface_add_control(interface_t *ifc, char *name, char type, char *value)
{
    size_t val_len;

    if (!ifc)
    {
        LOG(llevBug, "BUG: interface_add_control() called without interface!\n");
        return 1;
    }

    if (ifc->num_controls >= INTERFACE_MAX_CONTROLS)
    {
        LOG(llevBug, "BUG: interface_add_control() attempted to add too many controls!\n");
        return 1;
    }

    strncpy(ifc->controls[ifc->num_controls].name, name, INTERFACE_CONTROL_NAME_LEN);
    ifc->controls[ifc->num_controls].type = type;

    if (value)
    {
        val_len = strlen(value);

        if (val_len >= INTERFACE_CONTROL_VAL_LEN)
        {
            val_len = INTERFACE_CONTROL_VAL_LEN - 1;
        }

        strncpy(ifc->controls[ifc->num_controls].value, value, val_len);
    }

    ifc->num_controls++;
    return 0;
}

void interface_get_response(char *buf, int len, NewSocket *ns)
{
    interface_t ifc;
    int pos = 0;
    int i;

    memset(&ifc, 0, sizeof(interface_t));
    SHSTR_FREE_AND_ADD_STRING(ifc.name, buf);
    pos += strlen(buf) + 1;
    ifc.num_controls = *(buf + pos++);

    for (i = 0; i < ifc.num_controls; i++)
    {
        const char *name = NULL, *value = NULL;

        ifc.controls[i].type = *(buf + pos++);
        SHSTR_FREE_AND_ADD_STRING(name, buf + pos);
        pos += strlen(name) + 1;
        strncpy(ifc.controls[i].name, name, strlen(name) + 1);
        
        // Buttons do not need value - the name is the value
        if (ifc.controls[i].type != 'b')
        {
            SHSTR_FREE_AND_ADD_STRING(value, buf + pos);
            pos += strlen(value) + 1;
            strncpy(ifc.controls[i].value, value, strlen(value) + 1);
        }
    }
    
    if (ifc.name == shstr_cons.interface_waypoint)
    {
        ndi(NDI_UNIQUE, 0, ns->pl->ob, "Teleporting to: %s\n", ifc.controls[0].name);
    }
}

void interface_show(object_t *op, interface_t *ifc)
{
    sockbuf_struct *sptr;
    uint8_t i;

    SOCKBUF_REQUEST_BUFFER(&CONTR(op)->socket, SOCKET_SIZE_MEDIUM);
    sptr = ACTIVE_SOCKBUF(&CONTR(op)->socket);
    SockBuf_AddString(sptr, ifc->name, strlen(ifc->name));
    SockBuf_AddChar(sptr, ifc->num_controls);

    for (i = 0; i < ifc->num_controls; i++)
    {
        SockBuf_AddChar(sptr, ifc->controls[i].type);
        SockBuf_AddString(sptr, ifc->controls[i].name, strlen(ifc->controls[i].name));
        SockBuf_AddString(sptr, ifc->controls[i].value, strlen(ifc->controls[i].value));
    }

    SOCKBUF_REQUEST_FINISH(&CONTR(op)->socket, SERVER_CMD_DYNAMIC_INTERFACE, SOCKBUF_DYNAMIC);
}
