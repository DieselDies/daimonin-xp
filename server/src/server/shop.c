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

static sint64 PayFromWithValue(object_t *where, int coin_value, sint64 amount);
static void   InsertCoin(uint8 cointype, uint32 nrof, object_t *into);

// unidentified items drop to shop without selling (value 0)
// buying unidentified items is handled as bug, but is allowed, if this bug is not flooded
// flag F_TRUE or null is handled same, we calculate price without any fee, discount/bonus
// flag F_BUY and F_SELL is shop fee, royal fame, bank card and bulk discount/bonus (bulk discount only on buy)
// normal bankcards can give discount/bonus when buying, magical bankcards also when selling
sint64 query_cost(object_t *tmp, object_t *who, int flag)
{
    sint64 val;
    int quantity;

    if ((quantity = tmp->nrof) == 0)
        quantity = 1;

    if (tmp->type == MONEY) // money is always identified
        return quantity * tmp->value;

    if (QUERY_FLAG(tmp, FLAG_IDENTIFIED))
    {
        val = tmp->value;
    }
    else
    {
        if (flag == F_SELL)
            return 0; // unidentified items drop to shop without selling (value 0)

        LOG(llevBug, "BUG:: Asking for buy-value of unidentified object %s.\n", STRING_OBJ_NAME(tmp));
        if (tmp->arch != NULL)
        {
            val = tmp->arch->clone.value;
        }
        else
        {
            val = 10000; // No archetype with this object - we generate some dummy values
        }
    }

    if (quantity > 1)
        val *= quantity;

    // wands will count special. The base value is for a wand with one charge
    if (tmp->type == WAND)
    {
         if (tmp->stats.food == 0)
             return 1; // no need to calculate 0 food wands, we allow to sell them for 1 copper
         val *= tmp->level * tmp->stats.food;
    }

    else if (tmp->type == ROD || tmp->type == HORN || tmp->type == POTION || tmp->type == SCROLL)
        val *= tmp->level;

    // I removed charisma from discount
    // we dont want players forcing to switch their gear when shopping
    // or using alts or share shopping accounts

    // we need at least 76% shop profit,
    // to prevent players gaining profit by buy/sell items in a floor shop.
    // 44% buy/sell fame 110, 22% buy/sell royal bankcard, 10% buy bulk
    // I don't want to kill players profit, when selling to shop, so I keep shop profit on player sell actions on 25%
    // I use 55% shop profit on buy, that's total 80%

    if (flag == F_BUY)
    {
        player_t *pl = CONTR(who);

        float mod = 1.55f ; // +55% shop fee, when buying from shops
        // fame discount
        if (pl && pl->skill_ptr[SK_ROYAL_FAME])
        {
            mod -= 0.002f * pl->skill_ptr[SK_ROYAL_FAME]->level; // fame 100 is 20% (mod -0.2)
        }

        // bankcard discount
        object_t *item;
        if (pl && (item=pl->equipment[PLAYER_EQUIP_ITEM]) && item->type==TYPE_ITEM && item->subtype==1)
        {
            if (item->item_level)
            {
                mod -= 0.001f * item->item_level; // card level 100 is 10% (mod -0.1)
            }
        }

        // bulk discount
        // atm makes not so much sense, max we can buy on shop floors, is defined by map makers
        // so we have mainly 1k stacks ammo in stoneglow and 100 stacks ammo in iluma
        if (quantity > 1)
        {
            mod -= 0.0001f * MIN(quantity, 1000); // 1000 is 10% (mod -0.1)
        }

        val = (sint64)(mod * val);
    }
    else // flag == F_SELL
    {
        player_t *pl = CONTR(who);

        float mod = 0.75f; // -25% shop fee, when selling to shop

        // fame profit
        if (pl && pl->skill_ptr[SK_ROYAL_FAME])
        {
            mod += 0.002f * pl->skill_ptr[SK_ROYAL_FAME]->level; // fame 100 is 20% (mod +0.2)
        }

        // bankcard profit (only magical bankcards like royal card)
        object_t *item;
        if (pl && (item=pl->equipment[PLAYER_EQUIP_ITEM]) && item->type==TYPE_ITEM && item->subtype==1
             && QUERY_FLAG(item, FLAG_IS_MAGICAL))
        {
            if (item->item_level)
            {
                mod += 0.001f * item->item_level; // card level 100 is 10% (mod +0.1)
            }
        }

        val = (sint64)(mod * val);
    }

    if (val < 1)
        val = 1;

    return val;
}

