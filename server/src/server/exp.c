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

/* there are some more exp calc funtions in skill_util.c - but thats part
 * of /server/server and not of crosslib.a - so we can't move then easily
 * on this place - another reason to kill the crosslib.a asap.
 */

#include <global.h>

/* LevExp[n]is the exp modifier when a player, ie, kills a mob of level n. */
/*static float LevExp[MAXMOBLEVEL + 1] =
{
      0.00f,
      1.00f,   1.11f,   1.75f,   3.20f,   5.50f, // 1-5
     10.00f,  20.00f,  35.25f,  66.10f, 137.00f, // 6-10
    231.58f, 240.00f, 247.62f, 254.55f, 260.87f, // 11-15
    266.67f, 272.00f, 276.92f, 281.48f, 285.71f, // 16-20
    289.66f, 293.33f, 296.77f, 300.00f, 303.03f, // 21-25
    305.88f, 308.57f, 311.11f, 313.51f, 315.79f, // 26-30
    317.95f, 320.00f, 321.95f, 323.81f, 325.58f, // 31-35
    327.27f, 328.89f, 330.43f, 331.91f, 333.33f, // 36-40
    334.69f, 336.00f, 337.25f, 338.46f, 339.62f, // 41-45
    340.74f, 341.82f, 342.86f, 343.86f, 344.83f, // 46-50
    345.76f, 346.67f, 347.54f, 348.39f, 349.21f, // 51-55
    350.00f, 350.77f, 351.52f, 352.24f, 352.94f, // 56-60
    353.62f, 354.29f, 354.93f, 355.56f, 356.16f, // 61-65
    356.76f, 357.33f, 357.89f, 358.44f, 358.97f, // 66-70
    359.49f, 360.00f, 360.49f, 360.98f, 361.45f, // 71-75
    361.90f, 362.35f, 362.79f, 363.22f, 363.64f, // 76-80
    364.04f, 364.44f, 364.84f, 365.22f, 365.59f, // 81-85
    365.96f, 366.32f, 366.67f, 367.01f, 367.35f, // 86-90
    367.68f, 368.00f, 368.32f, 368.63f, 368.93f, // 91-95
    369.23f, 369.52f, 369.81f, 370.09f, 370.37f, // 96-100
    370.64f, 370.91f, 371.17f, 371.43f, 371.68f, // 101-105
    371.93f, 372.17f, 372.41f, 372.65f, 372.88f, // 106-110
    373.10f, 373.31f, 373.51f, 373.70f, 373.88f, // 111-115
    374.05f, 374.21f, 374.36f, 374.50f, 374.63f, // 116-120
    374.75f, 374.86f, 374.96f, 375.05f, 375.13f, // 121-125
    375.20f, 375.26f,                            // 126-127
};*/

static float LevExp[MAXMOBLEVEL + 1] =
{
      0.00f,
      1.00f,   5.00f,  10.00f,  15.00f,  20.00f, // 1-5
     25.00f,  30.00f,  35.00f,  40.00f,  45.00f, // 6-10
     50.00f,  55.00f,  60.00f,  65.00f,  70.00f, // 11-15
     75.00f,  80.00f,  85.00f,  90.00f,  95.00f, // 16-20
    100.00f, 105.00f, 110.00f, 115.00f, 120.00f, // 21-25
    125.00f, 130.00f, 135.00f, 140.00f, 145.00f, // 26-30
    150.00f, 155.00f, 160.00f, 165.00f, 170.00f, // 31-35
    175.00f, 180.00f, 185.00f, 190.00f, 195.00f, // 36-40
    200.00f, 205.00f, 210.00f, 215.00f, 220.00f, // 41-45
    225.00f, 230.00f, 235.00f, 240.00f, 245.00f, // 46-50
    250.00f, 255.00f, 260.00f, 265.00f, 270.00f, // 51-55
    275.00f, 280.00f, 285.00f, 290.00f, 295.00f, // 56-60
    300.00f, 305.00f, 310.00f, 315.00f, 320.00f, // 61-65
    325.00f, 330.00f, 335.00f, 340.00f, 345.00f, // 66-70
    350.00f, 355.00f, 360.00f, 365.00f, 370.00f, // 71-75
    375.00f, 380.00f, 385.00f, 390.00f, 395.00f, // 76-80
    400.00f, 405.00f, 410.00f, 415.00f, 420.00f, // 81-85
    425.00f, 430.00f, 435.00f, 440.00f, 445.00f, // 86-90
    450.00f, 455.00f, 460.00f, 465.00f, 470.00f, // 91-95
    475.00f, 480.00f, 485.00f, 490.00f, 495.00f, // 96-100
    500.00f, 505.00f, 510.00f, 515.00f, 520.00f, // 101-105
    525.00f, 530.00f, 535.00f, 540.00f, 545.00f, // 106-110
    550.00f, 555.00f, 560.00f, 565.00f, 570.00f, // 111-115
    375.00f, 580.00f, 585.00f, 590.00f, 595.00f, // 116-120
    600.00f, 605.00f, 610.00f, 615.00f, 620.00f, // 121-125
    625.00f, 630.00f,                            // 126-127
};

// this is old table, same this comment
/* new_levels[n] is the exp threshold for a player to be level n. */
/* around level 11 you need 38+(2*(your_level-11)) yellow
 * mobs with a base exp of 125 to level up.
 * Every level >11 needs 100.000 exp more as the one before but
 * also one mob more to kill.
 * This avoid things like: "you get 342.731.123 exp from this mob,
 * you have now 1.345.535.545.667 exp."
 * even here we have around 500.000.000 max exp - thats a pretty big
 * number.
 */
