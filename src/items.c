// What you carry and where it comes from: the pack, skinning game, mining ore, cutting wood, and the wild herds.
#include "game.h"

static const Color UI_BG = {30, 22, 26, 236};
static const Color UI_BD = {134, 98, 62, 255};
static const Color UI_TXT = {244, 232, 208, 255};
static const Color UI_DIM = {170, 150, 128, 255};
static const Color UI_GOLD = {255, 214, 90, 255};

const ItemDef ITEM[IT_COUNT] = {
    [IT_NONE] = {"", "", 0, 0, 0, 0},
    [IT_MEAT] = {"Raw meat", "Cook it at a campfire, or sell it.", 2, 8, IKD_GAME, 0},
    [IT_COOKED] = {"Cooked meat", "Eat it to mend: 30 health.", 3, 8, IKD_FOOD, 30},
    [IT_BONES] = {"Bones", "Buttons, glue and knife handles.", 1, 10, IKD_GAME, 0},
    [IT_FEATHER] = {"Feathers", "For hats and pillows.", 2, 10, IKD_GAME, 0},
    [IT_SNAKESKIN] = {"Rattlesnake skin", "Hatbands sell well back east.", 6, 5, IKD_GAME, 0},
    [IT_ANTLER] = {"Pronghorn horns", "A trophy for somebody's wall.", 8, 4, IKD_GAME, 0},
    [IT_PELT_RABBIT] = {"Rabbit pelt", "Soft. Glove lining.", 3, 6, IKD_GAME, 0},
    [IT_PELT_COYOTE] = {"Coyote pelt", "Ranchers pay to see these.", 7, 5, IKD_GAME, 0},
    [IT_PELT_DEER] = {"Pronghorn hide", "Good buckskin.", 10, 4, IKD_GAME, 0},
    [IT_PELT_BOAR] = {"Javelina hide", "Tough as a boot. Makes boots.", 9, 4, IKD_GAME, 0},
    [IT_PELT_WOLF] = {"Wolf pelt", "Warm, and proof you met one.", 14, 3, IKD_GAME, 0},
    [IT_PELT_COUGAR] = {"Cougar pelt", "Fine fur. Rare.", 30, 2, IKD_GAME, 0},
    [IT_PELT_BEAR] = {"Bear pelt", "A rug with a story.", 45, 2, IKD_GAME, 0},
    [IT_PELT_BISON] = {"Bison robe", "Heavy, and worth it.", 40, 2, IKD_GAME, 0},
    [IT_HIDE] = {"Cowhide", "Somebody's brand is on it.", 12, 3, IKD_GAME, 0},
    [IT_PELT_POOR] = {"Ragged pelt", "Shot to rags. A rifle or a knife keeps a hide whole.", 2, 6, IKD_GAME, 0},
    [IT_COAL] = {"Coal", "Burns hot. The railroad buys it.", 2, 10, IKD_ORE, 0},
    [IT_COPPER] = {"Copper ore", "Green-streaked rock.", 5, 8, IKD_ORE, 0},
    [IT_IRON] = {"Iron ore", "Heavy red rock.", 4, 8, IKD_ORE, 0},
    [IT_SILVER] = {"Silver ore", "What Copperhead was built on.", 14, 6, IKD_ORE, 0},
    [IT_GOLDNUG] = {"Gold nugget", "The reason anybody came out here.", 32, 6, IKD_ORE, 0},
    [IT_WOOD] = {"Firewood", "Dry and ready to burn.", 2, 10, IKD_WOOD, 0},
    [IT_MESQUITE] = {"Mesquite", "Hard, sweet-smoking wood.", 5, 8, IKD_WOOD, 0},
    [IT_CACTUS] = {"Cactus flesh", "Wet inside. Stock feed.", 1, 10, IKD_WOOD, 0},
    [IT_PEAR] = {"Prickly pears", "Sweet. Eat one for 8 health.", 2, 8, IKD_FOOD, 8},
    [IT_PICKAXE] = {"Pickaxe", "Hold E at an ore vein to work it.", 10, 1, IKD_TOOL, 0},
    [IT_AXE] = {"Axe", "Hold E at a tree or a cactus to cut it.", 8, 1, IKD_TOOL, 0},
    [IT_SATCHEL] = {"Satchel", "", 0, 1, IKD_TOOL, 0},
    [IT_BACKPACK] = {"Backpack", "", 0, 1, IKD_TOOL, 0},
};

// ---------------------------------------------------------------- the pack
int inv_cap(void) { return 6 + (P.satchel ? 3 : 0) + (P.backpack ? 5 : 0); }

int inv_count(int item) {
    int n = 0;
    for (int i = 0; i < MAX_INV; i++) if (P.inv[i].item == item) n += P.inv[i].n;
    return n;
}

int inv_used(void) {
    int n = 0;
    for (int i = 0; i < inv_cap(); i++) n += P.inv[i].item != IT_NONE;
    return n;
}

// Puts up to n in the pack, topping up stacks first. Returns how many would not fit.
int inv_add(int item, int n) {
    if (item <= IT_NONE || item >= IT_COUNT) return n;
    int cap = inv_cap(), st = ITEM[item].stack;
    for (int i = 0; i < cap && n > 0; i++)
        if (P.inv[i].item == item && P.inv[i].n < st) { int k = st - P.inv[i].n; if (k > n) k = n; P.inv[i].n += (unsigned char)k; n -= k; }
    for (int i = 0; i < cap && n > 0; i++)
        if (P.inv[i].item == IT_NONE) { int k = n > st ? st : n; P.inv[i].item = (unsigned char)item; P.inv[i].n = (unsigned char)k; n -= k; }
    return n;
}

bool inv_take(int item, int n) {
    if (inv_count(item) < n) return false;
    for (int i = MAX_INV - 1; i >= 0 && n > 0; i--)
        if (P.inv[i].item == item) {
            int k = P.inv[i].n < n ? P.inv[i].n : n;
            P.inv[i].n -= (unsigned char)k; n -= k;
            if (!P.inv[i].n) P.inv[i].item = IT_NONE;
        }
    return true;
}

// ---------------------------------------------------------------- the cart's load
int cart_cap(void) { return TRL.on ? TRDEF[TRL.kind].slots : 0; }
int cart_used(void) { int n = 0; for (int i = 0; i < cart_cap(); i++) n += TRL.inv[i].item != IT_NONE; return n; }
int cart_count(int item) { int n = 0; for (int i = 0; i < TR_SLOTS; i++) if (TRL.inv[i].item == item) n += TRL.inv[i].n; return n; }

