/* SPDX-License-Identifier: Apache-2.0
 * NeoSymbian (browser WB8d): the JIT's executable memory from one disconnected EKA2 code chunk
 * (ProcessExecutableMemorySymbian.cpp). P.I.P.S. mmap has no PROT_EXEC and its mprotect does nothing; a local chunk
 * created with ECode is EUserSelfModCode, mapped read/write/execute, and a disconnected one commits and decommits any
 * page. No EKA2 types here, so SpiderMonkey's sources never see the e32 headers. */

#ifndef jit_ProcessExecutableMemorySymbian_h
#define jit_ProcessExecutableMemorySymbian_h

#include <stddef.h>

namespace js::jit::symbian {

// Reserve `bytes` of address space (nothing committed); null if the process can't get it.
void* ReserveCode(size_t bytes);
// Close the chunk Reserve made.
void ReleaseCode();
// Commit pages of the reservation (read/write/execute); false when memory is out.
bool CommitCode(void* addr, size_t bytes);
// Decommit pages, which then fault until committed again.
void DecommitCode(void* addr, size_t bytes);
// User::IMB_Range: make code written to [code, code+size) visible to instruction fetch on every CPU.
void FlushCode(void* code, size_t size);

}  // namespace js::jit::symbian

#endif  // jit_ProcessExecutableMemorySymbian_h
