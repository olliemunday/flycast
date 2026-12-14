#pragma once
#include "types.h"
#include "stdclass.h"

//main system mem
extern RamRegion mem_b;

#include "hw/mem/addrspace.h"
#include "sh4_if.h"

#ifdef _MSC_VER
	typedef u8 (DYNACALL *ReadMem8Func)(u32 addr);
	typedef u16 (DYNACALL *ReadMem16Func)(u32 addr);
	typedef u32 (DYNACALL *ReadMem32Func)(u32 addr);
	typedef u64 (DYNACALL *ReadMem64Func)(u32 addr);

	typedef void (DYNACALL *WriteMem8Func)(u32 addr, u8 data);
	typedef void (DYNACALL *WriteMem16Func)(u32 addr, u16 data);
	typedef void (DYNACALL *WriteMem32Func)(u32 addr, u32 data);
	typedef void (DYNACALL *WriteMem64Func)(u32 addr, u64 data);
#else
	typedef u8 DYNACALL (*ReadMem8Func)(u32 addr);
	typedef u16 DYNACALL (*ReadMem16Func)(u32 addr);
	typedef u32 DYNACALL (*ReadMem32Func)(u32 addr);
	typedef u64 DYNACALL (*ReadMem64Func)(u32 addr);

	typedef void DYNACALL (*WriteMem8Func)(u32 addr, u8 data);
	typedef void DYNACALL (*WriteMem16Func)(u32 addr, u16 data);
	typedef void DYNACALL (*WriteMem32Func)(u32 addr, u32 data);
	typedef void DYNACALL (*WriteMem64Func)(u32 addr, u64 data);
#endif

extern ReadMem8Func ReadMem8;
extern ReadMem16Func ReadMem16;
extern ReadMem16Func IReadMem16;
extern ReadMem32Func ReadMem32;
extern ReadMem64Func ReadMem64;

extern WriteMem8Func WriteMem8;
extern WriteMem16Func WriteMem16;
extern WriteMem32Func WriteMem32;
extern WriteMem64Func WriteMem64;

#if defined(__EMSCRIPTEN__) && !defined(STRICT_MODE)
// wasm interpreter: the same lookup as addrspace::readt/writet, inlined into the opcode handlers instead of an
// indirect call through ReadMem32 etc. (no fastmem on wasm). Only without the MMU; handlers keep their path.
#define SH4_INLINE_MEM 1
extern bool mmuOn;	// hw/sh4/modules/mmu.h (not included here: its includes clash with the interpreter's)
namespace addrspace { extern void* memInfo_ptr[0x100]; }
// Set by every write and every non-memory (handler) read; the interpreter's idle-loop check (sh4_interpreter.cpp).
extern bool sh4IdleDirty;
template<typename T, typename F>
static inline T sh4InlineRead(u32 addr, F slow)
{
	if (!mmuOn)
	{
		const uintptr_t iirf = (uintptr_t)addrspace::memInfo_ptr[addr >> 24];
		u8 *ptr = (u8 *)(iirf & ~(uintptr_t)0x1F);
		if (likely(ptr != nullptr))
		{
			addr <<= (iirf & 0x1F);
			addr >>= (iirf & 0x1F);
			T v;
			memcpy(&v, ptr + addr, sizeof(T));
			return v;
		}
	}
	sh4IdleDirty = true;
	return slow(addr);
}
template<typename T, typename F>
static inline void sh4InlineWrite(u32 addr, T data, F slow)
{
	sh4IdleDirty = true;
	if (!mmuOn)
	{
		const uintptr_t iirf = (uintptr_t)addrspace::memInfo_ptr[addr >> 24];
		u8 *ptr = (u8 *)(iirf & ~(uintptr_t)0x1F);
		if (likely(ptr != nullptr))
		{
			addr <<= (iirf & 0x1F);
			addr >>= (iirf & 0x1F);
			memcpy(ptr + addr, &data, sizeof(T));
			return;
		}
	}
	slow(addr, data);
}
// For the interpreter's sources only (they define SH4_USE_INLINE_MEM before including this header).
#ifdef SH4_USE_INLINE_MEM
#define ReadMem8(a) sh4InlineRead<u8>(a, ReadMem8)
#define ReadMem16(a) sh4InlineRead<u16>(a, ReadMem16)
#define IReadMem16(a) sh4InlineRead<u16>(a, IReadMem16)
#define ReadMem32(a) sh4InlineRead<u32>(a, ReadMem32)
#define ReadMem64(a) sh4InlineRead<u64>(a, ReadMem64)
#define WriteMem8(a, d) sh4InlineWrite<u8>(a, d, WriteMem8)
#define WriteMem16(a, d) sh4InlineWrite<u16>(a, d, WriteMem16)
#define WriteMem32(a, d) sh4InlineWrite<u32>(a, d, WriteMem32)
#define WriteMem64(a, d) sh4InlineWrite<u64>(a, d, WriteMem64)
#endif
#endif

#define ReadMem8_nommu addrspace::read8
#define ReadMem16_nommu addrspace::read16
#define ReadMem32_nommu addrspace::read32

#define WriteMem8_nommu addrspace::write8
#define WriteMem16_nommu addrspace::write16
#define WriteMem32_nommu addrspace::write32

void WriteMemBlock_nommu_ptr(u32 dst, const u32 *src, u32 size);
void WriteMemBlock_nommu_sq(u32 dst, const SQBuffer *src);
void WriteMemBlock_nommu_dma(u32 dst, u32 src, u32 size);

//Init/Res/Term
void mem_Init();
void mem_Term();
void mem_Reset(bool hard);
void mem_map_default();

//Get pointer to ram area , 0 if error
//For debugger(gdb) - dynarec
u8* GetMemPtr(u32 Addr,u32 size);

static inline bool IsOnRam(u32 addr)
{
	// in area 3 but not in P4
	return ((addr >> 26) & 7) == 3 && ((addr >> 29) & 7) != 7;
}

void SetMemoryHandlers();