// returns what would not fit
int cart_add(int item, int n) {
    int st = ITEM[item].stack, cap = cart_cap();
    for (int i = 0; i < cap && n > 0; i++)
        if (TRL.inv[i].item == item && TRL.inv[i].n < st) { int k = st - TRL.inv[i].n; if (k > n) k = n; TRL.inv[i].n += (unsigned char)k; n -= k; }
    for (int i = 0; i < cap && n > 0; i++)
        if (TRL.inv[i].item == IT_NONE) { int k = n > st ? st : n; TRL.inv[i].item = (unsigned char)item; TRL.inv[i].n = (unsigned char)k; n -= k; }
    return n;
}

// returns how many came off
int cart_take(int item, int n) {
    int got = 0;
    for (int i = TR_SLOTS - 1; i >= 0 && n > 0; i--)
        if (TRL.inv[i].item == item) {
            int k = TRL.inv[i].n < n ? TRL.inv[i].n : n;
            TRL.inv[i].n -= (unsigned char)k; n -= k; got += k;
            if (!TRL.inv[i].n) TRL.inv[i].item = IT_NONE;
        }
    return got;
}

// what a storekeeper can buy off you: the pack, and the cart when it stands outside
bool cart_handy(void) { return trailer_reach(280); }
int goods_count(int item) { return inv_count(item) + (cart_handy() ? cart_count(item) : 0); }
void goods_take(int item, int n) {
    int p = inv_count(item) < n ? inv_count(item) : n;
    inv_take(item, p);
    if (n - p > 0 && cart_handy()) cart_take(item, n - p);
}

// anything in a slot past what the bags hold (after a load, say) is moved down or laid at your feet
void inv_tidy(void) {
    int cap = inv_cap();
    for (int i = cap; i < MAX_INV; i++) {
        if (P.inv[i].item == IT_NONE) continue;
        int item = P.inv[i].item, n = P.inv[i].n;
        P.inv[i].item = IT_NONE; P.inv[i].n = 0;
        n = inv_add(item, n);
        for (int k = 0; k < n; k++) pickup_add(PK_ITEM, P.pos, item);
    }
}

// Add to the pack with a floating note; what will not fit drops on the ground where it was got.
void inv_gain(int item, int n, Vector2 at) {
    int left = inv_add(item, n);
    if (left > 0 && trailer_reach(90)) {   // the cart is right here: the rest goes on it
        int onCart = left - cart_add(item, left);
        if (onCart > 0) dnum_text((Vector2){at.x, at.y - 24}, TextFormat("+%d %s (cart)", onCart, ITEM[item].name), rgba(200, 220, 255, 255));
        n -= onCart; left -= onCart;
    }
    if (n - left > 0) ui_hint(10, "Press I to look in your pack. Any general store buys hides, meat, ore and wood.");
    if (n - left > 0) dnum_text((Vector2){at.x, at.y - 14}, TextFormat("+%d %s", n - left, ITEM[item].name), rgba(255, 236, 170, 255));
    for (int k = 0; k < left; k++) pickup_add(PK_ITEM, (Vector2){at.x + frange(-6, 6), at.y + frange(-4, 4)}, item);
    if (left > 0) ui_hint(11, "Your pack is full. What didn't fit is on the ground. A satchel or backpack from a general store carries more.");
}

int item_price(int item, int town) {
    // what each town is short of
    static const float MUL[NTOWN][5] = {
        {1.00f, 1.00f, 1.00f, 1.0f, 1.0f},   // Dry Gulch
        {1.15f, 0.80f, 1.25f, 1.0f, 1.0f},   // Copperhead digs its own ore and burns timber in the shafts
        {1.00f, 1.15f, 0.90f, 1.2f, 1.0f},   // San Lazaro
        {0.85f, 1.10f, 0.85f, 0.9f, 1.0f},   // Perdition
        {1.25f, 0.90f, 1.30f, 1.1f, 1.0f},   // the fort buys hides, meat and firewood
        {0.80f, 1.05f, 0.80f, 0.85f, 0.9f},  // the Hole pays what it likes
        {0.90f, 1.10f, 0.85f, 1.10f, 0.95f}, // Calavera, down on the border
        {1.20f, 1.20f, 1.30f, 1.0f, 1.0f},   // Runner's Rest: everything comes up the canyon on a mule
        {1.05f, 1.10f, 1.05f, 1.15f, 1.0f},  // Bonanza City pays city prices
        {1.10f, 0.90f, 1.00f, 1.0f, 1.0f},   // Elk Creek
        {1.20f, 1.00f, 0.70f, 1.0f, 1.0f},   // Timberline has wood to burn
        {0.85f, 1.15f, 0.85f, 0.9f, 1.0f},   // Hellgate
        {1.10f, 1.05f, 1.10f, 1.0f, 1.0f},   // Rimrock
        {1.15f, 1.00f, 1.15f, 1.05f, 1.0f},  // Coldwater
        {1.10f, 1.10f, 1.20f, 1.10f, 1.0f},  // Vermilion: everything comes in by mule
        {1.25f, 1.20f, 1.30f, 1.20f, 1.0f},  // Havasu Springs, at the bottom of the canyon
        {1.15f, 0.95f, 0.80f, 1.05f, 1.0f},  // Kaibab Lodge has the forest at its back door
        {1.10f, 1.15f, 1.35f, 1.00f, 1.0f},  // Mirage, in the sand
        {1.10f, 1.00f, 0.75f, 1.05f, 1.0f},  // Tamarack has the woods
        {1.05f, 1.00f, 1.00f, 0.95f, 1.0f},  // Kettle Creek
        {1.10f, 0.80f, 1.10f, 1.05f, 1.0f},  // Ironwood digs its own
        {1.15f, 1.10f, 1.15f, 1.15f, 1.0f},  // Whitecap pays city prices
        {0.85f, 1.10f, 0.90f, 0.95f, 1.0f},  // Black Ice
        {1.25f, 0.95f, 1.30f, 1.10f, 1.0f},  // the fort buys hides and firewood
        {1.35f, 1.20f, 1.40f, 1.25f, 1.0f},  // Northstar: everything comes up on a sled
        {0.80f, 1.15f, 1.00f, 1.10f, 1.0f},  // Snowshoe: trappers by the dozen
        {1.10f, 1.05f, 0.75f, 1.10f, 1.0f},  // Hoarfrost cuts the timber
        {0.90f, 1.05f, 1.10f, 1.00f, 1.0f},  // Caribou Crossing
        {1.30f, 0.85f, 1.35f, 1.35f, 1.2f},  // Last Chance: boomtown prices
        {0.95f, 0.85f, 1.25f, 1.30f, 1.1f},  // Coldfoot
        {1.05f, 1.10f, 1.00f, 0.90f, 1.0f},  // Ptarmigan feeds the road
    };
    float m = town >= 0 && town < NTOWN ? MUL[town][ITEM[item].kind] : 1;
    int p = (int)roundf(ITEM[item].value * m);
    return p < 1 ? 1 : p;
}