/*
sint32 exp_threshold[MAXLEVEL + 2] =
{
             0,
             0,       1000,       2000,       4000,       8000, // 1-5
         16000,      32000,      64000,     128000,     256000, // 6-10
        512000,    1024000,    2300000,    3700000,    5200000, // 11-15
       6800000,    8900000,   10600000,   12500000,   14500000, // 16-20
      16600000,   18800000,   21100000,   23400000,   27000000, // 21-25
      29600000,   32300000,   35100000,   38000000,   41000000, // 26-30
      44400000,   47900000,   51500000,   55200000,   59000000, // 31-35
      62900000,   66900000,   71000000,   74900000,   79000000, // 36-40
      83100000,   87300000,   91600000,   96000000,  100500000, // 41-45
     105100000,  109800000,  114600000,  119500000,  124500000, // 46-50
     129600000,  134800000,  140100000,  145500000,  151000000, // 51-55
     156600000,  162300000,  168100000,  174000000,  180000000, // 56-60
     186600000,  192800000,  199100000,  205500000,  212000000, // 61-65
     218600000,  225300000,  232100000,  239000000,  246000000, // 66-70
     253100000,  260300000,  267600000,  275000000,  282500000, // 71-75
     290100000,  297800000,  305600000,  313500000,  321500000, // 76-80
     329600000,  337800000,  346100000,  354500000,  363000000, // 81-85
     371600000,  380300000,  389100000,  398000000,  407000000, // 86-90
     416600000,  425800000,  435100000,  444500000,  454000000, // 91-95
     463600000,  473300000,  483100000,  493000000,  503000000, // 96-100
     513600000,  523800000,  534100000,  544500000,  555000000, // 101-105
     565600000,  576300000,  587100000,  598000000,  610000000, // 106-110
#if 0
     700000000,  800000000,  900000000, 1000000000, 1100000000, // 111-115
    1200000000, 1300000000, 1400000000, 1500000000, 1600000000, // 116-120
    1700000000, 1800000000, 1900000000, 2000000000, 2100000000, // 121-125
    2123442323, 2147483647                                      // 126-127
#else
     700000000,                                                 // 111 (dummy)
#endif
};*/

// above exp table jumped to hard in early game
// this is same lvl 110 exp, but a more linear increasing leading to less grind in early and midgame
// Gauß sum S(N) = N*(N+1)/2 as base logic
// N is lvl-1, level shifted Gauß is
// result = (lvl-1)*lvl/2
// lvl_faktor = lvl - 9
// if lvl_faktor > 1 then result *= lvl_faktor
// result *= 1000
sint32 exp_threshold[MAXLEVEL + 2] =
{
             0,
             0,      1000,      3000,      6000,     10000, // 1-5
         15000,     21000,     28000,     36000,     45000, // 6-10
// now comes the addionally lvl_factor
        110000,    198000,    312000,    455000,    630000, // 11-15 // 15 ~ old 11
        840000,   1088000,   1377000,   1710000,   2090000, // 16-20 // 20 ~ 13
       2520000,   3003000,   3542000,   4140000,   4800000, // 21-25 // 25 ~ 14-15
       5525000,   6318000,   7182000,   8120000,   9135000, // 26-30 // 30 ~ 17
      10230000,  11408000,  12672000,  14025000,  15470000, // 31-35 // 35 ~ 20
      17010000,  18648000,  20387000,  22230000,  24180000, // 36-40 // 40 ~ 24
      26240000,  28413000,  30702000,  33110000,  35640000, // 41-45 // 45 ~ 28
      38295000,  41078000,  43992000,  47040000,  50225000, // 46-50 // 50 ~ 32-33
      53550000,  57018000,  60632000,  64395000,  68310000, // 51-55 // 55 ~ 37-38
      72380000,  76608000,  80997000,  85550000,  90270000, // 56-60 // 60 ~ 41
      95160000, 100223000, 105462000, 110880000, 116480000, // 61-65 // 65 ~ 48
     122265000, 128238000, 134402000, 140760000, 147315000, // 66-70 // 70 ~ 54
     154070000, 161028000, 168192000, 175565000, 183150000, // 71-75 // 75 ~ 60-61
     190950000, 198968000, 207207000, 215670000, 224360000, // 76-80 // 80 ~ 67
     233280000, 242433000, 251822000, 261450000, 271320000, // 81-85 // 85 ~ 72-74
     281435000, 291798000, 302412000, 313280000, 324405000, // 86-90 // 90 ~ 80
     335790000, 347438000, 359352000, 371535000, 383990000, // 91-95 // 95 ~ 87
     396720000, 409728000, 423017000, 436590000, 450450000, // 96-100 // 100 ~ 94-95
     464600000, 479043000, 493782000, 508820000, 524160000, // 101-105 // 105 ~ 102
     539805000, 555758000, 572002000, 588600000, 610000000, // 106-110 // last is normally 605495000, but this stays fix 610000000
#if 0
/* Only players gain exp and levels so we don't care about the values below.
 * As the sint32 max is 2147,483,647, we  have a ceiling if we go too high
 * anyway, hence the precise values foor 126-127. */
     700000000,  800000000,  900000000, 1000000000, 1100000000, // 111-115
    1200000000, 1300000000, 1400000000, 1500000000, 1600000000, // 116-120
    1700000000, 1800000000, 1900000000, 2000000000, 2100000000, // 121-125
    2123442323, 2147483647                                      // 126-127
#else
     700000000,                                                 // 111 (dummy)
#endif
};

