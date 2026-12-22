/* entity_names.c: see entity_names.h.
 *
 * The names are English, as the panel is, and every file the spawner offers has one. They were
 * gone through model by model by somebody who knows the film and its characters: a character by the
 * name the films and their books give, the rest by what is seen. M and F stand for male and female,
 * because the game's font has no signs for them. A pickup is named for what it is; the amount it
 * gives is the game's own text to say.
 */
#include "entity_names.h"

#include <string.h>

#define VEHICLE 1u

typedef struct entity_name_row {
    const char *stem;
    const char *name;
    uint32_t    marks;
} entity_name_row_t;

/* Sorted by stem, which the test holds. */
static const entity_name_row_t NAMES[] = {
    { "21b",      "Medical droid, blue",    0u },
    { "21bblk",   "Medical droid, black",   0u },
    { "21bgrn",   "Medical droid, green",   0u },
    { "21bgry",   "Medical droid, grey",    0u },
    { "21bprp",   "Medical droid, purple",  0u },
    { "21bred",   "Medical droid, red",     0u },
    { "2twigrn",  "Twi'lek, green",         0u },
    { "2twilek1", "Twi'lek, blue",          0u },
    { "2twired",  "Twi'lek, red",           0u },
    { "anakin",   "Anakin Skywalker",       0u },
    { "angelfsh", "Angel fish, Mee",        0u },
    { "aspodrac", "Anakin's podracer",      0u },
    { "barada",   "Barada",                 0u },
    { "baron",    "Battle droid",           0u },
    { "baronbaz", "Battle droid, missile",  0u },
    { "baroncom", "Battle droid commander", 0u },
    { "baronsec", "Battle droid security",  0u },
    { "bartend",  "Bartender, EV-7G7",      0u },
    { "bigguy",   "Jabba's champion",       0u },
    { "bighead",  "Anx",                    0u },
    { "bith",     "Bith",                   0u },
    { "bossnass", "Boss Nass",              0u },
    { "bugeye",   "Roonan, blue",           0u },
    { "bugeye2",  "Roonan, green",          0u },
    { "bugeye3",  "Roonan, purple",         0u },
    { "bugeye4",  "Roonan, red",            0u },
    { "bugeye5",  "Roonan, yellow",         0u },
    { "c3po",     "C-3PO",                  0u },
    { "corbum1",  "Human M, green",         0u },
    { "corbum2",  "Human M, black",         0u },
    { "corbum3",  "Rodian, grey",           0u },
    { "corbum4",  "Rodian, purple and red", 0u },
    { "corbum5",  "Human thug, jacket",     0u },
    { "corbus",   "Coruscant bus",          0u },
    { "corcrit1", "Coruscant critter",      0u },
    { "corcyl",   "Cylinder, Coruscant",    0u },
    { "corguard", "Coruscant Guard",        0u },
    { "corh4sit", "Tourist director",       0u },
    { "corhum1",  "Coruscant Human F",      0u },
    { "corhum2",  "Coruscant Human F",      0u },
    { "corhum3",  "Coruscant Human F",      0u },
    { "corhum4",  "Coruscant Human M",      0u },
    { "cortaxi",  "Coruscant taxi",         0u },
    { "corthug1", "Koorivar thug",          0u },
    { "corthug2", "Coruscant thug",         0u },
    { "corthug3", "Nikto thug",             0u },
    { "corthug4", "Underworld thug",        0u },
    { "destroyr", "Droideka",               0u },
    { "domedrd",  "Dome droid",             0u },
    { "dooreye",  "Dz5 security door",      0u },
    { "drdfitr",  "Droid starfighter",      VEHICLE },
    { "eopie",    "Eopie",                  0u },
    { "falcor",   "Millennium Falcon",      0u },
    { "fedbox1",  "Trade Federation panel", 0u },
    { "fedcyl",   "Cylinder, TF Ship",      0u },
    { "fish",     "Fish",                   0u },
    { "flunkrac", "Flunky, drink",          0u },
    { "flunky",   "Flunky",                 0u },
    { "gamguard", "Tatooine guard",         0u },
    { "gngcitf1", "Gungan F",               0u },
    { "gngcitk1", "Gungan child",           0u },
    { "gngcitk2", "Gungan child, green",    0u },
    { "gngcitm1", "Gungan M",               0u },
    { "gngcitm2", "Gungan M, purple",       0u },
    { "gngcitm3", "Gungan M, green",        0u },
    { "gngcitm4", "Gungan M, alt",          0u },
    { "gngsold1", "Gungan soldier",         0u },
    { "gonk",     "Gonk droid",             0u },
    { "gonkblk",  "Gonk droid, black",      0u },
    { "greedgun", "Rodian, gun",            0u },
    { "groupblu", "Grouper fish, blue",     0u },
    { "grouper",  "Grouper fish, Tee",      0u },
    { "gunggrd",  "Gungan Guard",           0u },
    { "gungkid1", "Gungan child, cut",      0u },
    { "hamrhed1", "Ithorian",               0u },
    { "hamrhed2", "Ithorian mother",        0u },
    { "hamrhed3", "Ithorian, lounge",       0u },
    { "handmaid", "Handmaiden",             0u },
    { "hangrdrd", "Hangar droid",           0u },
    { "horns",    "Mas Amedda",             0u },
    { "hovdroid", "Hover cannon",           0u },
    { "invishit", "Invisible target",       0u },
    { "ishithug", "Ishi Tib thug",          0u },
    { "ishitib",  "Ishi Tib",               0u },
    { "jabba",    "Jabba the Hutt",         0u },
    { "jarjar",   "Jar Jar Binks",          0u },
    { "jawa",     "Jawa",                   0u },
    { "jawagun",  "Jawa, gun",              0u },
    { "junkdrd",  "Junk droid",             0u },
    { "kaadu",    "Kaadu",                  0u },
    { "keymisc",  "Key device",             0u },
    { "keyyel",   "Key Card, yellow",       0u },
    { "lamproid", "Lamproid",               0u },
    { "maintdrd", "Maintenance droid",      0u },
    { "mawhonc",  "Mawhonic",               0u },
    { "maxbath",  "Max Rebo, bath",         0u },
    { "maxorgan", "Max Rebo's organ",       0u },
    { "maxrebo",  "Max Rebo",               0u },
    { "mine",     "Mine",                   0u },
    { "mott",     "Mott",                   0u },
    { "mtt",      "MTT transport",          VEHICLE },
    { "nabcit1",  "Naboo Human M",          0u },
    { "nabcit2",  "Naboo Human M, elder",   0u },
    { "nabcit3",  "Naboo Human M, boat",    0u },
    { "nabcit4",  "Coruscant Human M",      0u },
    { "nabfitr",  "Naboo starfighter, N-1", VEHICLE },
    { "nabkid",   "Naboo child",            0u },
    { "nabkids",  "Naboo children",         0u },
    { "nablever", "Lever",                  0u },
    { "nabmom1",  "Naboo mother",           0u },
    { "nabpilot", "Naboo pilot",            0u },
    { "ngdnogun", "Naboo Security Guard",   0u },
    { "nguard",   "Naboo Guard",            0u },
    { "nikto1",   "Nikto, gun",             0u },
    { "nimoid",   "Nute Gunray",            0u },
    { "nimoid3",  "Neimoidian",             0u },
    { "nrgdinj",  "Naboo Royal Guard, inj", 0u },
    { "nrgnogun", "Naboo Royal Guard",      0u },
    { "nrguard",  "Naboo Royal Guard",      0u },
    { "null",     "Chevin, drink",          0u },
    { "nuna",     "Nuna",                   0u },
    { "obi",      "Obi-Wan, disarmed",      0u },
    { "obiwan",   "Obi-Wan Kenobi",         0u },
    { "padme",    "Padme",                  0u },
    { "paldesk",  "Palace desk",            0u },
    { "palpatin", "Senator Palpatine",      0u },
    { "palthron", "Palace throne",          0u },
    { "panaka",   "Captain Panaka",         0u },
    { "panaknpc", "Captain Panaka, armed",  0u },
    { "partguy",  "Thief Boss",             0u },
    { "pekopeko", "Peko-peko",              0u },
    { "pitdroid", "Pit droid",              0u },
    { "popgun",   "Pop up gun",             0u },
    { "powrbox",  "Box, movable",           0u },
    { "pwrbacta", "Health Pack, small",     0u },
    { "pwrbazk1", "Missile launcher",       0u },
    { "pwrbiggn", "R-65 Heavy Blaster",     0u },
    { "pwrblst1", "Blaster Rifle",          0u },
    { "pwrchain", "Repeating Blaster",      0u },
    { "pwrgball", "Gungan Energy Balls",    0u },
    { "pwrgrend", "Flash Grenades",         0u },
    { "pwrhlth1", "Health Pack",            0u },
    { "pwrpist1", "Pistol",                 0u },
    { "pwrrckt1", "Proton Launcher",        0u },
    { "pwrshld1", "Energy Shield",          0u },
    { "pwrthrm1", "Thermal Detonator",      0u },
    { "pwrtick1", "City Tour tickets",      0u },
    { "pwrunit1", "Power unit",             0u },
    { "quarcor1", "Quarren",                0u },
    { "queen",    "Queen Amidala",          0u },
    { "queennpc", "Queen Amidala, armed",   0u },
    { "queenprs", "Queen Amidala, escort",  0u },
    { "quifinal", "Qui-Gon, cut",           0u },
    { "quigon",   "Qui-Gon Jinn",           0u },
    { "quigung",  "Qui-Gon, Otoh Gunga",    0u },
    { "quiweap",  "Qui-Gon, armed",         0u },
    { "r2blk",    "Astromech, black",       0u },
    { "r2blu1",   "Astromech, blue",        0u },
    { "r2d2",     "R2-D2",                  0u },
    { "r2grn1",   "Astromech, green",       0u },
    { "r2jabba",  "Astromech, Jabba's",     0u },
    { "r2org1",   "Astromech, orange",      0u },
    { "r2red1",   "Astromech droid, red",   0u },
    { "r2yel1",   "Astromech, yellow",      0u },
    { "r3po",     "Protocol droid, red",    0u },
    { "r3poblk",  "Protocol droid, black",  0u },
    { "r3poblu",  "Protocol droid, blue",   0u },
    { "r3pogrn",  "Protocol droid, green",  0u },
    { "r3poprp",  "Protocol droid, purple", 0u },
    { "ratboy2",  "Thief, rat boy",         0u },
    { "reecor1",  "Barbo",                  0u },
    { "remote",   "Training remote",        0u },
    { "repteer",  "Gungan Rep",             0u },
    { "rock",     "Rock",                   0u },
    { "ronto",    "Ronto",                  0u },
    { "sebulbap", "Sebulba, cut",           0u },
    { "sebulpod", "Sebulba's podracer",     0u },
    { "senldr",   "Chancellor Valorum",     0u },
    { "shmi",     "Shmi Skywalker",         0u },
    { "shot2",    "Green bolt",             0u },
    { "shotblue", "Shot effect, blue",      0u },
    { "shotcurl", "Curled green bolt",      0u },
    { "shotred",  "Green bolt, second",     0u },
    { "sithdrd",  "Sith probe droid",       0u },
    { "sithgoon", "Sith thug",              0u },
    { "sithjedi", "Darth Maul",             0u },
    { "sithmrc2", "Sith mercenary",         0u },
    { "sithrace", "Darth Maul, disarmed",   0u },
    { "snout",    "Ketwol",                 0u },
    { "spedgrn",  "Landspeeder",            0u },
    { "stap",     "STAP",                   0u },
    { "statue1",  "Statue",                 0u },
    { "swampliz", "Swamp lizard",           0u },
    { "t14hyp",   "T-14 hyperdrive",        0u },
    { "tatcrit",  "Neg's monster",          0u },
    { "tathum1",  "Tatooine Human F, gun",  0u },
    { "tathum2",  "Tatooine Human M",       0u },
    { "tathum3",  "Tatooine Human M, sale", 0u },
    { "tathum4g", "Tatooine Human M, gun",  0u },
    { "tathum5",  "Mat Rags",               0u },
    { "tatkid",   "Tatooine child",         0u },
    { "tc14",     "TC-14",                  0u },
    { "teemdrnk", "Teemto Pagalies, drink", 0u },
    { "teemto",   "Teemto Pagalies",        0u },
    { "tree",     "Tree",                   0u },
    { "tripod",   "Heavy Repeating Cannon", 0u },
    { "tusken",   "Tusken Raider",          0u },
    { "tuskgun",  "Tusken Raider, rifle",   0u },
    { "twifat",   "Orn Free Taa",           0u },
    { "twilek2",  "Twi'lek, red",           0u },
    { "watto",    "Watto",                  0u },
    { "whale",    "Whale",                  VEHICLE },
    { "wookband", "Wookiee, band",          0u },
    { "yakface",  "Yarkora",                0u }
};

#define NAME_ROWS (sizeof NAMES / sizeof NAMES[0])

/* The row whose stem is `file` up to its dot, case aside, or NULL. */
static const entity_name_row_t *row_of(const char *file)
{
    uint32_t i;

    if (file == NULL) {
        return NULL;
    }
    for (i = 0; i < NAME_ROWS; ++i) {
        size_t n = strlen(NAMES[i].stem);

        if (_strnicmp(file, NAMES[i].stem, n) == 0 && (file[n] == '.' || file[n] == '\0')) {
            return &NAMES[i];
        }
    }
    return NULL;
}

const char *entity_name_of(const char *file)
{
    const entity_name_row_t *row = row_of(file);

    return row != NULL ? row->name : NULL;
}

bool entity_name_is_vehicle(const char *file)
{
    const entity_name_row_t *row = row_of(file);

    return row != NULL && (row->marks & VEHICLE) != 0u;
}

uint32_t entity_names_count(void)
{
    return (uint32_t)NAME_ROWS;
}

bool entity_names_at(uint32_t index, const char **stem, const char **name)
{
    if (index >= NAME_ROWS || stem == NULL || name == NULL) {
        return false;
    }
    *stem = NAMES[index].stem;
    *name = NAMES[index].name;
    return true;
}