// ---------------------------------------------------------------- the pack on screen
// One cursor over two grids: 0.. is the pack, CART.. is the cart's bed when the cart is within reach.
#define CART 100
#define INV_COLS 7
#define CART_COLS 8
#define SLOT 24
static int invSel;
static bool invCart;

void inv_open(void) { G.ui = UI_INV; G.uiT = 0; invCart = trailer_reach(80); if (invSel >= CART ? !invCart || invSel - CART >= cart_cap() : invSel >= inv_cap()) invSel = 0; sfx(SFX_menu_sel, 0.3f, 1.1f); }
void inv_open_cart(void) { inv_open(); if (invCart) invSel = cart_used() && !inv_used() ? CART : 0; }

static void inv_layout(float *px, float *py, float *gx, float *gy, float *cy, int *ph) {
    int crow = invCart ? (cart_cap() + CART_COLS - 1) / CART_COLS : 0;
    *ph = invCart ? 158 + crow * SLOT : 172;
    *px = VW / 2.f - 158; *py = invCart ? 12 : 26;
    *gx = *px + 10; *gy = *py + 24;
    *cy = *gy + 2 * SLOT + 56;
}

static InvSlot *sel_slot(void) { return invSel >= CART ? &TRL.inv[invSel - CART] : &P.inv[invSel]; }

static void use_slot(int i) {
    InvSlot *s = &P.inv[i];
    if (s->item == IT_NONE) return;
    const ItemDef *d = &ITEM[s->item];
    if (d->heal) {
        if (P.hp >= P.hpMax) { ui_msg("You're not hurt."); return; }
        P.hp = fminf(P.hpMax, P.hp + d->heal);
        sfx(SFX_heal, 0.5f, 1.1f);
        if (!--s->n) s->item = IT_NONE;
    } else if (s->item == IT_MEAT) ui_msg("Raw. Cook it at a campfire first (hold C to make camp).");
    else if (d->kind == IKD_TOOL) ui_msg(s->item == IT_PICKAXE ? "Hold E beside an ore vein." : "Hold E beside a tree or a cactus.");
    else ui_msg("Sell it at a general store.");
}

// the whole stack across to the other side; what will not fit stays put
static void move_slot(void) {
    InvSlot *s = sel_slot();
    if (s->item == IT_NONE) return;
    int item = s->item, n = s->n;
    s->item = IT_NONE; s->n = 0;
    int left = invSel >= CART ? inv_add(item, n) : cart_add(item, n);
    if (left > 0) { s->item = (unsigned char)item; s->n = (unsigned char)left; }
    if (left == n) { sfx(SFX_error, 0.5f, 1); ui_msg(invSel >= CART ? "No room in your pack." : "No room on the cart."); }
    else sfx(SFX_swap, 0.35f, 1.0f);
}

void inv_update(void) {
    int cap = inv_cap(), ccap = cart_cap();
    if (kpress(KEY_I) || kpress(KEY_TAB)) { ui_close(); return; }
    if (invCart && !trailer_reach(120)) invCart = false;
    if (invSel >= CART && (!invCart || invSel - CART >= ccap)) invSel = 0;
    bool inCart = invSel >= CART;
    int k = inCart ? invSel - CART : invSel, n = inCart ? ccap : cap, cols = inCart ? CART_COLS : INV_COLS;
    if (kpress(KEY_A) || kpress(KEY_LEFT)) k = (k + n - 1) % n;
    if (kpress(KEY_D) || kpress(KEY_RIGHT)) k = (k + 1) % n;
    if (kpress(KEY_W) || kpress(KEY_UP)) {
        if (k >= cols) k -= cols;
        else if (inCart) { inCart = false; int c = k < INV_COLS ? k : INV_COLS - 1; k = ((cap - 1) / INV_COLS) * INV_COLS + c; if (k >= cap) k = cap - 1; }
    } else if (kpress(KEY_S) || kpress(KEY_DOWN)) {
        if (k + cols < n) k += cols;
        else if (!inCart && invCart) { inCart = true; k = k % INV_COLS; if (k >= ccap) k = ccap - 1; }
    }
    invSel = inCart ? CART + k : k;
    float px, py, gx, gy, cy; int ph;
    inv_layout(&px, &py, &gx, &gy, &cy, &ph);
    bool click = mpress(MOUSE_BUTTON_LEFT), rclick = mpress(MOUSE_BUTTON_RIGHT);
    bool moved = GetMouseDelta().x != 0 || GetMouseDelta().y != 0 || click || rclick;
    for (int i = 0; i < cap && moved; i++) {
        float x = gx + (i % INV_COLS) * SLOT, y = gy + (i / INV_COLS) * SLOT;
        if (mouseV.x >= x && mouseV.x < x + SLOT && mouseV.y >= y && mouseV.y < y + SLOT) invSel = i;
    }
    for (int i = 0; i < ccap && moved && invCart; i++) {
        float x = gx + (i % CART_COLS) * SLOT, y = cy + (i / CART_COLS) * SLOT;
        if (mouseV.x >= x && mouseV.x < x + SLOT && mouseV.y >= y && mouseV.y < y + SLOT) invSel = CART + i;
    }
    InvSlot *s = sel_slot();
    if (G.uiT < 0.15f) return;
    if (invCart && (kpress(KEY_F) || (invSel >= CART && (kpress(KEY_E) || kpress(KEY_ENTER) || click)))) { move_slot(); return; }
    if (invSel >= CART) return;
    if (kpress(KEY_E) || kpress(KEY_ENTER) || click) use_slot(invSel);
    if ((kpress(KEY_X) || rclick) && s->item != IT_NONE) {
        int cnt = kdown(KEY_LEFT_SHIFT) ? s->n : 1, item = s->item;
        for (int q = 0; q < cnt; q++) pickup_add(PK_ITEM, (Vector2){P.pos.x + P.face * 14 + frange(-4, 4), P.pos.y + frange(-3, 5)}, item | 0x100);
        s->n -= (unsigned char)cnt;
        if (!s->n) s->item = IT_NONE;
        sfx(SFX_swap, 0.3f, 0.9f);
    }
}

static void draw_slot(float x, float y, InvSlot *s, bool sel) {
    DrawRectangle((int)x, (int)y, SLOT - 2, SLOT - 2, rgba(58, 44, 42, 255));
    DrawRectangleLines((int)x, (int)y, SLOT - 2, SLOT - 2, sel ? UI_GOLD : UI_BD);
    if (s->item == IT_NONE) return;
    const SprRect *r = &SPR[SP_ITEM + s->item - 1];
    spr_ui_scaled(SP_ITEM + s->item - 1, x + 11 - r->w, y + 10 - r->h, 2, WHITE);
    if (s->n > 1) { const char *n = TextFormat("%d", s->n); text_sh(n, x + 20 - text_w(n, 10), y + 12, 10, UI_TXT); }
}

