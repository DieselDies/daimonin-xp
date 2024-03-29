/*
    Daimonin, the Massive Multiuser Online Role Playing Game
    Server Applicatiom

    Copyright (C) 2001-2006 Michael Toennies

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

/* shstr_ng.c
 *
 * Based on the shstr.c API by Kjetil T. Homme, Oslo 1992.
 * This is a simple shared strings package with a simple interface.
 * Now using the generic hashtable implementation
 *
 * Copyright (C) 2006 Björn Axelsson (gecko)
 */

#include "global.h"

// to run in save mode (prevent refcount overflow and triggers a server restart)
// if we are sure, we don't have unclean code outside producing overflows, we can run in unsafe mode for more performance
#define CATCH_OVERFLOW_SHSTR // --> toggle on/off save mode here
#if defined CATCH_OVERFLOW_SHSTR
void catched_overflow_shstr(const char *where, const char *name)
{
    // calling functions adjust ss->refcount to 2000000000, so enough space in both directions, before a possible crash
    static int shutdown=0; // this is only set to 0 on first call of this function
    if (shutdown++==1)     // we trigger the restart only one time
    {
        shutdown_agent(60, SERVER_EXIT_RESTART, NULL, "precatched crash");
    }
    // but still log if we have more overflows before restart
    LOG(llevBug, "!!!BUG!!!: %s:: ss->refcount overflow for string %s\n", where, STRING_SAFE(name));
    // this could lead to bug flooding shutdown, before our restart is triggered
    // but I don't think we produce more of this overflows in this 1 minute
    // if so we have still a server shutdown instead of a crash
}
#endif
// optional to watch refcounts in realtime
// output amount can be adjusted by TRACK_REFCOUNT_MODULO
//#define TRACK_REFCOUNT_SHSTR  // --> toggle on/off track refcount here here
#if defined TRACK_REFCOUNT_SHSTR
#define TRACK_REFCOUNT_MODULO 1000
#endif

// This produce a lot unnecessary processing time for our server
// also it has only the use to dump some stats
// if we don't want watch this stats, this option should be for sure toggled off
// #define GATHER_STATS_SHSTR // --> toogle on/off gather stats mode here
#if defined GATHER_STATS_SHSTR
#define GATHER(n) (++n)
static struct statistics *s_stats;
static struct statistics
{
    int calls;
    int hashed;
    int strcmps;
    int search;
    int linked;
} ladd_stats, add_stats, add_ref_stats, free_stats, find_stats, hash_stats;
#endif

static int stats_string_key_equals(const hashtable_const_key_t key1, const hashtable_const_key_t key2)
{
#if defined GATHER_STATS_SHSTR
    GATHER(s_stats->strcmps);
#endif
    return string_key_equals(key1, key2);
}

static hashtable_size_t stats_string_hash(const hashtable_const_key_t key)
{
#if defined GATHER_STATS_SHSTR
    GATHER(s_stats->hashed);
#endif
    return string_hash(key);
}

struct shared_string {
    uint32_t refcount;
    shstr_t string[0];    /* Area for storing the actual string */
};

/* SS() outputs the address of its input.
 *
 * By default it is assumed the input is a valid shared string which means the
 * output is always non-NULL. When DEBUG_SHSTR is defined, first check that
 * the input really is valid, if not log a BUG and output NULL. */
#if defined DEBUG_SHSTR
#   define SS(__a) \
        (((__a) != shstr_find((__a)) && \
          LOG(llevBug, "BUG:: %s %d: Invalid shstr: %s!\n", __FILE__, __LINE__, STRING_SAFE((__a)))) ? \
         NULL : ((struct shared_string *)((__a) - offsetof(struct shared_string, string))))
#else
#   define SS(__a) \
        ((struct shared_string *)((__a) - offsetof(struct shared_string, string)))
#endif

/* Our hashtable of shared strings */
static hashtable_t *shared_strings;

/* Allocates and initialises a new shared_string structure, containing the string str. */
static struct shared_string *new_shared_string(const char *str, const int n)
{
    struct shared_string  *ss;

