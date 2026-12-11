/* SPDX-License-Identifier: Apache-2.0
 * NeoSymbian (browser WB8d): the JIT's executable memory (ProcessExecutableMemorySymbian.h). One disconnected local
 * code chunk; the kernel test is e32-rs neowb1's jit_code (commit, write, IMB, call; recommit; patch on every CPU).
 * ProcessExecutableMemory keeps its own page bitmap and lock, so this file only maps calls onto the chunk. */

#include "jit/ProcessExecutableMemorySymbian.h"

// default visibility: Mozilla builds with hidden visibility, and a hidden reference cannot bind to euser's exports
#pragma GCC visibility push(default)
#include <e32debug.h>
#include <e32std.h>
#pragma GCC visibility pop
#include <stdint.h>

namespace js::jit::symbian {

namespace {

// TChunkCreateInfo keeps its type protected and has no setter for "disconnected code": set the bits here.
struct TCodeChunkInfo : public TChunkCreateInfo {
  explicit TCodeChunkInfo(TInt aMaxSize) {
    SetDisconnected(0, 0, aMaxSize);
    iType |= 0x20;  // TChunkCreate::ECode (u32std.h): EUserSelfModCode, user read/write/execute
  }
};

RChunk gChunk;
uintptr_t gBase;

}  // namespace

void* ReserveCode(size_t aBytes) {
  TCodeChunkInfo info{TInt(aBytes)};
  TInt r = gChunk.Create(info);
  if (r != KErrNone) {
    RDebug::Printf("js jit: no %d MiB code chunk (%d)", TInt(aBytes >> 20), r);
    return nullptr;
  }
  gBase = reinterpret_cast<uintptr_t>(gChunk.Base());
  RDebug::Printf("js jit: %d MiB code at %08x", TInt(aBytes >> 20), TUint(gBase));
  return gChunk.Base();
}

void ReleaseCode() {
  gChunk.Close();
  gBase = 0;
}

bool CommitCode(void* aAddr, size_t aBytes) {
  TInt r = gChunk.Commit(TInt(reinterpret_cast<uintptr_t>(aAddr) - gBase), TInt(aBytes));
  if (r != KErrNone) {
    RDebug::Printf("js jit: commit %d KiB failed (%d)", TInt(aBytes >> 10), r);
  }
  return r == KErrNone;
}

void DecommitCode(void* aAddr, size_t aBytes) {
  gChunk.Decommit(TInt(reinterpret_cast<uintptr_t>(aAddr) - gBase), TInt(aBytes));
}

void FlushCode(void* aCode, size_t aSize) { User::IMB_Range(aCode, static_cast<TUint8*>(aCode) + aSize); }

}  // namespace js::jit::symbian