void inv_draw(void) {
    float px, py, gx, gy, cy; int ph;
    inv_layout(&px, &py, &gx, &gy, &cy, &ph);
    int cap = inv_cap();
    DrawRectangle(0, 0, VW, VH, rgba(10, 6, 12, 120));
    panel(px, py, 316, (float)ph, UI_BG, UI_BD);
    text_sh("YOUR PACK", px + 10, py + 7, 10, UI_GOLD);
    const char *c = TextFormat("%d of %d", inv_used(), cap);
    text(c, px + 76, py + 7, 10, inv_used() >= cap ? rgba(255, 120, 100, 255) : UI_DIM);
    const char *m = TextFormat("$%d", P.money);
    text_sh(m, px + 306 - text_w(m, 10), py + 7, 10, rgba(140, 240, 140, 255));
    DrawRectangle((int)px + 6, (int)py + 19, 304, 1, UI_BD);
    for (int i = 0; i < MAX_INV; i++) {
        float x = gx + (i % INV_COLS) * SLOT, y = gy + (i / INV_COLS) * SLOT;
        if (i < cap) { draw_slot(x, y, &P.inv[i], i == invSel); continue; }
        DrawRectangle((int)x, (int)y, SLOT - 2, SLOT - 2, rgba(38, 30, 32, 255));
        DrawRectangleLines((int)x, (int)y, SLOT - 2, SLOT - 2, rgba(70, 54, 46, 255));
        int need = SP_ITEM + ((i < 9 && !P.satchel) || P.backpack ? IT_SATCHEL : IT_BACKPACK) - 1;   // what would open this place
        const SprRect *r = &SPR[need];
        spr_ui_scaled(need, x + 11 - r->w, y + 11 - r->h, 2, rgba(255, 255, 255, 46));
    }
    float dy = gy + 2 * SLOT + 4;
    DrawRectangle((int)px + 6, (int)dy - 2, 304, 1, UI_BD);
    InvSlot *s = sel_slot();
    if (s->item != IT_NONE) {
        const ItemDef *d = &ITEM[s->item];
        text_sh(d->name, px + 10, dy + 2, 10, UI_GOLD);
        const char *v = d->kind == IKD_TOOL ? "" : TextFormat("sells for about $%d each", d->value);
        text(v, px + 306 - text_w(v, 10), dy + 2, 10, UI_DIM);
        text_wrap(d->desc, px + 10, dy + 14, 296, 10, UI_TXT, true);
    } else text_wrap(inv_used() || cart_used() ? "Empty." : "Nothing yet. Skin what you shoot, or buy a pickaxe or an axe.", px + 10, dy + 2, 296, 10, UI_DIM, true);
    float by = dy + 40;
    DrawRectangle((int)px + 6, (int)by - 3, 304, 1, UI_BD);
    if (invCart) {
        text_sh(TRL.kind ? "FREIGHT WAGON" : "CART", px + 10, by, 10, UI_GOLD);
        const char *cc = TextFormat("%d of %d", cart_used(), cart_cap());
        text(cc, px + (TRL.kind ? 112 : 50), by, 10, cart_used() >= cart_cap() ? rgba(255, 120, 100, 255) : UI_DIM);
        if (trailer_captives()) { const char *tm = TextFormat("%d tied aboard", trailer_captives()); text(tm, px + 306 - text_w(tm, 10), by, 10, UI_DIM); }
        for (int i = 0; i < cart_cap(); i++) draw_slot(gx + (i % CART_COLS) * SLOT, cy + (i / CART_COLS) * SLOT, &TRL.inv[i], invSel == CART + i);
        text(invSel >= CART ? "[E] or [F] take off the cart    [I] close" : "[E] use / eat   [F] onto the cart   [X] put down   [I] close", px + 10, py + ph - 13, 10, rgba(120, 104, 96, 255));
        return;
    }
    // the rest of what is on you
    text(TextFormat("Tonics %d    Dynamite %d    Knives %d    Gold bars %d", P.tonics, P.dynamite, P.knives, P.gold), px + 10, by, 10, UI_TXT);
    text(P.ammo[AM_BOOM] > 0 || P.owned[WP_BRIMSTONE] ? TextFormat("Rounds: pistol %d   rifle %d   shells %d   explosive %d", P.ammo[AM_PISTOL], P.ammo[AM_RIFLE], P.ammo[AM_SHELL], P.ammo[AM_BOOM])
                                                      : TextFormat("Rounds: pistol %d   rifle %d   shells %d", P.ammo[AM_PISTOL], P.ammo[AM_RIFLE], P.ammo[AM_SHELL]), px + 10, by + 11, 10, UI_TXT);
    text(TextFormat("Hip: %s    Back: %s", WDEF[P.slot[0]].name, P.slot[1] >= 0 ? WDEF[P.slot[1]].name : "nothing"), px + 10, by + 22, 10, UI_DIM);
    text("[E] use / eat    [X] put down (SHIFT: all)    [I] close", px + 10, py + ph - 13, 10, rgba(120, 104, 96, 255));
}

// ---------------------------------------------------------------- skinning, mining, chopping
typedef struct { short x, y; unsigned char prop; float day; } Regrow;
#define MAX_REGROW 320
static Regrow regrow[MAX_REGROW];
static int nregrow;

static bool is_ore(int o) { return o == PR_ORE || (o >= PR_ORE_COAL && o <= PR_ORE_GOLD); }
static bool is_tree(int o) { return o == PR_DEADTREE || o == PR_JOSHUA || o == PR_MESQUITE || o == PR_PALM; }
static bool is_cactus(int o) { return o == PR_CACTUS1 || o == PR_CACTUS2 || o == PR_CACTUS3 || o == PR_BARRELCAC || o == PR_PEAR || o == PR_YUCCA; }

static void remember(int tx, int ty, int prop, float days) {
    if (nregrow >= MAX_REGROW) {   // out of room: the oldest one grows back now
        Regrow *r = &regrow[0];
        if (obj[r->y][r->x] == PR_STUMP || obj[r->y][r->x] == PR_CACTSTUMP || obj[r->y][r->x] == PR_RUBBLE) obj[r->y][r->x] = r->prop;
        memmove(regrow, regrow + 1, sizeof(Regrow) * (MAX_REGROW - 1));
        nregrow--;
    }
    regrow[nregrow++] = (Regrow){(short)tx, (short)ty, (unsigned char)prop, G.day + days};
}