/* Find the coin type that is worth more the 'c'.  Starts at the cointype placement, */
static inline archetype_t * find_next_coin(sint64 c, int *cointype)
{
    archetype_t  *coin;

    do
    {
        coin = coins_arch[*cointype];
        if (coin == NULL)
            return NULL;
        *cointype += 1;
    }
    while (coin->clone.value > c);

    return coin;
}

/* This returns a string of how much something is worth based on
 * an integer being passed.
 */
char * cost_string_from_value(sint64 cost, int mode)
{
    static char buf[MEDIUM_BUF];
    archetype_t  *coin, *next_coin;
    char       *endbuf;
    uint32      num;
    int         cointype = 0;

    coin = find_next_coin(cost, &cointype);
    if (coin == NULL)
        return "nothing";

    num = (uint32) (cost / coin->clone.value);
    cost -= num * coin->clone.value;
    /* careful - never set a coin arch to material_real = -1 ! */
    if (mode == COSTSTRING_SHORT)
        sprintf(buf, "%d%c", num, material_real[coin->clone.material_real].name[0]);
    else if (mode == COSTSTRING_FULL)
        sprintf(buf, "%d %s", num, material_real[coin->clone.material_real].name);

    next_coin = find_next_coin(cost, &cointype);
    while (next_coin)
    {
        endbuf = buf + strlen(buf);

        coin = next_coin;
        num = (uint32) (cost / coin->clone.value);
        cost -= num * coin->clone.value;

        if (cost == 0)
            next_coin = NULL;
        else
            next_coin = find_next_coin(cost, &cointype);

        if (next_coin)
        {
            /* There will be at least one more string to add to the list,
             * use a comma.
             */
            /* Can't work out how, but we need to check for and remove any
             * trailing space. Stupid material names. */
            strcat(endbuf, ", "); endbuf += 2;
        }
        else
        {
            if (mode == COSTSTRING_SHORT)
                strcat(endbuf++, " ");
            strcat(endbuf, "and "); endbuf += 4;
        }
        if (mode == COSTSTRING_SHORT)
            sprintf(endbuf, "%d%c", num, material_real[coin->clone.material_real].name[0]);
        else if (mode == COSTSTRING_FULL)
            sprintf(endbuf, "%d %s", num, material_real[coin->clone.material_real].name);
    };

    if (mode != COSTSTRING_SHORT)
    {
        if (num == 1)
            strcat(buf, "coin");
        else
            strcat(buf, "coins");
    }

    return buf;
}

char * query_cost_string(object_t *tmp, object_t *who, int flag, int mode)
{
    return cost_string_from_value(query_cost(tmp, who, flag), mode);
}

/* query_money() calculates the total value of coins in (including containers
 * in) where's inventory.
 *
 * If money is non-NULL, the exact nrof coin denominations is recorded here.
 *
 * The return is the total value. */
sint64 query_money(object_t *where, moneyblock_t *money)
{
    object_t *this,
           *next;
    sint64  total = 0;

    if (!where)
    {
        return 0;
    }

    FOREACH_OBJECT_IN_OBJECT(this, where, next)
    {
        if (this->type == CONTAINER)
        {
            total += query_money(this, money);
            continue;
        }

        if (this->type == MONEY)
        {
            total += this->nrof * this->value;

            if (money)
            {
                uint32 *cointype = NULL;

                if (this->value == coins_arch[0]->clone.value)
                {
                    cointype = &money->mithril;
                }
                else if (this->value == coins_arch[1]->clone.value)
                {
                    cointype = &money->gold;
                }
                else if (this->value == coins_arch[2]->clone.value)
                {
                    cointype = &money->silver;
                }
                else if (this->value == coins_arch[3]->clone.value)
                {
                    cointype = &money->copper;
                }

                if (cointype)
                {
                    money->mode = MONEY_MODE_AMOUNT;
                    *cointype += (uint32)(this->nrof * this->value);
                }
            }
        }
    }

    return total;
}