// level_color[level].index
// level : which level we want to compare from
// index : relative difference to classify the color
// color : green, blue, yellow, orange, red, purple
_level_color level_color[MAXMOBLEVEL + 1] =
{
    {  -2,  -1,   0,   1,   2,   3}, // 0
    {  -1,   0,   1,   2,   3,   4}, // 1
    {   0,   1,   2,   3,   4,   5}, // 2
    {   1,   2,   3,   4,   5,   6}, // 3
    {   2,   3,   4,   5,   6,   7}, // 4
    {   3,   4,   5,   6,   7,   8}, // 5
    {   4,   5,   6,   7,   8,   9}, // 6
    {   5,   6,   7,   8,   9,  10}, // 7
    {   6,   7,   8,   9,  10,  11}, // 8
    {   7,   8,   9,  10,  11,  12}, // 9
    {   7,   9,  10,  11,  12,  14}, // 10
    {   8,   9,  11,  12,  13,  15}, // 11
    {   9,  10,  12,  13,  14,  16}, // 12
    {   9,  11,  13,  14,  15,  17}, // 13
    {  10,  11,  14,  15,  16,  18}, // 14
    {  11,  12,  15,  16,  17,  19}, // 15
    {  11,  13,  16,  17,  18,  20}, // 16
    {  12,  14,  17,  18,  19,  21}, // 17
    {  13,  15,  18,  19,  20,  22}, // 18
    {  14,  16,  19,  20,  21,  23}, // 19
    {  14,  17,  20,  21,  22,  24}, // 20
    {  15,  17,  21,  22,  24,  26}, // 21
    {  16,  18,  22,  23,  25,  27}, // 22
    {  16,  19,  23,  24,  26,  28}, // 23
    {  17,  19,  24,  25,  27,  30}, // 24
    {  18,  20,  25,  26,  28,  31}, // 25
    {  19,  21,  26,  27,  29,  32}, // 26
    {  19,  22,  27,  28,  30,  33}, // 27
    {  20,  23,  28,  29,  31,  35}, // 28
    {  21,  24,  29,  30,  32,  36}, // 29
    {  22,  25,  30,  31,  33,  37}, // 30
    {  22,  25,  31,  32,  34,  38}, // 31
    {  23,  26,  32,  33,  35,  39}, // 32
    {  24,  27,  32,  35,  37,  41}, // 33
    {  25,  28,  33,  36,  38,  42}, // 34
    {  25,  28,  34,  37,  39,  43}, // 35
    {  26,  29,  35,  38,  40,  44}, // 36
    {  27,  30,  36,  39,  41,  45}, // 37
    {  28,  31,  37,  40,  42,  46}, // 38
    {  28,  32,  38,  41,  44,  48}, // 39
    {  29,  33,  39,  42,  45,  49}, // 40
    {  30,  34,  40,  43,  46,  50}, // 41
    {  30,  34,  41,  44,  47,  52}, // 42
    {  31,  35,  42,  45,  48,  53}, // 43
    {  32,  36,  43,  46,  49,  54}, // 44
    {  33,  37,  44,  47,  50,  55}, // 45
    {  33,  37,  45,  48,  51,  57}, // 46
    {  34,  38,  46,  49,  52,  58}, // 47
    {  35,  39,  47,  50,  53,  59}, // 48
    {  36,  40,  48,  51,  54,  60}, // 49
    {  36,  41,  49,  52,  55,  61}, // 50
    {  37,  42,  50,  53,  56,  62}, // 51
    {  38,  43,  51,  54,  57,  63}, // 52
    {  38,  43,  52,  55,  58,  65}, // 53
    {  39,  44,  53,  56,  59,  66}, // 54
    {  40,  45,  54,  57,  60,  67}, // 55
    {  41,  46,  55,  58,  61,  68}, // 56
    {  41,  47,  56,  59,  63,  70}, // 57
    {  42,  48,  57,  60,  64,  71}, // 58
    {  43,  49,  58,  61,  65,  72}, // 59
    {  44,  50,  59,  62,  66,  73}, // 60
    {  44,  50,  60,  63,  67,  75}, // 61
    {  45,  51,  61,  64,  68,  76}, // 62
    {  46,  52,  62,  65,  69,  77}, // 63
    {  47,  53,  63,  66,  70,  78}, // 64
    {  47,  53,  64,  67,  71,  79}, // 65
    {  48,  54,  64,  69,  73,  81}, // 66
    {  49,  55,  65,  70,  74,  82}, // 67
    {  50,  56,  66,  71,  75,  83}, // 68
    {  50,  56,  67,  72,  76,  84}, // 69
    {  51,  57,  68,  73,  77,  85}, // 70
    {  52,  58,  69,  74,  78,  86}, // 71
    {  53,  59,  70,  75,  79,  87}, // 72
    {  53,  60,  71,  76,  80,  89}, // 73
    {  54,  61,  72,  77,  81,  90}, // 74
    {  55,  62,  73,  78,  82,  91}, // 75
    {  56,  63,  74,  79,  83,  92}, // 76
    {  56,  63,  75,  80,  85,  94}, // 77
    {  57,  64,  76,  81,  86,  95}, // 78
    {  58,  65,  77,  82,  87,  96}, // 79
    {  59,  66,  78,  83,  88,  97}, // 80
    {  59,  67,  79,  84,  89,  99}, // 81
    {  60,  68,  80,  85,  90, 100}, // 82
    {  61,  69,  81,  86,  91, 101}, // 83
    {  62,  70,  82,  87,  92, 102}, // 84
    {  62,  70,  83,  88,  93, 103}, // 85
    {  63,  71,  84,  89,  94, 104}, // 86
    {  64,  72,  85,  90,  95, 105}, // 87
    {  65,  73,  86,  91,  96, 106}, // 88
    {  65,  73,  87,  92,  97, 108}, // 89
    {  66,  74,  88,  93,  98, 109}, // 90
    {  67,  75,  89,  94,  99, 110}, // 91
    {  68,  76,  90,  95, 100, 111}, // 92
    {  69,  77,  91,  96, 101, 112}, // 93
    {  69,  78,  92,  97, 103, 114}, // 94
    {  70,  79,  93,  98, 104, 115}, // 95
    {  71,  80,  94,  99, 105, 116}, // 96
    {  72,  81,  95, 100, 106, 117}, // 97
    {  72,  81,  96, 101, 107, 119}, // 98
    {  73,  82,  96, 103, 109, 120}, // 99
    {  74,  83,  97, 104, 110, 121}, // 100
    {  75,  84,  98, 105, 111, 122}, // 101
    {  75,  84,  99, 106, 112, 124}, // 102
    {  76,  85, 100, 107, 113, 125}, // 103
    {  77,  86, 101, 108, 114, 126}, // 104
    {  78,  87, 102, 109, 115, 127}, // 105
    {  79,  88, 103, 110, 116, 128}, // 106
    {  79,  89, 104, 111, 117, 129}, // 107
    {  80,  90, 105, 112, 118, 130}, // 108
    {  81,  91, 106, 113, 119, 131}, // 109
    {  82,  92, 107, 114, 120, 132}, // 110
    {  82,  92, 108, 115, 121, 134}, // 111
    {  83,  93, 109, 116, 122, 135}, // 112
    {  84,  94, 110, 117, 123, 136}, // 113
    {  85,  95, 111, 118, 124, 137}, // 114
    {  86,  96, 112, 119, 125, 138}, // 115
    {  86,  96, 113, 120, 126, 140}, // 116
    {  87,  97, 114, 121, 127, 141}, // 117
    {  88,  98, 115, 122, 128, 142}, // 118
    {  89,  99, 116, 123, 129, 143}, // 119
    {  90, 100, 117, 124, 130, 144}, // 120
    {  90, 101, 118, 125, 132, 146}, // 121
    {  91, 102, 119, 126, 133, 147}, // 122
    {  92, 103, 120, 127, 134, 148}, // 123
    {  93, 104, 121, 128, 135, 149}, // 124
    {  94, 105, 122, 129, 136, 150}, // 125
    {  94, 105, 123, 130, 137, 151}, // 126
    {  95, 106, 124, 131, 138, 152}, // 127
#if 0
    { 96, 107, 125, 132, 139, 153}, /* lvl 128 */
    { 97, 108, 126, 133, 140, 154}, /* lvl 129 */
    { 97, 109, 127, 134, 141, 156}, /* lvl 130 */
    { 98, 110, 128, 135, 142, 157}, /* lvl 131 */
    { 99, 110, 128, 137, 144, 158}, /* lvl 132 */
    { 100, 111, 129, 138, 145, 159}, /* lvl 133 */
    { 101, 112, 130, 139, 146, 160}, /* lvl 134 */
    { 101, 113, 131, 140, 147, 162}, /* lvl 135 */
    { 102, 114, 132, 141, 148, 163}, /* lvl 136 */
    { 103, 115, 133, 142, 149, 164}, /* lvl 137 */
    { 104, 116, 134, 143, 150, 165}, /* lvl 138 */
    { 105, 117, 135, 144, 151, 166}, /* lvl 139 */
    { 106, 118, 136, 145, 152, 167}, /* lvl 140 */
    { 106, 118, 137, 146, 153, 169}, /* lvl 141 */
    { 107, 119, 138, 147, 154, 170}, /* lvl 142 */
    { 108, 120, 139, 148, 155, 171}, /* lvl 143 */
    { 109, 121, 140, 149, 156, 172}, /* lvl 144 */
    { 110, 122, 141, 150, 157, 173}, /* lvl 145 */
    { 110, 122, 142, 151, 159, 175}, /* lvl 146 */
    { 111, 123, 143, 152, 160, 176}, /* lvl 147 */
    { 112, 124, 144, 153, 161, 177}, /* lvl 148 */
    { 113, 125, 145, 154, 162, 178}, /* lvl 149 */
    { 114, 126, 146, 155, 163, 179}, /* lvl 150 */
    { 114, 127, 147, 156, 164, 180}, /* lvl 151 */
    { 115, 128, 148, 157, 165, 181}, /* lvl 152 */
    { 116, 129, 149, 158, 166, 182}, /* lvl 153 */
    { 117, 130, 150, 159, 167, 183}, /* lvl 154 */
    { 118, 131, 151, 160, 168, 184}, /* lvl 155 */
    { 119, 132, 152, 161, 169, 185}, /* lvl 156 */
    { 119, 132, 153, 162, 170, 187}, /* lvl 157 */
    { 120, 133, 154, 163, 171, 188}, /* lvl 158 */
    { 121, 134, 155, 164, 172, 189}, /* lvl 159 */
    { 122, 135, 156, 165, 173, 190}, /* lvl 160 */
    { 123, 136, 157, 166, 174, 191}, /* lvl 161 */
    { 123, 137, 158, 167, 175, 193}, /* lvl 162 */
    { 124, 138, 159, 168, 176, 194}, /* lvl 163 */
    { 125, 139, 160, 169, 177, 195}, /* lvl 164 */
    { 126, 139, 160, 171, 179, 196}, /* lvl 165 */
    { 127, 140, 161, 172, 180, 197}, /* lvl 166 */
    { 128, 141, 162, 173, 181, 198}, /* lvl 167 */
    { 128, 142, 163, 174, 182, 200}, /* lvl 168 */
    { 129, 143, 164, 175, 183, 201}, /* lvl 169 */
    { 130, 144, 165, 176, 184, 202}, /* lvl 170 */
    { 131, 145, 166, 177, 185, 203}, /* lvl 171 */
    { 132, 146, 167, 178, 186, 204}, /* lvl 172 */
    { 133, 147, 168, 179, 187, 205}, /* lvl 173 */
    { 133, 147, 169, 180, 189, 207}, /* lvl 174 */
    { 134, 148, 170, 181, 190, 208}, /* lvl 175 */
    { 135, 149, 171, 182, 191, 209}, /* lvl 176 */
    { 136, 150, 172, 183, 192, 210}, /* lvl 177 */
    { 137, 151, 173, 184, 193, 211}, /* lvl 178 */
    { 138, 152, 174, 185, 194, 212}, /* lvl 179 */
    { 139, 153, 175, 186, 195, 213}, /* lvl 180 */
    { 139, 153, 176, 187, 196, 214}, /* lvl 181 */
    { 140, 154, 177, 188, 197, 215}, /* lvl 182 */
    { 141, 155, 178, 189, 198, 216}, /* lvl 183 */
    { 142, 156, 179, 190, 199, 217}, /* lvl 184 */
    { 143, 157, 180, 191, 200, 218}, /* lvl 185 */
    { 144, 158, 181, 192, 201, 219}, /* lvl 186 */
    { 144, 159, 182, 193, 202, 221}, /* lvl 187 */
    { 145, 160, 183, 194, 203, 222}, /* lvl 188 */
    { 146, 161, 184, 195, 204, 223}, /* lvl 189 */
    { 147, 162, 185, 196, 205, 224}, /* lvl 190 */
    { 148, 163, 186, 197, 206, 225}, /* lvl 191 */
    { 149, 164, 187, 198, 207, 226}, /* lvl 192 */
    { 150, 165, 188, 199, 208, 227}, /* lvl 193 */
    { 150, 165, 189, 200, 209, 229}, /* lvl 194 */
    { 151, 166, 190, 201, 210, 230}, /* lvl 195 */
    { 152, 167, 191, 202, 211, 231}, /* lvl 196 */
    { 153, 168, 192, 203, 212, 232}, /* lvl 197 */
    { 154, 169, 192, 205, 214, 233}, /* lvl 198 */
    { 155, 170, 193, 206, 215, 234}, /* lvl 199 */
    { 156, 171, 194, 207, 216, 235} /* lvl 200 */
#endif
};