// Worked-out veins and stumps go in the save by place alone; what stood there is read back off the rebuilt map.
void resources_save(FILE *f) {
    for (int i = 0; i < nregrow; i++) fprintf(f, "cut=%d,%d,%.3f\n", regrow[i].x, regrow[i].y, regrow[i].day);
}

void resources_restore(int x, int y, float day) {
    if (x < 1 || y < 1 || x >= MAP_W - 1 || y >= MAP_H - 1 || nregrow >= MAX_REGROW) return;
    int o = obj[y][x];
    int left = is_ore(o) ? PR_RUBBLE : is_tree(o) ? PR_STUMP : is_cactus(o) ? PR_CACTSTUMP : 0;
    if (!left) return;
    obj[y][x] = (unsigned char)left; ost[y][x] = 0;
    regrow[nregrow++] = (Regrow){(short)x, (short)y, (unsigned char)o, day};
}

// Metal catches the light: the better veins wink at you from across the flat.
static void veins_glint(float dt) {
    int x0 = (int)(icam.x / TILE) - 1, y0 = (int)(icam.y / TILE) - 1, x1 = x0 + VW / TILE + 3, y1 = y0 + VH / TILE + 3;
    for (int y = y0 < 1 ? 1 : y0; y <= y1 && y < MAP_H - 1; y++)
        for (int x = x0 < 1 ? 1 : x0; x <= x1 && x < MAP_W - 1; x++) {
            int o = obj[y][x];
            float rate = o == PR_ORE_GOLD || o == PR_ORE ? 1.1f : o == PR_ORE_SILVER ? 0.9f : o == PR_ORE_COPPER ? 0.35f : 0;
            if (rate <= 0 || frange(0, 1) > rate * dt) continue;
            Color c = o == PR_ORE_SILVER ? rgba(255, 255, 255, 255) : o == PR_ORE_COPPER ? rgba(150, 240, 200, 255) : rgba(255, 244, 150, 255);
            part_add(PA_FLASH, (Vector2){x * TILE + 8 + frange(-5, 5), y * TILE + 9 + frange(-4, 3)}, (Vector2){0, 0}, 0.28f, 1.6f, c);
        }
}

void resources_update(float dt) {
    static float tmr;
    veins_glint(dt);
    tmr -= dt;
    if (tmr > 0) return;
    tmr = 3;
    for (int i = 0; i < nregrow; i++) {
        Regrow *r = &regrow[i];
        if (G.day < r->day) continue;
        Vector2 c = {r->x * TILE + 8.f, r->y * TILE + 8.f};
        if (on_screen(c, 30)) continue;   // not while you are looking
        int o = obj[r->y][r->x];
        if (o == PR_STUMP || o == PR_CACTSTUMP || o == PR_RUBBLE) { obj[r->y][r->x] = r->prop; ost[r->y][r->x] = 0; }
        regrow[i--] = regrow[--nregrow];
    }
}

static const char *animal_word(int type) {
    switch (type) {
    case AT_SNAKE: return "rattler"; case AT_COYOTE: return "coyote"; case AT_COUGAR: return "cougar"; case AT_WOLF: return "wolf"; case AT_COW: return "cow";
    case AT_CHICKEN: return "chicken"; case AT_RABBIT: return "jackrabbit"; case AT_PRONGHORN: return "pronghorn"; case AT_BOAR: return "javelina";
    case AT_BISON: return "bison"; case AT_BEAR: return "bear";
    }
    return "animal";
}

static void skin(Actor *a) {
    int pelt = IT_NONE, meat = 0, bones = 0;
    Vector2 at = a->pos;
    switch (a->type) {
    case AT_SNAKE: pelt = IT_SNAKESKIN; meat = 1; break;
    case AT_COYOTE: pelt = IT_PELT_COYOTE; meat = 1; bones = 1; break;
    case AT_COUGAR: pelt = IT_PELT_COUGAR; meat = 2; bones = 1; break;
    case AT_WOLF: pelt = IT_PELT_WOLF; meat = 2; bones = 1; break;
    case AT_COW: pelt = IT_HIDE; meat = 5; bones = 2; break;
    case AT_CHICKEN: meat = 1; inv_gain(IT_FEATHER, 2, at); break;
    case AT_RABBIT: pelt = IT_PELT_RABBIT; meat = 1; break;
    case AT_PRONGHORN: pelt = IT_PELT_DEER; meat = 3; bones = 1; if (a->seed & 1) inv_gain(IT_ANTLER, 1, (Vector2){at.x, at.y - 30}); break;
    case AT_BOAR: pelt = IT_PELT_BOAR; meat = 3; bones = 1; break;
    case AT_BISON: pelt = IT_PELT_BISON; meat = 6; bones = 3; break;
    case AT_BEAR: pelt = IT_PELT_BEAR; meat = 4; bones = 2; break;
    }
    // buckshot and dynamite leave nothing a tanner would buy
    bool ragged = pelt != IT_NONE && pelt != IT_SNAKESKIN && a->hitBy >= 2, firstEver = !(G.hints & (1u << 10));
    if (ragged) pelt = IT_PELT_POOR;
    if (pelt != IT_NONE) inv_gain(pelt, 1, at);
    if (meat) inv_gain(IT_MEAT, meat, (Vector2){at.x, at.y - 10});
    if (bones) inv_gain(IT_BONES, bones, (Vector2){at.x, at.y - 20});
    if (ragged && !firstEver) ui_hint(12, "Buckshot and dynamite ruin a hide. Use a pistol, a rifle or throwing knives for a clean pelt.");
    a->skinned = 1;
    a->t = fminf(a->t, 5);
    sfx(SFX_stab, 0.45f, 0.8f);
    part_burst(a->pos, 5, 40, 0.3f, 1.2f, rgba(170, 40, 50, 255), PA_SPARK);
}

static void mine(int tx, int ty) {
    int o = obj[ty][tx], item;
    Vector2 c = {tx * TILE + 8.f, ty * TILE + 8.f};
    switch (o) {
    case PR_ORE_COAL: item = IT_COAL; break;
    case PR_ORE_COPPER: item = IT_COPPER; break;
    case PR_ORE_IRON: item = IT_IRON; break;
    case PR_ORE_SILVER: item = IT_SILVER; break;
    case PR_ORE_GOLD: item = IT_GOLDNUG; break;
    default: item = rand() % 5 < 2 ? IT_GOLDNUG : IT_SILVER; break;   // the showy rock at a mine head
    }
    inv_gain(item, 1, c);
    part_burst(c, 7, 70, 0.35f, 1.4f, rgba(150, 146, 160, 255), PA_SPARK);
    sfx(SFX_wall, 0.7f, 0.8f);
    shake_add(1.5f);
    noise_at(P.pos, 120, false);
    if (++ost[ty][tx] >= (item == IT_GOLDNUG ? 2 : 3)) {
        obj[ty][tx] = PR_RUBBLE; ost[ty][tx] = 0;
        remember(tx, ty, o, 2.5f);
        dust_puff(c, 2, 16);
    }
}

