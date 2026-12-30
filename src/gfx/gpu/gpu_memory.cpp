#include "gfx/gpu/gpu_memory.hpp"
#include "gfx/gpu/gpu2.hpp"
#include "core/log.hpp"

namespace fluffy_fox::gfx
{

GpuMemory::GpuMemory(
	Gpu2& owner,
	Block& block,
	vk::DeviceSize offset,
	vk::DeviceSize size
) :
	owner_(&owner),
	block_(&block),
	offset_(offset),
	size_(size)
{ }

GpuMemory::GpuMemory() :
	owner_(nullptr),
	block_(nullptr),
	offset_(0),
	size_(0)
{ }

GpuMemory::~GpuMemory()
{
	if (owner_)
	{
		owner_->free(*block_, {offset_, size_});
	}
}

GpuMemory::GpuMemory(GpuMemory&& other) :
	owner_(std::exchange(other.owner_, nullptr)),
	block_(std::exchange(other.block_, nullptr)),
	offset_(other.offset_),
	size_(other.size_)
{ }

GpuMemory& GpuMemory::operator=(GpuMemory&& other)
{
	if (this == &other) return *this;

	if (owner_) owner_->free(*block_, {offset_, size_});
	owner_ = std::exchange(other.owner_, nullptr);
	block_ = std::exchange(other.block_, nullptr);
	offset_ = other.offset_;
	size_ = other.size_;

	return *this;
}

vk::DeviceMemory GpuMemory::memory() const
{
	return block_ ? *block_->memory : vk::DeviceMemory{};
}

void* GpuMemory::mapped() const
{
	if (!block_ || !block_->mapped) return nullptr;
	return static_cast<u8*>(block_->mapped) + offset_;
}

void GpuMemory::flush() const
{
	if (!block_ || !block_->mapped)
	{
		log::warn("GpuMemory: attempted to flush non-mapped memory");
		return;
	}

	vk::MappedMemoryRange range {
		.memory = memory(),
		.offset = offset_,
		.size = block_->dedicated ? vk::WholeSize : size_
	};

	owner_->device_.logical().flushMappedMemoryRanges(range);
}
void GpuMemory::invalidate() const
{
	if (!block_ || !block_->mapped)
	{
		log::warn("GpuMemory: attempted to invalidate non-mapped memory");
		return;
	}

	vk::MappedMemoryRange range {
		.memory = memory(),
		.offset = offset_,
		.size = block_->dedicated ? vk::WholeSize : size_
	};

	owner_->device_.logical().invalidateMappedMemoryRanges(range);
}

}
