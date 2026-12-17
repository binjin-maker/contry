#include "game.h"

Bullet bul[MAX_BUL];
Pickup pick[MAX_PICK];
void coach_holdup(Vehicle *v);

const WeaponDef WDEF[WP_COUNT] = {
    [WP_RUSTY] = {"Rusty Revolver", "It shoots. Mostly.", WC_PISTOL, AM_PISTOL, 6, 1, 0, WS_REV1, SFX_shot_light, 0, 14, 0, 2.6f, 1.5f, 0.085f, 250, 520, 0, 0},
    [WP_CATTLEMAN] = {"Cattleman", "A working man's six-gun.", WC_PISTOL, AM_PISTOL, 6, 1, 1, WS_REV2, SFX_shot_mid, 0, 19, 45, 3.0f, 1.3f, 0.07f, 270, 540, 0, ST_G | ST_C | ST_L | ST_P | ST_F},
    [WP_SCHOFIELD] = {"Schofield", "Top-break. Reloads in a blink.", WC_PISTOL, AM_PISTOL, 6, 1, 2, WS_REV3, SFX_shot_mid2, 0, 25, 170, 3.3f, 0.9f, 0.06f, 290, 560, 0, ST_C | ST_L | ST_F | ST_N},
    [WP_PEACEMAKER] = {"Peacemaker", "The gun that won the West.", WC_PISTOL, AM_PISTOL, 6, 1, 3, WS_REV4, SFX_shot_heavy, 0, 34, 430, 3.4f, 1.2f, 0.05f, 300, 580, 0, ST_N | ST_P},
    [WP_MAUSER] = {"Broomhandle", "Ten shots, fast as you can pull.", WC_PISTOL, AM_PISTOL, 10, 1, 3, WS_MAUSER, SFX_shot_smg, 0, 21, 700, 6.5f, 1.5f, 0.08f, 280, 600, 0, ST_N | ST_X},
    [WP_GOLDEN] = {"Golden Peacemaker", "Tom Holt's own. It remembers.", WC_PISTOL, AM_PISTOL, 6, 1, 4, WS_REVGOLD, SFX_shot_gold, 0, 48, 0, 4.0f, 0.9f, 0.03f, 320, 620, WF_UNIQUE, 0},
    [WP_SAWED] = {"Sawed-Off", "Two barrels of bad news.", WC_SHOTGUN, AM_SHELL, 2, 6, 1, WS_SAWED, SFX_shotgun, 0, 10, 110, 2.2f, 1.5f, 0.30f, 130, 460, 0, ST_P | ST_X},
    [WP_VARMINT] = {"Varmint Rifle", "Light and quick.", WC_RIFLE, AM_RIFLE, 8, 1, 1, WS_VARMINT, SFX_shot_light2, 1, 23, 70, 2.2f, 1.8f, 0.03f, 380, 640, 0, ST_G | ST_C},
    [WP_REPEATER] = {"Lever Repeater", "Twelve rounds of rapid argument.", WC_RIFLE, AM_RIFLE, 12, 1, 2, WS_REPEATER, SFX_shot_lever, 1, 30, 260, 2.8f, 2.0f, 0.03f, 400, 660, 0, ST_C | ST_L | ST_P | ST_N},
    [WP_BOLT] = {"Bolt-Action", "Hits like a mule.", WC_RIFLE, AM_RIFLE, 5, 1, 3, WS_BOLT, SFX_shot_bolt, 1, 64, 540, 1.15f, 2.0f, 0.012f, 470, 760, 0, ST_N | ST_F},
    [WP_BUFFALO] = {"Buffalo Rifle", "One shot. Make it count.", WC_RIFLE, AM_RIFLE, 1, 1, 3, WS_BUFFALO, SFX_cannon, 1, 130, 820, 0.7f, 1.2f, 0.008f, 520, 820, WF_PIERCE, ST_N | ST_B},
    [WP_LONGTOM] = {"Long Tom", "Scoped. Reaches across the valley.", WC_RIFLE, AM_RIFLE, 5, 1, 4, WS_SCOPED, SFX_shot_sniper, 1, 95, 1150, 0.95f, 2.2f, 0.003f, 640, 900, 0, ST_X | ST_B},
    [WP_DOUBLE] = {"Double-Barrel", "Clears a doorway.", WC_SHOTGUN, AM_SHELL, 2, 7, 1, WS_DOUBLE, SFX_shotgun_dbl, 1, 12, 95, 2.0f, 1.6f, 0.22f, 170, 480, 0, ST_G | ST_C | ST_L},
    [WP_PUMP] = {"Pump Shotgun", "Five shells, no waiting.", WC_SHOTGUN, AM_SHELL, 5, 7, 2, WS_PUMP, SFX_shotgun2, 1, 12, 390, 1.5f, 2.3f, 0.19f, 185, 500, 0, ST_N | ST_P},
    [WP_KNIFE] = {"Throwing Knives", "Quiet work.", WC_THROW, AM_NONE, 0, 1, 1, WS_KNIFE, SFX_swing, 2, 45, 4, 2, 0, 0.02f, 220, 330, 0, 0},
    [WP_DYNAMITE] = {"Dynamite", "Opens vaults. And everything else.", WC_THROW, AM_NONE, 0, 1, 2, WS_DYNAMITE, SFX_swing, 2, 130, 18, 1.4f, 0, 0, 200, 0, 0, 0},
    [WP_LASSO] = {"Lasso", "Bring 'em back alive.", WC_LASSO, AM_NONE, 0, 1, 0, WS_LASSO, SFX_swing2, 2, 0, 0, 1, 0, 0, 118, 0, 0, 0},
    [WP_GATLING] = {"Gatling Gun", "", WC_GATLING, AM_NONE, 99, 1, 4, WS_GATLING, SFX_shot_gatling, 0, 15, 0, 11, 0, 0.09f, 400, 640, WF_CRANK, 0},
    [WP_DERRINGER] = {"Derringer", "Two shots from a vest pocket.", WC_PISTOL, AM_PISTOL, 2, 1, 1, WS_DERRINGER, SFX_shot_tiny, 0, 32, 25, 3.0f, 1.1f, 0.09f, 150, 480, 0, ST_G | ST_C | ST_P},
    [WP_PEPPERBOX] = {"Pepperbox", "Five barrels. None of them aim.", WC_PISTOL, AM_PISTOL, 5, 1, 1, WS_PEPPERBOX, SFX_shot_tiny, 0, 12, 40, 5.5f, 1.3f, 0.14f, 190, 500, 0, ST_G | ST_P},
    [WP_NAVY] = {"Navy Revolver", "Cap and ball. Slow to load, true.", WC_PISTOL, AM_PISTOL, 6, 1, 1, WS_NAVY, SFX_shot_navy, 0, 22, 70, 2.8f, 1.9f, 0.04f, 290, 550, 0, ST_G | ST_C | ST_F},
    [WP_VOLCANIC] = {"Volcanic Pistol", "Lever pistol. Eight quick ones.", WC_PISTOL, AM_PISTOL, 8, 1, 2, WS_VOLCANIC, SFX_shot_navy, 0, 19, 190, 4.4f, 1.4f, 0.07f, 260, 540, 0, ST_C | ST_L},
    [WP_DRAGOON] = {"Dragoon", "A horse pistol. Kicks like one.", WC_PISTOL, AM_PISTOL, 6, 1, 2, WS_DRAGOON, SFX_shot_dragoon, 0, 40, 260, 1.9f, 2.3f, 0.06f, 300, 580, 0, ST_C | ST_F | ST_N},
    [WP_MARESLEG] = {"Mare's Leg", "A cut-down rifle on your hip.", WC_RIFLE, AM_RIFLE, 6, 1, 2, WS_MARESLEG, SFX_shot_carbine, 0, 32, 300, 2.3f, 1.8f, 0.035f, 360, 640, 0, ST_C | ST_P | ST_B},
    [WP_LEMAT] = {"LeMat", "Nine in the wheel.", WC_PISTOL, AM_PISTOL, 9, 1, 3, WS_LEMAT, SFX_shot_mid2, 0, 30, 400, 3.3f, 1.7f, 0.055f, 290, 570, 0, ST_N | ST_P},
    [WP_HANDCANNON] = {"Hand Cannon", "Two bores you could lose a thumb in.", WC_PISTOL, AM_PISTOL, 2, 1, 3, WS_HANDCANNON, SFX_shot_handcannon, 0, 75, 560, 1.6f, 1.7f, 0.05f, 240, 600, WF_PIERCE, ST_P | ST_X},
    [WP_TWIN] = {"Twin Colts", "One in each hand.", WC_PISTOL, AM_PISTOL, 12, 1, 3, WS_TWIN, SFX_shot_twin, 0, 22, 820, 6.4f, 2.0f, 0.10f, 260, 560, WF_DUAL, ST_N | ST_X},
    [WP_LUGER] = {"Parabellum", "Straight off a ship from Hamburg.", WC_PISTOL, AM_PISTOL, 8, 1, 4, WS_LUGER, SFX_shot_luger, 0, 27, 980, 6.0f, 1.0f, 0.05f, 300, 640, 0, ST_X},
    [WP_SQUIRREL] = {"Squirrel Rifle", "Grandpa's muzzle-loader.", WC_RIFLE, AM_RIFLE, 1, 1, 1, WS_SQUIRREL, SFX_shot_single, 1, 58, 40, 0.8f, 1.9f, 0.012f, 430, 700, 0, ST_G | ST_B},
    [WP_TRAPDOOR] = {"Trapdoor", "Army single-shot. Honest work.", WC_RIFLE, AM_RIFLE, 1, 1, 1, WS_TRAPDOOR, SFX_shot_single, 1, 62, 110, 1.0f, 1.2f, 0.012f, 450, 740, 0, ST_G | ST_C | ST_F},
    [WP_CARBINE] = {"Saddle Carbine", "Short, handy, ten rounds.", WC_RIFLE, AM_RIFLE, 10, 1, 2, WS_CARBINE, SFX_shot_carbine, 1, 26, 190, 3.2f, 1.8f, 0.04f, 340, 640, 0, ST_C | ST_L | ST_F},
    [WP_HENRY] = {"Henry", "Load on Sunday, shoot all week.", WC_RIFLE, AM_RIFLE, 16, 1, 2, WS_HENRY, SFX_shot_henry, 1, 28, 330, 3.0f, 2.2f, 0.03f, 400, 660, 0, ST_C | ST_L | ST_N},
    [WP_SHARPS] = {"Sharps", "Big fifty. Drops what it touches.", WC_RIFLE, AM_RIFLE, 1, 1, 2, WS_SHARPS, SFX_shot_sharps, 1, 100, 400, 0.85f, 1.0f, 0.008f, 520, 800, WF_PIERCE, ST_N | ST_F | ST_B},
    [WP_EVANS] = {"Evans Repeater", "Twenty-eight in the stock.", WC_RIFLE, AM_RIFLE, 28, 1, 3, WS_EVANS, SFX_shot_henry, 1, 23, 600, 3.6f, 3.4f, 0.035f, 380, 650, 0, ST_N},
    [WP_AUTOLOADER] = {"Autoloader", "Fires as fast as you can squeeze.", WC_RIFLE, AM_RIFLE, 5, 1, 4, WS_AUTOLOADER, SFX_shot_auto, 1, 50, 1350, 3.2f, 1.6f, 0.02f, 480, 780, 0, ST_X},
    [WP_ELEPHANT] = {"Elephant Gun", "Goes through two men and a door.", WC_RIFLE, AM_RIFLE, 2, 1, 4, WS_ELEPHANT, SFX_shot_elephant, 1, 170, 1700, 1.2f, 2.2f, 0.01f, 480, 820, WF_PUNCH, ST_X | ST_B},
    [WP_MG] = {"Potato Digger", "Belt-fed. Heavy as sin.", WC_RIFLE, AM_RIFLE, 60, 1, 4, WS_MG, SFX_shot_mg, 1, 24, 2600, 9.5f, 3.6f, 0.08f, 400, 700, WF_HEAVY, ST_X},
    [WP_BLUNDERBUSS] = {"Blunderbuss", "Loads with anything. Hits everything.", WC_SHOTGUN, AM_SHELL, 1, 12, 1, WS_BLUNDERBUSS, SFX_shotgun_big, 1, 9, 50, 1.0f, 2.0f, 0.42f, 110, 420, 0, ST_G | ST_P | ST_B},
    [WP_LEVERSG] = {"Lever Shotgun", "Five shells on a lever.", WC_SHOTGUN, AM_SHELL, 5, 7, 3, WS_LEVERSG, SFX_shotgun_lever, 1, 13, 500, 2.3f, 2.2f, 0.20f, 185, 500, 0, ST_N | ST_P},
    [WP_GOOSE] = {"Goose Gun", "Ten gauge. Reaches out.", WC_SHOTGUN, AM_SHELL, 1, 13, 3, WS_GOOSE, SFX_shotgun_big, 1, 13, 650, 0.9f, 1.9f, 0.13f, 240, 540, 0, ST_N | ST_B},
    [WP_HUMPBACK] = {"Humpback", "Self-loading. Five as fast as you like.", WC_SHOTGUN, AM_SHELL, 5, 7, 4, WS_HUMPBACK, SFX_shotgun_auto, 1, 12, 920, 3.2f, 2.2f, 0.19f, 185, 500, 0, ST_X},
    [WP_WEASEL] = {"The Weasel", "Pete's four-barrel. Always one left.", WC_PISTOL, AM_PISTOL, 4, 1, 1, WS_WEASEL, SFX_shot_tiny, 0, 26, 0, 3.6f, 1.2f, 0.07f, 190, 520, WF_UNIQUE, 0},
    [WP_TORMENTA] = {"La Tormenta", "Dolores's dragoon. Loud as she was.", WC_PISTOL, AM_PISTOL, 6, 1, 2, WS_TORMENTA, SFX_shot_dragoon, 0, 44, 0, 2.4f, 1.8f, 0.05f, 310, 600, WF_UNIQUE, 0},
    [WP_HOWLER] = {"The Howler", "Mad Dog's three-barrel.", WC_SHOTGUN, AM_SHELL, 3, 7, 3, WS_HOWLER, SFX_shotgun_big, 0, 11, 0, 2.6f, 1.5f, 0.30f, 140, 470, WF_UNIQUE, 0},
    [WP_GOODWORD] = {"The Good Word", "The Preacher's rifle. Chapter and verse.", WC_RIFLE, AM_RIFLE, 5, 1, 4, WS_GOODWORD, SFX_shot_sharps, 1, 84, 0, 1.5f, 1.8f, 0.006f, 560, 860, WF_UNIQUE | WF_PIERCE, 0},
    [WP_SWEEPER] = {"Street Sweeper", "Iron Ike's pump. Seven shells.", WC_SHOTGUN, AM_SHELL, 7, 8, 4, WS_SWEEPER, SFX_shotgun2, 1, 13, 0, 2.2f, 2.4f, 0.19f, 190, 500, WF_UNIQUE, 0},
    [WP_GEMELAS] = {"Las Gemelas", "Rosa's twins. They never jam.", WC_PISTOL, AM_PISTOL, 12, 1, 4, WS_GEMELAS, SFX_shot_twin, 0, 25, 0, 7.2f, 1.8f, 0.08f, 280, 600, WF_UNIQUE | WF_DUAL, 0},
    [WP_COLONEL] = {"The Colonel", "Crane's own. Gold where it shows.", WC_RIFLE, AM_RIFLE, 8, 1, 4, WS_COLONEL, SFX_shot_auto, 1, 56, 0, 3.6f, 1.5f, 0.015f, 500, 800, WF_UNIQUE, 0},
    // full auto: hold the trigger
    [WP_GATPISTOL] = {"Gatling Pistol", "Four barrels and a crank. A madman out in Perdition makes them.", WC_PISTOL, AM_PISTOL, 24, 1, 2, WS_GATPISTOL, SFX_shot_smg, 0, 13, 520, 10, 2.0f, 0.13f, 250, 540, WF_CRANK, ST_P | ST_X},
    [WP_SCHNELL] = {"Schnellfeuer", "A Broomhandle with the selector filed loose. Hang on.", WC_PISTOL, AM_PISTOL, 20, 1, 4, WS_SCHNELL, SFX_shot_machpistol, 0, 15, 1450, 14, 1.7f, 0.12f, 270, 580, 0, ST_X},
    [WP_BERGMANN] = {"Bergmann", "Thirty-two in a snail drum. Pistol rounds.", WC_RIFLE, AM_PISTOL, 32, 1, 3, WS_BERGMANN, SFX_shot_drum, 1, 20, 1150, 9, 2.4f, 0.07f, 320, 620, 0, ST_P | ST_X},
    [WP_TYPEWRITER] = {"Typewriter", "Fifty in the drum. Types fast, never edits.", WC_RIFLE, AM_PISTOL, 50, 1, 4, WS_TYPEWRITER, SFX_shot_drum, 1, 19, 2300, 12.5f, 3.0f, 0.085f, 320, 620, 0, ST_X},
    [WP_PEROSA] = {"Twin Perosa", "Two barrels, two magazines, one long burst.", WC_RIFLE, AM_PISTOL, 50, 1, 4, WS_PEROSA, SFX_shot_machpistol, 1, 11, 1900, 20, 2.6f, 0.12f, 280, 600, 0, ST_X},
    [WP_GARDNER] = {"Gardner Gun", "Two barrels and a crank. Turn it like a coffee mill.", WC_RIFLE, AM_RIFLE, 40, 1, 2, WS_GARDNER, SFX_shot_gatling, 1, 20, 900, 7, 3.4f, 0.08f, 380, 660, WF_HEAVY | WF_CRANK, ST_P | ST_X},
    [WP_MADSEN] = {"Madsen", "Danish light machine gun. Light, the man said.", WC_RIFLE, AM_RIFLE, 30, 1, 3, WS_MADSEN, SFX_shot_lmg, 1, 28, 1650, 8, 2.6f, 0.05f, 420, 720, 0, ST_X},
    [WP_LEWIS] = {"Lewis Gun", "Forty-seven rounds in a pan on top.", WC_RIFLE, AM_RIFLE, 47, 1, 4, WS_LEWIS, SFX_shot_lmg, 1, 26, 2600, 9.5f, 3.2f, 0.06f, 420, 720, WF_HEAVY, ST_X},
    [WP_MAXIM] = {"Maxim Gun", "A hundred-round belt. The devil's paintbrush.", WC_RIFLE, AM_RIFLE, 100, 1, 4, WS_MAXIM, SFX_shot_maxim, 1, 30, 3900, 10, 4.5f, 0.06f, 440, 740, WF_HEAVY, ST_X},
    [WP_CAMEL] = {"Camel Gatling", "Six barrels off a cavalry mount. Crank and pray.", WC_RIFLE, AM_RIFLE, 120, 1, 4, WS_CAMEL, SFX_shot_gatling, 1, 22, 4800, 15, 5.0f, 0.10f, 400, 680, WF_HEAVY | WF_CRANK, ST_X},
    [WP_DRUMSG] = {"Drum Shotgun", "Twelve shells in a drum. Fires till it's dry.", WC_SHOTGUN, AM_SHELL, 12, 7, 4, WS_DRUMSG, SFX_shotgun_drum, 1, 11, 2800, 5, 3.2f, 0.20f, 185, 500, 0, ST_X},
    [WP_BRIMSTONE] = {"Brimstone Minigun", "Six barrels on a clockwork motor. Every round goes bang.", WC_RIFLE, AM_BOOM, 150, 1, 4, WS_BRIMSTONE, SFX_shot_maxim, 1, 12, 6500, 16, 5.5f, 0.11f, 220, 430, WF_HEAVY | WF_CRANK | WF_BOOM, ST_X},
    [WP_MINIGUN] = {"Minigun", "Six barrels on a clockwork motor, plain lead. Eats a belt in a breath.", WC_RIFLE, AM_RIFLE, 200, 1, 4, WS_MINIGUN, SFX_shot_maxim, 1, 17, 5200, 20, 6.0f, 0.10f, 380, 700, WF_HEAVY | WF_CRANK, ST_X},
    // pipe guns: cheap, crude, they get the job done most days
    [WP_PIPEREV] = {"Pipe Revolver", "A length of pipe and a wheel off a dead gun. It mostly fires.", WC_PISTOL, AM_PISTOL, 5, 1, 0, WS_PIPEREV, SFX_shot_tiny, 0, 17, 18, 2.6f, 1.9f, 0.10f, 230, 500, WF_JAM, ST_ALL},
    [WP_PIPERIFLE] = {"Pipe Rifle", "Pipe, a plank and a spring. Full auto, after a fashion.", WC_RIFLE, AM_PISTOL, 24, 1, 1, WS_PIPERIFLE, SFX_shot_machpistol, 1, 12, 140, 8.5f, 2.6f, 0.12f, 270, 560, WF_JAM, ST_P},
    // 1.13.0: the North sells what the money up there can buy; the Back Country keeps its own odd old pieces
    [WP_OFFICER] = {"Officer's Revolver", "Double action and a break-top. Six fast, and six more just as fast.", WC_PISTOL, AM_PISTOL, 6, 1, 3, WS_OFFICER, SFX_shot_twin, 0, 40, 900, 4.6f, 0.8f, 0.035f, 320, 640, 0, ST_N},
    [WP_M95] = {"Model '95", "Box magazine and smokeless powder. Hits like a freight car.", WC_RIFLE, AM_RIFLE, 10, 1, 4, WS_M95, SFX_shot_lever, 1, 58, 1150, 2.6f, 2.0f, 0.012f, 520, 820, 0, ST_N},
    [WP_EXPRESSRIF] = {"Express Rifle", "Two barrels of grizzly medicine. Northern money buys it.", WC_RIFLE, AM_RIFLE, 2, 1, 4, WS_EXPRESSRIF, SFX_shot_elephant, 1, 150, 1400, 2.2f, 2.4f, 0.008f, 520, 840, WF_PIERCE, ST_N},
    [WP_TRENCH] = {"Trench Pump", "Six shells and a heat shield. Hold the trigger and work the slide.", WC_SHOTGUN, AM_SHELL, 6, 8, 4, WS_TRENCH, SFX_shotgun2, 1, 13, 1250, 2.8f, 2.2f, 0.21f, 190, 520, 0, ST_N},
    [WP_HUNTER] = {"Creedmoor", "Target rifle with a brass telescope. Reaches past anything else sold.", WC_RIFLE, AM_RIFLE, 5, 1, 4, WS_HUNTER, SFX_shot_sniper, 1, 120, 1600, 1.0f, 2.2f, 0.002f, 720, 960, WF_PIERCE, ST_N},
    [WP_KENTUCKY] = {"Kentucky Rifle", "Patched ball and a flint. Slow to load, true as a plumb line.", WC_RIFLE, AM_RIFLE, 1, 1, 3, WS_KENTUCKY, SFX_shot_single, 1, 115, 380, 0.6f, 2.8f, 0.002f, 680, 820, WF_PIERCE, ST_B},
    [WP_PUNT] = {"Punt Gun", "A duck gun meant to be bolted to a boat. Throws a fistful of shot.", WC_SHOTGUN, AM_SHELL, 1, 18, 4, WS_PUNT, SFX_shotgun_big, 1, 13, 950, 0.6f, 2.8f, 0.30f, 230, 520, WF_HEAVY, ST_B},
    [WP_CROSSBOW] = {"Crossbow", "Quiet as a thought. Nobody hears where it came from.", WC_RIFLE, AM_RIFLE, 1, 1, 3, WS_CROSSBOW, SFX_bow, 1, 90, 520, 0.9f, 1.3f, 0.004f, 440, 460, WF_PIERCE | WF_QUIET, ST_B},
    [WP_DUCKFOOT] = {"Duck's Foot", "Four barrels splayed like a duck's foot. Made for a crowd.", WC_PISTOL, AM_PISTOL, 1, 4, 3, WS_DUCKFOOT, SFX_shotgun_dbl, 0, 30, 480, 1.0f, 1.6f, 0.32f, 220, 560, 0, ST_B},
    [WP_HOWDAH] = {"Howdah Pistol", "Two rifle barrels cut down to a pistol. For when the bear is close.", WC_PISTOL, AM_RIFLE, 2, 1, 3, WS_HOWDAH, SFX_shot_handcannon, 0, 88, 640, 3.0f, 1.6f, 0.03f, 280, 640, WF_PIERCE, ST_B},
    [WP_SIDEWINDER] = {"The Sidewinder", "Sidewinder Sal's nickel carbine. Fast and mean.", WC_RIFLE, AM_RIFLE, 14, 1, 4, WS_SIDEWINDER, SFX_shot_carbine, 1, 48, 0, 4.0f, 1.8f, 0.02f, 460, 760, WF_UNIQUE, 0},
    [WP_LAMPLIGHTER] = {"The Lamplighter", "Lantern Jack's short shotgun. Four shells, worn on the hip.", WC_SHOTGUN, AM_SHELL, 4, 8, 4, WS_LAMPLIGHTER, SFX_shotgun2, 0, 14, 0, 2.4f, 1.5f, 0.28f, 160, 480, WF_UNIQUE, 0},
    [WP_CORLISS] = {"Corliss Special", "The best gunsmith in the mountains built it for himself.", WC_RIFLE, AM_RIFLE, 6, 1, 5, WS_CORLISS, SFX_shot_sniper, 1, 130, 0, 1.4f, 2.0f, 0.002f, 740, 980, WF_UNIQUE | WF_PIERCE, 0},
    [WP_HAMMER] = {"Hellgate Hammer", "Big Jim's fifty-caliber revolver. One hit, one man.", WC_PISTOL, AM_PISTOL, 5, 1, 4, WS_HAMMER, SFX_shot_handcannon, 0, 95, 0, 2.2f, 1.4f, 0.03f, 300, 660, WF_UNIQUE | WF_PIERCE, 0},
    [WP_BARON] = {"The Baron", "Cornelius Ashby's gold-chased Winchester. Never fired in anger, until you.", WC_RIFLE, AM_RIFLE, 16, 1, 5, WS_BARON, SFX_shot_lever, 1, 66, 0, 4.6f, 1.8f, 0.012f, 560, 860, WF_UNIQUE, 0},
    [WP_DUTCHMAN] = {"The Dutchman", "Dutch Haskell's ten-gauge, cut down for close work in a mine.", WC_SHOTGUN, AM_SHELL, 2, 10, 5, WS_SAWED, SFX_shotgun_dbl, 0, 15, 0, 2.3f, 1.3f, 0.26f, 170, 480, WF_UNIQUE, 0},
    [WP_HUSH] = {"Hush", "Silent Mary Kettle's carbine. Nobody ever heard it go off.", WC_RIFLE, AM_RIFLE, 10, 1, 5, WS_CARBINE, SFX_shot_carbine, 1, 62, 0, 2.8f, 1.6f, 0.01f, 560, 820, WF_UNIQUE | WF_QUIET, 0},
    [WP_CONDOR] = {"The Condor", "Ezra Vane's scoped Sharps. From Shiva Temple he could reach either rim.", WC_RIFLE, AM_RIFLE, 2, 1, 5, WS_SCOPED, SFX_shot_sniper, 1, 150, 0, 1.1f, 1.7f, 0.002f, 740, 980, WF_UNIQUE | WF_PIERCE, 0},
    [WP_VIPER] = {"Viper's Kiss", "Sand Viper Lou's pepperbox. Six barrels, and she filed every one true.", WC_PISTOL, AM_PISTOL, 6, 1, 4, WS_PEPPERBOX, SFX_shot_light2, 0, 32, 0, 5.8f, 1.6f, 0.06f, 250, 560, WF_UNIQUE, 0},
    [WP_THOMPSON] = {"Thompson", "Nickel and walnut, a thirty-round stick and a finned barrel. The law's own submachine gun: hits hard, fires fast, and costs what a county pays a sheriff in a year.", WC_RIFLE, AM_PISTOL, 30, 1, 5, WS_THOMPSON, SFX_shot_smg, 1, 27, 4200, 14, 2.0f, 0.05f, 360, 700, WF_LAWFUL, 0},
    [WP_FROSTBITE] = {"Frostbite", "A lever rifle with its stock wrapped in white canvas and the action packed with goose grease so it won't freeze. Overland's working gun.", WC_RIFLE, AM_RIFLE, 12, 1, 4, WS_FROSTBITE, SFX_shot_lever, 1, 38, 950, 3.6f, 2.0f, 0.02f, 460, 740, WF_OVERLAND, 0},
    [WP_KLONDIKE] = {"Klondike Carbine", "Short enough to fire from a sled, brass enough to shine in the snow.", WC_RIFLE, AM_RIFLE, 8, 1, 4, WS_KLONDIKE, SFX_shot_carbine, 1, 34, 700, 4.0f, 1.6f, 0.03f, 380, 680, WF_OVERLAND, 0},
    [WP_WHITEOUT] = {"Whiteout", "A long bolt rifle painted white, scope and all, for shooting across a frozen lake at a man who never sees you.", WC_RIFLE, AM_RIFLE, 5, 1, 5, WS_WHITEOUT, SFX_shot_sharps, 1, 110, 2400, 1.1f, 2.4f, 0.005f, 640, 900, WF_PIERCE | WF_OVERLAND, 0},
    [WP_MUSHER] = {"Musher", "A heavy forty-five with a bone grip and a trigger guard you can get a mitten into.", WC_PISTOL, AM_PISTOL, 6, 1, 4, WS_MUSHER, SFX_shot_dragoon, 0, 44, 640, 2.4f, 2.0f, 0.05f, 320, 600, WF_OVERLAND, 0},
    [WP_TRAPPER] = {"Trapper's Ten", "A double ten-gauge with a strip of wolf fur round the forestock. For wolves, and whatever else comes out of the trees.", WC_SHOTGUN, AM_SHELL, 2, 9, 4, WS_TRAPPER, SFX_shotgun_dbl, 1, 14, 520, 2.2f, 1.8f, 0.2f, 190, 500, WF_OVERLAND, 0},
    [WP_AVALANCHE] = {"Avalanche", "A belt-fed gun painted white for the fort's sled patrols. Eighty rounds, and heavy as a stove.", WC_RIFLE, AM_RIFLE, 80, 1, 5, WS_AVALANCHE, SFX_shot_maxim, 1, 30, 4400, 11, 4.0f, 0.06f, 440, 740, WF_HEAVY | WF_OVERLAND, 0},
    [WP_AURORA] = {"Aurora", "Blued steel inlaid with green and gold, like the lights over the icefields. Fast, far, and clean through. The lawful towns' finest.", WC_RIFLE, AM_RIFLE, 15, 1, 5, WS_AURORA, SFX_shot_lmg, 1, 58, 6900, 6.0f, 2.2f, 0.015f, 620, 960, WF_PIERCE | WF_LAWFUL | WF_OVERLAND, 0},
    [WP_POLARBEAR] = {"Polar Bear", "A double .577 built for the white bears up on the ice. Two shots, and either one will do.", WC_RIFLE, AM_RIFLE, 2, 1, 5, WS_POLARBEAR, SFX_shot_elephant, 1, 190, 2600, 1.0f, 2.6f, 0.008f, 540, 860, WF_PUNCH | WF_OVERLAND, 0},
    [WP_DEGREASER] = {"Degreaser", "Silver with gold inlay over a black stock and grip, the North's fanciest piece. Near as quick as a Thompson, reaches past anything, and every round goes clean through.", WC_RIFLE, AM_RIFLE, 20, 1, 5, WS_DEGREASER, SFX_shot_lmg, 1, 46, 7800, 11, 2.6f, 0.025f, 600, 980, WF_PUNCH | WF_NORTHONLY, ST_N},
    [WP_MIRAGE] = {"Mirage Twins", "The Mirage Kid's pearl-handled pair, quicker than the eye.", WC_PISTOL, AM_PISTOL, 14, 1, 5, WS_TWIN, SFX_shot_twin, 0, 31, 0, 7.8f, 1.6f, 0.08f, 290, 600, WF_DUAL | WF_UNIQUE, 0},
};
const short GUN_ORDER[] = {WP_RUSTY, WP_PIPEREV, WP_DERRINGER, WP_PEPPERBOX, WP_CATTLEMAN, WP_NAVY, WP_SCHOFIELD, WP_VOLCANIC, WP_DRAGOON, WP_MARESLEG, WP_LEMAT, WP_PEACEMAKER, WP_DUCKFOOT, WP_GATPISTOL, WP_HANDCANNON, WP_MUSHER, WP_HOWDAH, WP_MAUSER, WP_TWIN, WP_OFFICER, WP_LUGER, WP_SCHNELL, WP_GEMELAS, WP_WEASEL, WP_MIRAGE, WP_VIPER, WP_TORMENTA, WP_GOLDEN, WP_HAMMER, WP_SAWED, WP_HOWLER, WP_LAMPLIGHTER, WP_DUTCHMAN, WP_SQUIRREL, WP_VARMINT, WP_TRAPDOOR, WP_PIPERIFLE, WP_CARBINE, WP_REPEATER, WP_HENRY, WP_KENTUCKY, WP_SHARPS, WP_CROSSBOW, WP_BOLT, WP_EVANS, WP_KLONDIKE, WP_BUFFALO, WP_GARDNER, WP_FROSTBITE, WP_BERGMANN, WP_M95, WP_LONGTOM, WP_AUTOLOADER, WP_EXPRESSRIF, WP_HUNTER, WP_MADSEN, WP_ELEPHANT, WP_PEROSA, WP_TYPEWRITER, WP_WHITEOUT, WP_MG, WP_LEWIS, WP_POLARBEAR, WP_MAXIM, WP_THOMPSON, WP_AVALANCHE, WP_CAMEL, WP_MINIGUN, WP_BRIMSTONE, WP_AURORA, WP_DEGREASER, WP_SIDEWINDER, WP_COLONEL, WP_HUSH, WP_BARON, WP_GOODWORD, WP_CORLISS, WP_CONDOR, WP_BLUNDERBUSS, WP_DOUBLE, WP_PUMP, WP_LEVERSG, WP_TRAPPER, WP_GOOSE, WP_HUMPBACK, WP_PUNT, WP_TRENCH, WP_DRUMSG, WP_SWEEPER};
const int GUN_ORDER_N = (int)(sizeof GUN_ORDER / sizeof GUN_ORDER[0]);
Bullet *bullet_add(int owner, int wpn, Vector2 p, float ang, bool enemy) {
    static int next;
    for (int k = 0; k < MAX_BUL; k++) {
        Bullet *b = &bul[(next + k) % MAX_BUL];
        if (b->on) continue;
        next = (next + k + 1) % MAX_BUL;
        const WeaponDef *d = &WDEF[wpn];
        memset(b, 0, sizeof *b);
        b->on = true; b->enemy = enemy; b->owner = (short)owner; b->wpn = (short)wpn; b->kind = BU_BULLET;
        float spd = enemy ? fmaxf(230, d->speed * 0.5f) : d->speed;
        b->pos = b->start = p;
        b->vel = vpolar(ang, spd);
        b->ang = ang;
        b->dmg = d->dmg;
        b->range = d->range * (enemy ? 0.9f : 1);
        b->life = b->range / spd;
        b->lethal = 1;
        return b;
    }
    return NULL;
}