/* exp_adjust() adjusts pl->skill_ptr[nr], if non-NULL, by exp. It also works
 * out if this causes level change. Adjustments are propagated through
 * skillgroup and main, as necessary. Player notification is handled by script.
 */

// adjust exp to pl->skill_ptr[nr], calcs bonus exp and caps
// force = 1 means, its the direct exp, with no bonus, no caps and no exp.lua call
// force = 0 means, exp gets bonus, cap and calls exp.lua
// you can gain/loose max 1/4 exp each level, addionally you can't level down when not forced
// bonus works only on plus exp and only on "indirect" skills
// cap goes only in "indirect" skills, also on minus exp

sint32 exp_adjust(player_t *pl, sint16 nr, sint32 exp, uint8 force)
{
    // the synonym lvl is used here with focus on the amount of levels(relative changes) and not as the absolute value for a level
    object_t *skill, *drain, *skillgroup; // tmp pointers
    int i;
    sint32    exp_bonus;   // extra exp in relation to player, skill and server bonus
    sint32    exp_skill;   // exp gained/lost in skill target by nr
    sint8     lvl_skill;   // level gained/lost in skill
    sint32    exp_group;   // exp gained/lost in skillgroup
    sint8     lvl_group;   // level gained/lost in skillgroup
    sint32    exp_main;    // exp gained/lost in main
    sint8     lvl_drained; // drained levels
    sint8     lvl_main;    // level gained/lost in main
    // we have real main level, this is level + drained level
    // we have main level, this is "current" level, including a drain situation
    // we have gained/lost main levels

    if (exp == 0)
        return 0;

    if (!pl ||
        nr < 0 ||
        nr >= NROFSKILLS)
    {
        LOG(llevBug, "BUG:: exp_adjust(): Sanity!\n");
        return 0;
    }

    /* Find the skill object. If this is NULL, player has not such skill*/
    if (!(skill = pl->skill_ptr[nr]))
    {
#ifdef DEBUG_EXP
        LOG(llevDebug, "DEBUG:: exp_adjust(): %s does not have skill %d!\n",
            pl->quick_name, nr);
#endif
        return 0;
    }

    /* Skill must be levelable and has not reached the caps. */
    if (skill->last_eat == NONLEVELING ||
        (exp > 0 && skill->stats.exp >= EXP_MAXEXP) ||
        (exp < 0 && skill->stats.exp <= 0))
    {
#ifdef DEBUG_EXP
        LOG(llevDebug, "DEBUG:: exp_adjust(): %s is trying to %s exp in %s but cannot (last_eat %d, stats.exp %d)!\n",
            pl->quick_name, (exp > 0) ? "gain" : "lose",
            STRING_OBJ_NAME(skill), skill->last_eat, skill->stats.exp);
#endif
        return 0;
    }

    // todo change exp_adjust, that it can also handle direct level adjustments
    // atm its in the responsible of outside callers, to pre calc needed exp, when they want us to adjust a specified level
    // and thats inefficient, when we can simple set the levels here
    // it's like A: I want you to adjust to lvl x. B: Can you translate this to exp, so I can find the lvl you want to adjust to ...
    if (force || skill->last_eat == DIRECT)
    {
        exp_bonus = 0;
        exp_skill = exp;
    }
    else if (skill->last_eat != INDIRECT)
    {
        LOG(llevDebug, "DEBUG:: exp_adjust(): %s no NONLEVELING, DIRECT, INDIRECT!\n", pl->quick_name, nr);
        return 0;
    }
    else
    {
        if (exp > 0)
        {
            // bonus

            // pl->exp_bonus is in percent, mainly rarely used for probably old donation exp amulets
            exp_bonus = pl->exp_bonus ? (sint32)(0.01f * pl->exp_bonus * exp) : 0;

            // global_exp_bonus is in factor percent
            if (global_exp_bonus) exp_bonus += (sint32)(global_exp_bonus * exp);

            // guild exp bonus is in percent
            for (i = 0; i <= 2; i++)
                if (pl->base_skill_group[i] == skills[skill->stats.sp]->clone.magic)
                    exp_bonus += (sint32) (0.01f * pl->base_skill_group_exp[i] * exp);


            if (exp_bonus < 0)
            {
                exp_bonus = 0;
                LOG(llevDebug, "DEBUG:: exp_adjust(): catched negativ exp_bonus!\n");
            }

            // cap

            int exp_cap = (exp_threshold[skill->level + 1] - exp_threshold[skill->level]) / 4;
            exp_skill = exp + exp_bonus;
            if (exp_skill > exp_cap)
            {
                exp_skill = exp_cap; // cap the exp for this skill
                exp_bonus = MAX(0, exp_skill - exp); // and recalc exp_bonus
            }
        }
        else // if (exp < 0)
        {
            exp_bonus = 0; // no bonus for negative exp

            // cap

            int exp_cap = -(exp_threshold[skill->level + 1] - exp_threshold[skill->level]) / 4;
            exp_skill = exp;
            if (exp_skill < exp_cap)
            {
                exp_skill = exp_cap; // and cap the exp loose for this skill
            }
            // this prevents to level down on INDIRECT levels when not forced
            // and its ugly ...
            if (skill->stats.exp + exp_skill < exp_threshold[skill->level])
                exp_skill = -(skill->stats.exp - exp_threshold[skill->level]);
        }
    }

    if (exp_skill == 0)
        return 0;

    skill->stats.exp += exp_skill; // adjust exp
    if (skill->stats.exp < 0) // min cap
    {
        exp_skill -= skill->stats.exp;
        skill->stats.exp = 0;
    }
    else if (skill->stats.exp > EXP_MAXEXP) // max cap
    {
        exp_skill -= (skill->stats.exp - EXP_MAXEXP);
        if (exp_bonus)
            exp_bonus -= MAX(0, skill->stats.exp - EXP_MAXEXP);
        skill->stats.exp = EXP_MAXEXP;
    }

    // adjust skill level and calc relativ skill level gain/loose
    lvl_skill = 0;
    if (exp_skill > 0)
    {
        while (skill->level < MAXLEVEL &&
            skill->stats.exp >= exp_threshold[skill->level + 1])
        {
            skill->level++;
            lvl_skill++;
        }
    }
    else // if (exp_skill < 0)
    {
        while (skill->level > 1 &&
            skill->stats.exp < exp_threshold[skill->level])
        {
            skill->level--;
            lvl_skill--;
        }
    }

    // find the best skill in skillgroup, skill->magic holds the skillgroup number(index)
    object_t *best_skill = skill;
    for (i = 0; i < NROFSKILLS; i++)
    {
        object_t *this = pl->skill_ptr[i];
        if (!this || this == skill)
            continue;

        if (this->magic == skill->magic &&
            (this->stats.exp > best_skill->stats.exp))
        {
            best_skill = this;
        }
    }

    // calc the exp gain/loose in relation to the best skill in group to get the relativ group exp/level change
    skillgroup = pl->skillgroup_ptr[skill->magic]; // shortcut to skillgroup
    exp_group = best_skill->stats.exp - skillgroup->stats.exp;
    lvl_group = best_skill->level - skillgroup->level;

    // (always*) update skillgroup exp/level
    skillgroup->stats.exp = best_skill->stats.exp;
    skillgroup->level = best_skill->level;
    pl->highest_skill[skill->magic] = best_skill; // (always*) update pl shortcut
    // *this is a blind logic, always updating these values, also its not needed

    // find the best skill group in this skills group
    object_t *best_skill_group = NULL;
    for (i = 0; i < NROFSKILLGROUPS_ACTIVE; i++)
    {
        object_t *this = pl->skillgroup_ptr[i];

        if (best_skill_group == NULL ||
            this->stats.exp > best_skill_group->stats.exp)
        {
            best_skill_group = this;
        }
    }

    // calc relativ main exp/level change
    object_t *player = pl->ob;
    exp_main = best_skill_group->stats.exp - player->stats.exp;
    lvl_drained = ((drain = present_arch_in_ob(archetype_global._drain, player))) ? drain->level : 0;
    lvl_main = best_skill_group->level - player->level - lvl_drained; // relative main levels gained/lost excluding any drained levels

    player->stats.exp = best_skill_group->stats.exp;
    player->level = best_skill_group->level - lvl_drained;

    // I changed the typcast here from sint8 to char, because atm this is used in ALL other code places
    // also the sint8 would be technically cleaner

    if (lvl_group > 0)
    {
        // maxsp, maxgrace is 3, makes no sense to use the hp switch logic for sp and grace, simply roll a 1-3 for each lvl bonus
        if (skillgroup->subtype == SKILLGROUP_MAGIC)
        {
            sint16 maxsp = player->arch->clone.stats.maxsp;

            for (i = 0; i < lvl_group; i++)
            {
                pl->levsp[skillgroup->level - i] = (char)RANDOM_ROLL_IN_RANGE(1, maxsp);
            }
            pl->levsp[0] = 0; // flag this 0, so fixplayer is triggered to recalc this array
            // could be for sure improved more, but atm its a quick fix, to speed up fixplayer
        }
        else if (skillgroup->subtype == SKILLGROUP_WISDOM)
        {
            sint16 maxgrace = player->arch->clone.stats.maxgrace;

            for (i = 0; i < lvl_group; i++)
            {
                pl->levgrace[skillgroup->level - i] = (char)RANDOM_ROLL_IN_RANGE(1, maxgrace);
            }

            pl->levgrace[0] = 0; // flag this 0, so fixplayer is triggered to recalc this array
            // could be for sure improved more, but atm its a quick fix, to speed up fixplayer
        }
    }

    if (lvl_main > 0)
    {
        sint32 maxhp = player->arch->clone.stats.maxhp;

        for (i = 0; i < lvl_main; i++)
        {
            int level = player->level + lvl_drained - i;
            if (level > 9) // all levels above 9 get the normal random
                pl->levhp[level] = (char)RANDOM_ROLL_IN_RANGE(1, maxhp);
            else if (level > 4) // lvl 5-9 get a boosted random
                pl->levhp[level] = (char)RANDOM_ROLL_IN_RANGE(maxhp / 2, maxhp);
            else // lvl 2-4 get the fixed maxed bonus
                pl->levhp[level] = (char)maxhp;
        }
        pl->levhp[0] = 0; // flag this 0, so fixplayer is triggered to recalc this array
        // could be for sure improved more, but atm its a quick fix, to speed up fixplayer
    }

    // run exp.lua, but only for non forced calls
    if (!force)
    {
        char buf[MEDIUM_BUF];

        sprintf(buf, "%d %d %d %d %d %d %d %d", exp_bonus, lvl_drained, exp_skill, lvl_skill, exp_group, lvl_group, exp_main, lvl_main);
        (void)plugin_trigger_player_event(shstr_cons.plugin_name, shstr_cons.plugin_script_player_exp,
            buf, player, skill, skillgroup, NULL, 0, 0);
    }

    // feature to grant players a full hp, sp, grace refill on each lvl up, also low skill leveling
    if (lvl_skill > 0)
    {
        // fix_player is adjusting out of range values to max
        // so we can use -1, like fix_monster is using directly to order a refill hp, sp and grace
        // for sure this needs a fix_player call after!
        player->stats.hp = -1;
        player->stats.sp = -1;
        player->stats.grace = -1;
    }

    /* TODO: Old code. Remove soon. */
    /* reset the player skillgroup to NULL */
    /* I let this in but because we use single skill exp and skill nr now,
     * this broken skillgroup concept can be removed */
    //
    // if (player->skillgroup)
    //     player->skillgroup = NULL;

    // always trigger a fixplayer on skill level changes, also when we loose skills
    if (lvl_skill != 0)
        FIX_PLAYER(player, "exp_adjust");

    pl->update_skills = 1; /* we will sure change skill exp, mark for update */

    /* Return the actual exp added to our skill. */
    return exp_skill;
}

