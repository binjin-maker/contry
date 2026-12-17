#include "game.h"
#include <ctype.h>

static const Color UI_BG = {30, 22, 26, 232};
static const Color UI_BD = {134, 98, 62, 255};
static const Color UI_TXT = {244, 232, 208, 255};
static const Color UI_DIM = {170, 150, 128, 255};
static const Color UI_GOLD = {255, 214, 90, 255};

enum { IK_LEAVE, IK_AMMO_P, IK_AMMO_R, IK_AMMO_S, IK_TONIC, IK_KNIVES, IK_DYN, IK_VIGOR, IK_EYE, IK_WEAPON, IK_HORSE, IK_HORSE_GET, IK_VEH, IK_VEH_GET, IK_REPAIR,
       IK_TRAVEL, IK_ROOM, IK_DRINK, IK_HEAL, IK_DEPOSIT, IK_WITHDRAW, IK_TURNIN, IK_PAYBOUNTY, IK_BOARD, IK_NEXT, IK_SELLGOLD, IK_REST_MORN, IK_REST_NIGHT, IK_DUEL, IK_BRIBE,
       IK_GUNS, IK_BACK, IK_TOOL, IK_SACK, IK_SELL, IK_SELLALL, IK_COOK, IK_WEAR, IK_ARMOR, IK_MEND, IK_CLOTHES, IK_CART, IK_CART_GET, IK_HITCH, IK_UNHITCH, IK_UNLOAD, IK_CARGO, IK_PARDON, IK_AMMO_X, IK_SELLHORSE, IK_SELLVEH, IK_SIGHT, IK_LAMP, IK_DONATE, IK_FREIGHT, IK_FREIGHTX, IK_CONTRACT, IK_PLOWJOB, IK_PLOWX };
typedef struct { char name[64], desc[260]; int price, kind, arg, spr; bool ok; } Item;
#define MAX_ITEMS 160
#define SHOP_VIS 11
static Item items[MAX_ITEMS];
static int nitems;
static char uiTitle[48], uiSub[80];
static int shop_vis(void);
static int uiRole;
static float dlgChars;

bool ui_blocking(void) { return G.ui != UI_NONE || G.duel != 0 || G.state != ST_PLAY || G.paused || G.devOpen; }

static Item *add(int kind, int arg, int price, const char *name, const char *desc, bool ok) {
    static Item spare;   // a full list drops the extra rows rather than writing over its last one
    Item *it = nitems < MAX_ITEMS ? &items[nitems++] : &spare;
    memset(it, 0, sizeof *it);
    it->kind = kind; it->arg = arg; it->price = price; it->ok = ok; it->spr = -1;
    snprintf(it->name, sizeof it->name, "%s", name);
    snprintf(it->desc, sizeof it->desc, "%s", desc ? desc : "");
    return it;
}

// what ten points of standing cost at the sheriff's: cheap while folks think badly of you, dearer as they think well of you
static int donate_price(void) { return 100 + (G.honor > 0 ? G.honor * 6 : 0); }

static int pr(int base) { int p = (int)roundf(base * price_mul(G.uiTown)); return p < 1 ? 1 : p; }

static void add_gun(int w, bool sell) {
    const WeaponDef *d = &WDEF[w];
    bool own = P.owned[w], eq = P.slot[d->slot] == w;
    const char *extra = (d->flags & WF_PUNCH) ? "  Goes through." : (d->flags & WF_PIERCE) ? "  Goes through a kill." : (d->flags & WF_HEAVY) ? "  Slows you." : "";
    Item *it = add(IK_WEAPON, w, own || !sell ? 0 : pr(d->price), d->name,
                   TextFormat("%s  DMG %d%s  RATE %.1f  MAG %d%s", d->desc, d->dmg, d->pellets > 1 ? TextFormat("x%d", d->pellets) : "", d->rate, d->mag, extra), !eq);
    it->spr = WSPR[d->ws];
    const char *slot = d->slot == 0 ? "hip" : "back";
    if (eq) snprintf(it->name, sizeof it->name, "%s  (in hand)", d->name);
    else if (own) snprintf(it->name, sizeof it->name, "%s  (yours - %s)", d->name, slot);
}

static void add_wear(int id, bool sell) {
    const WearDef *w = &WEAR[id];
    bool own = wear_owned(id), on = P.wear[w->slot] == id;
    Item *it = add(IK_WEAR, id, own || !sell ? 0 : pr(w->price), "", w->desc, !on);
    snprintf(it->name, sizeof it->name, "%s: %s%s", WEAR_SLOT[w->slot], w->name, on ? "  (on)" : own ? "  (yours)" : "");
}

// the Hole's shops carry what Perdition and San Lazaro carry, and some
// which racks a town's gunsmith carries: the West sells the lighter guns, the North the heavy and expensive ones,
// and the Back Country its own odd pieces
static unsigned town_stock(int t) {
    switch (t) {
    case TN_HOLE: return ST_P | ST_L;
    case TN_CALAVERA: return ST_P | ST_G;
    case TN_RUNNERS: return ST_G | ST_C;
    case TN_BONANZA: case TN_ELK: case TN_TIMBER: return ST_N | ST_C | ST_L | ST_F;
    case TN_HELLGATE: return ST_X | ST_N | ST_P;
    case TN_RIMROCK: case TN_COLDWATER: return ST_B | ST_G;
    case TN_VERMILION: return ST_N | ST_B | ST_L;
    case TN_HAVASU: return ST_G | ST_C;
    case TN_KAIBAB: return ST_N | ST_F | ST_L;
    case TN_MIRAGE: return ST_C | ST_L | ST_P;
    }
    return 1u << t;
}

static bool gun_stocked(int w, int t) {
    if (t < 0) return false;
    // 1.16.0: each country's gunsmiths sell that country's guns: Overland's further up into the winter, and the finest only where there's law
    bool ov = (WDEF[w].flags & WF_OVERLAND) != 0;
    if (town_country(t) != (int)ov) return false;
    if (ov) return (!(WDEF[w].flags & WF_LAWFUL) || !towns[t].lawless) && (WDEF[w].tier <= towns[t].tier || towns[t].lawless);
    if (WDEF[w].flags & WF_LAWFUL) return !towns[t].lawless;
    if ((WDEF[w].flags & WF_NORTHONLY) && zone_of(towns[t].x, towns[t].y) != Z_NORTH) return false;
    return (WDEF[w].stock & town_stock(t)) != 0;
}

static void add_armor(int t) {
    if (P.armor && P.armorHp > 0) {
        int c = armor_mend_cost();
        add(IK_MEND, 0, c ? pr(c) : 0, TextFormat("Mend your %s", ARMORS[P.armor].name), c ? TextFormat("%d of %d left. Mended, it is as good as new.", (int)ceilf(P.armorHp), ARMORS[P.armor].hp) : "Not a mark on it.", c > 0)->spr = SP_ICON + 5;
    }
    for (int a = 1; a < ARMOR_COUNT; a++) {
        const ArmorDef *d = &ARMORS[a];
        if (t < 0 || !(town_country(t) ? a >= ARMOR_OV0 : (d->stock & town_stock(t)) != 0)) continue;
        bool same = P.armor == a && P.armorHp >= d->hp;
        Item *it = add(IK_ARMOR, a, pr(d->price), same ? TextFormat("%s  (on)", d->name) : d->name,
                       TextFormat("%s Takes %d damage before it breaks.%s", d->desc, d->hp, P.armor && P.armor != a && P.armorHp > 0 ? " Replaces what you have on." : ""), !same);
        it->spr = SP_ICON + 5;
    }
}

// carts, sold wherever horses or motors are
static void add_carts(void) {
    for (int k = 0; k < TR_KINDS; k++) {
        const TrailerDef *d = &TRDEF[k];
        bool mine = TRL.on && TRL.kind == k;
        int price = pr(d->price) - (TRL.on ? pr(TRDEF[TRL.kind].price) / 2 : 0);
        add(IK_CART, k, mine || price < 0 ? 0 : price, mine ? TextFormat("%s  (yours)", d->name) : d->name,
            TextFormat("Hitches to your horse or your motor and slows it by %d%%. %s", (int)(d->slow * 100), d->desc), !mine);
    }
    if (TRL.on) add(IK_CART_GET, 0, pr(3), TRL.kind ? "Bring my wagon round" : "Bring my cart round", "Fetched here, load and all.", true);
}