void fire_weapon(int wpn, Vector2 from, float ang, int owner, bool enemy, float dmgMul) {
    const WeaponDef *d = &WDEF[wpn];
    float spread = d->spread * (!enemy && P.deadeye ? 0.15f : 1) * (!enemy && P.horse >= 0 ? 1.35f : 1);
    for (int i = 0; i < d->pellets; i++) {
        Bullet *b = bullet_add(owner, wpn, from, ang + frange(-spread, spread) * (d->pellets > 1 ? 1 : 0.5f) * (d->pellets > 1 || !enemy ? 1 : 0), enemy);
        if (!b) break;
        b->dmg *= dmgMul;
        if (d->flags & WF_BOOM) b->kind = BU_SHELL;
        if (d->pellets > 1) { float k = frange(0.85f, 1.1f); b->vel = Vector2Scale(b->vel, k); }
    }
    bool far = enemy && vdist(from, P.pos) > 330 && d->cls != WC_GATLING;
    float pm = wpn == WP_PEROSA ? 1.14f : wpn == WP_LEWIS ? 0.93f : wpn == WP_TYPEWRITER ? 0.94f : wpn == WP_GARDNER ? 1.08f : wpn == WP_CAMEL ? 0.9f : wpn == WP_GATPISTOL ? 1.12f : wpn == WP_BRIMSTONE ? 0.78f : wpn == WP_MINIGUN ? 0.9f : wpn == WP_PIPEREV ? 1.2f : wpn == WP_PIPERIFLE ? 1.15f : 1;
    sfx_at(far ? SFX_shot_enemy : d->sfx, from, far ? 0.9f : enemy ? 0.6f : wpn == WP_BRIMSTONE ? 0.55f : 0.85f, frange(0.95f, 1.05f) * pm * (enemy ? 0.96f : 1));
    muzzle_flash(from, ang, d->cls == WC_SHOTGUN || d->dmg > 60 || (d->flags & WF_BOOM) ? 2 : d->cls == WC_RIFLE || d->cls == WC_GATLING ? 1 : 0);
    part_add(PA_SMOKE, from, vpolar(ang, 20), 0.35f, 1.6f, rgba(230, 226, 220, 150));
}

