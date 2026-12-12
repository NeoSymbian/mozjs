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
// committed bytes and their high-water mark, logged per 4 MiB (WB10i: what Ion and wasm cost)
size_t gCommitted;  // GCC atomics (<atomic> would redefine e32's placement new)
size_t gLogged;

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
    return false;
  }
  size_t now = __atomic_add_fetch(&gCommitted, aBytes, __ATOMIC_RELAXED);
  size_t mark = now & ~size_t((4 << 20) - 1);
  size_t logged = __atomic_load_n(&gLogged, __ATOMIC_RELAXED);
  if (mark > logged && __atomic_compare_exchange_n(&gLogged, &logged, mark, false, __ATOMIC_RELAXED,
                                                   __ATOMIC_RELAXED)) {
    RDebug::Printf("js jit: %d MiB of code committed", TInt(mark >> 20));
  }
  return true;
}

void DecommitCode(void* aAddr, size_t aBytes) {
  gChunk.Decommit(TInt(reinterpret_cast<uintptr_t>(aAddr) - gBase), TInt(aBytes));
  __atomic_sub_fetch(&gCommitted, aBytes, __ATOMIC_RELAXED);
}

void FlushCode(void* aCode, size_t aSize) { User::IMB_Range(aCode, static_cast<TUint8*>(aCode) + aSize); }

}  // namespace js::jit::symbian