    /* Allocate room for a struct which can hold str. Note that some bytes for the string
     * are already allocated in the shared_string struct. */
    ss = (struct shared_string *) malloc(sizeof(struct shared_string) + n + 1);
    ss->refcount = 1;
    /*LOG(llevDebug,"SS: >%s< #%d - new\n",str,ss->refcount);*/
    memcpy((char *)ss->string, str, n);
    ((char *)ss->string)[n] = '\0'; /* We aren't guaranteed to be given a 0-terminated string */

    return ss;
}

/* Hacked wrappers for inserting strings without terminating null char */
static int s_newstringlength;
static const char *s_newstring;
static int lstring_key_equals(const hashtable_const_key_t key1, const hashtable_const_key_t key2)
{
    register char __res = 1, *k1 = (char *)key1, *k2 = (char *)key2;
    register signed int l = (key1 == s_newstring || key2 == s_newstring ? s_newstringlength : -1);

#if defined GATHER_STATS_SHSTR
    GATHER(ladd_stats.strcmps);
#endif
    // Try to find a quick answer (see guarantee given about equals() use in hashtable.c)
    if(key2 == HASH_EMPTY_KEY)
        return key1 == HASH_EMPTY_KEY;
    else if(key2 == HASH_DELETED_KEY)
        return key1 == HASH_DELETED_KEY;

    // Fast implementation adapted from Linux kernel source (sys/lib/string.c)
    // Copyright (C) 1991, 1992  Linus Torvalds
    while (l) {
        if (!(__res = (*k1 == *k2++)) || !*k1++)
            break;
        --l;
    }
    return __res;
}

static hashtable_size_t lstring_hash(const hashtable_const_key_t key)
{
#if defined GATHER_STATS_SHSTR
    GATHER(ladd_stats.hashed);
#endif
    return generic_hash(key, key == s_newstring ? s_newstringlength : (int)strlen(key));
}

/* Initialises the hash-table used by the shared string library. */
void shstr_init(void)
{
    /* This is the initial number of buckets in the hashtable. */
    shared_strings = string_hashtable_new(8192);
    shared_strings->hash = stats_string_hash;
    shared_strings->equals = stats_string_key_equals;
}

/* Description: This will add 'str' to the hash table. If there's no entry for this
 *              string, a copy will be allocated, and a pointer to that is returned.
 * Return values: pointer to string identical to str
 */
shstr_t *shstr_add_string(const char *str)
{
    struct shared_string *ss;
#if defined GATHER_STATS_SHSTR
    GATHER(add_stats.calls);
#endif

    /* Should really core dump here, since functions should not be calling shstr_add_string with a null parameter.
     * But this will prevent a few core dumps. */
    if (str == NULL)
    {
        LOG(llevBug, "BUG: shstr_add_string(): try to add null string to hash table\n");
        return NULL;
    }

#if defined GATHER_STATS_SHSTR
    s_stats = &add_stats;
    GATHER(add_stats.search);
#endif

    /* Unfortunately, this means two probes in the case of
     * strings that weren't in the hashtable already. */
    if((ss = hashtable_find(shared_strings, str)))
    {
#if defined CATCH_OVERFLOW_SHSTR
        if (ss->refcount==4294967295) // one before integer overflow 4.294.967.295
        {
            ss->refcount=2000000000; // prevent crash on next possible ss->refcount--
            catched_overflow_shstr("shstr_add_string", ss->string);
        }
#endif
        ss->refcount++;
#if defined TRACK_REFCOUNT_SHSTR
        if (ss->refcount%TRACK_REFCOUNT_MODULO==0)
        {
            LOG(llevInfo, "Info: shstr_add_refcount %d for string %s\n", ss->refcount, STRING_SAFE(ss->string));
        }
#endif
    }
    else
    {
#if defined GATHER_STATS_SHSTR
        GATHER(add_stats.search);
#endif
        ss = new_shared_string(str, strlen(str));
        hashtable_insert(shared_strings, ss->string, ss);
    }

    return ss->string;
}

/* Description: This will add 'str' to the hash table. If there's no entry for this
 *              string, a copy will be allocated, and a pointer to that is returned.
 *              Only n characters will be added, and a NULL char will be added at the
 *              end of the string.
 *              This function is useful for adding parts of other buffers.
 * Return values: pointer to string identical to str
 */