int dbgEnemyDyn;
void throw_dynamite(Vector2 from, Vector2 to, bool byPlayer) {
    Bullet *b = bullet_add(byPlayer ? -1 : -3, WP_DYNAMITE, from, 0, !byPlayer);
    if (!b) return;
    if (!byPlayer) dbgEnemyDyn++;
    float dist = vdist(from, to);
    float maxd = byPlayer ? 190 : 210;
    if (dist > maxd) { to = Vector2Add(from, Vector2Scale(Vector2Subtract(to, from), maxd / dist)); dist = maxd; }
    float T = clampf(dist / 200.f, 0.3f, 0.95f);
    b->kind = BU_DYNAMITE;
    b->vel = Vector2Scale(Vector2Subtract(to, from), 1 / T);
    b->life = T;
    b->fuse = byPlayer ? 1.5f : 1.45f;
    b->z = 6;
    b->vz = 0.5f * 260 * T;
    b->start = to;
    sfx_at(SFX_swing, from, 0.5f, 0.8f);
}

void damage_player(float dmg, Vector2 from) {
    if (P.dead || P.invT > 0 || G.devGod || G.state != ST_PLAY) return;
    if (P.veh >= 0) {
        Vehicle *v = &veh[P.veh];
        veh_damage(v, dmg * 1.4f);
        dmg *= v->kind == VK_WAR ? 0 : 0.3f;
        if (dmg <= 0) return;
    }
    if (P.horse >= 0 && rand() % 100 < 30) horses[P.horse].hp -= dmg * 0.6f;
    freight_jolt();   // hit with a crate in your arms: down it goes
    if (P.masked && WEAR[P.wear[WR_MASK]].a == MK_GAS) dmg *= 0.95f;
    dmg = armor_absorb(dmg);
    if (dmg <= 0) {   // the armour took all of it
        P.invT = 0.14f; P.regenT = 0; G.combatT = 6;
        shake_add(2);
        G.flashT = 0.08f; G.flashCol = rgba(210, 220, 240, 46);
        return;
    }
    P.hp -= dmg;
    P.hurtFlash = 0.35f;
    P.invT = 0.14f;
    P.regenT = 0;
    G.combatT = 6;
    shake_add(3 + dmg * 0.12f);
    sfx(SFX_hurt, 0.6f, frange(0.95f, 1.05f));
    part_burst((Vector2){P.pos.x, P.pos.y - 7}, 5, 60, 0.35f, 1.6f, rgba(170, 30, 44, 255), PA_DOT);
    G.flashT = 0.12f; G.flashCol = rgba(200, 30, 40, 70);
    (void)from;
    if (P.hp <= 0) { P.hp = 0; player_die(); }
}