static void build(void) {
    bool noLeave = false;
    nitems = 0;
    int t = G.uiTown, tier = t >= 0 ? towns[t].tier : 1;
    uiSub[0] = 0;
    switch (uiRole) {
    case RO_STORE:
        snprintf(uiTitle, sizeof uiTitle, t == TN_LAZARO ? "TIENDA" : t == TN_FORT || t == TN_ERMINE ? "QUARTERMASTER" : "GENERAL STORE");
        if (t == TN_FORT || t == TN_ERMINE) {
            snprintf(uiSub, sizeof uiSub, t == TN_ERMINE ? "Winter issue, sold as seen." : "Army surplus, sold as seen.");
            for (int k = 0; k < GUN_ORDER_N; k++) {
                const WeaponDef *gd = &WDEF[GUN_ORDER[k]];
                bool ov = (gd->flags & WF_OVERLAND) != 0;
                if (t == TN_ERMINE ? ov : !ov && ((gd->stock & ST_F) || (gd->flags & WF_LAWFUL))) add_gun(GUN_ORDER[k], true);
            }
            add_armor(t);
        }
        add(IK_AMMO_P, 0, pr(4), "Pistol rounds x12", TextFormat("You have %d.", P.ammo[AM_PISTOL]), true);
        add(IK_AMMO_R, 0, pr(5), "Rifle rounds x8", TextFormat("You have %d.", P.ammo[AM_RIFLE]), true);
        add(IK_AMMO_S, 0, pr(5), "Shotgun shells x6", TextFormat("You have %d.", P.ammo[AM_SHELL]), true);
        add(IK_TONIC, 0, pr(8), "Health tonic", TextFormat("Press T to drink. Restores 50 health. You have %d.", P.tonics), true);
        add(IK_KNIVES, 0, pr(9), "Throwing knives x3", TextFormat("Silent. Slot 4. You have %d.", P.knives), true);
        if (tier >= 2) add(IK_DYN, 0, pr(18), "Dynamite", TextFormat("Slot 3 or G. Opens vaults. You have %d.", P.dynamite), true);
        if (P.hpUp < 5) add(IK_VIGOR, 0, pr(60 * (P.hpUp + 1)), "Dr. Hale's Vigor Bitters", "Permanently +12 max health.", true);
        if (P.eyeUp < 4) add(IK_EYE, 0, pr(80 * (P.eyeUp + 1)), "Eagle-Eye Elixir", "Permanently +20 Dead Eye.", true);
        if (P.sightUp == 0) add(IK_SIGHT, 0, pr(250), "Field glasses", "You take in more of the country around you, and see trouble coming sooner. Z switches the view.", true);
        else if (P.sightUp == 1 && tier >= 3) add(IK_SIGHT, 0, pr(950), "Brass telescope", "See further still. Z switches between the views you have.", true);
        if (P.lampUp == 0) add(IK_LAMP, 0, pr(120), "Bullseye lantern", "A brighter lamp with a lens: you see further at night and underground.", true);
        else if (P.lampUp == 1 && tier >= 3) add(IK_LAMP, 0, pr(480), "Carbide lamp", "The miners' acetylene lamp. Night and the caves hold no secrets from it.", true);
        if (!inv_count(IT_PICKAXE)) { Item *it = add(IK_TOOL, IT_PICKAXE, pr(40), "Pickaxe", "Hold E at an ore vein to dig it. Any general store buys ore.", true); it->spr = SP_ITEM + IT_PICKAXE - 1; }
        if (!inv_count(IT_AXE)) { Item *it = add(IK_TOOL, IT_AXE, pr(32), "Axe", "Hold E at a tree or cactus out of town to cut it. Wood sells anywhere.", true); it->spr = SP_ITEM + IT_AXE - 1; }
        if (!P.satchel) { Item *it = add(IK_SACK, 0, pr(60), "Satchel", "Three more places in your pack (press I).", true); it->spr = SP_ITEM + IT_SATCHEL - 1; }
        if (!P.backpack) { Item *it = add(IK_SACK, 1, pr(220), "Backpack", "Five more places in your pack (press I).", true); it->spr = SP_ITEM + IT_BACKPACK - 1; }
        // goods going out to other towns' stores, for anybody willing to haul them
        if (freight_active()) add(IK_FREIGHTX, 0, 0, "Give up the freight job", "The crates go back on the shelf and nobody pays you.", true);
        else if (t >= 0 && t != TN_FORT) {
            int fd[3], fn[3], fg[3], fp[3], k = freight_offers(t, fd, fn, fg, fp, 3);
            for (int i = 0; i < k; i++)
                add(IK_FREIGHT, i, 0, TextFormat("Haul %d crate%s to %s ($%d)", fn[i], fn[i] > 1 ? "s" : "", towns[fd[i]].name, fp[i]),
                    TextFormat("%c%s, sealed. Drop one, wreck the ride, or leave them behind, and you're paid nothing.%s", toupper((unsigned char)freight_goods_name(fg[i])[0]), freight_goods_name(fg[i]) + 1, fg[i] == 7 ? " Powder: it goes off if dropped." : ""), true);
        }
        {
            // what you have to sell: hides, meat, ore, wood
            int total = 0, kinds = 0, first = nitems;
            for (int k = 1; k < IT_COUNT; k++) {
                int n = ITEM[k].kind == IKD_TOOL ? 0 : goods_count(k);
                if (!n) continue;
                int each = item_price(k, t);
                Item *it = add(IK_SELL, k, -each * n, TextFormat("Sell %s x%d", ITEM[k].name, n), TextFormat("$%d apiece here. %s", each, ITEM[k].desc), true);
                it->spr = SP_ITEM + k - 1;
                if (ITEM[k].kind != IKD_FOOD) { total += each * n; kinds++; }
            }
            if (kinds > 1 && nitems < MAX_ITEMS) {
                // "everything" goes above the single rows
                memmove(&items[first + 1], &items[first], sizeof(Item) * (size_t)(nitems - first));
                nitems++;
                Item *it = &items[first];
                memset(it, 0, sizeof *it);
                it->kind = IK_SELLALL; it->price = -total; it->ok = true; it->spr = -1;
                snprintf(it->name, sizeof it->name, "Sell all your goods");
                snprintf(it->desc, sizeof it->desc, "Hides, meat, bones, ore and wood. Your tools and anything you can eat stay in the pack.");
            }
        }
        break;
    case RO_GUNS:
        snprintf(uiTitle, sizeof uiTitle, "GUNSMITH");
        // ammunition up top, then what this town stocks, then anything else you already own so you can swap here
        add(IK_AMMO_P, 0, pr(4), "Pistol rounds x12", TextFormat("You have %d.", P.ammo[AM_PISTOL]), true);
        add(IK_AMMO_R, 0, pr(5), "Rifle rounds x8", TextFormat("You have %d.", P.ammo[AM_RIFLE]), true);
        add(IK_AMMO_S, 0, pr(5), "Shotgun shells x6", TextFormat("You have %d.", P.ammo[AM_SHELL]), true);
        add(IK_AMMO_P, 1, pr(17), "Crate of pistol rounds x60", "For the guns that never stop.", true);
        add(IK_AMMO_R, 1, pr(21), "Crate of rifle rounds x40", "A belt's worth, near enough.", true);
        add(IK_AMMO_S, 1, pr(21), "Crate of shells x30", "Feeds a drum twice and a half.", true);
        if (t >= 0 && towns[t].lawless) {
            add(IK_AMMO_X, 0, pr(54), "Explosive rounds x30", TextFormat("For the Brimstone. You have %d.", P.ammo[AM_BOOM]), true);
            add(IK_AMMO_X, 1, pr(240), "Belt of explosive rounds x150", "A full belt. Stand well back.", true);
        }
        if (t == TN_PERDITION || t == TN_CALAVERA || t == TN_HELLGATE) add(IK_DYN, 0, pr(14), "Dynamite", TextFormat("No questions asked. You have %d.", P.dynamite), true);
        for (int k = 0; k < GUN_ORDER_N; k++) { int w = GUN_ORDER[k]; if (gun_stocked(w, t)) add_gun(w, true); }
        for (int k = 0; k < GUN_ORDER_N; k++) { int w = GUN_ORDER[k]; if (P.owned[w] && !gun_stocked(w, t)) add_gun(w, false); }
        break;
    case RO_SALOON:
        snprintf(uiTitle, sizeof uiTitle, t == TN_LAZARO ? "CANTINA" : "SALOON");
        add(IK_ROOM, 0, pr(3), "Rent a room", "Sleep until morning. Full health. Saves your game.", true);
        add(IK_DRINK, 0, pr(1), "Whiskey", "Steadies the hand. Refills Dead Eye.", true);
        add(IK_DUEL, 0, 20 * tier, "Call out the house gunslinger", TextFormat("Out in the street. Click him when the bell rings. Win and take $%d.", 50 * tier), P.horse < 0);
        break;
    case RO_HOTEL:
        snprintf(uiTitle, sizeof uiTitle, "HOTEL");
        add(IK_ROOM, 0, pr(5), "A room with a real bed", "Sleep until morning. Full health. Saves your game.", true);
        break;
    case RO_DOC: {
        snprintf(uiTitle, sizeof uiTitle, "DOCTOR");
        int need = (int)ceilf((P.hpMax - P.hp) / 5);
        add(IK_HEAL, 0, pr(need < 1 ? 1 : need), "Patch me up", need < 1 ? "You're fit as a fiddle." : "Back to full health.", need >= 1);
        add(IK_TONIC, 0, pr(7), "Health tonic", TextFormat("Press T to drink. You have %d.", P.tonics), true);
    } break;
    case RO_BANK:
        snprintf(uiTitle, sizeof uiTitle, "BANK");
        snprintf(uiSub, sizeof uiSub, "On deposit: $%d. Banked money is safe when you die.", G.bank);
        add(IK_DEPOSIT, 0, 0, TextFormat("Deposit $%d", P.money), "Put everything in the vault.", P.money > 0);
        add(IK_DEPOSIT, 100, 0, "Deposit $100", "", P.money >= 100);
        add(IK_WITHDRAW, 0, 0, TextFormat("Withdraw $%d", G.bank), "", G.bank > 0);
        add(IK_WITHDRAW, 100, 0, "Withdraw $100", "", G.bank >= 100);
        break;
    case RO_STABLE: {
        snprintf(uiTitle, sizeof uiTitle, "LIVERY STABLE");
        bool have = P.myHorse >= 0 && horses[P.myHorse].on;
        int trade = have ? BREED[horses[P.myHorse].breed].price * 3 / 10 : 0;
        if (have) snprintf(uiSub, sizeof uiSub, "Your %s trades in for $%d.", BREED[horses[P.myHorse].breed].name, trade);
        for (int b = 1; b < NBREED; b++) {
            if (!BREED[b].price || BREED[b].tier > tier + (t == TN_PERDITION || t == TN_CALAVERA || t == TN_HELLGATE) || BREED[b].tier < tier - 1) continue;
            bool mine = have && horses[P.myHorse].breed == b;
            Item *it = add(IK_HORSE, b, pr(BREED[b].price) - trade, mine ? TextFormat("%s  (yours)", BREED[b].name) : BREED[b].name,
                           TextFormat("%s  Speed %d  Health %d", BREED[b].desc, (int)BREED[b].gallop, (int)BREED[b].hp), !mine);
            if (it->price < 0) it->price = 0;
        }
        add(IK_HORSE_GET, 0, pr(5), "Fetch my horse", "Bring your horse here, rested and healed.", have);
        if (have) {
            Horse *h = &horses[P.myHorse];
            int v = (int)(BREED[h->breed].price * 0.45f * (0.5f + 0.5f * h->hp / fmaxf(1, h->hpMax)));
            add(IK_SELLHORSE, 0, -(v < 15 ? 15 : v), TextFormat("Sell my %s", BREED[h->breed].name), "Cash in hand. You walk out of here.", true);
        }
        // 1.16.0: Overland's liveries keep dog teams
        if (worldCountry) {
            bool haveV = P.myVeh >= 0 && veh[P.myVeh].on;
            add(IK_VEH, VK_SLED, pr(VDEF[VK_SLED].price), VDEF[VK_SLED].name, TextFormat("%s  Top speed %d on snow.", VDEF[VK_SLED].desc, (int)VDEF[VK_SLED].top), !(haveV && veh[P.myVeh].kind == VK_SLED));
        }
        if (t >= 0 && towns[t].lawless && !worldCountry) {
            bool haveV = P.myVeh >= 0 && veh[P.myVeh].on;
            add(IK_VEH, VK_DUNE, pr(VDEF[VK_DUNE].price), VDEF[VK_DUNE].name, TextFormat("%s  Top speed %d, on any ground.", VDEF[VK_DUNE].desc, (int)VDEF[VK_DUNE].top), !(haveV && veh[P.myVeh].kind == VK_DUNE));
        }
        if (t == TN_MIRAGE) {
            bool haveV = P.myVeh >= 0 && veh[P.myVeh].on;
            add(IK_VEH, VK_SAND, pr(VDEF[VK_SAND].price), VDEF[VK_SAND].name, TextFormat("%s  Top speed %d, on any ground.", VDEF[VK_SAND].desc, (int)VDEF[VK_SAND].top), !(haveV && veh[P.myVeh].kind == VK_SAND));
        }
        // the North's liveries have carriages to sell
        if (t >= 0 && zone_of(towns[t].x, towns[t].y) == Z_NORTH && !towns[t].lawless) {
            bool haveV = P.myVeh >= 0 && veh[P.myVeh].on;
            add(IK_VEH, VK_CARRIAGE, pr(VDEF[VK_CARRIAGE].price), VDEF[VK_CARRIAGE].name, TextFormat("%s  Top speed %d", VDEF[VK_CARRIAGE].desc, (int)VDEF[VK_CARRIAGE].top), !(haveV && veh[P.myVeh].kind == VK_CARRIAGE));
        }
        add_carts();
    } break;
    case RO_GARAGE: {
        snprintf(uiTitle, sizeof uiTitle, "MOTOR WORKS");
        bool have = P.myVeh >= 0 && veh[P.myVeh].on;
        // the West's works sell what the West can afford; the North's sell the fast and the fancy; Overland's, machines for the snow
        bool north = t >= 0 && zone_of(towns[t].x, towns[t].y) == Z_NORTH;
        static const unsigned char WESTV[] = {VK_BUGGY, VK_MOTOR, VK_SAND, VK_RUNABOUT}, NORTHV[] = {VK_MOTOR, VK_SAND, VK_RUNABOUT, VK_TOURING, VK_LANDAU, VK_SPEEDSTER, VK_ARMORED}, OVV[] = {VK_SNOWMO, VK_SNOWBUG, VK_PLOW, VK_PLOWTRUCK};
        const unsigned char *list = worldCountry ? OVV : north ? NORTHV : WESTV;
        int nlist = worldCountry ? 4 : north ? 7 : 4;
        for (int j = 0; j < nlist; j++) {
            int k = list[j];
            if (k == VK_RUNABOUT && tier < 3) continue;
            add(IK_VEH, k, pr(VDEF[k].price), VDEF[k].name, TextFormat(k == VK_SAND ? "%s  Top speed %d, on any ground." : veh_snowkind(k) ? "%s  Top speed %d on snow." : "%s  Top speed %d", VDEF[k].desc, (int)VDEF[k].top), !(have && veh[P.myVeh].kind == k));
        }
        if (G.warWagon) add(IK_VEH, VK_WAR, 0, "War Wagon (yours)", VDEF[VK_WAR].desc, !(have && veh[P.myVeh].kind == VK_WAR));
        if (have) {
            int cost = (int)ceilf((veh[P.myVeh].hpMax - veh[P.myVeh].hp) / 4);
            add(IK_REPAIR, 0, pr(cost < 1 ? 1 : cost), "Repair my motor", cost < 1 ? "She's running fine." : "Good as new.", cost >= 1);
            add(IK_VEH_GET, 0, pr(10), "Tow my motor here", "", true);
            Vehicle *v = &veh[P.myVeh];
            if (v->kind != VK_WAR) {
                int val = (int)(VDEF[v->kind].price * 0.45f * (0.4f + 0.6f * v->hp / fmaxf(1, v->hpMax)));
                add(IK_SELLVEH, 0, -val, TextFormat("Sell my %s", VDEF[v->kind].name), "Cash for the keys. No questions asked.", true);
            }
        }
        // 1.16.5: Overland's works pay to have drifted roads pushed open
        if (worldCountry && t >= 0 && !towns[t].lawless) {
            if (plow_active()) add(IK_PLOWX, 0, 0, "Give up the road job", "The drifts stay where they are, and nobody pays you.", true);
            else {
                bool plow = have && veh_plow(veh[P.myVeh].kind);
                int tw[3], pp[3], yd[3], k = plow_offers(t, tw, pp, yd, 3);
                for (int i = 0; i < k; i++)
                    add(IK_PLOWJOB, i, 0, TextFormat("Plow the road toward %s ($%d)", towns[tw[i]].name, pp[i]),
                        plow ? TextFormat("It drifted shut in the night, %d yards out of town. Push the drifts off the road with your plow and you're paid when it's open.", yd[i])
                             : "It drifted shut in the night. You'll need a plow of your own: we sell them, right here.", plow);
            }
        }
        add_carts();
    } break;
    case RO_STAGE:
        // no more tickets: the stage carries the mail and the strongboxes, and folks ride or catch a train
        snprintf(uiTitle, sizeof uiTitle, "STAGE LINE");
        snprintf(uiSub, sizeof uiSub, "\"Mail and strongboxes only, friend. Ride, or catch the train.\"");
        break;
    case RO_FENCE:
        snprintf(uiTitle, sizeof uiTitle, "TRADING POST");
        snprintf(uiSub, sizeof uiSub, "\"Whatever you've got, I never saw it.\"");
        add(IK_SELLGOLD, 0, -(int)(120 * (1 + 0.05f * outlaw_rank_i())), TextFormat("Sell a gold bar (%d)", P.gold), "Stolen bullion, melted down by morning.", P.gold > 0);
        add(IK_DYN, 0, pr(14), "Dynamite", TextFormat("You have %d.", P.dynamite), true);
        add(IK_KNIVES, 0, pr(8), "Throwing knives x3", TextFormat("You have %d.", P.knives), true);
        add(IK_TONIC, 0, pr(8), "Health tonic", TextFormat("You have %d.", P.tonics), true);
        if (G.bounty >= 1) add(IK_BRIBE, 0, (int)ceilf(G.bounty * 1.3f), "Make my posters disappear", t == TN_HOLE ? "A rider takes the money to a friend at the telegraph office tonight." : "A man at the telegraph office owes Whisper a favor.", true);
        if (pardon_needed()) add(IK_PARDON, 0, pardon_price(), "Buy a governor's pardon", "Your name squared with the law: the price on your head, your bad name and your notoriety, all gone. The gangs forget you too. You're Neutral again.", G.heat <= 0);
        break;
    case RO_SHERIFF:
        snprintf(uiTitle, sizeof uiTitle, t == TN_FORT ? "U.S. MARSHAL" : "SHERIFF'S OFFICE");
        snprintf(uiSub, sizeof uiSub, "%s  -  $%d collected  -  %d brought in alive", law_rank(), G.lawEarned, G.captures);
        if (bounty_can_turn_in()) add(IK_TURNIN, 0, 0, "Turn in bounty", "Collect what you're owed.", true);
        if (G.bounty >= 1) add(IK_PAYBOUNTY, 0, (int)ceilf(G.bounty), "Pay off the price on my head", "Wipe the slate clean.", true);
        add(IK_BOARD, 0, 0, "Bounty board", "See who's wanted.", G.bounty < 1);
        {
            // Vermilion's marshal and Mirage's sheriff each have a gang they want broken, a name at a time
            int c = contract_chain(t);
            const char *cn, *cd; int cr;
            if (c >= 0 && contract_step(c, &cn, &cd, &cr) >= 0) {
                if (contract_live(c)) add(IK_CONTRACT, c, 0, TextFormat("Contract: %s (taken)", cn), cd, false);
                else add(IK_CONTRACT, c, 0, TextFormat("Contract: %s ($%d)", cn, cr), G.bounty < 1 ? cd : "\"Not for a man with a price on his head.\"", G.bounty < 1);
            }
        }
        {
            // money for the town buys a better name with the law, but only from a man the law isn't after
            bool clean = G.heat <= 0 && G.bounty < 1 && !notorious();
            const char *st = G.honor >= 35 ? "respected" : G.honor <= -30 ? "unfriendly" : "neutral";
            if (G.honor < 100) add(IK_DONATE, 0, donate_price(), "Donate to the town fund", clean ? TextFormat("Roads, the schoolhouse, the widows and orphans. The law thinks better of you for it (+10 standing). You're %s now: %d.", st, G.honor) : "\"Not from a man with a price on his head. Square that first.\"", clean);
        }
        add(IK_NEXT, 0, 0, "What's my next move?", "", true);
        break;
    case RO_TAILOR:
        snprintf(uiTitle, sizeof uiTitle, t == TN_LAZARO ? "SASTRE" : "TAILOR");
        snprintf(uiSub, sizeof uiSub, "What is yours you can change into for nothing.");
        for (int s = 0; s < WR_COUNT; s++)
            for (int i = 0; i < WEAR_COUNT; i++) if (WEAR[i].slot == s && (wear_owned(i) || (t >= 0 && (town_country(t) ? i >= WEAR_OV0 : (WEAR[i].stock & town_stock(t)) != 0)))) add_wear(i, true);
        break;
    case RO_ARMOR:
        snprintf(uiTitle, sizeof uiTitle, t == TN_LAZARO ? "ARMERIA" : "ARMORER");
        if (P.armor && P.armorHp > 0) snprintf(uiSub, sizeof uiSub, "You have on: %s, %d of %d.", ARMORS[P.armor].name, (int)ceilf(P.armorHp), ARMORS[P.armor].hp);
        else snprintf(uiSub, sizeof uiSub, "It gets hit before you do, until it breaks.");
        add_armor(t);
        break;
    case -6: {
        // the caravan master's wagon: a bit of everything, and he pays well for what he can carry off to sell
        snprintf(uiTitle, sizeof uiTitle, "CARAVAN");
        snprintf(uiSub, sizeof uiSub, "\"Goods from both sides of the canyon. Fair prices, no questions.\"");
        add(IK_AMMO_P, 0, pr(3), "Pistol rounds x12", TextFormat("You have %d.", P.ammo[AM_PISTOL]), true);
        add(IK_AMMO_R, 0, pr(4), "Rifle rounds x8", TextFormat("You have %d.", P.ammo[AM_RIFLE]), true);
        add(IK_AMMO_S, 0, pr(4), "Shotgun shells x6", TextFormat("You have %d.", P.ammo[AM_SHELL]), true);
        add(IK_TONIC, 0, pr(7), "Health tonic", TextFormat("Press T to drink. Restores 50 health. You have %d.", P.tonics), true);
        add(IK_DYN, 0, pr(15), "Dynamite", TextFormat("Slot 3 or G. You have %d.", P.dynamite), true);
        add(IK_KNIVES, 0, pr(8), "Throwing knives x3", TextFormat("Silent. Slot 4. You have %d.", P.knives), true);
        int tt = nearest_town(P.pos, false);
        for (int k = 1; k < IT_COUNT; k++) {
            int n = ITEM[k].kind == IKD_TOOL ? 0 : goods_count(k);
            if (!n) continue;
            int each = (int)ceilf(item_price(k, tt) * 1.25f);
            Item *it = add(IK_SELL, k, -each * n, TextFormat("Sell %s x%d", ITEM[k].name, n), TextFormat("$%d apiece. A quarter over the town price.", each), true);
            it->spr = SP_ITEM + k - 1;
        }
    } break;
    case -5: {
        const TrailerDef *d = &TRDEF[TRL.kind];
        snprintf(uiTitle, sizeof uiTitle, TRL.kind ? "FREIGHT WAGON" : "BUCKBOARD CART");
        int what = 0;
        bool can = trailer_can_hitch(&what);
        if (TRL.hitch) snprintf(uiSub, sizeof uiSub, "Hitched to your %s. It costs you %d%% of your speed.", TRL.hitch == 1 ? "horse" : "motor", (int)roundf((1 - trailer_drag(TRL.hitch)) * 100));
        else snprintf(uiSub, sizeof uiSub, "Standing loose.");
        if (TRL.hitch) add(IK_UNHITCH, 0, 0, "Unhitch", "Leave it standing here.", true);
        else add(IK_HITCH, what, 0, can ? (what == 1 ? "Hitch to your horse" : "Hitch to your motor") : "Hitch it up", can ? "It follows wherever that goes, rider or no rider." : "Bring your horse or your motor up close first.", can);
        add(IK_CARGO, 0, 0, TextFormat("Goods  (%d of %d)", cart_used(), cart_cap()), "Move things between your pack and the bed. A store buys straight off the cart when it stands outside.", true);
        for (int i = 0; i < d->men; i++) {
            if (TRL.cap[i] < 0) continue;
            Actor *a = &act[TRL.cap[i]];
            add(IK_UNLOAD, i, 0, TextFormat("Take %.24s down", a->name[0] ? a->name : ADEF[a->type].name), "Over your shoulder he goes.", P.carry < 0);
        }
    } break;
    case -4:
        snprintf(uiTitle, sizeof uiTitle, "YOUR CLOTHES");
        snprintf(uiSub, sizeof uiSub, "Everything you own is in the saddlebag.");
        for (int s = 0; s < WR_COUNT; s++)
            for (int i = 0; i < WEAR_COUNT; i++) if (WEAR[i].slot == s && wear_owned(i)) add_wear(i, false);
        add(IK_BACK, 0, 0, "Back", "", true);
        noLeave = true;
        break;
    case -3:
        snprintf(uiTitle, sizeof uiTitle, "YOUR GUNS");
        snprintf(uiSub, sizeof uiSub, "One on the hip, one on your back.");
        for (int k = 0; k < GUN_ORDER_N; k++) if (P.owned[GUN_ORDER[k]]) add_gun(GUN_ORDER[k], false);
        add(IK_BACK, 0, 0, "Back", "", true);
        noLeave = true;
        break;
    case -2:
        snprintf(uiTitle, sizeof uiTitle, "CAMPFIRE");
        add(IK_REST_MORN, 0, 0, "Sleep until morning", "Full health. Saves your game.", true);
        add(IK_REST_NIGHT, 0, 0, "Wait until nightfall", "Fewer eyes after dark.", true);
        add(IK_GUNS, 0, 0, "Your guns", "Unroll the bedroll and pick what you carry.", true);
        add(IK_CLOTHES, 0, 0, "Your clothes", "Change hat, clothes, bandana and the rest.", true);
        if (inv_count(IT_MEAT)) add(IK_COOK, 0, 0, TextFormat("Cook your meat (%d)", inv_count(IT_MEAT)), "Cooked meat mends 30 health apiece. Eat it from your pack (I).", true);
        break;
    }
    if (!noLeave) add(IK_LEAVE, 0, 0, "Leave", "", true);
    if (G.uiSel >= nitems) G.uiSel = nitems - 1;
    int vis = shop_vis();
    if (G.uiScroll > nitems - vis) G.uiScroll = nitems > vis ? nitems - vis : 0;
    if (G.uiSel < G.uiScroll) G.uiScroll = G.uiSel;
    if (G.uiSel >= G.uiScroll + vis) G.uiScroll = G.uiSel - vis + 1;
}