// value 1 for copper, 100 for silver, 10000 for gold, 10000000 for mithril
sint64 PayFromWithValue(object_t *where, int coin_value, sint64 amount)
{
    object_t *this;

    /* Sanity checks. */
    if (!where ||
        amount <= 0)
    {
        return amount;
    }

    this = where->inv;

    while (this)
    {
        object_t *next = this->below;

        if (amount <= 0)
        {
            break;
        }

        if (this->type == MONEY)
        {
          if (this->value == coin_value) // find the right coin we want pay with . 1=copper, 100 silver, ...
          {
            if (amount < this->value*this->nrof) // we have more coins we need
            {
              if (coin_value == 1)
              {
                // if we pay with copper, use part of this coins to pay
                decrease_ob_nr(this, (uint32)amount);
                amount=0;
                break;
              }
              else
              {
                // if we pay with silver, gold or mith, use part of this coins
                sint64 coins=amount/coin_value; // how much of our coins we need  (rounded division)
                if (coins*coin_value<amount) coins++; // we need one coin more (division remainder)
                decrease_ob_nr(this, (uint32)coins);
                amount-=coins*coin_value; // this can go minus, so we know we must give back change
              }
            }
            else // use all this coins to pay
            {
              amount -= (this->nrof * this->value);
              remove_ob(this);
            }
          }
        }
        this = next;
    }
    return amount;
}

// Tries to pay if op can afford it. Returns 1 on success or 0 on failure.
// With applied bankcard try to pay from bank account
uint8 shop_pay_amount(sint64 amount, object_t *op)
{
    /* Sanity check. */
    if (!op)
    {
        return 0;
    }

    if (amount <= 0) // free
    {
        return 1;
    }

    // player paying with an applied bankcard?
    player_t *pl;
    object_t *item;
    if ((pl=CONTR(op)) && (item=pl->equipment[PLAYER_EQUIP_ITEM]) && item->type==TYPE_ITEM && item->subtype==1)
    {
        // check money from bank account
        object_t *this, *next;
    		FOREACH_OBJECT_IN_OBJECT(this, op, next)
        {
            if (this->name &&
            this->arch == archetype_global._player_info &&
            !strcmp(this->name, "BANK_GENERAL"))
            {
                if (this->value>=amount)
                {
                    this->value-=amount;
                    ndi(NDI_UNIQUE, 0, op, "You pay with your %s.", STRING_OBJ_NAME(item));
                    return 1;
                }
                else
                {
                    ndi(NDI_UNIQUE, 0, op, "Looks like your %s is uncovered.", STRING_OBJ_NAME(item));
                    return 0;
                }
            }
        }
        ndi(NDI_UNIQUE, 0, op, "Your %s is not working.", STRING_OBJ_NAME(item));
        return 0;
    }

    if (amount > query_money(op, NULL)) // can't afford it
    {
        return 0;
    }

    if (op->type == PLAYER)
    {
        SET_FLAG(op, FLAG_NO_FIX_PLAYER);
    }

    int coin_value=1; // start with coppers
    while (amount>0)
    {
        // try to pay from player root inventory first
        if ((amount = PayFromWithValue(op, coin_value, amount)) > 0)
        {
            object_t *this,
                  *next;
            // try to pay out of each container next
            FOREACH_OBJECT_IN_OBJECT(this, op, next)
            {
                if (this->type == CONTAINER &&
                    (amount = PayFromWithValue(this, coin_value, amount)) <= 0)
                {
                    break;
                }
            }
        }

        if (amount>0) // still to pay?
        {
            if (coin_value==1)
            {
                coin_value=100; // pay next with silver
            }
            else if (coin_value==100)
            {
                coin_value=10000; // pay next with gold
            }
            else if (coin_value==10000)
            {
                coin_value=10000000; // pay next with mith
            }
            else
            {
                // this can normally not happen, we have a query_money check above
                // so no need to calculate money back to player, but prevent endless loop and msg this error
                LOG(llevDebug,"ERROR : shop_pay_amount, not enough money.\n");
                return 0;
            }
        }
    }

    /* Negative means we're due change. */
    if (amount < 0)
    {
        moneyblock_t  money;
        object_t       *loot;

        (void)enumerate_coins(ABS(amount), &money);
        loot = create_financial_loot(&money, op, MODE_NO_INVENTORY);
        SHSTR_FREE_AND_ADD_STRING(loot->name, "your change");
        (void)thing_pick_up(op, loot, NULL, 1);
    }

    if (op->type == PLAYER)
    {
        CLEAR_FLAG(op, FLAG_NO_FIX_PLAYER);
    }

    return 1;
}