shstr_t *shstr_add_lstring(const char *str, int n)
{
    struct shared_string  *ss;
#if defined GATHER_STATS_SHSTR
    GATHER(ladd_stats.calls);
#endif

    /* Should really core dump here, since functions should not be calling
     * shstr_add_string with a null parameter.  But this might prevent a few
     * core dumps. */
    if (str == NULL)
    {
        LOG(llevBug, "BUG: shstr_add_string(): try to add null string to hash table\n");
        return NULL;
    }

    /* TODO: this got very ugly and probably not efficient... */

    /* hack the hashtable functions for strings of known length */
    shared_strings->hash = lstring_hash;
    shared_strings->equals = lstring_key_equals;
    s_newstringlength = n;
    s_newstring = str;

#if defined GATHER_STATS_SHSTR
    GATHER(ladd_stats.search);
#endif
    /* Unfortunately, this means two probes in the case of
     * strings that weren't in the hashtable already. */
    if((ss = hashtable_find(shared_strings, str)))
    {
#if defined CATCH_OVERFLOW_SHSTR
        if (ss->refcount==4294967295) // one before integer overflow 4.294.967.295
        {
            ss->refcount=2000000000; // prevent crash on next possible ss->refcount--
            catched_overflow_shstr("shstr_add_lstring", ss->string);
        }
#endif
        ss->refcount++;
#if defined TRACK_REFCOUNT_SHSTR
        if (ss->refcount%TRACK_REFCOUNT_MODULO==0)
        {
            LOG(llevInfo, "Info: shstr_add_refcount %d for string %s\n", ss->refcount, STRING_SAFE(ss->string));
        }
#endif
    }
    else
    {
#if defined GATHER_STATS_SHSTR
        GATHER(ladd_stats.search);
#endif
        ss = new_shared_string(str, n);
        hashtable_insert(shared_strings, ss->string, ss);
    }

    /* Restore hashing functions */
    shared_strings->hash = stats_string_hash;
    shared_strings->equals = stats_string_key_equals;
    return ss->string;
}

/* Description: This will increase the refcount of the string str, which *must*
 *              have been returned from a previous shstr_add_string().
 * Return values: str
 */
shstr_t * shstr_add_refcount(shstr_t* str)
{
    struct shared_string  *ss;

    if (!str ||
        !(ss = SS(str)))
    {
        return NULL;
    }
#if defined GATHER_STATS_SHSTR
    GATHER(add_ref_stats.calls);
#endif
#if defined CATCH_OVERFLOW_SHSTR
    if (ss->refcount==4294967295) // one before integer overflow 4.294.967.295
    {
        ss->refcount=2000000000; // prevent crash on next possible ss->refcount--
        catched_overflow_shstr("shstr_add_refcount", ss->string);
    }
#endif
    ss->refcount++;
#if defined TRACK_REFCOUNT_SHSTR
    if (ss->refcount%TRACK_REFCOUNT_MODULO==0)
    {
        LOG(llevInfo, "Info: shstr_add_refcount %d for string %s\n", ss->refcount, STRING_SAFE(ss->string));
    }
#endif

    /*LOG(llevDebug,"SS: >%s< #%d addref\n", str,ss->refcount);*/
    return str;
}

/* Description: This will return the refcount of the string str, which *must*
 *              have been returned from a previous shstr_add_string().
 * Return values: length
 */
int shstr_query_refcount(shstr_t *str)
{
    struct shared_string  *ss;

    if (!str ||
        !(ss = SS(str)))
    {
        return 0;
    }

    return ss->refcount;
}

/* Description: This will see if str is in the hash table, and return the address
 *              of that string if it exists.
 * Return values: pointer to identical string or NULL
 */
shstr_t *shstr_find(const char *str)
{
    struct shared_string  *ss;
#if defined GATHER_STATS_SHSTR
    GATHER(find_stats.calls);
    GATHER(find_stats.search);
    s_stats = &find_stats;
#endif

    if((ss = hashtable_find(shared_strings, str)))
        return ss->string;
    else
        return NULL;
}