// a motor at speed puts a tree or a saguaro on the ground; it grows back in a few days
void prop_knockdown(int tx, int ty, Vector2 dir) {
    int o = obj[ty][tx];
    if (!is_tree(o) && !is_cactus(o)) return;
    bool tree = is_tree(o);
    Vector2 c = {tx * TILE + 8.f, ty * TILE + 6.f};
    obj[ty][tx] = tree ? PR_STUMP : PR_CACTSTUMP;
    ost[ty][tx] = 0;
    remember(tx, ty, o, tree ? 3.f : 2.f);
    Vector2 n = Vector2Normalize(dir);
    for (int k = 0; k < 14; k++)
        part_add(PA_SQUARE, (Vector2){c.x + frange(-4, 4), c.y + frange(-8, 2)}, (Vector2){n.x * frange(40, 110) + frange(-30, 30), n.y * frange(40, 110) - frange(10, 50)}, frange(0.4f, 0.8f), frange(1.2f, 2.4f),
                 tree ? (k & 1 ? rgba(150, 110, 70, 255) : rgba(112, 82, 52, 255)) : (k & 1 ? rgba(90, 170, 80, 255) : rgba(60, 128, 64, 255)));
    dust_puff((Vector2){c.x, c.y + 6}, 4, 30);
    sfx_at(SFX_slam, c, 0.7f, tree ? 0.62f : 0.85f);
    sfx_at(SFX_wall, c, 0.6f, 0.55f);
    shake_add(3);
}

static void chop(int tx, int ty) {
    int o = obj[ty][tx];
    Vector2 c = {tx * TILE + 8.f, ty * TILE + 6.f};
    switch (o) {
    case PR_MESQUITE: inv_gain(IT_MESQUITE, 2, c); inv_gain(IT_WOOD, 1, (Vector2){c.x, c.y - 10}); break;
    case PR_PALM: inv_gain(IT_WOOD, 3, c); break;
    case PR_DEADTREE: case PR_JOSHUA: inv_gain(IT_WOOD, 2, c); break;
    case PR_CACTUS1: case PR_CACTUS2: inv_gain(IT_CACTUS, 3, c); break;
    case PR_PEAR: inv_gain(IT_PEAR, 3, c); inv_gain(IT_CACTUS, 1, (Vector2){c.x, c.y - 10}); break;
    default: inv_gain(IT_CACTUS, o == PR_YUCCA ? 1 : 2, c); break;
    }
    bool tree = is_tree(o);
    obj[ty][tx] = tree ? PR_STUMP : PR_CACTSTUMP;
    ost[ty][tx] = 0;
    remember(tx, ty, o, tree ? 3.f : 2.f);
    part_burst(c, 8, 60, 0.4f, 1.4f, tree ? rgba(150, 110, 70, 255) : rgba(90, 170, 80, 255), PA_SPARK);
    dust_puff((Vector2){c.x, c.y + 6}, 2, 18);
    sfx(SFX_wall, 0.8f, 0.7f);
    shake_add(2);
}

// What is there to work on within reach? Fills the prompt. kind: 1 skin, 2 mine, 3 chop; 0 with a prompt means "you lack the tool".
int harvest_find(char *text, int n, int *tx, int *ty, int *actor) {
    float bd = 20; int bi = -1;
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || a->state != AS_DEAD || a->faction != FA_ANIMAL || a->skinned || a->type == AT_VULTURE) continue;
        float d = vdist(a->pos, P.pos);
        if (d < bd) { bd = d; bi = i; }
    }
    if (bi >= 0) { *actor = bi; snprintf(text, n, "[Hold E] Skin the %s", animal_word(act[bi].type)); return 1; }
    int ptx = (int)floorf(P.pos.x / TILE), pty = (int)floorf(P.pos.y / TILE);
    float best = 24; int kind = -1;
    for (int y = pty - 2; y <= pty + 2; y++)
        for (int x = ptx - 2; x <= ptx + 2; x++) {
            if (x < 1 || y < 1 || x >= MAP_W - 1 || y >= MAP_H - 1) continue;
            int o = obj[y][x];
            bool ore = is_ore(o), wood = is_tree(o) || is_cactus(o);
            if (!ore && !wood) continue;
            if (wood && ((tfl[y][x] & TF_TOWN) || !inv_count(IT_AXE))) continue;
            float d = vdist((Vector2){x * TILE + 8.f, y * TILE + 10.f}, P.pos);
            if (d < best) { best = d; *tx = x; *ty = y; kind = ore ? 2 : 3; }
        }
    if (kind == 2) {
        if (!inv_count(IT_PICKAXE)) { snprintf(text, n, "Ore. You need a pickaxe"); return 0; }
        snprintf(text, n, "[Hold E] Mine the vein");
    } else if (kind == 3) {
        int o = obj[*ty][*tx];
        snprintf(text, n, "[Hold E] Cut the %s", o == PR_MESQUITE ? "mesquite" : o == PR_PALM ? "palm" : o == PR_JOSHUA ? "joshua tree" : o == PR_DEADTREE ? "dead tree" : o == PR_PEAR ? "prickly pear" : o == PR_YUCCA ? "yucca" : "cactus");
    }
    return kind < 0 ? -1 : kind;
}

float harvest_time(int kind) { return kind == 1 ? 1.1f : kind == 2 ? 1.5f : 1.4f; }

// the swing of the tool while you hold the key: a knock every beat
void harvest_tick(int kind, int tx, int ty, float useT, float dt) {
    if (kind == 1) return;
    float beat = 0.45f;
    if ((int)(useT / beat) != (int)((useT - dt) / beat)) {
        Vector2 c = {tx * TILE + 8.f, ty * TILE + 6.f};
        sfx(SFX_wall, 0.5f, kind == 2 ? 1.25f : 0.95f);
        part_burst(c, 3, 50, 0.25f, 1, kind == 2 ? rgba(170, 166, 180, 255) : rgba(160, 120, 80, 255), PA_SPARK);
        P.meleeT = 0.2f; P.meleeAng = angle_to(P.pos, c);
        P.face = c.x >= P.pos.x ? 1 : -1;
    }
}

void harvest_do(int kind, int tx, int ty, int actor) {
    if (kind == 1) { if (actor >= 0 && act[actor].on && !act[actor].skinned) skin(&act[actor]); }
    else if (kind == 2) { if (is_ore(obj[ty][tx])) mine(tx, ty); }
    else if (kind == 3) { if (is_tree(obj[ty][tx]) || is_cactus(obj[ty][tx])) chop(tx, ty); }
}

