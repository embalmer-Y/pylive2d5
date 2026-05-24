#pragma once

#include <CubismFramework.hpp>
#include <ICubismAllocator.hpp>

#include <cstdlib>

namespace live2d::python
{

class CubismAllocator final : public Csm::ICubismAllocator
{
public:
    void* Allocate(const Csm::csmSizeType size) override
    {
        return std::malloc(size);
    }

    void Deallocate(void* memory) override
    {
        std::free(memory);
    }

    void* AllocateAligned(const Csm::csmSizeType size, const Csm::csmUint32 alignment) override
    {
        const std::size_t offset = alignment - 1 + sizeof(void*);
        void* allocation = Allocate(size + static_cast<Csm::csmUint32>(offset));
        std::size_t aligned_address = reinterpret_cast<std::size_t>(allocation) + sizeof(void*);
        const std::size_t shift = aligned_address % alignment;

        if (shift != 0)
        {
            aligned_address += alignment - shift;
        }

        auto* preamble = reinterpret_cast<void**>(aligned_address);
        preamble[-1] = allocation;

        return reinterpret_cast<void*>(aligned_address);
    }

    void DeallocateAligned(void* aligned_memory) override
    {
        auto* preamble = static_cast<void**>(aligned_memory);
        Deallocate(preamble[-1]);
    }
};

} // namespace live2d::python