/* Description: This will reduce the refcount, and if it has reached 0, str will be freed.
 * Return values: None
 */
void shstr_free(shstr_t *str)
{
    struct shared_string  *ss;

    /* Lets not make a big song and dance when passed NULL. Means freeing an
     * already free'd (and NULL'd) shstr is valid (if pointless), a la free()
     * for malloc'd pointers. */
    if (!str ||
        !(ss = SS(str)))
    {
        return;
    }
#if defined GATHER_STATS_SHSTR
    GATHER(free_stats.calls);
#endif
    ss->refcount--;

    if (ss->refcount == 0)
    {
#if defined GATHER_STATS_SHSTR
        s_stats = &free_stats;
        GATHER(free_stats.search);
#endif
        hashtable_erase(shared_strings, str);
        free(ss);
    }
    /*
        else
            LOG(llevDebug,"SS: >%s< #%d dec\n", str,ss->refcount& ~TOPBIT);
    */
}

#if defined GATHER_STATS_SHSTR
/** Returns the number of unique string entries,
 * the total number of references used and the total number
 * of links in the hash table.
 *
 * A large "refs" number indicates either that the memory savings
 * of shared strings are good, or a reference leak.
 *
 * A "links" value much larger than "entries" indicates a too small
 * table size and/or a bad hashing function.
 */
void shstr_get_totals(int *entries, int *refs, int *links)
{
    hashtable_iterator_t i;

    *entries = hashtable_size((void *)shared_strings);
    *refs = 0;
    *links = 0;

    for (i = hashtable_iterator(shared_strings);
        i != hashtable_iterator_end(shared_strings);
        i = hashtable_iterator_next(shared_strings, i))
    {
        struct shared_string *ss = hashtable_iterator_value(shared_strings, i);
        int                   probes = hashtable_num_probes_needed(shared_strings, ss->string);

        *refs += ss->refcount;
        *links += probes;
    }
}
#endif

/* shstr_command_dump() logs some statistics about the current shstr usage. */
/* I'm not convinced this is particularly useful. I think the original
 * author just liked statistics. Still, here it is. Also, what's the deal with
 * shstr_get_totals()? Is this not just a way of totting up the entire hash
 * table, as opposed to the statistics struct which keeps running counts?
 * -- Smacky 20160812 */
 // If we don't use this, we should for sure deactivate it, this produce unnecessary processing time for our server
 // I made this logic optional -- Dolfo 20231013
int shstr_command_dump(object_t *op, char *params)
{
#if defined GATHER_STATS_SHSTR
    int  entries = 0,
         refs = 0,
         links = 0;

    shstr_get_totals(&entries, &refs, &links);
    ndi(NDI_UNIQUE, 0, op, "Shared string statistics dumped to logs!");
    LOG(llevInfo, "SHSTR STATISTICS DUMP\n");
    LOG(llevInfo, "        CALLS  HASHED STRCMP SEARCH LINKED\n");
    LOG(llevInfo, " ADD  : %6d %6d %6d %6d %6d\n", add_stats.calls, add_stats.hashed, add_stats.strcmps, add_stats.search, add_stats.linked);
    LOG(llevInfo, " LADD : %6d %6d %6d %6d %6d\n", ladd_stats.calls, ladd_stats.hashed, ladd_stats.strcmps, ladd_stats.search, ladd_stats.linked);
    LOG(llevInfo, " FIND : %6d %6d %6d %6d %6d\n", find_stats.calls, find_stats.hashed, find_stats.strcmps, find_stats.search, find_stats.linked);
    LOG(llevInfo, " REF  : %6d\n", add_ref_stats.calls);
    LOG(llevInfo, " FREE : %6d\n", free_stats.calls);
    LOG(llevInfo, " HASH : %6d\n", hash_stats.calls);
    LOG(llevInfo, "[ %d entries ] [ %d refs ] [ %d links ]", entries, refs, links);
#elseif
    LOG(llevInfo, "SHSTR STATISTICS DUMP is deactivated\n");
#endif
    return COMMANDS_RTN_VAL_OK_SILENT;
}