void ui_close(void) {
    G.ui = UI_NONE;
    G.mapOpen = false;
}

static void sleep_until(float hour) {
    float cur = fmodf(G.day, 1) * 24;
    float add = hour - cur;
    if (add <= 0.5f) add += 24;
    G.day += add / 24;
    G.clock = hour;
    P.hp = P.hpMax; P.eye = P.eyeMax; P.stam = 100;
    if (P.myHorse >= 0 && horses[P.myHorse].on) { horses[P.myHorse].hp = horses[P.myHorse].hpMax; horses[P.myHorse].stam = 100; }
    G.fade = 1; G.fadeDir = -1;
    board_refresh(-1, false);
    ui_close();
    save_write();
    ui_msg(hour < 12 ? "Morning. You feel rested." : "Night falls.");
}

static void travel(int to) {
    Building *dst = NULL;
    for (int i = 0; i < nbld; i++) if (bld[i].town == to && bld[i].role == RO_STAGE) dst = &bld[i];
    Vector2 p = dst ? (Vector2){dst->doorX * TILE + 8.f, (dst->y + dst->h) * TILE + 12.f} : (Vector2){towns[to].x * TILE, (towns[to].y + 1) * TILE};
    float d = hypotf((float)(towns[to].x - towns[G.uiTown].x), (float)(towns[to].y - towns[G.uiTown].y));
    P.pos = find_free(p, 60);
    if (P.myHorse >= 0 && horses[P.myHorse].on) horses[P.myHorse].pos = find_free((Vector2){P.pos.x + 24, P.pos.y + 10}, 60);
    trailer_update(0);   // a hitched cart comes along behind the horse
    G.day += d / 60 / 24;
    G.fade = 1; G.fadeDir = -1;
    actors_clear_far();
    spawnNow = true;
    update_camera(0, true);
    ui_close();
    G.curTown = -1;
}

