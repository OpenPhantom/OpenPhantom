/* cut_content.c: see cut_content.h. */
#include "cut_content.h"

#include <stddef.h>
#include <string.h>

/* The characters and then the models, each by the name a person reads (entity_names.c), which is
 * the order the lists show them in. The test holds the order and holds every row against the
 * generated table of the archive: a clip in the file, and no retail placement. */
static const cut_content_row_t CUT[] = {
    { "r2blu1.baf",   CUT_CHARACTER, false },
    { "r2grn1.baf",   CUT_CHARACTER, false },
    { "r2jabba.baf",  CUT_CHARACTER, false },
    { "r2yel1.baf",   CUT_CHARACTER, false },
    { "barada.baf",   CUT_CHARACTER, true  },
    { "bugeye5.baf",  CUT_CHARACTER, true  },
    { "senldr.baf",   CUT_CHARACTER, true  },
    { "gungkid1.baf", CUT_CHARACTER, true  },
    { "corbum1.baf",  CUT_CHARACTER, true  },
    { "corbum2.baf",  CUT_CHARACTER, true  },
    { "21b.baf",      CUT_CHARACTER, true  },
    { "21bgrn.baf",   CUT_CHARACTER, true  },
    { "21bgry.baf",   CUT_CHARACTER, true  },
    { "r3poblk.baf",  CUT_CHARACTER, true  },
    { "r3poprp.baf",  CUT_CHARACTER, true  },
    { "quarcor1.baf", CUT_CHARACTER, true  },
    { "quifinal.baf", CUT_CHARACTER, true  },
    { "corbum3.baf",  CUT_CHARACTER, true  },
    { "corbum4.baf",  CUT_CHARACTER, true  },
    { "sebulbap.baf", CUT_CHARACTER, false },
    { "teemto.baf",   CUT_CHARACTER, true  },
    { "corbum5.baf",  CUT_CHARACTER, true  },
    { "corthug3.baf", CUT_CHARACTER, true  },
    { "2twigrn.baf",  CUT_CHARACTER, true  },
    { "corhum3.baf",  CUT_CHARACTER, true  },
    { "shotblue.baf", CUT_MODEL,     false },
    { "shotcurl.baf", CUT_MODEL,     false },
    { "fedbox1.baf",  CUT_MODEL,     false },
    { "shot2.baf",    CUT_MODEL,     false },
    { "shotred.baf",  CUT_MODEL,     false },
    { "keymisc.baf",  CUT_MODEL,     false },
    { "falcor.baf",   CUT_MODEL,     false },
    { "pwrbazk1.baf", CUT_MODEL,     false },
    { "pwrpist1.baf", CUT_MODEL,     false },
    { "keyyel.baf",   CUT_MODEL,     false }
};

_Static_assert(sizeof CUT / sizeof CUT[0] == CUT_CONTENT_ROWS,
               "the table and CUT_CONTENT_ROWS disagree");

cut_kind_t cut_content_kind(const char *file)
{
    uint32_t i;

    if (file == NULL) {
        return CUT_NONE;
    }
    for (i = 0; i < CUT_CONTENT_ROWS; ++i) {
        if (_stricmp(file, CUT[i].file) == 0) {
            return CUT[i].kind;
        }
    }
    return CUT_NONE;
}

const cut_content_row_t *cut_content_at(uint32_t index)
{
    return index < CUT_CONTENT_ROWS ? &CUT[index] : NULL;
}

const char *cut_content_wearable_at(uint32_t index)
{
    uint32_t i;

    for (i = 0; i < CUT_CONTENT_ROWS; ++i) {
        if (CUT[i].wearable && index-- == 0u) {
            return CUT[i].file;
        }
    }
    return NULL;
}
