#include "gfx/descriptor_allocator.hpp"
#include "core/log.hpp"
#include <map>

using namespace fluffy_fox::gfx;

DescriptorAllocator::DescriptorAllocator(
	const Device& device,
	const vk::raii::DescriptorSetLayout& layout,
	std::span<const vk::DescriptorSetLayoutBinding> bindings,
	u32 initial_set_count
) :
	device_(device),
	layout_(layout),
	bindings_(bindings.begin(), bindings.end()),
	curr_set_count_(initial_set_count),
	curr_pool_(create_pool(initial_set_count))
{
	log::info("allocator created!");
}

vk::raii::DescriptorPool DescriptorAllocator::create_pool(
	u32 set_count
) const
{
	std::vector<vk::DescriptorPoolSize> sizes = sizes_for(bindings_, set_count);

	vk::DescriptorPoolCreateInfo pool_info {
		// .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, // no eFreeDescriptorSet - sets are reclaimed when the pool dies
		.maxSets = set_count,
		.poolSizeCount = static_cast<u32>(sizes.size()),
		.pPoolSizes = sizes.data()
	};

	return vk::raii::DescriptorPool(device_.logical(), pool_info);
}

std::optional<vk::DescriptorSet> DescriptorAllocator::try_allocate(
	vk::raii::DescriptorPool& pool
) const
{
	vk::DescriptorSetAllocateInfo alloc_info {
		.descriptorPool = pool,
		.descriptorSetCount = 1,
		.pSetLayouts = &*layout_
	};

	try // FIXME remove try catch eventually
	{
		std::vector<vk::raii::DescriptorSet> sets = device_.logical().allocateDescriptorSets(alloc_info);
		return sets[0].release(); // take the raw handle, the raii wrapper won't free it
	}
	catch (const vk::OutOfPoolMemoryError&) { return std::nullopt; }
	catch (const vk::FragmentedPoolError&) { return std::nullopt; }
}

vk::DescriptorSet DescriptorAllocator::allocate()
{
	std::optional<vk::DescriptorSet> set = try_allocate(curr_pool_);
	if (set) return *set;

	full_pools_.emplace_back(std::move(curr_pool_));
	curr_set_count_ = std::min(curr_set_count_ * 2, 4096u); // not to make pools too big
	curr_pool_ = create_pool(curr_set_count_);

	set = try_allocate(curr_pool_);
	if (!set) log::fatal("DescriptorAllocator: allocation failed.");
	return *set;
}

std::vector<vk::DescriptorPoolSize> DescriptorAllocator::sizes_for(
	std::span<const vk::DescriptorSetLayoutBinding> bindings,
	u32 set_count
)
{
	std::map<vk::DescriptorType, u32> totals;
	for (const vk::DescriptorSetLayoutBinding& binding : bindings)
	{
		totals[binding.descriptorType] += binding.descriptorCount * set_count;
	}

	std::vector<vk::DescriptorPoolSize> sizes;
	for (auto& [type, count] : totals)
	{
		sizes.emplace_back(vk::DescriptorPoolSize {
			.type = type,
			.descriptorCount = count
		});
	}
	return sizes;
}