static void buy(int idx) {
    Item *it = &items[idx];
    if (it->kind == IK_LEAVE) { ui_close(); return; }
    if (!it->ok) { sfx(SFX_error, 0.5f, 1); return; }
    if (it->price > 0 && P.money < it->price) { sfx(SFX_error, 0.5f, 1); ui_msg("You can't afford that."); return; }
    int t = G.uiTown;
    bool charge = true;
    switch (it->kind) {
    case IK_AMMO_P: P.ammo[AM_PISTOL] += it->arg ? 60 : 12; break;
    case IK_AMMO_R: P.ammo[AM_RIFLE] += it->arg ? 40 : 8; break;
    case IK_AMMO_S: P.ammo[AM_SHELL] += it->arg ? 30 : 6; break;
    case IK_AMMO_X: P.ammo[AM_BOOM] += it->arg ? 150 : 30; break;
    case IK_TONIC: P.tonics++; break;
    case IK_KNIVES: P.knives += 3; break;
    case IK_DYN: P.dynamite++; break;
    case IK_VIGOR: P.hpUp++; P.hpMax += 12; P.hp += 12; break;
    case IK_EYE: P.eyeUp++; P.eyeMax += 20; P.eye = P.eyeMax; break;
    case IK_FREIGHT: {
        int fd[3], fn[3], fg[3], fp[3], k = freight_offers(t, fd, fn, fg, fp, 3), i = it->arg;
        Vector2 at = G.uiBld >= 0 ? (Vector2){bld[G.uiBld].doorX * TILE + 8.f, (bld[G.uiBld].y + bld[G.uiBld].h + 2) * TILE + 8.f} : P.pos;
        if (i < k) freight_accept(t, fd[i], fn[i], fg[i], fp[i], at);
        ui_close();
        return;
    }
    case IK_FREIGHTX: freight_abandon(); ui_close(); return;
    case IK_PLOWJOB: plow_accept(t, it->arg); ui_close(); return;
    case IK_PLOWX: plow_abandon(); ui_close(); return;
    case IK_CONTRACT: contract_take(it->arg); ui_close(); return;
    case IK_SIGHT: P.sightUp++; P.viewLvl = P.sightUp; ui_hint(31, "Z switches between the views your glasses give you."); break;
    case IK_LAMP: P.lampUp++; break;
    case IK_DONATE: {
        bool wasResp = G.honor >= 35, wasCold = G.honor <= -30;
        honor_add(10);
        if (!wasResp && G.honor >= 35) ui_banner("RESPECTED", "The law thinks well of you.");
        else if (wasCold && G.honor > -30) ui_msg("\"Folks will come round to you now.\"");
        else ui_msg("\"Obliged. The town won't forget it.\"");
    } break;
    case IK_WEAPON:
        if (P.owned[it->arg]) { charge = false; sfx(SFX_cock, 0.5f, 1.1f); }
        give_gun(it->arg, true);
        P.wcur = WDEF[it->arg].slot; P.reloadT = 0;
        break;
    case IK_TOOL: if (inv_add(it->arg, 1)) { sfx(SFX_error, 0.5f, 1); ui_msg("No room in your pack."); return; } break;
    case IK_SACK: if (it->arg) P.backpack = true; else P.satchel = true; break;
    case IK_SELL: goods_take(it->arg, goods_count(it->arg)); break;
    case IK_SELLALL: for (int k = 1; k < IT_COUNT; k++) if (ITEM[k].kind != IKD_TOOL && ITEM[k].kind != IKD_FOOD) goods_take(k, goods_count(k)); break;
    case IK_COOK: { int n = inv_count(IT_MEAT); inv_take(IT_MEAT, n); inv_add(IT_COOKED, n); sfx(SFX_heal, 0.4f, 0.8f); ui_msg(TextFormat("%d cooked. Eat it from your pack (I).", n)); } break;
    case IK_CART: {
        Vector2 p = uiRole == RO_STABLE && t >= 0 && towns[t].stableX ? (Vector2){towns[t].stableX * TILE + 30.f, towns[t].stableY * TILE + 14.f}
                  : G.uiBld >= 0 ? (Vector2){bld[G.uiBld].doorX * TILE - 20.f, (bld[G.uiBld].y + bld[G.uiBld].h + 2) * TILE + 8.f} : P.pos;
        bool had = TRL.on;
        trailer_buy(it->arg, p);
        if (!had) ui_msg(TextFormat("Your %s is waiting outside. Walk up to it and press E.", it->arg ? "wagon" : "cart"));
        ui_hint(16, "A cart hitches to your horse or your motor: stand at it, press E, Hitch. It hauls tied men and goods, and slows whatever pulls it.");
    } break;
    case IK_CART_GET: {
        Vector2 p = uiRole == RO_STABLE && t >= 0 && towns[t].stableX ? (Vector2){towns[t].stableX * TILE + 30.f, towns[t].stableY * TILE + 14.f}
                  : G.uiBld >= 0 ? (Vector2){bld[G.uiBld].doorX * TILE - 20.f, (bld[G.uiBld].y + bld[G.uiBld].h + 2) * TILE + 8.f} : P.pos;
        TRL.hitch = 0;
        trailer_place(p);
    } break;
    case IK_HITCH: trailer_hitch(it->arg); break;
    case IK_UNHITCH: TRL.hitch = 0; sfx(SFX_swap, 0.4f, 0.8f); break;
    case IK_SELLHORSE:
        if (P.myHorse >= 0) {
            if (P.horse == P.myHorse) player_dismount();
            if (TRL.hitch == 1) TRL.hitch = 0;
            horses[P.myHorse].on = false;
            P.myHorse = -1;
            ui_msg("Sold. It's a long walk home.");
        }
        break;
    case IK_SELLVEH:
        if (P.myVeh >= 0) {
            if (P.veh == P.myVeh) player_exit_veh();
            if (TRL.hitch == 2) TRL.hitch = 0;
            veh[P.myVeh].on = false;
            P.myVeh = -1;
            ui_msg("Sold. They hand you the money and keep the crank.");
        }
        break;
    case IK_UNLOAD: { int ai = trailer_unload(it->arg); if (ai >= 0) { P.carry = ai; sfx(SFX_pickup, 0.5f, 0.8f); } ui_close(); return; }
    case IK_CARGO: ui_close(); inv_open_cart(); return;
    case IK_WEAR: wear_put_on(it->arg); if (!it->price) { charge = false; sfx(SFX_menu_sel, 0.5f, 1.2f); } break;
    case IK_ARMOR: armor_put_on(it->arg); break;
    case IK_MEND: P.armorHp = ARMORS[P.armor].hp; break;
    case IK_CLOTHES: uiRole = -4; G.uiSel = 0; G.uiScroll = 0; build(); return;
    case IK_GUNS: uiRole = -3; G.uiSel = 0; G.uiScroll = 0; build(); return;
    case IK_BACK: uiRole = -2; G.uiSel = 0; G.uiScroll = 0; build(); return;
    case IK_HORSE: {
        if (P.horse >= 0) player_dismount();
        if (P.myHorse >= 0 && horses[P.myHorse].on) horses[P.myHorse].on = false;
        Vector2 p = t >= 0 && towns[t].stableX ? (Vector2){towns[t].stableX * TILE + 8.f, towns[t].stableY * TILE + 14.f} : P.pos;
        P.myHorse = horse_spawn(it->arg, find_free(p, 60), HO_PLAYER);
        ui_msg(TextFormat("The %s is waiting outside by the corral.", BREED[it->arg].name));
    } break;
    case IK_HORSE_GET:
        if (P.myHorse >= 0) {
            Horse *h = &horses[P.myHorse];
            Vector2 p = t >= 0 && towns[t].stableX ? (Vector2){towns[t].stableX * TILE + 8.f, towns[t].stableY * TILE + 14.f} : P.pos;
            h->pos = find_free(p, 60); h->hp = h->hpMax; h->stam = 100;
        }
        break;
    case IK_VEH: {
        if (P.myVeh >= 0 && veh[P.myVeh].on) veh[P.myVeh].on = false;
        Building *b = &bld[G.uiBld];
        P.myVeh = veh_spawn(it->arg, find_free((Vector2){b->doorX * TILE + 16.f, (b->y + b->h + 2) * TILE + 8.f}, 80), 1);
        ui_msg(TextFormat("Your %s is parked out front.", VDEF[it->arg].name));
    } break;
    case IK_VEH_GET:
        if (P.myVeh >= 0) { Building *b = &bld[G.uiBld]; veh[P.myVeh].pos = find_free((Vector2){b->doorX * TILE + 16.f, (b->y + b->h + 2) * TILE + 8.f}, 80); veh[P.myVeh].spd = 0; }
        break;
    case IK_REPAIR: if (P.myVeh >= 0) veh[P.myVeh].hp = veh[P.myVeh].hpMax; break;
    case IK_TRAVEL: P.money -= it->price; sfx(SFX_buy, 0.6f, 1); travel(it->arg); return;
    case IK_ROOM: P.money -= it->price; sleep_until(7); return;
    case IK_DRINK: P.eye = P.eyeMax; P.hp = fminf(P.hpMax, P.hp + 6); break;
    case IK_HEAL: P.hp = P.hpMax; sfx(SFX_heal, 0.6f, 1); break;
    case IK_DEPOSIT: { int a = it->arg ? it->arg : P.money; P.money -= a; G.bank += a; } break;
    case IK_WITHDRAW: { int a = it->arg ? it->arg : G.bank; P.money += a; G.bank -= a; } break;
    case IK_TURNIN: ui_close(); bounty_turn_in(t); return;
    case IK_PAYBOUNTY: law_pay(); charge = false; ui_msg("Your name is clear. Keep it that way."); break;
    case IK_BRIBE: G.bounty = 0; ui_msg("\"What posters?\""); break;
    case IK_PARDON: G.pardonLoot = G.loot; G.bounty = 0; if (G.honor < 0) G.honor = 0; law_clear(); ui_banner("PARDONED", "The law doesn't care about you now. Neutral."); ui_msg("\"The governor owed a man who owed me. You're nobody again.\""); break;
    case IK_BOARD: G.ui = UI_BOARD; G.uiSel = 0; return;
    case IK_NEXT: ui_close(); say1(t == TN_GULCH ? "Sheriff Holt" : "Sheriff", CH_SHERIFF, objective_text_all()[0] ? objective_text_all() : "Nothing on my desk. Check the board, or go make the roads safer."); return;
    case IK_SELLGOLD: P.gold--; break;
    case IK_REST_MORN: sleep_until(7); return;
    case IK_REST_NIGHT: sleep_until(20.5f); return;
    case IK_DUEL: {
        P.money -= it->price;
        ui_close();
        // out into the street in front of the saloon, a good few paces apart with nothing between you
        Vector2 p = find_free((Vector2){P.pos.x + (P.face > 0 ? 70 : -70), P.pos.y}, 60);
        Vector2 me, him;
        if (duel_street(G.uiBld, &me, &him)) {
            if (P.horse >= 0) player_dismount();
            P.pos = me; P.vel = (Vector2){0, 0}; P.face = 1; p = him;
            G.fade = 1; G.fadeDir = -1;
            update_camera(0, true);
        }
        int ai = actor_spawn(AT_BHUNTER, p);
        if (ai >= 0) {
            Actor *a = &act[ai];
            a->faction = FA_CIV; a->flags |= AF_NOLOOT; a->cash = 0; a->tier = (unsigned char)(t >= 0 ? towns[t].tier : 1);
            snprintf(a->name, sizeof a->name, "House gunslinger");
            duel_start(ai);
            G.duelFoeT = 1.00f - 0.09f * a->tier;
            a->cash = 50 * a->tier + it->price;
            a->flags &= ~AF_NOLOOT;
        }
        return;
    }
    }
    if (charge) { P.money -= it->price; if (it->price) sfx(SFX_buy, 0.5f, 1); }
    build();
}