void damage_actor(Actor *a, float dmg, Vector2 dir, bool lethal, bool byPlayer) {
    if (!a->on || a->state == AS_DEAD || a->state == AS_CARRIED || a->state == AS_JAILED) return;
    const ActorDef *d = &ADEF[a->type];
    for (int i = 0; i < MAX_VEH; i++) if (veh[i].on && veh[i].kind == VK_WAR && veh[i].driver == (int)(a - act)) return;
    if ((d->flags & AF_HEAVY) && lethal) dmg *= 0.75f;
    if (a->type == AT_SHERIFF && a->town == TN_GULCH) lethal = false;
    bool wasHostile = actor_hostile(a);
    a->hp -= dmg;
    a->flash = 0.12f;
    if (!(d->flags & (AF_HEAVY | AF_STATIC))) a->knock = Vector2Add(a->knock, Vector2Scale(dir, fminf(130, dmg * 2.4f)));
    part_burst((Vector2){a->pos.x, a->pos.y - 7}, 4, 60, 0.35f, 1.6f, a->faction == FA_ANIMAL && a->type == AT_CHICKEN ? rgba(240, 240, 240, 255) : rgba(160, 30, 44, 255), PA_DOT);
    dnum_add((Vector2){a->pos.x, a->pos.y - 12}, (int)dmg, lethal ? rgba(255, 236, 170, 255) : rgba(200, 220, 255, 255), dmg >= 60);
    sfx_at(SFX_hit, a->pos, 0.35f, frange(0.9f, 1.1f));
    bool kill = a->hp <= 0 && lethal;
    if (byPlayer) {
        if (a->faction == FA_CIV && !wasHostile) {
            crime(kill ? CR_MURDER : CR_ASSAULT, a->pos);
            honor_add(kill ? -8 : -3);
            if (!kill) {
                if (d->flags & AF_ARMED) { a->flags |= AF_ANGRY; actor_alert(a, P.pos); }
                else { a->state = AS_FLEE; a->stT = 9; a->lastSeen = P.pos; }
            }
        } else if (a->faction == FA_LAW) {
            G.shotLaw = true;
            crime(kill ? CR_LAWKILL : CR_ASSAULT, a->pos);
            if (kill) honor_add(-10);
            actor_alert(a, P.pos);
        } else if (a->faction == FA_OUTLAW) {
            bool crossfire = a->foe1 && act[a->foe1 - 1].faction == FA_LAW && !actor_hostile(a);
            if (!crossfire) {
                if (a->town == TN_HOLE) hole_breach();
                else if (a->town == TN_PERDITION || notorious()) { a->flags |= AF_ANGRY; if (a->town != TN_PERDITION) outlaws_rally(a->pos, 300); }
                actor_alert(a, P.pos);
            }
        } else if (a->type == AT_COW && kill && a->spawn >= 0) { crime(CR_VANDAL, a->pos); honor_add(-2); }
        else if (a->faction == FA_ANIMAL && !animal_prey(a->type)) a->flags |= AF_ANGRY;
        noise_at(a->pos, 190, false);
        if (!animal_prey(a->type)) G.combatT = 5;
    }
    if (a->hp > 0) return;
    a->hp = 0;
    if (a->state == AS_TIED) { if (byPlayer && a->faction == FA_OUTLAW) honor_add(-4); actor_die(a, byPlayer); return; }
    if (!lethal && a->faction != FA_ANIMAL) { a->koed = true; actor_down(a); return; }
    if ((a->flags & AF_TARGET) && !(a->phase & 0x100) && a->state != AS_DOWN && dmg < 100) { a->koed = false; actor_down(a); return; }
    actor_die(a, byPlayer);
}