/* exp_death_penalty() causes players to lose a percentage of accumulated
 * exp (according to that skill's level) in his best indirect skill.
 * Royal Fame, Find Traps, Disarm Traps are excluded to loose exp.
 */
sint32 exp_death_penalty(player_t *pl)
{
    object_t *skill;
    sint16 nr;
    sint32 exp;
    sint32 best_exp = 0;
    sint16 best_nr = 0;
    float perc;
    sint32 lost = 0;

    for (nr = 0; nr < NROFSKILLS; nr++)
    {
        // for sure removing exp from royal fame is a no go,
        // also slow to level skills like traps skills we better exclude
        if (nr == SK_ROYAL_FAME || nr == SK_FIND_TRAPS || nr == SK_DISARM_TRAPS) continue;
        skill = pl->skill_ptr[nr];

        if (!skill ||
            skill->last_eat != INDIRECT ||
            skill->stats.exp <= 0 ||
            skill->level <= 0 ||
            (exp = skill->stats.exp - exp_threshold[skill->level]) <= 0)
        {
            continue;
        }
        // now we have a valid skill and we know the exp, player grind on his way to next level
        if (exp > best_exp)
        {
            best_exp = exp;
            best_nr = nr;
        }
    }

    if (best_exp > 0)
    {
        skill = pl->skill_ptr[best_nr];
        perc = 0.927f - ((float)skill->level / 5.0f) * 0.00337f;
        exp = MAX(1, best_exp - (sint32)((float)best_exp * perc));
        lost -= exp_adjust(pl, best_nr, -exp, 1);
        if (lost > 0 )
        {
            ndi(NDI_UNIQUE, 0, pl->ob, "You lose %d exp in %s!", lost, skill->name); // not save
        }
    }

    return lost;
}