bool ui_caravan_open(void) { return G.ui == UI_SHOP && uiRole == -6; }
bool ui_resting(void) { return G.ui == UI_SHOP && (uiRole == -2 || uiRole == -3 || uiRole == -4); }

void ui_open(int role, int bldi) {
    if (role == -2) {
        bool danger = G.heat > 0 || G.combatT > 0;
        for (int i = 0; i < MAX_ACT && !danger; i++) danger = act[i].on && act[i].alive && actor_hostile(&act[i]) && act[i].state != AS_TIED && act[i].state != AS_DOWN && vdist(act[i].pos, P.pos) < 300;
        if (danger) { ui_msg("No resting with trouble this close."); return; }
    }
    if (role != -1 && role != -2) { G.uiTown = bldi >= 0 ? bld[bldi].town : town_at(P.pos); if (G.uiTown >= NTOWN) G.uiTown = -1; }
    G.uiBld = bldi;
    G.uiSel = 0; G.uiScroll = 0; G.uiT = 0;
    bool lawful = G.uiTown >= 0 && !towns[G.uiTown].lawless;
    // with the stars on you they won't serve you, unless your whole face is hidden and they can't tell it's you
    if (role > 0 && G.heat > 0 && lawful && (role == RO_SHERIFF || !hooded())) {
        static const char *WHO[] = {"", "Shopkeeper", "Gunsmith", "Bartender", "Doctor", "Teller", "Stablemaster", "Sheriff", "Stage agent", "Mechanic", "Fence", "Hotel clerk", "Ticket clerk", "Tailor", "Armorer"};
        int ch = role == RO_SHERIFF ? CH_SHERIFF : CH_SHOPKEEP;
        if (bldi >= 0 && bld[bldi].keeper >= 0 && spawns[bld[bldi].keeper].actor >= 0) ch = ADEF[act[spawns[bld[bldi].keeper].actor].type].ch;
        say1(role <= RO_ARMOR ? WHO[role] : "Shopkeeper", ch, role == RO_SHERIFF ? "You've got nerve walking in here." : "I don't serve wanted men. Get out!");
        return;
    }
    if (role == -1) { G.ui = UI_BOARD; return; }
    if (role == RO_SHERIFF) {
        story_talk_sheriff(G.uiTown);
        if (G.ui == UI_DIALOG) return;
    }
    uiRole = role;
    G.ui = UI_SHOP;
    build();
    sfx(SFX_menu_sel, 0.4f, 1);
}