void explode(Vector2 p, float r, float dmg, bool byPlayer) {
    part_add(PA_FLASH, p, (Vector2){0, 0}, 0.16f, r * 0.75f, rgba(255, 244, 200, 255));
    part_add(PA_RING, p, (Vector2){0, 0}, 0.4f, r, rgba(255, 190, 90, 255));
    part_burst(p, 22, 150, 0.6f, 3, rgba(255, 150, 50, 255), PA_SPARK);
    part_burst(p, 12, 60, 0.9f, 5, rgba(60, 54, 60, 255), PA_SMOKE);
    part_burst(p, 14, 110, 0.7f, 2.5f, rgba(120, 90, 60, 255), PA_SQUARE);
    for (int i = 0; i < 10; i++) part_add(PA_EMBER, (Vector2){p.x + frange(-r, r) * 0.5f, p.y + frange(-r, r) * 0.4f}, (Vector2){frange(-20, 20), frange(-60, -20)}, frange(0.6f, 1.2f), 1, rgba(255, 170, 60, 255));
    dust_puff(p, 10, 70);
    glow_add(p.x, p.y, r * 1.4f, rgba(255, 180, 80, 220));
    light_add(p.x, p.y, r * 4, rgba(255, 220, 160, 255));
    shake_add(7);
    sfx_at(SFX_exp_big, p, 0.9f, frange(0.9f, 1.05f));
    G.flashT = 0.1f; G.flashCol = rgba(255, 240, 200, 60);
    roost_gate_blast(p, r, dmg);
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || a->state == AS_DEAD || a->type == AT_VULTURE) continue;
        float d = vdist(a->pos, p);
        if (d > r + 6) continue;
        float f = 1 - 0.6f * clampf(d / r, 0, 1);
        a->hitBy = 3;
        damage_actor(a, dmg * f, Vector2Normalize(Vector2Subtract(a->pos, p)), true, byPlayer);
        a->stun = fmaxf(a->stun, 0.8f);
    }
    float dp = vdist(P.pos, p);
    if (dp < r + 4) damage_player(dmg * (byPlayer ? 0.3f : 0.28f) * (1 - 0.5f * clampf(dp / r, 0, 1)), p);
    for (int i = 0; i < MAX_VEH; i++)
        if (veh[i].on && vdist(veh[i].pos, p) < r + 12) veh_damage(&veh[i], dmg * (veh[i].kind == VK_WAR ? 2.2f : 1.2f));
    for (int i = 0; i < MAX_HORSE; i++)
        if (horses[i].on && vdist(horses[i].pos, p) < r) { horses[i].hp -= dmg * 0.5f; horses[i].spook = 3; }
    explode_tiles(p, r * 0.85f);
    trains_blast(p, r, dmg, byPlayer);
    noise_at(p, 620, true);
    if (byPlayer) { int t = town_at(p); if (t >= 0 && !towns[t].lawless) crime(CR_VANDAL, p); }
}