// normally who_lvl is player, op_lvl is monster
// return is a ratio factor
// monster and player same level is always factor 1 (100%)
// monster 1 player 2 is 0.5 (50%)
// monster 1 player 100 is 0.001 (1%)
// monster 1 player 110 is 0.0009 (0,9%)
// monster 2 player 1 is 2 (200%)
// monster 20 player 10 is 2 (200%)
// monster 100 player 50 is 2 (200%)
// monster 100 player 1 is 100 (10000%) but we cap this outside to 1/4 dots max each level
float calc_level_difference(int who_lvl, int op_lvl)
{
  /* some sanity checks */if (who_lvl<0 || who_lvl>127 || op_lvl<0 || op_lvl>127)
  {
    LOG(llevBug, "Calc_level:: Level out of range! (%d - %d)\n", who_lvl, op_lvl);
    return 0.0f;
  }
  return (float)op_lvl/who_lvl; // thx to shroud for this idea, function looks so beautiful now
}

/* calc_skill_exp() - calculates amount of experience can be gained for
 * successful use of a skill.  Returns value of experience gain.
 * If level is == -1, we get the used skill from (player) who.
 */
// we return 0 or the exp
// function makes no difference if we return 0 because of error or 0 because we really have 0 exp
// function is also used to calculate royal experience. so function is more a "calc_exp"
// GLOBAL_EXP_FACTOR goes in here, because we want this out of bonus calculation and we have also cap check here