void dialog(const char *who, int ch, const char **lines, int n, void (*done)(void)) {
    G.ui = UI_DIALOG;
    G.dlgWho = who; G.dlgSpr = ch;
    G.dlgN = n > 12 ? 12 : n;
    for (int i = 0; i < G.dlgN; i++) G.dlg[i] = lines[i];
    G.dlgI = 0;
    G.dlgDone = done;
    dlgChars = 0;
}

void say1(const char *who, int ch, const char *line) {
    static char buf[200];
    static const char *one[1];
    snprintf(buf, sizeof buf, "%s", line);
    one[0] = buf;
    dialog(who, ch, one, 1, NULL);
}

// the tallest description on the list, so the panel always has room for whichever row is under the cursor
static int shop_desc_h(int pw) {
    int h = 12;
    for (int i = 0; i < nitems; i++) { int d = text_wrap(items[i].desc, 0, 0, pw - 16, 10, WHITE, false); if (d > h) h = d; }
    return h > 72 ? 72 : h;
}

// the shop always sits in the UI layer: as many rows as fit above the description on that screen, up to SHOP_VIS
static void shop_layout(float *px, float *py, float *ly, int *vis, int *pw) {
    *pw = 290;
    *px = UW / 2.f - *pw / 2.f;
    *py = 10;
    *ly = *py + 24 + (uiSub[0] ? text_wrap(uiSub, 0, 0, *pw - 16, 10, WHITE, false) : 0);
    int fit = (int)((UH - 4 - *ly - 26 - shop_desc_h(*pw)) / 13);
    if (fit > SHOP_VIS) fit = SHOP_VIS;
    if (fit < 4) fit = 4;
    *vis = nitems < fit ? nitems : fit;
}
static int shop_vis(void) { float a, b, c; int v, w; shop_layout(&a, &b, &c, &v, &w); return v < 1 ? 1 : v; }