// ---------------------------------------------------------------- ore in the ground
static unsigned rhash(unsigned x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }

static bool ground_free(int x, int y) {
    if (x < 3 || y < 3 || x >= MAP_W - 3 || y >= MAP_H - 4) return false;
    if (obj[y][x] || wal[y][x] || bldAt[y][x] || ter[y][x] == T_WATER || ter[y][x] == T_ROAD) return false;
    if (tfl[y][x] & (TF_ROAD | TF_TOWN | TF_KEEP | TF_INSIDE | TF_RAIL | TF_DOOR)) return false;
    return true;
}

// Seeded by position alone, so the veins are in the same place every time the territory is built and nothing else on the map moves.
void resources_place(void) {
    nregrow = 0;
    static unsigned char taken[MAP_H][MAP_W];
    memset(taken, 0, sizeof taken);
    for (int i = 0; i < nspawn; i++)
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            int x = spawns[i].tx + dx, y = spawns[i].ty + dy;
            if (x >= 0 && y >= 0 && x < MAP_W && y < MAP_H) taken[y][x] = 1;
        }
    // Only ground you can walk to from Dry Gulch gets ore: a mesa top with no way up is no place for a seam to wink at you.
    // The Roost counts as open for this, whatever its gate is doing.
    static unsigned char reach[MAP_H][MAP_W];
    static int rq[MAP_W * MAP_H];
    memset(reach, 0, sizeof reach);
    {
        int qh = 0, qt = 0, sx = towns[TOWN_LO].x, sy = towns[TOWN_LO].y + 1;
        reach[sy][sx] = 1; rq[qt++] = sy * MAP_W + sx;
        while (qh < qt) {
            int cx = rq[qh] % MAP_W, cy = rq[qh] / MAP_W; qh++;
            static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; k++) {
                int nx = cx + DX[k], ny = cy + DY[k];
                if (nx < 1 || ny < 1 || nx >= MAP_W - 1 || ny >= MAP_H - 1 || reach[ny][nx]) continue;
                bool gate = ny == roostGateY && nx >= roostGateX && nx < roostGateX + 3;
                if (!gate && !nav_pass(nx, ny)) continue;
                reach[ny][nx] = 1; rq[qt++] = ny * MAP_W + nx;
            }
        }
    }
    // chance in 10000 per tile, and what the rock holds, by region: coal copper iron silver gold
    static const short DENS[NREG] = {8, 6, 9, 22, 10, 9, 17, 8, 21, 24, 14, 10, 8, 10, 40, 14, 12, 16, 22, 10, 18, 12, 26,
                                     14, 18, 20, 28, 12, 26, 22, 16, 18, 10, 12};
    static const unsigned char MIX[NREG][5] = {
        {50, 15, 35, 0, 0}, {55, 10, 35, 0, 0}, {45, 20, 30, 5, 0}, {30, 28, 27, 12, 3}, {20, 40, 28, 9, 3},
        {25, 30, 30, 12, 3}, {30, 30, 25, 12, 3}, {10, 35, 25, 22, 8}, {10, 28, 27, 25, 10}, {5, 25, 25, 30, 15},
        {20, 30, 25, 17, 8},
        {20, 30, 30, 15, 5}, {20, 28, 30, 15, 7}, {20, 28, 28, 16, 8}, {10, 20, 20, 30, 20}, {25, 25, 25, 15, 10}, {35, 25, 30, 8, 2},
        {30, 20, 30, 12, 8}, {10, 25, 25, 25, 15}, {30, 25, 30, 10, 5}, {15, 30, 25, 20, 10}, {30, 25, 30, 12, 3}, {5, 25, 20, 30, 20},
        {30, 15, 35, 12, 8}, {10, 30, 20, 25, 15}, {10, 35, 20, 25, 10}, {5, 20, 15, 30, 30}, {10, 30, 30, 20, 10}, {5, 25, 20, 30, 20},
        {10, 30, 20, 25, 15}, {20, 30, 25, 15, 10}, {10, 30, 25, 25, 10}, {20, 30, 30, 15, 5}, {10, 25, 25, 25, 15},
    };
    int placed = 0;
    for (int y = 4; y < MAP_H - 5; y++)
        for (int x = 4; x < MAP_W - 4; x++) {
            if (taken[y][x] || !ground_free(x, y) || !reach[y][x]) continue;
            unsigned h = rhash((unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ 0x0e5a11u);
            int reg = region_index((Vector2){x * TILE + 8.f, y * TILE + 8.f});
            int dens = DENS[reg];
            // Overland: coal and iron in the green hills, more and richer the further into the winter
            static const unsigned char OVMIX[4][5] = {{45, 10, 40, 5, 0}, {30, 15, 35, 15, 5}, {15, 15, 25, 30, 15}, {5, 10, 20, 35, 30}};
            int oz = worldCountry ? ov_zone(x, y) - Z_GREEN : 0;
            if (worldCountry) dens = 10 + oz * 5;
            // rock country and the foot of a cliff are where it shows
            bool rocky = ter[y][x] == T_ROCK || ter[y][x] == T_HARD;
            for (int dy = -2; dy <= 2 && !rocky; dy++) for (int dx = -2; dx <= 2; dx++) {
                int o = obj[y + dy][x + dx];
                if (wal[y + dy][x + dx] == W_CLIFF || o == PR_ROCK1 || o == PR_ROCK3 || o == PR_BIGROCK) { rocky = true; break; }
            }
            if (rocky) dens *= 4; else dens /= 3;
            if ((int)(h % 10000) >= dens) continue;
            // leave a way round: never wall something in
            int nb = 0;
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) nb += !nav_pass(x + dx, y + dy);
            if (nb > 3) continue;
            int r = (int)((h >> 14) % 100), k = 0;
            const unsigned char *mix = worldCountry ? OVMIX[oz] : MIX[reg];
            while (k < 4 && r >= mix[k]) { r -= mix[k]; k++; }
            obj[y][x] = (unsigned char)(PR_ORE_COAL + k);
            ost[y][x] = 0;
            placed++;
        }
    // every mine has good rock around the shaft
    for (int i = 0; i < npoi; i++) {
        if (pois[i].kind != PO_MINE) continue;
        for (int k = 0, n = 0; k < 400 && n < 9; k++) {
            unsigned h = rhash((unsigned)(i * 9176 + k * 6113 + 77));
            int x = pois[i].x + (int)(h % 25) - 12, y = pois[i].y + (int)((h >> 8) % 21) - 10;
            if (x < 4 || y < 4 || x >= MAP_W - 4 || y >= MAP_H - 5 || taken[y][x]) continue;
            if (obj[y][x] || wal[y][x] || bldAt[y][x] || ter[y][x] == T_WATER || (tfl[y][x] & (TF_ROAD | TF_INSIDE | TF_RAIL | TF_DOOR))) continue;
            int nb = 0;
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) nb += !nav_pass(x + dx, y + dy);
            if (nb > 2) continue;
            obj[y][x] = (unsigned char)((h >> 20) % 10 < 5 ? PR_ORE_SILVER : (h >> 20) % 10 < 7 ? PR_ORE_GOLD : PR_ORE_COPPER);
            n++; placed++;
        }
    }
    TraceLog(LOG_INFO, "ORE: %d veins placed", placed);
}