/* Tries to buy every unpaid item in the inv of or below this (which should originally be op->inv). */
uint8 shop_checkout(object_t *op, object_t *this)
{
    uint8 success;

    /* Always report success in these cases even though we are not actually making a purchase. */
    if (!this)
    {
        return 1;
    }

    if (QUERY_FLAG(this, FLAG_UNPAID) &&
        !QUERY_FLAG(this, FLAG_SYS_OBJECT))
    {
        sint64 price = query_cost(this, op, F_BUY);

        if (!(success = shop_pay_amount(price, op)))
        {
            ndi(NDI_UNIQUE, 0, op, "You lack the funds to buy %s.",
                          QUERY_SHORT_NAME(this, op));
        }
        else
        {
            CLEAR_FLAG(this, FLAG_UNPAID);
            ndi(NDI_UNIQUE, 0, op, "You paid ~%s~ for %s.",
                          cost_string_from_value(price, COSTSTRING_SHORT),
                          QUERY_SHORT_NAME(this, op));

            /* Item is leaving the floorshop:
             * merge_ob() handles its own deletion/re-insertion client updates on success.
             * If merging fails, we must explicitly sync the client to drop the 'U' (unpaid)
             * from the item's name and refresh its shop flags. */
            if (!merge_ob(this, NULL))
            {
                OBJECT_UPDATE_UPD(this, UPD_FLAGS | UPD_NAME);
            }
        }
    }
    else
    {
        success = 1;
    }

    /* Recursively go through EVERY item in the inv, no matter how deeply
     * buried in closed containers. TODO: In future we can modify this function
     * to perhaps allow a chance for shoplifting. */
    if (success)
    {
        if (!QUERY_FLAG(this, FLAG_SYS_OBJECT))
        {
            success = shop_checkout(op, this->inv);
        }

        if (success)
        {
            success = shop_checkout(op, this->below);
        }
    }

    return success;
}

/* shop_return_unpaid(). */
void shop_return_unpaid(object_t *who, msp_t *msp)
{
    object_t *this,
             *next;

    FOREACH_OBJECT_IN_OBJECT(this, who, next)
    {
        if (QUERY_FLAG(this, FLAG_SYS_OBJECT))
        {
            continue;
        }

        if (this->type == PLAYER ||
            this->type == MONSTER ||
            this->type == CONTAINER)
        {
            shop_return_unpaid(this, msp);
        }

        if (QUERY_FLAG(this, FLAG_UNPAID))
        {
            remove_ob(this);
        }
    }
}

/* get_money_from_string() parses string to money.
 *
 * string should include a sequence of tokens of the basic form '# cointype'.
 * The space is optional and cointype is case insensitive and cointype may be
 * any abbreviation of the full word. For example: '1g', '1gold' '1GoL', '1 g',
 * '1g, 2 silver and 3CoP' are all valid. Alternatively string may be the
 * keyword 'all'.
 *
 * The return is money-> mode (so MONEY_MODE_NOTHING, MONEY_MODE_AMOUNT, or
 * MONEY_MODE_ALL depending on string).  */
int get_money_from_string(char *string, struct moneyblock_t *money)
{
    char *cp = string,
          buf[MEDIUM_BUF];

    memset(money, 0, sizeof(struct moneyblock_t));
    (void)get_token(string, buf, 0);

    if (!strncasecmp(buf, "all", 3))
    {
        money->mode = MONEY_MODE_ALL;
        return money->mode;
    }

    do
    {
        sint64  value;
        char   *endp;

        cp = get_token(cp, buf, 0);

        if (buf[0] != '\0' &&
            (value = strtol(buf, &endp, 10)))
        {
            if (*endp == '\0')
            {
                cp = get_token(cp, buf, 0);
                endp = buf;
            }

            if (*endp != '\0')
            {
                size_t len = strspn(endp, "cdeghilmoiprstvCDEGHILMOPRSTV");

                /* There is no way to test the coin arches directly for the
                 * name -- they get the "silver", "gold" part from material. */
                if (!strncasecmp("mithril", endp, len))
                {
                    money->mode = MONEY_MODE_AMOUNT;
                    money->mithril += (uint32) value; // the conversion *can* fail but the uint32 removes the casting warning
                }
                else if (!strncasecmp("gold", endp, len))
                {
                    money->mode = MONEY_MODE_AMOUNT;
                    money->gold += (uint32) value;
                }
                else if (!strncasecmp("silver", endp, len))
                {
                    money->mode = MONEY_MODE_AMOUNT;
                    money->silver += (uint32) value;
                }
                else if (!strncasecmp("copper", endp, len))
                {
                    money->mode = MONEY_MODE_AMOUNT;
                    money->copper += (uint32) value;
                }
            }
        }
    }
    while (cp);

    return money->mode;
}