static bool hover(float x, float y, float w, float h) { return mouseV.x >= x && mouseV.x < x + w && mouseV.y >= y && mouseV.y < y + h; }

static void ui_update_in(void);
void ui_update(void) {
    int vw = VW, vh = VH, vs = VSCALE;
    VW = UW; VH = UH; VSCALE = USCALE;
    ui_update_in();
    VW = vw; VH = vh; VSCALE = vs;
}
static void ui_update_in(void) {
    if (G.ui == UI_NONE) {
        if ((kpress(KEY_TAB) || kpress(KEY_M)) && G.state == ST_PLAY && !G.duel) { G.ui = UI_MAP; bigmap_open(); sfx(SFX_menu_sel, 0.3f, 1); }
        else if (kpress(KEY_I) && G.state == ST_PLAY && !G.duel && !P.dead) inv_open();
        return;
    }
    G.uiT += frameDt;
    bool ok = kpress(KEY_ENTER) || kpress(KEY_E) || kpress(KEY_SPACE);
    bool click = mpress(MOUSE_BUTTON_LEFT);
    if (G.ui == UI_TALK) { talk_update(); return; }
    if (G.ui == UI_INV) { inv_update(); return; }
    if (G.ui == UI_DIALOG) {
        dlgChars += frameDt * 60;
        if ((ok || click) && G.uiT > 0.15f) {
            int len = (int)strlen(G.dlg[G.dlgI]);
            if (dlgChars < len) dlgChars = (float)len;
            else {
                G.dlgI++; dlgChars = 0;
                sfx(SFX_blip, 0.3f, 1);
                if (G.dlgI >= G.dlgN) {
                    void (*f)(void) = G.dlgDone;
                    G.dlgDone = NULL;
                    G.ui = UI_NONE; G.dlgN = 0;
                    if (f) f();
                }
            }
        }
        return;
    }
    if (G.ui == UI_MAP) { if ((kpress(KEY_TAB) || kpress(KEY_M)) && !mapline_busy()) ui_close(); else bigmap_input(); return; }
    if (G.ui == UI_BOARD) {
        int t = G.uiTown;
        for (int k = 0; k < BOARD_N; k++) {
            float x = VW / 2.f - (BOARD_N * 70 - 6) / 2.f + k * 70, y = 34;
            if (hover(x, y, 64, 88)) { G.uiSel = k; if (click) bounty_accept(bslot(t, k)); }
        }
        if (kpress(KEY_A) || kpress(KEY_LEFT)) G.uiSel = (G.uiSel + BOARD_N - 1) % BOARD_N;
        if (kpress(KEY_D) || kpress(KEY_RIGHT)) G.uiSel = (G.uiSel + 1) % BOARD_N;
        if (ok && G.uiT > 0.2f) bounty_accept(bslot(t, G.uiSel));
        return;
    }
    int rows = nitems, pw, vis;
    float px, py, ly;
    shop_layout(&px, &py, &ly, &vis, &pw);
    bool moved = false;
    if (kpress(KEY_W) || kpress(KEY_UP)) { G.uiSel = (G.uiSel + rows - 1) % rows; sfx(SFX_menu_move, 0.3f, 1); moved = true; }
    if (kpress(KEY_S) || kpress(KEY_DOWN)) { G.uiSel = (G.uiSel + 1) % rows; sfx(SFX_menu_move, 0.3f, 1); moved = true; }
    float wh = GetMouseWheelMove();
    if (wh != 0 && rows > vis) {
        G.uiScroll += wh > 0 ? -2 : 2;
        G.uiScroll = G.uiScroll < 0 ? 0 : G.uiScroll > rows - vis ? rows - vis : G.uiScroll;
        if (G.uiSel < G.uiScroll) G.uiSel = G.uiScroll;
        if (G.uiSel >= G.uiScroll + vis) G.uiSel = G.uiScroll + vis - 1;
    }
    if (moved) { if (G.uiSel < G.uiScroll) G.uiScroll = G.uiSel; if (G.uiSel >= G.uiScroll + vis) G.uiScroll = G.uiSel - vis + 1; }
    for (int r = 0; r < vis; r++) {
        int i = G.uiScroll + r;
        if (i < rows && hover(px, ly + r * 13 - 1, (float)pw, 13) && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0 || click)) { G.uiSel = i; if (click) { buy(i); return; } }
    }
    if (ok && G.uiT > 0.2f) buy(G.uiSel);
}

static void draw_shop(void) {
    int pw, vis;
    float px, py, ly;
    shop_layout(&px, &py, &ly, &vis, &pw);
    int ph = (int)(ly - py) + 16 + vis * 13 + 4 + shop_desc_h(pw) + (nitems > vis ? 6 : 0);
    DrawRectangle(0, 0, VW, VH, rgba(10, 6, 12, 120));
    panel(px, py, (float)pw, (float)ph, UI_BG, UI_BD);
    text_sh(uiTitle, px + 8, py + 6, 10, UI_GOLD);
    const char *m = TextFormat("$%d", P.money);
    text_sh(m, px + pw - 8 - text_w(m, 10), py + 6, 10, rgba(140, 240, 140, 255));
    DrawRectangle((int)px + 6, (int)py + 18, pw - 12, 1, UI_BD);
    if (uiSub[0]) text_wrap(uiSub, px + 8, py + 22, pw - 16, 10, UI_DIM, true);
    float y = ly;
    if (nitems > vis) {
        // scroll bar, and arrows where there is more to see
        float th = vis * 13.f, bh = fmaxf(8, th * vis / nitems), by = ly + (th - bh) * G.uiScroll / (float)(nitems - vis);
        DrawRectangle((int)(px + pw - 5), (int)ly - 1, 2, (int)th, rgba(70, 52, 40, 255));
        DrawRectangle((int)(px + pw - 6), (int)by - 1, 4, (int)bh, UI_BD);
        if (G.uiScroll > 0) text_c("^", px + pw / 2.f, ly - 9, 10, UI_GOLD);
        if (G.uiScroll + vis < nitems) text_c("v", px + pw / 2.f, ly + th - 2, 10, UI_GOLD);
    }
    for (int i = G.uiScroll; i < nitems && i < G.uiScroll + vis; i++) {
        Item *it = &items[i];
        bool sel = i == G.uiSel, afford = it->price <= 0 || P.money >= it->price;
        if (sel) DrawRectangle((int)px + 4, (int)y - 1, pw - 8, 12, rgba(134, 98, 62, 110));
        Color c = !it->ok ? rgba(120, 108, 100, 255) : sel ? WHITE : UI_TXT;
        float tx = px + 10;
        if (it->spr >= 0) { const SprRect *s = &SPR[it->spr]; spr_ui(it->spr, px + 9 + (22 - s->w) / 2.f, y + (10 - s->h) / 2.f, it->ok ? WHITE : rgba(140, 140, 140, 255)); tx += 26; }
        text(it->name, tx, y, 10, c);
        if (it->price > 0) { const char *p = TextFormat("$%d", it->price); text(p, px + pw - 14 - text_w(p, 10), y, 10, !afford ? rgba(230, 90, 90, 255) : UI_GOLD); }
        else if (it->price < 0) { const char *p = TextFormat("+$%d", -it->price); text(p, px + pw - 14 - text_w(p, 10), y, 10, rgba(140, 240, 140, 255)); }
        y += 13;
    }
    y = ly + vis * 13 + (nitems > vis ? 6 : 0);
    DrawRectangle((int)px + 6, (int)y + 2, pw - 12, 1, UI_BD);
    text_wrap(items[G.uiSel].desc, px + 8, y + 6, pw - 16, 10, UI_DIM, true);
    // how you would look with the row under the cursor
    Item *cur = &items[G.uiSel];
    if (uiRole == RO_TAILOR || uiRole == RO_ARMOR || uiRole == -4 || cur->kind == IK_ARMOR || cur->kind == IK_MEND) {
        unsigned char w[WR_COUNT];
        memcpy(w, P.wear, sizeof w);
        int arm = P.armorHp > 0 ? P.armor : 0;
        if (cur->kind == IK_WEAR) w[WEAR[cur->arg].slot] = (unsigned char)cur->arg;
        if (cur->kind == IK_ARMOR) arm = cur->arg;
        wardrobe_preview(w, arm);
        float fx = px + pw + 4, fw = 58;
        if (fx + fw > VW - 2) fx = VW - 2 - fw;
        panel(fx, py, fw, 136, UI_BG, UI_BD);
        spr_ui_scaled(SP_C_PREVIEW, fx + 5, py + 6, 3, WHITE);
        text_c("down", fx + fw / 2, py + 55, 10, UI_DIM);
        spr_ui_scaled(SP_C_PREVIEW + 1, fx + 5, py + 70, 3, WHITE);
        text_c("B: up", fx + fw / 2, py + 119, 10, UI_DIM);
    }
}