// who is exp target(player), op is exp source (monster), mod is modificator where 1 is *1
int calc_skill_exp(object_t *who, object_t *op, float mod, int level)
{
    int     who_lvl = level, op_lvl = 0;
    int     op_exp = 0;
    float   exp_mul;

    if (!who || who->type != PLAYER) /* no exp for non players... its senseless to do */
    {
        LOG(llevDebug, "DEBUG: calc_skill_exp() called with who != PLAYER or NULL (%s (%s)- %s)\n", STRING_OBJ_NAME(who),
            !who ? "NULL" : "", STRING_OBJ_NAME(op));
        return 0;
    }

    if(level == -1) // we let this in, but we don't use this atm from outside
        who_lvl = SK_level(who); /* thats the releated skill level */

    if (!op) /* hm.... */
    {
        // whatever this is, it leads to return 0 later, so useless atm
        // also send the object name of a null pointer to a log message looks strange?
        LOG(llevBug, "BUG: calc_skill_exp() called with op == NULL (who = %s)\n", STRING_OBJ_NAME(who));
        return 0;
        //LOG(llevBug, "BUG: calc_skill_exp() called with op == NULL (%s - %s)\n", STRING_OBJ_NAME(who), STRING_OBJ_NAME(op));
        //op_lvl = who->map->difficulty < 1 ? 1 : who->map->difficulty;
        //op_exp = 0;
    }
    else if (op->type == RUNE)
    {
        //adjusting exp 0 means we return 0 at the sanity check later? so useless atm
        return 0;
        // op_exp = 0;
        // op_lvl = op->level;
    }
    else /* all other items/living creatures */
    {
        op_exp = op->stats.exp; /* get base exp */
        op_lvl = op->level;
    }

    if (op_lvl < 1 || op_exp < 1)
        return 0; /* no exp for no level and no exp ;) */

    exp_mul = calc_level_difference(who_lvl, op_lvl); // get the level difference multiplicator
    op_exp = (int) ((GLOBAL_EXP_FACTOR * (float) op_exp * LevExp[op_lvl] * mod)* exp_mul); // this is ugly here, this is automated monster exp adjust in here
    // this should be not calculated for each player(also in group) when killing a monster, should be calculated when monster spawns
    op_exp = MIN(op_exp, (exp_threshold[who_lvl + 1] - exp_threshold[who_lvl]) / 4); // and cap the exp, when necessary

    return op_exp;
}

