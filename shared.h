#ifndef SHARED_H_
#define SHARED_H_

#define BUILD_FOLDER "build/"

#define COB_IMPLEMENTATION
#include "cob.h"

static inline CobFlags *cob_default_flags(Cob *f)
{
    CobFlags *fl = cob_flags_new(f);
    cob_flags_add_cflag(fl, "-Wall");
    cob_flags_add_cflag(fl, "-Wextra");
    cob_flags_add_cflag(fl, "-Wpedantic");
    return fl;
}

#endif /* SHARED_H_ */
