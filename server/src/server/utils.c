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

/*
 * Functions we have no good other place for to add in.
 */

#include <global.h>

/*
 *  Return the number of the spell that whose name passes the pasesed string
 *  argument.   Return -1 if no such spell name match is found.
 */
int look_up_spell_name(const char *spname)
{
    register int i;
    for (i = 0; i < NROFREALSPELLS; i++)
    {
        if (strcmp(spname, spells[i].name) == 0)
            return i;
    }
    return -1;
}
racelink_t * find_racelink(const char *name)
{
    racelink_t   *test    = NULL;

    if (name && first_race)
        for (test = first_race; test && test != test->next; test = test->next)
            if (!test->name || !strcmp(name, test->name))
                break;

    return test;
}

/* get_token() extracts the first 'token' from string, writing this to token
 * and returning a pointer to the suffix of string.
 *
 * A 'token' is defined as a sequence of characters between two delimeters.
 * By default ' ' is the delimeter. If qflag is non-zero then '"' is the
 * delimeter. Leading whitespace is always skipped.
 *
 * token should point to an array large enough to hold any possible 'token'.
 *
 * The return is the rest of string after token or NULL if the end of string
 * has been reached (or it was NULL to begin with. */
char *get_token(char *string, char *token, uint8 qflag)
{
    uint16 i;

    /* Blank the token. */
    *token = '\0';

    if (string)
    {
        /* Skip leading whitespace. */
        for (i = 0; *(string + i) != '\0'; i++)
        {
            if (!isspace(*(string + i)))
            {
                break;
            }
        }

        /* Something left. */
        if (*(string + i) != '\0')
        {
            uint16 j = 0;
            char   delimeter = ' ';

            /* We're looking for a quoted string and find an (opening) '"''. */
            if (qflag &&
                *(string + i) == '"')
            {
                delimeter = '"';
                i++;
            }

            /* Copy string to token until end of string or delimeter is reached. */
            while (*(string + i) != '\0')
            {
                if (*(string + i) == delimeter)
                {
                    i++;
                    break;
                }

                *(token + j++) = *(string + i++);
            }

            *(token + j) = '\0';
        }
    }

    /* If string is NULL or we reached the end, return NULL. */
    if (!string ||
        *(string + i) == '\0')
    {
        return NULL;
    }

    /* Return suffix of string. */
    return (string + i);
}

/* buf_overflow() - we don't want to exceed the buffer size of
 * buf1 by adding on buf2! Returns true if overflow will occur.
 */

int buf_overflow(const char *buf1, const char *buf2, int bufsize)
{
    int len1 = 0, len2 = 0;

    if (buf1)
        len1 = strlen(buf1);
    if (buf2)
        len2 = strlen(buf2);
    if ((len1 + len2) >= bufsize)
        return 1;
    return 0;
}

/* Gives a percentage clipped to 0% -> 100% of a/b. */
int clipped_percent(int a, int b)
{
    int rv;

    if (b <= 0)
        return 0;

    rv = (int) ((100.0f * ((float) a) / ((float) b)) + 0.5f);

    if (rv < 0)
        return 0;
    else if (rv > 100)
        return 100;

    return rv;
}

void NDI_LOG(log_t logLevel, int flags, int pri, object_t *ob, char *format, ...)
{
    va_list ap;
    char    buf[HUGE_BUF];

    va_start(ap, format);
    vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);

    LOG(logLevel, "%s\n", buf);

    if (ob &&
        CONTR(ob))
        ndi(flags, pri, ob, "%s", buf);
}

// fast function to compare two strings
// !has no check for NULL, so only call with valid strings
int string_is_same(char *s1, char *s2)
{
    while (*s1 == *s2)
    {
        if (*s1 == '\0') return 1; // both are equal and end at same length
        s1++;
        s2++;
    }
    return 0;
}

// fast function to compare two strings
// same as above, but compares only x chars
// so works with not 0 terminated strings or can be used to compare partial
// !has no check for NULL, so only call with valid strings
// has no initial x<1 check, so call with x<1 is same than call with x=1
int leftstring_is_same(char *s1, char *s2, int x)
{
    while (*s1 == *s2)
    {
        x--;
        if (x < 1) return 1; // all x chars are same
        if (*s1 == '\0') return 1; // both are equal and end at same length
        s1++;
        s2++;
    }
    return 0;
}

// uint32 0 to 4,294,967,295 (max 9 digits are save, 10th digit need extra check. 11th+ digit is for sure overflow)
// return 0 no overflow
//        1 overflow
// function has no initial NULL check
// function is focused on findind uint32 overflows and don't care about non digit strings
int string_overflows_uint32(char *string)
{
    int digit = 0;
    char *s = string;
    while (*s >= '0' && *s <= '9')
    {
        digit++;
        if (digit > 10)
            return 1; // diggit overflow
        s++;
    }

    if (digit == 10)
    {
        const char *max = "4294967295";
        int pos;
        for (pos = 0; pos < 10; pos++)
        {
            if (*(string + pos) > *(max + pos))
                return 1; // max overflow
        }
    }
    return 0;
}

// fast function to parse string to value, focus is on speed and validation

// function has no initial null check
// we return pointer to next char behind our parsed value or NULL when invalid
// we write the value to an extern adress we need the pointer before
// in case of invalid (NULL)
// we write value 0 for invalid syntax and value 1 for overflow

// extern call is
// *char pos ... points to the memory with the string (start)
// uint32 value;
// pos = string_to_uint32(pos, &value)
// if (pos)
//     printf("value is %lu\n", value);
// else
//     printf("%s error!\n", val?"overflow":"syntax");

// because our source "value" is in string format, we can easy detect uint32 overflow without slow math
// by counting the digits and comparing with a max string if nessessary -> see string_overflows_uint32
char * string_to_uint32(char *string, uint32 *value)
{
    if (*string >= '0' && *string <= '9') // check for number
    {
        if (string_overflows_uint32(string))
        {
            *value = 1; // overflow error
            return NULL;
        }

        *value = *string - '0'; // init value with first diggit
        string++;

        while (*string >= '0' && *string <= '9')
        {
           *value = *value * 10 + (*string - '0');
           string++;
        }
        return string;
    }
    else
    {
        // error, in this case also the - is an error, we want parse an unsigned type here
        *value = 0; // syntax error
        return NULL;
    }
}