/* A simple function to calculate the optimum number of coins of each
 * denomination for a given value. */
int enumerate_coins(sint64 value, struct moneyblock_t *money)
{
    memset(money, 0, sizeof(struct moneyblock_t));
    money->mode = MONEY_MODE_NOTHING;

    if ((money->mithril = (uint32)(value / 10000000)))
    {
        money->mode = MONEY_MODE_AMOUNT;
        value -= (sint64)money->mithril * 10000000; // typecast is important here,
        // if not the math would be in uint32 and would overflow at 200-300 mith coins
    }
    if ((money->gold = (uint32)(value / 10000)))
    {
        money->mode = MONEY_MODE_AMOUNT;
        value -= money->gold * 10000;
    }
    if ((money->silver = (uint32) (value / 100)))
    {
        money->mode = MONEY_MODE_AMOUNT;
        value -= money->silver * 100;
    }
    if ((money->copper = (uint32) value))
        money->mode = MONEY_MODE_AMOUNT;

    return money->mode;
}

/* create_financial_loot() creates a loot_container and fills it with coins
 * according to money.
 *
 * The precise distribution of coins depends on money->mode. If this is
 * MONEY_MODE_AMOUNT, the exact amount of coins of each cointype specified in
 * money will be used. If MONEY_MODE_ALL, the optimum number of coins for the
 * total value of money will be used. If any other value (in theory this should
 * only be MONEY_MODE_NOTHING) or if money is NULL, the function does nothing
 * and returns NULL.
 *
 * If who is non-NULL and mode is MODE_NO_INVENTORY, the loot will be inserted
 * at who->map, who->x, who->y (or the map of the environment of who). If mode
 * is MODE_INVENTORY, the loot will be inderted in the inventory of who.
 *
 * The return is this loot object. Remember that the loot_container arch is a
 * sys object and is not detectable to normal players, so neither are it's
 * contents. IOW something should be done with it immediately following this
 * function to extract those contents. */
/* TODO: This can form the basis of the business end of a pickpocket skill. */
object_t *create_financial_loot(moneyblock_t *money, object_t *who, uint8 mode)
{
    object_t *loot;

    if (money &&
        money->mode == MONEY_MODE_ALL)
    {
        sint64 total = 0;

        total += (money->mithril * 10000000);
        total += (money->gold * 10000);
        total += (money->silver * 100);
        total += (money->copper * 1);
        (void)enumerate_coins(total, money); // resets money->mode
    }
    else if (!money ||
             money->mode != MONEY_MODE_AMOUNT)
    {
        return NULL;
    }

    loot = arch_to_object(archetype_global._loot_container);
    SET_FLAG(loot, FLAG_IS_NAMED); // suppress article in query_name()
    if (money->mithril > 0)
        InsertCoin(0, money->mithril, loot);
    if (money->gold > 0)
        InsertCoin(1, money->gold, loot);
    if (money->silver > 0)
        InsertCoin(2, money->silver, loot);
    if (money->copper > 0)
        InsertCoin(3, money->copper, loot);

    if (who)
    {
        if (mode == MODE_NO_INVENTORY)
        {
            object_t *this;

            for (this = who; this->env; this = this->env)
            {
                ;
            }

            loot->x = this->x;
            loot->y = this->y;
            (void)insert_ob_in_map(loot, this->map, NULL, INS_NO_MERGE | INS_NO_WALK_ON);
        }
        else
        {
            (void)insert_ob_in_ob(loot, who);
        }
    }

    return loot;
}

/* InsertCoin() inserts nrof * coins of cointype into into. */
static void InsertCoin(uint8 cointype, uint32 nrof, object_t *into)
{
     object_t *coin = clone_object(&coins_arch[cointype]->clone, 0, MODE_NO_INVENTORY);

     coin->nrof = nrof;
     (void)insert_ob_in_ob(coin, into);
}
