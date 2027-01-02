#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <utility>
#include "Engine/Core/Utils/_Defines.h"
#include "Engine/Core/Utils/Log.h"

namespace lne
{
class SlabAllocatorCore
{
public:
    std::size_t         GetBlockSize() const noexcept { return m_BlockSize; }
    std::size_t         GetAlignment() const noexcept { return m_Alignment; }

protected:
    static constexpr std::size_t INIT_MAX_GROWTH_SIZE = ToMiB(64);
    SlabAllocatorCore(std::size_t blockSize, std::size_t alignment,
                      std::size_t slabBytes = 0, std::size_t maxSlabBytes = INIT_MAX_GROWTH_SIZE);
    NON_COPYABLE_AND_MOVABLE(SlabAllocatorCore)

    ~SlabAllocatorCore();

    /**
     * Allocates a block of memory of the blockSize that you inputed into the constructor.
     * This block size is aligned by the alignment that you gave.
     * @return a void ptr of at least the block size that you gave with the correct alignment.
     */
    void*               AllocateImpl();
    /**
     * Deallocates a memory block. !!!! Expects that you handled the destruction
     * logic of your object before returning the block to the allocator.
     * @param block is a block of memory that was returned by the Allocate method.
     */
    void                DeallocateImpl(void* block);

private:
    struct SlabNode
    {
        SlabNode*   Next;
        std::size_t Size;
    };

    struct FreeBlockNode
    {
        FreeBlockNode* Next;
    };

    std::size_t    m_BlockSize;
    std::size_t    m_Alignment;
    std::size_t    m_MaxSlabSize;
    std::size_t    m_NextSlabSize;
    SlabNode*      m_CurrentSlab{};
    u8*            m_EndOfSlab{};
    FreeBlockNode* m_FreedBlockHead{};
    u8*            m_CurrentBlock{};

    void                Grow();
};

struct NullMutex
{
    constexpr void      lock() noexcept {}
    constexpr void      unlock() noexcept {}
};

template<typename T>
concept SlabAllocSyncPolicy = requires(T& mutex)
{
    mutex.lock();
    mutex.unlock();
};

template<SlabAllocSyncPolicy MutexType>
class BasicSlabAllocator : public SlabAllocatorCore
{
public:
    BasicSlabAllocator(std::size_t blockSize, std::size_t alignment,
                       std::size_t slabBytes = 0, std::size_t maxSlabBytes = INIT_MAX_GROWTH_SIZE)
        : SlabAllocatorCore{ blockSize, alignment, slabBytes, maxSlabBytes }
    {}

    void*               Allocate()
    {
        std::lock_guard lock(m_Mutex);
        return AllocateImpl();
    }

    void                Deallocate(void* block)
    {
        if (block == nullptr)
            return;
        std::lock_guard lock(m_Mutex);
        DeallocateImpl(block);
    }

    template<typename T, typename... Args>
    T*                  Create(Args&&... args)
    {
        if (sizeof(T) > GetBlockSize() || alignof(T) > GetAlignment())
        {
            LNE_ASSERT(false, "Object does not fit the slab block size or alignment");
            return nullptr;
        }

        T* object = static_cast<T*>(Allocate());
        try
        {
            return std::construct_at(object, std::forward<Args>(args)...);
        }
        catch (...)
        {
            Deallocate(object);
            LNE_ASSERT(false, "Failed to construct object in slab block");
        }
    }

    template<typename T>
    void                Destroy(T* object)
    {
        if (object == nullptr)
            return;

        std::destroy_at(object);
        Deallocate(object);
    }

private:
    MutexType           m_Mutex{};
};

using SlabAllocator   = BasicSlabAllocator<NullMutex>;
using MTSlabAllocator = BasicSlabAllocator<std::mutex>;
}