// calc royal experience, also update royal_experience system object
// who is player object, op is monster object, mod is modifactor, level is player level
int calc_royal_exp(object_t *who, object_t *op, float mod, int level)
{
    // passive bonus, we calc independent from player level, but we cap against player level
    int exp = (int) (GLOBAL_EXP_FACTOR * (float) op->stats.exp * LevExp[op->level] * mod); // this is ugly here, this is automated monster exp adjust in here
    // this should be not calculated for each player(also in group) when killing a monster, should be calculated when monster spawns

    player_t * pl = CONTR(who);
    if (pl->exp_bonus) exp += (int)(0.01f * pl->exp_bonus * exp);
    if (global_exp_bonus) exp += (int)(global_exp_bonus * exp);

    if (exp > 0)
    {
        int cap = (exp_threshold[level + 1] - exp_threshold[level]) / 4;
        if (exp > cap) exp = cap;  // cap the exp, when necessary
        // and store in royal_experience object
        object_t *obj = present_arch_in_ob(archetype_global._royal_experience, who);
        if (!obj) obj = insert_ob_in_ob(arch_to_object(archetype_global._royal_experience), who);
        if (obj)
        {
            obj->stats.exp += exp;
            if (obj->stats.exp > ROYAL_MAXEXP) obj->stats.exp = ROYAL_MAXEXP;
        }
    }
    return exp;
}
