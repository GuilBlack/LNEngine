#include "SlabAllocator.h"
#include "Engine/Core/Memory/Alloc.h"
#include <bit>
#include <new>

namespace lne
{
SlabAllocatorCore::SlabAllocatorCore(std::size_t blockSize, std::size_t alignment, std::size_t slabBytes /*= 0*/, std::size_t maxSlabBytes /*= INIT_MAX_GROWTH_SIZE*/)
    : m_BlockSize{ std::max(blockSize, sizeof(FreeBlockNode)) },
    m_Alignment{ std::max(alignment, alignof(FreeBlockNode)) }, m_MaxSlabSize{ maxSlabBytes }
{
    LNE_ASSERT(std::has_single_bit(alignment), "Slab alignment must be a power of two!");

    m_BlockSize = GlobalUtils::AlignmentRoundUp(m_BlockSize, m_Alignment);

    const std::size_t overhead   = sizeof(SlabNode) + (m_Alignment - 1);
    const std::size_t blockCount = slabBytes == 0 ? 16 : 1;
    LNE_ASSERT(m_BlockSize <= (SIZE_MAX - overhead) / blockCount, "Slab size exceeds SIZE_MAX!");

    const std::size_t minimumSize = overhead + blockCount * m_BlockSize;
    m_NextSlabSize                = RoundUpToVPages(std::max(slabBytes, minimumSize));
}

SlabAllocatorCore::~SlabAllocatorCore()
{
    while (m_CurrentSlab != nullptr)
    {
        SlabNode* slab = m_CurrentSlab;
        m_CurrentSlab  = slab->Next;
        LneVirtualFree(slab, slab->Size);
    }
}

void* SlabAllocatorCore::AllocateImpl()
{
    if (m_FreedBlockHead)
    {
        auto* block      = m_FreedBlockHead;
        m_FreedBlockHead = block->Next;
        return block;
    }

    if (m_CurrentBlock == m_EndOfSlab)
        Grow();

    auto* block     = m_CurrentBlock;
    m_CurrentBlock += m_BlockSize;
    return block;
}

void SlabAllocatorCore::DeallocateImpl(void* block)
{
    LNE_ASSERT(reinterpret_cast<std::uintptr_t>(block) % m_Alignment == 0, "Misaligned slab block");
    LNE_ASSERT(block != m_FreedBlockHead, "Slab block was already returned");
    m_FreedBlockHead = ::new(block) FreeBlockNode{ m_FreedBlockHead };
}

void SlabAllocatorCore::Grow()
{
    void* memory = LneVirtualAlloc(m_NextSlabSize);
    LNE_ASSERT(memory != nullptr, "Failed to allocate virtual memory for slab");

    void* firstBlock   = static_cast<u8*>(memory) + sizeof(SlabNode);
    std::size_t usable = m_NextSlabSize - sizeof(SlabNode);
    LNE_ASSERT(std::align(m_Alignment, m_BlockSize, firstBlock, usable), "Slab must fit at least one aligned block");

    m_CurrentSlab  = ::new(memory) SlabNode{ m_CurrentSlab, m_NextSlabSize };
    m_CurrentBlock = static_cast<u8*>(firstBlock);
    m_EndOfSlab    = m_CurrentBlock + (usable / m_BlockSize) * m_BlockSize;

    // Limit automatic growth while preserving larger initial slab sizes.
    m_NextSlabSize = std::min(m_NextSlabSize * 2, m_MaxSlabSize);
}
}