#define SHELL_R 22
#define SHELL_DMG 24
static void shell_burst(Vector2 p) {
    part_add(PA_FLASH, p, (Vector2){0, 0}, 0.1f, SHELL_R * 0.6f, rgba(255, 240, 190, 255));
    part_add(PA_RING, p, (Vector2){0, 0}, 0.25f, SHELL_R, rgba(255, 170, 80, 230));
    part_burst(p, 8, 120, 0.4f, 2, rgba(255, 150, 50, 255), PA_SPARK);
    part_burst(p, 4, 40, 0.7f, 4, rgba(60, 54, 60, 220), PA_SMOKE);
    part_burst(p, 4, 80, 0.5f, 2, rgba(120, 90, 60, 255), PA_SQUARE);
    part_add(PA_EMBER, p, (Vector2){frange(-20, 20), frange(-50, -20)}, frange(0.4f, 0.8f), 1, rgba(255, 190, 90, 255));
    glow_add(p.x, p.y, SHELL_R, rgba(255, 170, 70, 200));
    light_add(p.x, p.y, SHELL_R * 3, rgba(255, 210, 150, 255));
    shake_add(2.2f);
    sfx_at(rand() & 1 ? SFX_exp_s : SFX_exp_s2, p, 0.36f, frange(0.95f, 1.2f));
    roost_gate_blast(p, SHELL_R, SHELL_DMG);
    for (int i = 0; i < MAX_ACT; i++) {
        Actor *a = &act[i];
        if (!a->on || a->state == AS_DEAD || a->state == AS_CARRIED || a->state == AS_JAILED) continue;
        float d = vdist(a->pos, p);
        if (d > SHELL_R + 5) continue;
        a->hitBy = 3;
        damage_actor(a, SHELL_DMG * (1 - 0.6f * clampf(d / SHELL_R, 0, 1)), Vector2Normalize(Vector2Subtract(a->pos, p)), true, true);
        a->stun = fmaxf(a->stun, 0.3f);
    }
    for (int i = 0; i < MAX_VEH; i++)
        if (veh[i].on && i != P.veh && vdist(veh[i].pos, p) < SHELL_R + 12) veh_damage(&veh[i], SHELL_DMG * (veh[i].kind == VK_WAR ? 1.6f : 1));
    for (int i = 0; i < MAX_HORSE; i++)
        if (horses[i].on && i != P.horse && vdist(horses[i].pos, p) < SHELL_R) { horses[i].hp -= SHELL_DMG * 0.5f; horses[i].spook = 3; }
    explode_tiles(p, SHELL_R * 0.7f);
    trains_blast(p, SHELL_R, SHELL_DMG, true);
    noise_at(p, 520, true);
    int t = town_at(p);
    if (t >= 0 && !towns[t].lawless) crime(CR_VANDAL, p);
}

