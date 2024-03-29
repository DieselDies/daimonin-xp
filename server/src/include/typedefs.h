#ifndef __TYPEDEFS_H
#define __TYPEDEFS_H

#include <stdint.h>

/* Here we typedef *all* the data types used in the non-3rd party server code.
 * TODO: There are a lot of unupdated typedefs yet.
 *
 * By doing it here this means we can use the alias *anywhere* in the code.
 * This is particularly useful for the complex types such as structs as it
 * means that we can declare self-referential members like this:
 *   struct object_t
 *   {
 *       object_t *next; // no explicit struct keyword
 *       ...
 *   };
 *
 * And more importantly we can declare functions with a struct parameter or
 * return again without explicit keywords or worrying about whether the actual
 * struct has been declared yet (which means we can declare functions in
 * specific headers and include those headers in any order and therefore not
 * need unwieldy ...proto.h headers. */

 /* SCALAR TYPES (integers of specific byte sizes, etc):
  *
  * Type defines for specific signed/unsigned variables of a certain number
  * of bits.  If a certain number of bits is required, these type defines
  * should then be used.  This will make porting to systems that have different
  * sized data types easier.
  *
  * Note:  When using something that is normally stored in a character (ie,
  * strings), don't use the uint8_t/int8_t typdefs, use 'char' instead. The
  * signedness for char is probably not universal, and using char will
  * probably be more portable than int8_t/unit8.*/

#   ifdef WIN32
typedef __int64            sint64;
typedef unsigned __int64   uint64;
#   elif SIZEOF_LONG == 8
typedef unsigned long      uint64;
typedef signed long        sint64;
#   elif SIZEOF_LONG_LONG == 8
typedef unsigned long long uint64;
typedef signed long long   sint64;
#   endif

typedef const char         shstr_t;

/* ENUM TYPES:
 *
 * Unfortunately typedefs don't work quite so smoothly with enums in C, so eg
 * 'typedef enum log_t log_t;' here with 'enum log_t { ... };' later in a
 * specific header (treating enums as directly analogous to structs, see below,
 * does not work as expected). So instead we typedef the alias as an int (C
 * stores enums internally as ints) here and declare the enum later.
 *
 * In theory I think this should prevent the useful behaviour of the compiler
 * choking on variables of the enum type being assigned values not declared in
 * the enumeration. In practice this doesn't seem to work anyway (GCC bug or me
 * bug?), so no big loss. */
typedef int attack_envmode_t;
typedef int attack_nr_t;
typedef int log_t;
typedef int map_memory_t;
typedef int msp_slice_t;
typedef int msp_clayer_t;
typedef int msp_slayer_t;
typedef int stat_nr_t;
typedef int tiling_direction_t;

/* NON-SCALAR TYPES (structs and unions):
 *
 * We use the _t suffix for both struct, etc declarator and typedef identifier
 * for ease of use. There is no conflict as they use different namespaces.
 *
 * Note: While this is actually relevant tooo the struct declarationss, not the
 * typedefs, this is a nice central place to mention it.
 *
 * Use (at least) basic structure packing techniques to squeeze structures into
 * as small a memory foo;;tprint as possible. Here is a very readable resource
 * on this subject: http://www.catb.org/esr/structure-packing/
 *
 * I think two things about this are important to stress.
 *
 * Firstly, while it is definitely worthwhile to remove/reduce unnecessary
 * padding on very often-used structures (such as map_t, msp_t, and object_t),
 * the saving per structure is only going to be a few bytes and this may seem
 * pointless when a new feature (such as msp_t being able to back reference its
 * map, x, y in 0.10.7) can add this and more, but that's useful, padding
 * isn't.
 *
 * Secondly, structure packing is an art, not a science. A very tightly packed
 * structure that is totally unreadable/unmaintainable as a result is of
 * dubious benefit. Also, keep in mind the memory cache. This is a complex
 * subject in detail but the basics seem simple enough: when a program first
 * accesses a specific address in memory (ie, a struct), a given block of that
 * memory -- the cache line, allegedly usually 32 or 64 bytes, depending on
 * architecture -- is copied into the cache. Subsequent operations work on this
 * cache, if available, first. Therefore it improves access times to put the
 * most commonly accessed members within the cache line.
 *
 * Older code tended (inconsistently) to use #pragma pack (on Windows). Don't
 * do this. */
typedef struct archetype_t       archetype_t;
typedef struct artifact_t        artifact_t;
typedef struct artifactlist_t    artifactlist_t;
typedef struct attack_name_t     attack_name_t;
typedef struct ban_t             ban_t;
typedef struct godlink_t         godlink_t;
typedef struct hashtable_t       hashtable_t;
typedef struct interface_t       interface_t;
typedef struct living_t          living_t;
typedef struct map_t             map_t;
typedef struct mob_pathfinding_t mob_pathfinding_t;
typedef struct moneyblock_t      moneyblock_t;
typedef struct msp_t             msp_t;
typedef struct object_t          object_t;
typedef struct objectlink_t      objectlink_t;
typedef struct player_t          player_t;
typedef struct player_template_t player_template_t;
typedef struct racelink_t        racelink_t;
typedef struct rv_t              rv_t;
typedef struct rv_cache_t        rv_cache_t;
typedef struct settings_t        settings_t;
typedef struct shstr_linked_t    shstr_linked_t;
typedef struct tiling_t          tiling_t;
typedef struct treasure_t        treasure_t;
typedef struct treasurelist_t    treasurelist_t;
typedef struct view_map_t        view_map_t;
typedef struct view_msp_t        view_msp_t;
typedef struct face_t            face_t;

#endif // __TYPEDEFS_H