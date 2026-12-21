/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <sys/mman.h>
#include "kernel_operator.h"

int block_idx = 0;
int block_num = 1;
int sub_block_idx = 0;
int g_taskRation = 1;
int32_t g_coreType = AscendC::MIX;
KernelMode g_kernelMode{};
AscendC::TPipe* GetTPipePtr()
{
#ifdef SPLIT_CORE_CUBE
    return g_cubeTPipePtr;
#elif defined(SPLIT_CORE_VEC)
    return g_vecTPipePtr;
#else
    return g_tPipePtr;
#endif
}
uint8_t* GetSysWorkSpacePtr() { return g_sysWorkspaceReserved; }
void* GmAlloc(size_t size) { return std::calloc(1, size); }
void GmFree(void* ptr) { std::free(ptr); }
void trap()
{
    llt::Record("trap");
#if __NPU_ARCH__ == 2201
    AscendC::KernelRaise::GetInstance().Raise(SIGABRT);
#endif
}
namespace AscendC {
void SetGCoreType(int value)
{
    g_coreType = value;
    g_taskRation = value != 0 && g_kernelMode == KernelMode::MIX_MODE ? 2 : 1;
}
bool g_isAtomic = false;
ProcessLock* ProcessLock::processLock = nullptr;
ProcessLock::ProcessLock()
{
    pthread_rwlockattr_init(&attr);
    pthread_rwlockattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_rwlock_init(&lock, &attr);
}
ProcessLock::~ProcessLock()
{
    pthread_rwlock_destroy(&lock);
    pthread_rwlockattr_destroy(&attr);
}
ProcessLock* ProcessLock::CreateLock()
{
    void* address = mmap(nullptr, sizeof(ProcessLock), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (address == MAP_FAILED) {
        processLock = static_cast<ProcessLock*>(address);
        std::raise(SIGABRT);
        return processLock;
    }
    processLock = new (address) ProcessLock();
    return processLock;
}
void ProcessLock::FreeLock()
{
    if (processLock && processLock != MAP_FAILED) {
        processLock->~ProcessLock();
        munmap(processLock, sizeof(ProcessLock));
    }
    processLock = nullptr;
}
int ProcessLock::Read() { return pthread_rwlock_rdlock(&lock); }
int ProcessLock::Write() { return pthread_rwlock_wrlock(&lock); }
int ProcessLock::Unlock() { return pthread_rwlock_unlock(&lock); }
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
bool BufIdTracker::AddBufIdEvent(uint8_t id, pipe_t pipe, bool mode, bool released)
{
    auto& events = g_coreType == AIC ? bufIdMapAic_ : bufIdMapAiv_;
    auto it = events.find(id);
    if (it != events.end() && it->second.released == released) {
        (g_coreType == AIC ? aicState_ : aivState_) = false;
        return false;
    }
    events[id] = {pipe, mode, released};
    return true;
}
bool BufIdTracker::GetState() { return g_coreType == AIC ? aicState_ : aivState_; }
#endif
namespace check {
#if __NPU_ARCH__ == 2201 || defined(ASC_LLT_LEGACY_ARCH)
bool CheckFuncLoadData2dImpl(LoadData2dApiParams& p, const char*) { return p.srcDtypeBytes && p.dstDtypeBytes; }
bool CheckFuncLoadData3dv2ProImpl(LoadData3dv2ProApiParams& p, const char*)
{
    return p.srcDtypeBytes && p.dstDtypeBytes;
}
#endif
bool CheckFuncDataCopyPadImpl(DataCopyPadApiParams& p, const char*) { return p.dstDtypeBytes && p.srcDtypeBytes; }
bool CheckFuncInitConstValueImpl(CubeInitConstValueApiParams& p, const char*) { return p.dstDtypeBytes != 0; }
bool CheckFuncLoadData2dv2Impl(LoadData2dv2ApiParams& p, const char*) { return p.srcDtypeBytes && p.dstDtypeBytes; }
bool CheckFuncDataCopyImpl(DataCopyApiParams& params, const char*)
{
    return params.srcDtypeBytes && params.dstDtypeBytes;
}
bool CheckFunDupImpl(VecDupApiParams& params, const char*) { return params.dstDtypeBytes != 0; }
} // namespace check
} // namespace AscendC
vector_bool pset_b8(Pat) { return UINT16_MAX; }
vector_bool pset_b16(Pat) { return UINT16_MAX; }
vector_bool pset_b32(Pat) { return UINT16_MAX; }
#define LLT_REG_TRACE(op) \
    void op(...) { llt::Record(#op); }
LLT_REG_TRACE(chistv2)
LLT_REG_TRACE(dhistv2)
LLT_REG_TRACE(pld)
LLT_REG_TRACE(plds)
vector_bool ppack(...) { return UINT16_MAX; }
LLT_REG_TRACE(pst)
LLT_REG_TRACE(psts)
vector_bool punpack(...) { return UINT16_MAX; }
LLT_REG_TRACE(vabs)
LLT_REG_TRACE(vabsdif)
LLT_REG_TRACE(vadds)
LLT_REG_TRACE(vand)
LLT_REG_TRACE(vcadd)
LLT_REG_TRACE(vcgadd)
LLT_REG_TRACE(vcgmax)
LLT_REG_TRACE(vcgmin)
LLT_REG_TRACE(vci)
LLT_REG_TRACE(vcmax)
LLT_REG_TRACE(vcmin)
LLT_REG_TRACE(vcvt)
LLT_REG_TRACE(vcvt_s42bf16)
LLT_REG_TRACE(vcvt_s42s16)
LLT_REG_TRACE(vdiv)
LLT_REG_TRACE(vdup)
LLT_REG_TRACE(vexpdif)
LLT_REG_TRACE(vld)
LLT_REG_TRACE(vldas)
LLT_REG_TRACE(vlds)
LLT_REG_TRACE(vldu)
LLT_REG_TRACE(vldus)
LLT_REG_TRACE(vln)
LLT_REG_TRACE(vlrelu)
LLT_REG_TRACE(vmadd)
LLT_REG_TRACE(vmaxs)
LLT_REG_TRACE(vmins)
LLT_REG_TRACE(vmov)
LLT_REG_TRACE(vmul)
LLT_REG_TRACE(vmula)
LLT_REG_TRACE(vmuls)
LLT_REG_TRACE(vmulscvt)
LLT_REG_TRACE(vneg)
LLT_REG_TRACE(vnot)
LLT_REG_TRACE(vor)
LLT_REG_TRACE(vpack)
LLT_REG_TRACE(vprelu)
LLT_REG_TRACE(vrelu)
LLT_REG_TRACE(vsldb)
LLT_REG_TRACE(vsqrt)
LLT_REG_TRACE(vsstb)
LLT_REG_TRACE(vst)
LLT_REG_TRACE(vstas)
LLT_REG_TRACE(vsts)
LLT_REG_TRACE(vstu)
LLT_REG_TRACE(vstus)
LLT_REG_TRACE(vsub)
LLT_REG_TRACE(vtrc)
LLT_REG_TRACE(vunpack)
LLT_REG_TRACE(vxor)
#undef LLT_REG_TRACE

#include <gtest/gtest.h>
namespace AscendC {
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
void BufIdTracker::Reset()
{
    bufIdMapAic_.clear();
    bufIdMapAiv_.clear();
    aicState_ = aivState_ = true;
}
#endif
namespace {
struct ResetDeviceState final : testing::EmptyTestEventListener {
private:
    void OnTestStart(const testing::TestInfo&) override
    {
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
        BufIdTracker::GetInstance().Reset();
#endif
        pendingEvents = {};
#if __NPU_ARCH__ == 9201
        for (auto& value : llt::ipcReg)
            value = 0;
        for (auto& value : llt::ipcScb)
            value = 0;
        g_matmulCount = 0;
#endif
        llt::countMode = false;
        llt::control = 0;
        llt::mask = {UINT64_MAX, UINT64_MAX};
#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
        set_ffts_base_addr(0);
#endif
#if __NPU_ARCH__ == 2201
        llt::atomicConfig = 0;
        MaskSetter::Instance().SetMask(true);
        llt::accumulator = 0;
#endif
#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 1001 || __NPU_ARCH__ == 2002
        llt::reservedCount = 0;
#endif
        g_coreType = MIX;
        g_kernelMode = KernelMode::MIX_MODE;
        block_idx = sub_block_idx = 0;
        block_num = 1;
#if __NPU_ARCH__ == 2201 && defined(__DAV_VEC__)
        g_taskRation = 2;
#else
        g_taskRation = 1;
#endif
        conditionRegister = conditionFlag = 0;
        llt::instructionCount = 0;
        llt::lastInstruction = nullptr;
    }
};
struct ListenerRegistration {
    ListenerRegistration() { testing::UnitTest::GetInstance()->listeners().Append(new ResetDeviceState); }
} registration;
} // namespace
} // namespace AscendC

#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
void set_mask_count()
{
    llt::countMode = true;
    llt::control |= 1ULL << 56;
}
#endif
void sprclr(...) { llt::Record("sprclr"); }
void vaxpy(...) { llt::Record("vaxpy"); }
void vsqz(...) { llt::Record("vsqz"); }
void vstur(...) { llt::Record("vstur"); }
namespace AscendC::check {
bool CheckFunDupImplForMaskArray(VecDupApiParams& p, const uint64_t* mask, const char*)
{
    return mask && p.dstDtypeBytes;
}
bool CheckFunReduceImpl(VecReduceApiParams& p, const char*) { return p.dstDtypeBytes != 0; }
static bool FitsVector(uint64_t size, unsigned bytes, unsigned block, unsigned stride, unsigned repeats, uint64_t lanes)
{
    if (!bytes)
        return false;
    if (!repeats || !lanes)
        return true;
    const uint64_t offset = (lanes - 1) * bytes;
    const uint64_t end = 32ULL * ((repeats - 1) * stride + (offset / 32) * block) + offset % 32 + bytes;
    return end <= size;
}

template <class P>
static bool FitsCast(const P& p, uint64_t lanes, bool contiguous = false)
{
    const auto fits = [&](uint64_t size, unsigned bytes, unsigned block, unsigned stride) {
        if (contiguous)
            return bytes && lanes <= size / bytes;
        return FitsVector(size, bytes, block, stride, p.repeatTimes, lanes);
    };
    if constexpr (std::is_same_v<P, VecBinaryApiParams>) {
        if (!fits(p.src1Size, p.src1DtypeBytes, p.src1BlockStride, p.src1RepeatStride))
            return false;
    }
    return fits(p.dstSize, p.dstDtypeBytes, p.dstBlockStride, p.dstRepeatStride) &&
           fits(p.src0Size, p.src0DtypeBytes, p.src0BlockStride, p.src0RepeatStride);
}

static bool IsCast(const char* name)
{
    return name && (std::strcmp(name, "Cast") == 0 || std::strcmp(name, "AddReluCast") == 0 ||
                    std::strcmp(name, "SubReluCast") == 0);
}

static bool IsVectorPosition(uint8_t position);
extern "C" void DlogRecord(uint32_t, int32_t, const char*, ...) __attribute__((weak));
static bool CheckBinaryPosition(const VecBinaryApiParams& p, const char* name)
{
    if (IsVectorPosition(p.dstLogicPos) && IsVectorPosition(p.src0LogicPos) && IsVectorPosition(p.src1LogicPos)) {
        return true;
    }
    if (DlogRecord)
        DlogRecord(0, 3, "%s operands must be in UB\n", name);
    return false;
}

static unsigned LastLane(const uint64_t* mask, unsigned bytes)
{
    for (unsigned i = std::min(128U, 256U / bytes); i > 0; --i) {
        if ((mask[(i - 1) / 64] >> ((i - 1) % 64)) & 1)
            return i;
    }
    return 0;
}

bool CheckFunVecBinaryScalarImpl(VecBinaryScalarApiParams& p, uint64_t mask, const char* name)
{
#if __NPU_ARCH__ == 2201
    MaskSetter::Instance().SetMask(true);
    return p.dstDtypeBytes && (llt::countMode || FitsCast(p, mask));
#else
    return p.dstDtypeBytes && (!IsCast(name) || FitsCast(p, mask));
#endif
}
bool CheckFuncCopyImpl(CopyApiParams& p, uint64_t, const char*) { return p.srcDtypeBytes && p.dstDtypeBytes; }
bool CheckFuncCreateVecIndexImpl(VecCreateVecIndexApiParams& p, const char*) { return p.dstDtypeBytes != 0; }
bool CheckFuncVecBinaryImpl(VecBinaryApiParams& p, const char* name)
{
#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510
    return CheckBinaryPosition(p, name) && FitsCast(p, p.calCount, true);
#else
    return p.dstDtypeBytes != 0;
#endif
}
uint64_t GetHardWarebufferSize(uint8_t index)
{
    const auto& lengths = ConstDefiner::Instance().bufferInitLen;
    auto it = lengths.find(static_cast<Hardware>(index));
    return it != lengths.end() ? it->second : 0;
}
} // namespace AscendC::check

#if __NPU_ARCH__ == 2201 || defined(ASC_LLT_LEGACY_ARCH)
void vmrgsort4(...) { llt::Record("vmrgsort4"); }
void vsel(...) { llt::Record("vsel"); }
#endif
namespace AscendC::check {
bool CheckFunBcBImpl(VecBroadCastApiParams& p, uint32_t, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFunDupImpl(VecDupApiParams& p, uint64_t, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFunProposalImpl(VecProposalApiParams& p, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFunReduceImplMode2(VecReduceApiParams& p, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFunReduceOtherImpl(VecReduceApiParams& p, uint64_t, const char*)
{
    const size_t elements = p.repeatTimes ? (p.repeatTimes - 1) * p.dstRepeatStride + 1 : 0;
    return p.dstDtypeBytes && elements * p.dstDtypeBytes <= p.dstSize;
}
bool CheckFunReduceOtherImplForMaskArray(VecReduceApiParams& p, const uint64_t* mask, char const*)
{
    return mask && p.dstDtypeBytes != 0;
}
bool CheckFunReduceOtherWhlImpl(VecReduceWhlApiParams& p, uint64_t, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFunVecBinaryScalarImpl(VecBinaryScalarApiParams& p, const char* name)
{
#if __NPU_ARCH__ == 2201
    return FitsCast(p, p.calCount, true);
#else
    return p.dstDtypeBytes && (!IsCast(name) || FitsCast(p, p.calCount, true));
#endif
}
bool CheckFunVecBinaryScalarImplForMaskArray(VecBinaryScalarApiParams& p, const uint64_t* mask, char const*)
{
    if (!mask || !p.dstDtypeBytes || !p.src0DtypeBytes)
        return false;
    if (p.repeatTimes == 0 || llt::countMode)
        return true;
    // Byte offset of the final active lane, including the last repeat.
    const unsigned width = std::min(128U, 256U / p.dstDtypeBytes);
    for (int i = width - 1; i >= 0; --i) {
        if (!((mask[i / 64] >> (i % 64)) & 1))
            continue;
        auto end = [&](unsigned bytes, unsigned block, unsigned stride) {
            const unsigned offset = i * bytes;
            return 32ULL * ((p.repeatTimes - 1) * stride + (offset / 32) * block) + offset % 32 + bytes;
        };
        return end(p.dstDtypeBytes, p.dstBlockStride, p.dstRepeatStride) <= p.dstSize &&
               end(p.src0DtypeBytes, p.src0BlockStride, p.src0RepeatStride) <= p.src0Size;
    }
    return true;
}
bool CheckFuncVecBinaryCmpImpl(VecBinaryApiParams& p, uint64_t mask, const char* name)
{
    return p.dstDtypeBytes && (!IsCast(name) || FitsCast(p, mask));
}
bool CheckFuncVecBinaryImpl(VecBinaryApiParams& p, uint64_t mask, const char* name)
{
#if __NPU_ARCH__ == 2201
    return CheckBinaryPosition(p, name) && (llt::countMode || FitsCast(p, mask));
#else
    return p.dstDtypeBytes != 0;
#endif
}
bool CheckFuncVecBinaryImplForMaskArray(VecBinaryApiParams& p, const uint64_t* mask, const char* name)
{
#if __NPU_ARCH__ == 2201
    return mask && p.dstDtypeBytes && CheckBinaryPosition(p, name) &&
           (llt::countMode || FitsCast(p, LastLane(mask, p.dstDtypeBytes)));
#else
    return mask && p.dstDtypeBytes != 0;
#endif
}
bool CheckFuncVecBinaryScalarCmpImpl(VecBinaryScalarApiParams& p, uint64_t, char const*)
{
    return p.dstDtypeBytes != 0;
}
bool CheckFuncVecGatherMaskImpl(VecGatherMaskApiParams& p, uint32_t, char const*) { return p.dstDtypeBytes != 0; }
} // namespace AscendC::check
#ifdef ASC_LLT_LEGACY_ARCH
namespace AscendC {
AtomicType g_atomicType{};
}
void mem_bar(Literal) { llt::Record("mem_bar"); }
vector_bool pset_b32(Literal p) { return pset_b16(p); }
vector_bool plt_b16(...) { return UINT16_MAX; }
vector_bool plt_b32(...) { return UINT16_MAX; }
void copy_cbuf_to_bt(...) { llt::Record("copy_cbuf_to_bt"); }
void copy_cbuf_to_fbuf(...) { llt::Record("copy_cbuf_to_fbuf"); }
void copy_matrix_cc_to_ub(...) { llt::Record("copy_matrix_cc_to_ub"); }
void load_cbuf_to_cb_transpose(...) { llt::Record("load_cbuf_to_cb_transpose"); }
void set_fmatrix(...) { llt::Record("set_fmatrix"); }
void set_fmatrix_b(...) { llt::Record("set_fmatrix_b"); }
void set_loop3_para(...) { llt::Record("set_loop3_para"); }
void set_quant_pre(...) { llt::Record("set_quant_pre"); }
#endif
#if __NPU_ARCH__ == 2002 || __NPU_ARCH__ == 1001
namespace AscendC {
thread_local void* deqTensorPtr = nullptr;
void SetModelDeqTensor(void* address) { deqTensorPtr = address; }
namespace check {
bool CheckFuncBroadCastToMMImpl(VecBroadCastToMMApiParams& p, const char*) { return p.dstDtypeBytes != 0; }
} // namespace check
} // namespace AscendC
void set_mask_count()
{
    llt::countMode = true;
    llt::control |= 1ULL << 56;
}
void create_cbuf_matrix(...) { llt::Record("create_cbuf_matrix"); }
void scatter_vnchwconv_b8(...) { llt::Record("scatter_vnchwconv_b8"); }
void set_va_reg_sb(...) { llt::Record("set_va_reg_sb"); }
void vtranspose(...) { llt::Record("vtranspose"); }
#endif

#if __NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
namespace AscendC {
void CheckNumBlocksForFfts(int blocks)
{
    if (blocks <= 0 || blocks > GetMaxCoreNum())
        throw std::out_of_range("FFTS block count");
    block_num = blocks;
}
} // namespace AscendC
namespace {
constexpr int cubeBase = AscendC::GetMaxCoreNum() * 2;
int currentCore()
{
    return g_coreType == AscendC::AIC_TYPE ? cubeBase + block_idx : block_idx * g_taskRation + sub_block_idx;
}
} // namespace
void set_ffts_base_addr(uint64_t address)
{
    AscendC::g_syncCounterFfts = reinterpret_cast<AscendC::FlagRow*>(address);
    std::memset(AscendC::g_syncCounterEachcore, 0, sizeof(AscendC::g_syncCounterEachcore));
}
void ffts_cross_core_sync(pipe_t, uint64_t config)
{
    using namespace AscendC;
    llt::Record("ffts_cross_core_sync");
    if (!g_syncCounterFfts)
        return;
    const int flag = (config >> 8) & 31;
    const int mode = (config >> 4) & 3;
    const bool cube = g_coreType == AIC_TYPE;
    const int lanes = g_kernelMode == KernelMode::MIX_MODE ? 2 : 1;
    const int start = cube ? cubeBase : 0;
    const int count = block_num * (cube ? 1 : lanes);
    ++g_syncCounterFfts[currentCore()][flag];
    for (int i = start; i < start + count; ++i)
        if (!g_syncCounterFfts[i][flag])
            return;
    for (int i = start; i < start + count; ++i)
        --g_syncCounterFfts[i][flag];
    const bool notifyCube = mode == 2 ? !cube : cube;
    const int target = notifyCube ? cubeBase : 0;
    for (int i = 0; i < block_num * (notifyCube ? 1 : lanes); ++i)
        ++g_syncCounterEachcore[target + i][flag];
}
void wait_flag_dev(int64_t flag)
{
    auto& count = AscendC::g_syncCounterEachcore[currentCore()][flag & 31];
    if (count)
        --count;
    llt::Record("wait_flag_dev");
}
void wait_flag_dev(pipe_t, int64_t flag) { wait_flag_dev(flag); }
void set_intra_block(pipe_t, uint64_t flag)
{
    using namespace AscendC;
    if (g_coreType == AIC_TYPE)
        ++g_syncCounterEachcore[block_idx * 2 + ((flag >> 4) & 1)][flag & 15];
    else
        ++g_syncCounterEachcore[cubeBase + block_idx][(flag & 15) + 16 * sub_block_idx];
}
void wait_intra_block(pipe_t, uint64_t flag) { wait_flag_dev(flag); }
#endif

#if __NPU_ARCH__ == 2201
namespace AscendC {
void SetIndexMatrix(void*) { llt::Record("SetIndexMatrix"); }
} // namespace AscendC
#endif
namespace AscendC::check {
bool CheckFunReduceImpl(VecReduceApiParams& p, uint64_t, const char*) { return p.dstDtypeBytes != 0; }
bool CheckFunReduceImplForMaskArray(VecReduceApiParams& p, const uint64_t* mask, const char*)
{
    return mask && p.dstDtypeBytes;
}
bool CheckFunTransposeImpl(VecTransposeApiParams& p, const char*)
{
    if (!p.dstDtypeBytes || !p.srcDtypeBytes)
        return false;
    if (p.transposeType == TransposeType::TRANSPOSE_TYPE_NONE)
        return true;
    uint64_t elements = uint64_t(p.hSize) * p.wSize;
    if (p.transposeType != TransposeType::TRANSPOSE_ND2ND_B16)
        elements *= uint64_t(p.nSize) * p.cSize;
    return elements <= p.srcSize / p.srcDtypeBytes && elements <= p.dstSize / p.dstDtypeBytes;
}
bool CheckFuncCopyImplForMaskArray(CopyApiParams& p, const uint64_t* mask, const char*)
{
    return mask && p.srcDtypeBytes && p.dstDtypeBytes;
}
bool CheckFuncCreateVecIndexImpl(VecCreateVecIndexApiParams& p, uint64_t, const char*) { return p.dstDtypeBytes != 0; }
bool CheckFuncCreateVecIndexImpl(VecCreateVecIndexApiParams& p, const uint64_t* mask, const char*)
{
    return mask && p.dstDtypeBytes;
}
bool CheckFuncLoadData3dv2Impl(LoadData3dv2ApiParams& p, const char*) { return p.dstDtypeBytes && p.srcDtypeBytes; }
bool CheckFuncLoadImageToLocalImpl(LoadImageToLocalApiParams& p, const char*) { return p.horizSize && p.vertSize; }
bool CheckFuncVecBinaryCmpImpl(VecBinaryApiParams& p, const char* name)
{
    return p.dstDtypeBytes && (!IsCast(name) || FitsCast(p, p.calCount, true));
}
bool CheckFuncVecBinaryCmpImplForMaskArray(VecBinaryApiParams& p, const uint64_t* mask, const char* name)
{
    if (!mask || !p.dstDtypeBytes || !p.src0DtypeBytes)
        return false;
    if (!IsCast(name))
        return true;
    const auto width = std::min(128U, 256U / std::max(p.dstDtypeBytes, p.src0DtypeBytes));
    for (unsigned i = width; i > 0; --i) {
        if ((mask[(i - 1) / 64] >> ((i - 1) % 64)) & 1)
            return FitsCast(p, i);
    }
    return true;
}
} // namespace AscendC::check
#if __NPU_ARCH__ == 2201
void copy_matrix_cc_to_gm(...) { llt::Record("copy_matrix_cc_to_gm"); }
#endif
#if __NPU_ARCH__ != 3510 && __NPU_ARCH__ != 5102 && __NPU_ARCH__ != 9201
#define LLT_AIPP_REGISTER(n) \
    void set_aipp_spr_##n(uint64_t value) { aippRegisters[n] = value; }
static thread_local uint64_t aippRegisters[22];
LLT_AIPP_REGISTER(0)
LLT_AIPP_REGISTER(1)
LLT_AIPP_REGISTER(2)
LLT_AIPP_REGISTER(3)
LLT_AIPP_REGISTER(4)
LLT_AIPP_REGISTER(5)
LLT_AIPP_REGISTER(6)
LLT_AIPP_REGISTER(7)
LLT_AIPP_REGISTER(8)
LLT_AIPP_REGISTER(9)
LLT_AIPP_REGISTER(18)
LLT_AIPP_REGISTER(19)
LLT_AIPP_REGISTER(20)
LLT_AIPP_REGISTER(21)
#undef LLT_AIPP_REGISTER
#endif

void SetSysWorkSpacePtr(uint8_t* ptr) { g_sysWorkspaceReserved = ptr; }
namespace AscendC {
bool g_isVdeq = false;
}
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
void ldva(ub_addr8_t, uint64_t, bool) { llt::Record("ldva"); }
void pstu(...) { llt::Record("pstu"); }
void set_pcie_rd_ctrl(uint64_t) { llt::Record("set_pcie_rd_ctrl"); }
#endif
namespace AscendC::check {
extern "C" void DlogRecord(uint32_t, int32_t, const char*, ...) __attribute__((weak));
static bool IsVectorPosition(uint8_t position)
{
    const auto pos = static_cast<TPosition>(position);
    return pos == TPosition::VECIN || pos == TPosition::VECOUT || pos == TPosition::VECCALC;
}
bool CheckFunScatterImpl(VecScatterApiParams& p, const char*)
{
    const char* invalid = !IsVectorPosition(p.dstLogicPos)       ? "dst" :
                          !IsVectorPosition(p.srcLogicPos)       ? "src" :
                          !IsVectorPosition(p.dstOffsetLogicPos) ? "dstOffset" :
                                                                   nullptr;
    if (invalid && DlogRecord) {
        DlogRecord(0, 3, "Scatter.%s must be in UB\n", invalid);
    }
    return !invalid && p.dstDtypeBytes && p.srcDtypeBytes && p.dstOffsetDtypeBytes;
}
bool CheckFunScatterImpl(VecScatterApiParams& p, uint64_t, const char* name) { return CheckFunScatterImpl(p, name); }
bool CheckFunScatterImplForMaskArray(VecScatterApiParams& p, const uint64_t* mask, const char* name)
{
    return mask && CheckFunScatterImpl(p, name);
}
static bool CheckBilinearRows(const VecBilinearInterpolationApiParams& p)
{
    return p.dstDtypeBytes && (p.vRepeat <= 1 || (p.vROffset * p.dstDtypeBytes) % 32 == 0);
}
bool CheckFuncBilinearInterpolationImpl(VecBilinearInterpolationApiParams& p, const uint64_t* mask, const char*)
{
    return mask && CheckBilinearRows(p);
}
bool CheckFuncBilinearInterpolationImpl(VecBilinearInterpolationApiParams& p, uint64_t, const char*)
{
    return CheckBilinearRows(p);
}
bool CheckFuncCopyImpl(CopyApiParams& p, char const*) { return p.srcDtypeBytes && p.dstDtypeBytes; }
bool CheckFuncGatherbImpl(VecGatherApiParams& p, uint32_t, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFuncVecBinaryScalarCmpImpl(VecBinaryScalarApiParams& p, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFuncVecCmpRgtImpl(VecCmpRgtApiParams& p, uint64_t, char const*) { return p.src0DtypeBytes != 0; }
bool CheckFuncVecCmpRgtImplForMaskArray(VecCmpRgtApiParams& p, const uint64_t* mask, char const*)
{
    return mask && p.src0DtypeBytes != 0;
}
bool CheckFuncVecSelectImpl(VecSelectApiParams& p, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFuncVecSelectImpl(VecSelectApiParams& p, uint64_t, char const*) { return p.dstDtypeBytes != 0; }
bool CheckFuncVecSelectImplForMaskArray(VecSelectApiParams& p, const uint64_t* mask, char const*)
{
    return mask && p.dstDtypeBytes != 0;
}
} // namespace AscendC::check

bfloat16_t& operator+=(bfloat16_t& value, float increment) { return value = value.ToFloat() + increment; }
namespace AscendC {
void SetModelGatherbSrc0Tensor(uint64_t, uint32_t) { llt::Record("SetModelGatherbSrc0Tensor"); }
void __ib_set_stub(int, int, bool) { llt::Record("__ib_set_stub"); }
void __ib_wait_stub(int, int, bool) { llt::Record("__ib_wait_stub"); }
void __sync_all_stub(int, bool) { llt::Record("__sync_all_stub"); }
namespace check {
bool CheckFunReduceOtherWhlImplForMaskArray(VecReduceWhlApiParams& p, const uint64_t* mask, const char*)
{
    return mask && p.dstDtypeBytes;
}
bool CheckFuncDataCopySliceImpl(DataCopySliceApiParams& p, const char*)
{
    if (!IsVectorPosition(p.logicPos)) {
        if (DlogRecord)
            DlogRecord(0, 3, "DataCopy SliceInfo local operand must be in UB\n");
        return false;
    }
    return p.srcDtypeBytes && p.dstDtypeBytes;
}
bool CheckFuncGatherImpl(VecGatherApiParams& p, const char*) { return p.dstDtypeBytes != 0; }
bool CheckFuncGatherImpl(VecGatherApiParams& p, uint64_t, const char*) { return p.dstDtypeBytes != 0; }
#if __NPU_ARCH__ != 3510 && __NPU_ARCH__ != 5102 && __NPU_ARCH__ != 9201
bool CheckFuncLoadData3dv1Impl(LoadData3dv1ApiParams& p, const char*) { return p.dstDtypeBytes && p.srcDtypeBytes; }
#endif
bool CheckSortImpl(SortApiParams& p, const char*) { return p.dstDtypeBytes != 0; }
} // namespace check
} // namespace AscendC
namespace AscendC {
uint64_t g_fixpipeNdNzParam = 0;
}
#if __NPU_ARCH__ == 3510 || __NPU_ARCH__ == 5102 || __NPU_ARCH__ == 9201
void copy_gm_to_cbuf_multi_dn2nz(...) { llt::Record("copy_gm_to_cbuf_multi_dn2nz"); }
void copy_matrix_cc_to_ub(...) { llt::Record("copy_matrix_cc_to_ub"); }
void mad_mx(...) { llt::Record("mad_mx"); }
void set_mte2_src_para(uint64_t) { llt::Record("set_mte2_src_para"); }
#endif
#if __NPU_ARCH__ == 5102
void copy_cbuf_to_bt(...) { llt::Record("copy_cbuf_to_bt"); }
#endif

#ifdef ASC_LLT_LEGACY_ARCH
namespace AscendC {
void SetModelScatterDst0Tensor(uint64_t, uint32_t) { llt::Record("SetModelScatterDst0Tensor"); }
void SetUnzipCompressedLen(uint32_t) { llt::Record("SetUnzipCompressedLen"); }
void SetVbiSrc0Param(half*, int) { llt::Record("SetVbiSrc0Param"); }
namespace check {
bool CheckVectorPadding(VectorPaddingApiParams& p, const char*) { return p.dstDtypeBytes != 0; }
bool CheckVectorPadding(VectorPaddingApiParams& p, uint64_t, const char*) { return p.dstDtypeBytes != 0; }
bool CheckVectorPaddingForMaskArray(VectorPaddingApiParams& p, const uint64_t* mask, const char*)
{
    return mask && p.dstDtypeBytes;
}
} // namespace check
} // namespace AscendC
int64_t get_block_idx() { return block_idx; }
int64_t get_block_num() { return block_num; }
int64_t get_pc() { return reinterpret_cast<int64_t>(__builtin_return_address(0)); }
int64_t get_rsvd_cnt() { return 0; }
vector_bool pset_b8(Literal p) { return pset_b16(p); }
vector_bool plt_b8(...) { return UINT16_MAX; }
vector_bool movp_b16(...) { return UINT16_MAX; }
vector_bool movp_b32(...) { return UINT16_MAX; }
vector_bool pmov(...) { return UINT16_MAX; }
uint64_t get_ar(...) { return 0; }
void set_pad_val_outtoub(uint64_t) { llt::Record("set_pad_val_outtoub"); }
#define LLT_LEGACY_TRACE(name) \
    void name(...) { llt::Record(#name); }
LLT_LEGACY_TRACE(pdintlv_b16)
LLT_LEGACY_TRACE(pdintlv_b8)
LLT_LEGACY_TRACE(pintlv_b16)
LLT_LEGACY_TRACE(scatter_vnchwconv_b16)
LLT_LEGACY_TRACE(set_flag)
LLT_LEGACY_TRACE(wait_flag)
LLT_LEGACY_TRACE(set_fpc)
LLT_LEGACY_TRACE(set_l3d_rpt)
LLT_LEGACY_TRACE(set_mov_pad_val)
LLT_LEGACY_TRACE(vbr)
LLT_LEGACY_TRACE(vcmp_eq)
LLT_LEGACY_TRACE(vcmp_ge)
LLT_LEGACY_TRACE(vcmp_gt)
LLT_LEGACY_TRACE(vcmp_le)
LLT_LEGACY_TRACE(vcmp_lt)
LLT_LEGACY_TRACE(vcmp_ne)
LLT_LEGACY_TRACE(vcmps_eq)
LLT_LEGACY_TRACE(vcmps_ge)
LLT_LEGACY_TRACE(vcmps_gt)
LLT_LEGACY_TRACE(vcmps_le)
LLT_LEGACY_TRACE(vcmps_lt)
LLT_LEGACY_TRACE(vcmps_ne)
LLT_LEGACY_TRACE(vcpadd)
LLT_LEGACY_TRACE(vdintlv)
LLT_LEGACY_TRACE(vgather2)
LLT_LEGACY_TRACE(vgatherb)
LLT_LEGACY_TRACE(vintlv)
LLT_LEGACY_TRACE(vscatter)
LLT_LEGACY_TRACE(vstar)
LLT_LEGACY_TRACE(create_cbuf_matrix_bf16)
#if __NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3102
void set_mask_count()
{
    llt::countMode = true;
    llt::control |= 1ULL << 56;
}
LLT_LEGACY_TRACE(vtranspose)
LLT_LEGACY_TRACE(create_cbuf_matrix)
LLT_LEGACY_TRACE(scatter_vnchwconv_b8)
#endif
#undef LLT_LEGACY_TRACE
#endif
void set_mte2_qtable0(uint64_t) { llt::Record("set_mte2_qtable0"); }
void set_mte2_qtable1(uint64_t) { llt::Record("set_mte2_qtable1"); }

void AscendC::CheckSyncState()
{
    for (size_t src = 0; src < pendingEvents.size(); ++src) {
        for (size_t dst = 0; dst < pendingEvents[src].size(); ++dst) {
            const auto& events = pendingEvents[src][dst];
            for (size_t id = 0; id < events.size(); ++id) {
                if (events[id]) {
                    throw std::logic_error(
                        "unmatched set_flag from pipe " + std::to_string(src) + " to " + std::to_string(dst) +
                        " event " + std::to_string(id));
                }
            }
        }
    }
}
