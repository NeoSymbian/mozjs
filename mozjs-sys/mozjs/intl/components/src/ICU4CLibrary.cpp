/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "mozilla/intl/ICU4CLibrary.h"

#include "unicode/putil.h"
#include "unicode/uclean.h"
#include "unicode/utypes.h"
#include "unicode/uversion.h"

#ifdef __symbian__
#  include <stdio.h>
#  include <stdlib.h>

#  include "mozilla/SymbianOS.h"
#  include "unicode/udata.h"

// NeoSymbian (browser WB8a): ICU's data is not linked in (icu_data.S is an
// empty package on Symbian). It is a file cut to en, hy, ru
// (etc/neosymbian-icu-data.sh), read once into the heap: from C: first, so a
// new file can be tried without a new ROM, else from the ROM (Z:).
static void NeoSymbianLoadICUData() {
  static const char* const kPaths[] = {
      "C:\\resource\\neoweb\\" U_ICUDATA_NAME ".dat",
      "Z:\\resource\\neoweb\\" U_ICUDATA_NAME ".dat"};
  for (const char* path : kPaths) {
    FILE* file = fopen(path, "rb");
    if (!file) {
      continue;
    }
    long size = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
    void* data = size > 0 ? malloc(size) : nullptr;
    bool read = data && fseek(file, 0, SEEK_SET) == 0 &&
                fread(data, 1, size, file) == size_t(size);
    fclose(file);
    UErrorCode status = read ? U_ZERO_ERROR : U_FILE_ACCESS_ERROR;
    if (read) {
      udata_setCommonData(data, &status);  // keeps |data| until u_cleanup
      if (U_SUCCESS(status)) {
        MozSymbianLog("ICU data: %s, %ld bytes", path, size);
        return;
      }
    }
    MozSymbianLog("ICU data: %s unusable (%s)", path, u_errorName(status));
    free(data);
  }
  MozSymbianLog("ICU data: no " U_ICUDATA_NAME ".dat on C: or Z:");
}
#endif

namespace mozilla::intl {

ICUResult ICU4CLibrary::Initialize() {
#ifdef __symbian__
  NeoSymbianLoadICUData();
#endif
#if !MOZ_SYSTEM_ICU
  // Explicitly set the data directory to its default value, but only when we're
  // sure that we use our in-tree ICU copy. See bug 1527879 and ICU bug
  // report <https://unicode-org.atlassian.net/browse/ICU-20491>.
  u_setDataDirectory("");
#endif

  UErrorCode status = U_ZERO_ERROR;
  u_init(&status);
  return ToICUResult(status);
}

void ICU4CLibrary::Cleanup() { u_cleanup(); }

ICUResult ICU4CLibrary::SetMemoryFunctions(MemoryFunctions aMemoryFunctions) {
  UErrorCode status = U_ZERO_ERROR;
  u_setMemoryFunctions(/* context = */ nullptr, aMemoryFunctions.mAllocFn,
                       aMemoryFunctions.mReallocFn, aMemoryFunctions.mFreeFn,
                       &status);
  return ToICUResult(status);
}

Span<const char> ICU4CLibrary::GetVersion() {
  return MakeStringSpan(U_ICU_VERSION);
}

}  // namespace mozilla::intl