static void draw_board(void) {
    int t = G.uiTown;
    DrawRectangle(0, 0, VW, VH, rgba(10, 6, 12, 150));
    text_csh("BOUNTY BOARD", VW / 2.f, 8, 20, UI_GOLD);
    for (int k = 0; k < BOARD_N; k++) {
        Bounty *b = &bounties[bslot(t, k)];
        float x = VW / 2.f - (BOARD_N * 70 - 6) / 2.f + k * 70, y = 34;
        bool sel = k == G.uiSel;
        if (b->state == BS_NONE || b->state == BS_DONE) { DrawRectangleLines((int)x, (int)y, 64, 88, rgba(90, 70, 50, 255)); text_c("claimed", x + 32, y + 38, 10, UI_DIM); continue; }
        spr_ui(SP_POSTERBIG, x, y - (sel ? 2 : 0), b->state == BS_POSTED ? WHITE : rgba(180, 170, 150, 255));
        int ch = ADEF[b->sprType].ch;
        spr_ui_scaled(CHSPR[ch], x + 16, y + 24 - (sel ? 2 : 0), 2, WHITE);
        const char *rw = TextFormat("$%d", b->reward);
        text(rw, x + 32 - text_w(rw, 10) / 2, y + 68 - (sel ? 2 : 0), 10, rgba(122, 32, 24, 255));
        if (b->state != BS_POSTED) { DrawRectangle((int)x + 6, (int)y + 34, 52, 12, rgba(30, 20, 20, 210)); text_c("TAKEN", x + 32, y + 35, 10, rgba(255, 120, 100, 255)); }
        if (sel) DrawRectangleLines((int)x - 1, (int)y - 3, 66, 92, UI_GOLD);
    }
    Bounty *b = &bounties[bslot(t, G.uiSel % BOARD_N)];
    float pw = fminf(320, VW - 16), px = VW / 2.f - pw / 2, py = 132;
    int tw = (int)pw - 16, ph = 80;
    if (b->state != BS_NONE && b->state != BS_DONE) {
        const char *wf = TextFormat("Wanted for: %s", b->crime);
        char ls[160];
        snprintf(ls, sizeof ls, "Last seen: %s (%s)", pois[b->poi].name, region_name((Vector2){pois[b->poi].x * TILE, pois[b->poi].y * TILE}));
        char wfb[160];
        snprintf(wfb, sizeof wfb, "%s", wf);
        int h1 = text_wrap(wfb, 0, 0, tw, 10, WHITE, false), h2 = text_wrap(ls, 0, 0, tw, 10, WHITE, false);
        ph = 20 + h1 + h2 + 12 * 3 + 6;
        panel(px, py, pw, (float)ph, UI_BG, UI_BD);
        float y = py + 6;
        text_sh(b->name, px + 8, y, 10, UI_GOLD); y += 14;
        text_wrap(wfb, px + 8, y, tw, 10, UI_TXT, true); y += h1;
        text_wrap(ls, px + 8, y, tw, 10, UI_TXT, true); y += h2;
        text(TextFormat("Reward: $%d alive, $%d dead", b->reward, b->reward / 2), px + 8, y, 10, rgba(140, 240, 140, 255)); y += 12;
        const char *dg = b->tier <= 1 ? "Danger: low" : b->tier == 2 ? "Danger: moderate" : b->tier == 3 ? "Danger: high" : b->tier == 4 ? "Danger: extreme" : "Danger: deadly";
        text(dg, px + 8, y, 10, b->tier >= 3 ? rgba(255, 120, 100, 255) : UI_DIM); y += 12;
        text(b->state == BS_POSTED ? "[Click] Take this poster" : "You're on this one.", px + 8, y, 10, UI_DIM);
    } else {
        const char *cl = "Somebody already collected on this one. Check back tomorrow.";
        ph = 16 + text_wrap(cl, 0, 0, tw, 10, WHITE, false);
        panel(px, py, pw, (float)ph, UI_BG, UI_BD);
        text_wrap(cl, px + 8, py + 8, tw, 10, UI_DIM, true);
    }
    text_c("[Esc] Close", VW / 2.f, py + ph + 6, 10, UI_DIM);
}

static void draw_dialog(void) {
    float pw = fminf(360, VW - 20), ph = 62;
    bool narr = G.dlgSpr < 0;
    if (!narr) ph = fmaxf(62, 19 + text_wrap(G.dlg[G.dlgI], 0, 0, (int)(pw - 72), 10, WHITE, false) + 14);
    float px = VW / 2.f - pw / 2, py = VH - ph - 10;
    if (narr) { DrawRectangle(0, 0, VW, VH, rgba(12, 8, 10, 235)); py = VH / 2.f - 40; }
    else panel(px, py, pw, ph, UI_BG, UI_BD);
    float tx = px + 10;
    if (!narr) {
        panel(px + 6, py + 6, 50, 50, rgba(60, 44, 40, 255), UI_BD);
        spr_ui_scaled(CHSPR[G.dlgSpr], px + 7, py + 5, 3, WHITE);
        tx = px + 64;
        text_sh(G.dlgWho, tx, py + 6, 10, UI_GOLD);
    }
    char buf[700];
    int n = (int)dlgChars, len = (int)strlen(G.dlg[G.dlgI]);
    if (n > len) n = len;
    if (n > 698) n = 698;
    memcpy(buf, G.dlg[G.dlgI], (size_t)n);
    buf[n] = 0;
    text_wrap(buf, tx, py + (narr ? 10 : 19), (int)(px + pw - tx - 8), 10, UI_TXT, true);
    if (n >= len && ((int)(gtime * 3) & 1)) text(narr ? "[click]" : ">", px + pw - (narr ? 46 : 14), py + ph - 13, 10, UI_DIM);
}

void ui_draw(void) {
    switch (G.ui) {
    case UI_SHOP: draw_shop(); break;
    case UI_BOARD: draw_board(); break;
    case UI_DIALOG: draw_dialog(); break;
    case UI_MAP: bigmap_draw(); break;
    case UI_TALK: talk_draw(); break;
    case UI_INV: inv_draw(); break;
    }
}

void ui_test_pick(int i) { if (G.ui == UI_SHOP && i >= 0 && i < nitems) { G.uiSel = i; buy(i); } }
void ui_test_list(void) { if (G.ui != UI_SHOP) { fprintf(stderr, "SHOP (closed)\n"); return; } fprintf(stderr, "SHOP %s:", uiTitle); for (int i = 0; i < nitems; i++) fprintf(stderr, " [%d] %s %d;", i, items[i].name, items[i].price); fprintf(stderr, "\n"); }
void ui_test_pick_name(const char *s) { if (G.ui != UI_SHOP) return; for (int i = 0; i < nitems; i++) if (!strncmp(items[i].name, s, strlen(s))) { G.uiSel = i; buy(i); return; } fprintf(stderr, "SHOP no row '%s'\n", s); }