static void impact(Bullet *b, bool wall) {
    if (b->kind == BU_SHELL) {
        b->on = false;
        shell_burst(wall ? Vector2Subtract(b->pos, Vector2Scale(Vector2Normalize(b->vel), 4)) : b->pos);
        return;
    }
    Vector2 back = Vector2Scale(Vector2Normalize(b->vel), -1);
    part_burst(b->pos, 3, 60, 0.2f, 1, rgba(255, 220, 150, 255), PA_SPARK);
    if (wall) part_add(PA_DUST, b->pos, Vector2Scale(back, 14), 0.3f, 1.6f, rgba(226, 198, 150, 255));
    if (wall && on_screen(b->pos, 0)) sfx_at(SFX_wall, b->pos, 0.45f, frange(0.85f, 1.25f));
    b->on = false;
}

// a stick that went in through a door is under that building's roof
static bool dyn_roofed(const Bullet *b) {
    int tx = (int)floorf(b->pos.x / TILE), ty = (int)floorf(b->pos.y / TILE);
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return false;
    int bi = bldAt[ty][tx];
    return bi && bld[bi - 1].alpha > 0.5f;
}

void bullets_update(float dt) {
    for (int i = 0; i < MAX_BUL; i++) {
        Bullet *b = &bul[i];
        if (!b->on) continue;
        if (b->kind == BU_DYNAMITE) {
            b->fuse -= dt;
            b->spin += dt * 12;
            if (b->life > 0) {
                b->life -= dt;
                Vector2 np = Vector2Add(b->pos, Vector2Scale(b->vel, dt));
                if (thigh((int)floorf(np.x / TILE), (int)floorf(np.y / TILE))) { b->vel = (Vector2){0, 0}; b->life = 0; }
                else b->pos = np;
                b->z += b->vz * dt; b->vz -= 260 * dt;
                if (b->life <= 0 || b->z <= 0) { b->z = 0; b->life = 0; }
            }
            if (frand() < dt * 30 && !dyn_roofed(b)) part_add(PA_SPARK, (Vector2){b->pos.x, b->pos.y - b->z - 3}, (Vector2){frange(-20, 20), frange(-30, -5)}, 0.2f, 1, rgba(255, 220, 120, 255));
            if (b->fuse <= 0) { b->on = false; explode(b->pos, 48, b->dmg, !b->enemy); }
            continue;
        }
        b->life -= dt;
        if (b->life <= 0) { b->on = false; if (b->kind == BU_SHELL) shell_burst(b->pos); continue; }
        float len = Vector2Length(b->vel) * dt;
        int steps = (int)(len / 5.f) + 1;
        Vector2 st = Vector2Scale(b->vel, dt / steps);
        for (int s = 0; s < steps && b->on; s++) {
            b->pos = Vector2Add(b->pos, st);
            int tx = (int)floorf(b->pos.x / TILE), ty = (int)floorf(b->pos.y / TILE);
            if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) { b->on = false; break; }
            if (thigh(tx, ty)) { impact(b, true); break; }
            int o = obj[ty][tx];
            if (o) {
                int fl = PROPDEF[o].flags;
                if (fl & (PF_BREAK | PF_EXPLO)) { extern bool propByNpc; propByNpc = b->owner >= 0 || b->enemy; bool hit = prop_hit(tx, ty, b->dmg, false); propByNpc = false; if (hit) { impact(b, false); break; } }
                else if (PROPDEF[o].col == 2 && hypotf(b->pos.x - (tx * TILE + 8), b->pos.y - (ty * TILE + 9)) < PROPDEF[o].rad) { impact(b, true); break; }
            }
            if (b->dmg <= 0) continue;   // show-only tracer (duels)
            { int th = train_bullet(b); if (th) { impact(b, th == 1); break; } }
            if (b->enemy) {
                float pr = P.horse >= 0 ? 7 : P.veh >= 0 ? 11 : 5;
                Vector2 pc = {P.pos.x, P.pos.y - (P.horse >= 0 ? 11 : P.veh >= 0 ? 9 : 6)};
                if (!P.dead && vdist(b->pos, pc) < pr) {
                    if (P.dodgeT > 0) continue;
                    damage_player(b->dmg, b->start);
                    impact(b, false);
                }
                continue;
            }
            for (int k = 0; k < MAX_ACT && b->on; k++) {
                Actor *a = &act[k];
                if (!a->on || a->state == AS_DEAD || a->state == AS_CARRIED || a->state == AS_JAILED || train_actor_hidden(k)) continue;
                // a lawman's or an outlaw's shot at the other side only finds the other side
                if (b->owner >= 0 && (k == b->owner || a->faction == act[b->owner].faction || a->faction == FA_CIV || a->faction == FA_ANIMAL)) continue;
                float cy = a->pos.y - (a->mount >= 0 ? 12 : a->drive >= 0 || a->ride >= 0 ? 10 : a->state == AS_TIED || a->koed ? 3 : 6);
                float rr = a->type == AT_BISON || a->type == AT_BEAR ? 9 : a->type == AT_COW || a->mount >= 0 || a->drive >= 0 || a->ride >= 0 ? 8 : a->type == AT_SNAKE || a->type == AT_CHICKEN || a->type == AT_RABBIT ? 4 : 6;
                if (fabsf(a->pos.x - b->pos.x) > rr || fabsf(cy - b->pos.y) > rr + 1) continue;
                float dmg = b->dmg;
                float d0 = vdist(b->start, b->pos);
                if (WDEF[b->wpn].cls == WC_SHOTGUN && d0 > b->range * 0.55f) dmg *= 0.6f;
                if (b->lastHit == k + 1) continue;
                a->hitBy = WDEF[b->wpn].cls == WC_SHOTGUN ? 2 : 1;
                damage_actor(a, dmg, Vector2Normalize(b->vel), b->lethal, b->owner < 0);
                int wf = WDEF[b->wpn].flags;
                if ((wf & WF_PUNCH) || ((wf & WF_PIERCE) && a->hp <= 0)) { b->dmg *= 0.6f; b->lastHit = (short)(k + 1); if (b->dmg > 8) continue; }
                b->on = false;
                if (b->kind == BU_SHELL) shell_burst(b->pos);
            }
            for (int k = 0; k < MAX_VEH && b->on && b->owner < 0; k++) {
                Vehicle *v = &veh[k];
                if (!v->on || k == P.veh || v->dieT > 0) continue;
                if (fabsf(v->pos.x - b->pos.x) > 15 || fabsf(v->pos.y - 10 - b->pos.y) > 10) continue;
                if (v->kind == VK_COACH) { if (vdist((Vector2){v->pos.x, v->pos.y - 10}, mouseW) < 40) coach_holdup(v); }   // only shooting at the stage stops it; a stray from another fight just rings off the panels
                else if (v->driver >= 0) veh_damage(v, b->dmg * (v->kind == VK_WAR ? 0.35f : 1));
                else continue;
                part_burst(b->pos, 4, 70, 0.25f, 1, rgba(255, 230, 170, 255), PA_SPARK);
                sfx_at(SFX_armor, b->pos, 0.3f, frange(0.9f, 1.2f));
                b->on = false;
                if (b->kind == BU_SHELL) shell_burst(b->pos);
            }
        }
    }
}

// sticks on the ground take their place among walls and roofs, so one inside a building is under its roof
void dyn_queue(void) {
    for (int i = 0; i < MAX_BUL; i++) {
        Bullet *b = &bul[i];
        if (!b->on || b->kind != BU_DYNAMITE || !on_screen(b->pos, 60)) continue;
        if (b->z <= 0 || dyn_roofed(b)) dq_add(DK_DYN, i, b->pos.y);
    }
}

