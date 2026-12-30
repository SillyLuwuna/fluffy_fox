#include "gfx/gpu/gpu2.hpp"
#include "gfx/gpu/gpu_memory.hpp"
#include "core/log.hpp"

namespace fluffy_fox::gfx
{
Gpu2::Gpu2(
	const Device& device,
	vk::DeviceSize block_size
) :
	device_(device),
	memory_properties_(device.physical().getMemoryProperties()),
	non_coherent_atom_size_(device.physical().getProperties().limits.nonCoherentAtomSize),
	block_size_(block_size)
{ }

GpuMemory Gpu2::alloc(
	const vk::MemoryRequirements& requirements,
	vk::MemoryPropertyFlags memory_properties,
	ResourceKind kind,
	const vk::MemoryDedicatedAllocateInfo* dedicated
)
{
	const u32 type = find_memory_type(requirements.memoryTypeBits, memory_properties);
	const vk::MemoryType& memory_type = memory_properties_.memoryTypes[type];
	const vk::MemoryPropertyFlags flags = memory_type.propertyFlags;

	vk::DeviceSize size = requirements.size;
	vk::DeviceSize alignment = requirements.alignment;

	// keep non-coherent allocations on atom boundaries so flushing is legal
	const bool non_coherent =
		(flags & vk::MemoryPropertyFlagBits::eHostVisible) &&
		!(flags & vk::MemoryPropertyFlagBits::eHostCoherent);

	if (non_coherent && !dedicated)
	{
		alignment = std::max(alignment, non_coherent_atom_size_);
		size = align_up(size, non_coherent_atom_size_);
	}

	// don't let one small block eat a small heap
	const vk::DeviceSize block_size = std::min(
		block_size_,
		memory_properties_.memoryHeaps[memory_type.heapIndex].size / 8
	);

	if (dedicated || is_big_allocation(size, block_size))
	{
		Block& block = create_block(size, type, kind, true, dedicated);
		return GpuMemory(*this, block, 0, size);
	}

	vk::DeviceSize offset = 0;
	for (std::unique_ptr<Block>& block : blocks_)
	{
		if (block->dedicated || block->memory_type != type || block->kind != kind) continue;

		if (try_fit_in_block(*block, offset, alignment, size))
		{
			return GpuMemory(*this, *block, offset, size);
		}
	}

	Block& block = create_block(block_size, type, kind, false, nullptr);
	if (!try_fit_in_block(block, offset, alignment, size))
	{
		log::fatal("Gpu: allocation does not fit in a new block");
	}

	return GpuMemory(*this, block, offset, size);
}

void Gpu2::free(Block& block, Range range)
{
	if (block.dedicated)
	{
		std::erase_if(blocks_, [&](const auto& b) {
			return b.get() == &block;
		});
		return;
	}

	auto next = std::lower_bound(
		block.free.begin(),
		block.free.end(),
		range.offset,
		[](const Range& r, vk::DeviceSize offset) {
			return r.offset < offset;
		}
	);

	// merge with the range after
	if (next != block.free.end() && (range.offset + range.size == next->offset))
	{
		range.size += next->size;
		next = block.free.erase(next);
	}

	// merge with the range before
	if (next != block.free.begin())
	{
		auto prev = std::prev(next);
		if (prev->offset + prev->size == range.offset)
		{
			prev->size += range.size;
			return;
		}
	}
	block.free.insert(next, range);
}

bool Gpu2::try_fit_in_block(
	Block& out_block,
	vk::DeviceSize& out_offset,
	vk::DeviceSize alignment,
	vk::DeviceSize size
)
{
	for (auto it = out_block.free.begin(); it != out_block.free.end(); it++)
	{
		out_offset = align_up(it->offset, alignment);
		const vk::DeviceSize end = it->offset + it->size;
		if (out_offset + size > end) continue;

		const Range before {it->offset, out_offset - it->offset};
		const Range after {out_offset + size, end - (out_offset + size)};

		it = out_block.free.erase(it);
		if (after.size > 0)
		{
			it = out_block.free.insert(it, after);
		}
		if (before.size > 0)
		{
			out_block.free.insert(it, before);
		}

		return true;
	}

	return false;
}

u32 Gpu2::find_memory_type(u32 type_bits, vk::MemoryPropertyFlags properties) const
{
	for (u32 i = 0; i < memory_properties_.memoryTypeCount; i++)
	{
		if ((type_bits & (1u << i)) &&
			(memory_properties_.memoryTypes[i].propertyFlags & properties) == properties)
		{
			return i;
		}
	}

	log::fatal("Gpu: no suitable memory type");
}

vk::DeviceSize Gpu2::align_up(vk::DeviceSize value, vk::DeviceSize alignment)
{
	return (value + alignment - 1) & ~(alignment - 1);
}

Block& Gpu2::create_block(
	vk::DeviceSize size,
	u32 memory_type,
	ResourceKind kind,
	bool dedicated,
	const void* next
)
{
	std::unique_ptr<Block> block = std::make_unique<Block>();
	block->memory = vk::raii::DeviceMemory(
		device_.logical(),
		vk::MemoryAllocateInfo {
			.pNext = next,
			.allocationSize = size,
			.memoryTypeIndex = memory_type
		}
	);

	block->size = size;
	block->memory_type = memory_type;
	block->kind = kind;
	block->dedicated = dedicated;
	if (!dedicated) block->free.push_back({0, size});

	vk::MemoryPropertyFlags flags = memory_properties_.memoryTypes[memory_type].propertyFlags;
	if (flags & vk::MemoryPropertyFlagBits::eHostVisible)
	{
		block->mapped = block->memory.mapMemory(0, vk::WholeSize);
	}

	blocks_.push_back(std::move(block));
	return *blocks_.back();
}

GpuBuffer2 Gpu2::create_buffer(
	const vk::BufferCreateInfo& info,
	vk::MemoryPropertyFlags memory_properties
)
{
	vk::raii::Buffer buffer (device_.logical(), info);

	auto chain = device_.logical().getBufferMemoryRequirements2<
		vk::MemoryRequirements2,
		vk::MemoryDedicatedRequirements
	>(vk::BufferMemoryRequirementsInfo2{.buffer = *buffer});

	const auto& wants = chain.get<vk::MemoryDedicatedRequirements>();

	vk::MemoryDedicatedAllocateInfo dedicated {.buffer = *buffer};

	GpuMemory memory = alloc(
		chain.get<vk::MemoryRequirements2>().memoryRequirements,
		memory_properties,
		ResourceKind::Linear,
		wants.prefersDedicatedAllocation || wants.requiresDedicatedAllocation
			? &dedicated : nullptr
	);

	buffer.bindMemory(memory.memory(), memory.offset());
	return {std::move(memory), std::move(buffer)};
}

GpuImage2 Gpu2::create_image(
	const vk::ImageCreateInfo& info,
	vk::MemoryPropertyFlags memory_properties
)
{
	vk::raii::Image image(device_.logical(), info);

	auto chain = device_.logical().getImageMemoryRequirements2<
		vk::MemoryRequirements2,
		vk::MemoryDedicatedRequirements
	>(vk::ImageMemoryRequirementsInfo2{.image= *image});

	const auto& wants = chain.get<vk::MemoryDedicatedRequirements>();

	vk::MemoryDedicatedAllocateInfo dedicated {.image = *image};

	GpuMemory memory = alloc(
		chain.get<vk::MemoryRequirements2>().memoryRequirements,
		memory_properties,
		info.tiling == vk::ImageTiling::eLinear
			? ResourceKind::Linear
			: ResourceKind::Optimal,
		wants.prefersDedicatedAllocation || wants.requiresDedicatedAllocation
			? &dedicated : nullptr
	);

	image.bindMemory(memory.memory(), memory.offset());
	return {std::move(memory), std::move(image)};
}

}