// ---------------------------------------------------------------- the herds
// Game comes and goes around you: a few animals to a view, by country, gone when you ride on.
void wild_update(float dt) {
    static float tmr;
    tmr -= dt;
    if (tmr > 0) return;
    tmr = 1.5f;
    int near = 0, bunches = 0;
    unsigned seen[8] = {0};
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || !a->wild) continue;
        float d = vdist(a->pos, P.pos);
        if (d > 1050 || (a->state == AS_DEAD && d > 700)) { a->on = false; continue; }
        if (a->state == AS_DEAD) continue;
        near++;
        if (!(seen[a->wild >> 5] & (1u << (a->wild & 31)))) { seen[a->wild >> 5] |= 1u << (a->wild & 31); bunches++; }
    }
    bool night = G.clock < 5.5f || G.clock > 20.5f;
    if (bunches >= (night ? 3 : 6) || near >= 24 || P.inside || town_at(P.pos) >= 0) return;
    if (rand() % 100 >= (bunches < 3 ? 75 : 35)) return;
    // somewhere out of sight, on open ground, away from towns and camps
    float ang = frange(0, 6.2832f), r = frange(430, 640);
    Vector2 c = {P.pos.x + cosf(ang) * r * 1.25f, P.pos.y + sinf(ang) * r};
    int tx = (int)(c.x / TILE), ty = (int)(c.y / TILE);
    if (!ground_free(tx, ty) || on_screen(c, 60) || ter[ty][tx] == T_CAVE) return;
    for (int i = 0; i < npoi; i++) if (hypotf(pois[i].x - tx, pois[i].y - ty) < 26 && pois[i].kind != PO_REST && pois[i].kind != PO_OASIS && pois[i].kind != PO_HORSES) return;
    for (int i = TOWN_LO; i < TOWN_HI; i++) if (hypotf(towns[i].x - tx, towns[i].y - ty) < towns[i].r + 14) return;
    int reg = region_index(c);
    if (worldCountry) {   // Overland: hares and boar down in the woods, wolf packs and bears up in the snow
        int z = ov_zone(tx, ty);
        static const short OT[4][4] = {{AT_RABBIT, AT_BOAR, AT_RABBIT, AT_BEAR}, {AT_RABBIT, AT_WOLF, AT_BOAR, AT_BEAR}, {AT_RABBIT, AT_WOLF, AT_WOLF, AT_BEAR}, {AT_WOLF, AT_WOLF, AT_BEAR, AT_RABBIT}};
        int type = OT[z - Z_GREEN][rand() % 4];
        int n = type == AT_WOLF ? irange(3, 5) : type == AT_BOAR ? irange(1, 3) : type == AT_RABBIT ? irange(1, 2) : 1;
        static unsigned char bunchO;
        bunchO = (unsigned char)(bunchO % 250 + 1);
        for (int j = 0; j < n; j++) {
            Vector2 p = find_free((Vector2){c.x + frange(-46, 46), c.y + frange(-34, 34)}, 40);
            if (on_screen(p, 30) || !ground_free((int)(p.x / TILE), (int)(p.y / TILE))) continue;
            int ai = actor_spawn(type, p);
            if (ai < 0) return;
            Actor *a = &act[ai];
            a->wild = bunchO; a->home = p; a->seed = (unsigned)rand(); a->face = rand() & 1 ? 1 : -1;
            a->state = AS_IDLE; a->stT = frange(0.5f, 4);
        }
        return;
    }
    // rabbit pronghorn boar bison bear, out of 100
    static const unsigned char MIX[NREG][5] = {
        {34, 38, 12, 16, 0}, {26, 36, 8, 30, 0}, {34, 36, 14, 12, 4}, {26, 28, 20, 4, 22}, {50, 14, 34, 0, 2},
        {30, 30, 26, 12, 2}, {30, 32, 18, 8, 12}, {52, 12, 34, 0, 2}, {44, 6, 34, 0, 16}, {40, 8, 30, 0, 22},
        {42, 20, 34, 0, 4},
        {70, 10, 20, 0, 0}, {80, 0, 20, 0, 0}, {60, 20, 20, 0, 0}, {100, 0, 0, 0, 0}, {30, 30, 10, 20, 10}, {25, 30, 10, 20, 15},
        {20, 20, 15, 10, 35}, {25, 15, 20, 10, 30}, {30, 25, 10, 15, 20}, {40, 20, 30, 0, 10}, {45, 25, 25, 5, 0}, {35, 10, 25, 0, 30},
        {20, 35, 10, 5, 30}, {35, 25, 20, 0, 20}, {45, 25, 20, 0, 10}, {50, 20, 25, 0, 5}, {45, 30, 20, 0, 5}, {50, 20, 25, 0, 5},
        {45, 25, 25, 0, 5}, {40, 35, 20, 0, 5}, {50, 25, 20, 0, 5}, {70, 10, 20, 0, 0}, {75, 10, 15, 0, 0},
    };
    static const short TYPE[5] = {AT_RABBIT, AT_PRONGHORN, AT_BOAR, AT_BISON, AT_BEAR};
    int k = 0, roll = rand() % 100;
    while (k < 4 && roll >= MIX[reg][k]) { roll -= MIX[reg][k]; k++; }
    int type = TYPE[k], n = type == AT_PRONGHORN ? irange(3, 5) : type == AT_BISON ? irange(2, 4) : type == AT_BOAR ? irange(1, 3) : type == AT_RABBIT ? irange(1, 2) : 1;
    static unsigned char bunch;
    bunch = (unsigned char)(bunch % 250 + 1);
    for (int j = 0; j < n; j++) {
        Vector2 p = find_free((Vector2){c.x + frange(-46, 46), c.y + frange(-34, 34)}, 40);
        if (on_screen(p, 30) || !ground_free((int)(p.x / TILE), (int)(p.y / TILE))) continue;
        int ai = actor_spawn(type, p);
        if (ai < 0) return;
        Actor *a = &act[ai];
        a->wild = bunch; a->home = p; a->seed = (unsigned)rand(); a->face = rand() & 1 ? 1 : -1;
        a->state = AS_IDLE; a->stT = frange(0.5f, 4);
    }
}