void dyn_draw(int i) {
    Bullet *b = &bul[i];
    if (!b->on) return;
    float x = b->pos.x - icam.x, y = b->pos.y - icam.y;
    bool roofed = dyn_roofed(b);
    if (b->z <= 0) {
        if (!roofed) {
            float k = 1 - clampf(b->fuse / 1.5f, 0, 1);
            DrawCircleLines((int)x, (int)y, 48 * (0.5f + 0.5f * k), rgba(255, 70, 50, (int)(90 + 140 * k)));
            if (((int)(b->fuse * 10)) & 1) DrawCircleLines((int)x, (int)y, 46, rgba(255, 200, 80, 120));
        }
    } else spr(SP_SHADOW, b->pos.x, b->pos.y + 1, false, rgba(255, 255, 255, 70));
    spr_rot(SP_PROJ + 1, b->pos.x, b->pos.y - b->z - 2, b->z > 0 ? b->spin : 0.3f, false, WHITE);
    if (!roofed) glow_add(b->pos.x + 3, b->pos.y - b->z - 4, 5, rgba(255, 200, 90, 200));
}

void bullets_draw(void) {
    for (int i = 0; i < MAX_BUL; i++) {
        Bullet *b = &bul[i];
        if (!b->on) continue;
        float x = b->pos.x - icam.x, y = b->pos.y - icam.y;
        if (x < -40 || y < -40 || x > VW + 40 || y > VH + 40) continue;
        if (b->kind == BU_DYNAMITE) {
            if (b->z > 0 && !dyn_roofed(b)) dyn_draw(i);
            continue;
        }
        if (b->kind == BU_KNIFE) { spr_rot(SP_PROJ + 2, b->pos.x, b->pos.y, b->ang, false, WHITE); continue; }
        if (b->kind == BU_SHELL) {
            Vector2 d = Vector2Scale(Vector2Normalize(b->vel), 7);
            DrawLineV((Vector2){x - d.x, y - d.y}, (Vector2){x, y}, rgba(255, 120, 40, 170));
            DrawRectangle((int)x - 1, (int)y - 1, 3, 3, rgba(255, 200, 90, 255));
            DrawRectangle((int)x, (int)y, 1, 1, rgba(255, 250, 220, 255));
            glow_add(b->pos.x, b->pos.y, 7, rgba(255, 140, 50, 190));
            continue;
        }
        Vector2 d = Vector2Scale(Vector2Normalize(b->vel), b->enemy ? 5 : 9);
        Color c = b->enemy ? rgba(255, 120, 70, 255) : rgba(255, 236, 150, 255);
        DrawLineV((Vector2){x - d.x, y - d.y}, (Vector2){x, y}, cfade(c, 0.6f));
        DrawRectangle((int)x - 1, (int)y - 1, 2, 2, b->enemy ? rgba(255, 226, 190, 255) : WHITE);
        glow_add(b->pos.x, b->pos.y, b->enemy ? 5 : 4, cfade(c, 0.55f));
    }
}

Pickup *pickup_add(int kind, Vector2 p, int val) {
    for (int i = 0; i < MAX_PICK; i++) {
        Pickup *k = &pick[i];
        if (k->on) continue;
        *k = (Pickup){true, kind, val, p, vpolar(frange(0, 6.283f), frange(14, 44)), 0, 4, frange(60, 110)};
        return k;
    }
    return NULL;
}

void cash_burst(Vector2 p, int amount) {
    if (amount <= 0) return;
    int n = amount <= 6 ? amount : amount < 40 ? 5 : amount < 300 ? 7 : 9;
    int each = amount / n, rem = amount - each * n;
    for (int i = 0; i < n; i++) {
        int v = each + (i == 0 ? rem : 0);
        pickup_add(v >= 60 ? PK_BAG : v >= 8 ? PK_CASH : PK_COIN, p, v);
    }
}

void pickups_update(float dt) {
    for (int i = 0; i < MAX_PICK; i++) {
        Pickup *k = &pick[i];
        if (!k->on) continue;
        k->t += dt;
        if (k->z > 0 || k->vz > 0) {
            k->z += k->vz * dt; k->vz -= 380 * dt;
            Vector2 np = Vector2Add(k->pos, Vector2Scale(k->vel, dt));
            if (!solid_at(np.x, np.y)) k->pos = np;
            if (k->z <= 0) { k->z = 0; k->vz = 0; k->vel = (Vector2){0, 0}; }
        }
        float d = vdist(k->pos, P.pos);
        if (k->kind != PK_PROOF && (d > 1100 || k->t > 150)) { k->on = false; continue; }
        if (P.dead || k->t < 0.35f) continue;
        if (k->kind == PK_ITEM) {
            // something you put down stays down until you have walked off; nothing jumps into a full pack
            if (k->val & 0x100) { if (d > 44) k->val &= 0xff; continue; }
            int it = k->val & 0xff, room = 0;
            for (int s = 0; s < inv_cap() && !room; s++) room = P.inv[s].item == IT_NONE || (P.inv[s].item == it && P.inv[s].n < ITEM[it].stack);
            if (!room) continue;
        }
        if (d < 30) k->pos = Vector2Add(k->pos, Vector2Scale(Vector2Normalize(Vector2Subtract(P.pos, k->pos)), 150 * dt));
        if (d > 9) continue;
        k->on = false;
        Vector2 tp = {P.pos.x, P.pos.y - 16};
        switch (k->kind) {
        case PK_COIN: case PK_CASH: case PK_BAG:
            P.money += k->val;
            sfx(k->kind == PK_COIN ? SFX_coin : SFX_coins, 0.35f, frange(0.95f, 1.1f));
            dnum_text(tp, TextFormat("+$%d", k->val), rgba(140, 240, 140, 255));
            break;
        case PK_AMMO_P: P.ammo[AM_PISTOL] += 12; dnum_text(tp, "+12 pistol rounds", rgba(255, 226, 150, 255)); sfx(SFX_pickup, 0.4f, 1); break;
        case PK_AMMO_R: P.ammo[AM_RIFLE] += 8; dnum_text(tp, "+8 rifle rounds", rgba(255, 226, 150, 255)); sfx(SFX_pickup, 0.4f, 1); break;
        case PK_AMMO_S: P.ammo[AM_SHELL] += 6; dnum_text(tp, "+6 shells", rgba(255, 226, 150, 255)); sfx(SFX_pickup, 0.4f, 1); break;
        case PK_TONIC: P.tonics++; dnum_text(tp, "+1 tonic [T]", rgba(255, 150, 160, 255)); sfx(SFX_pickup, 0.4f, 1.2f); break;
        case PK_GOLD: P.gold++; G.loot += 0; dnum_text(tp, "Gold bar", rgba(255, 226, 90, 255)); sfx(SFX_coins, 0.5f, 0.8f); ui_hint(7, "Gold bars sell at the Trading Post in Perdition."); break;
        case PK_ITEM: inv_add(k->val & 0xff, 1); dnum_text(tp, TextFormat("+1 %s", ITEM[k->val & 0xff].name), rgba(255, 236, 170, 255)); sfx(SFX_pickup, 0.35f, 1.1f); break;
        case PK_DYN: P.dynamite++; dnum_text(tp, "+1 dynamite [G]", rgba(255, 150, 120, 255)); sfx(SFX_pickup, 0.4f, 0.9f); break;
        case PK_PROOF:
            if (k->val >= 0 && k->val < MAX_BOUNTY && bounties[k->val].state == BS_ACTIVE) { bounties[k->val].state = BS_DEAD; ui_msg("Proof of death collected. Any sheriff will pay out."); }
            sfx(SFX_pickup, 0.5f, 0.7f);
            break;
        }
    }
}

void pickups_draw(void) {
    for (int i = 0; i < MAX_PICK; i++) {
        Pickup *k = &pick[i];
        if (!k->on || !on_screen(k->pos, 16)) continue;
        if (k->t > 140 && k->kind != PK_PROOF && ((int)(k->t * 8) & 1)) continue;
        spr(SP_SHADOW, k->pos.x, k->pos.y + 2, false, rgba(255, 255, 255, 60));
        int id = k->kind == PK_COIN ? SP_COIN + ((int)(k->t * 8 + i)) % 4 : k->kind == PK_ITEM ? SP_ITEM + (k->val & 0xff) - 1 : SP_PICK + k->kind - 1;
        spr(id, k->pos.x, k->pos.y - k->z - (k->z <= 0 ? fabsf(sinf(k->t * 4 + i)) * 1.5f : 0), false, WHITE);
        if (k->kind == PK_GOLD || k->kind == PK_PROOF || k->kind == PK_BAG) glow_add(k->pos.x, k->pos.y, 7, rgba(255, 220, 120, 60));
    }
}
