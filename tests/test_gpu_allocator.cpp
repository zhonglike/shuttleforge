// GPU suballocator tests (WF-M3-003, closes TD-M2-02): block pooling,
// best-fit reuse, alignment isolation, dedicated allocations, budget
// enforcement, fragmentation statistics and multi-resource stress.

#include <cstdint>
#include <cstring>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/rhi/rhi.h"

namespace {

struct AllocFixture {
  std::unique_ptr<wf::rhi::Device> device;
  AllocFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
  }
};

wf::rhi::BufferHandle make_buffer(wf::rhi::Device& device, std::uint64_t size, bool host_visible) {
  wf::rhi::BufferDesc desc;
  desc.size = size;
  desc.usage = wf::rhi::BufferUsage::Storage | wf::rhi::BufferUsage::TransferDst;
  desc.host_visible = host_visible;
  auto buffer = device.create_buffer(desc);
  REQUIRE(buffer.ok());
  return buffer.value();
}

void fill_and_verify(wf::rhi::Device& device, wf::rhi::BufferHandle buffer, std::uint64_t size,
                     std::uint8_t seed) {
  std::vector<std::uint8_t> data(static_cast<std::size_t>(size));
  for (std::size_t i = 0; i < data.size(); ++i) {
    data[i] = static_cast<std::uint8_t>(seed + (i % 251));
  }
  REQUIRE(device.write_buffer(buffer, 0, data.data(), size).ok());
  std::vector<std::uint8_t> read_back(static_cast<std::size_t>(size), 0);
  REQUIRE(device.read_buffer(buffer, 0, read_back.data(), size).ok());
  REQUIRE(read_back == data);
}

}  // namespace

TEST_CASE("suballocator pools many small buffers into few blocks", "[unit]") {
  AllocFixture fixture;
  auto& device = *fixture.device;
  std::vector<wf::rhi::BufferHandle> buffers;
  for (int i = 0; i < 200; ++i) {
    buffers.push_back(make_buffer(device, 256, true));
  }
  const auto stats = device.gpu_memory_stats();
  REQUIRE(stats.suballocation_count == 200);
  REQUIRE(stats.allocated_bytes == device.live_allocation_bytes());
  REQUIRE(stats.block_count <= 2);
  REQUIRE(stats.block_bytes >= stats.allocated_bytes);
  REQUIRE(stats.dedicated_allocation_count == 0);
  for (wf::rhi::BufferHandle buffer : buffers) {
    device.destroy_buffer(buffer);
  }
  const auto after = device.gpu_memory_stats();
  REQUIRE(after.allocated_bytes == 0);
  REQUIRE(after.suballocation_count == 0);
  REQUIRE(after.fragmentation_ratio == 0.0);
  REQUIRE(device.live_allocation_count() == 0);
  REQUIRE(device.validation_error_count() == 0);
}

TEST_CASE("suballocated buffers do not bleed into each other", "[unit]") {
  AllocFixture fixture;
  auto& device = *fixture.device;
  // Odd sizes exercise alignment padding between neighbours.
  const auto a = make_buffer(device, 100, true);
  const auto b = make_buffer(device, 333, true);
  const auto c = make_buffer(device, 65, true);
  fill_and_verify(device, a, 100, 0x11);
  fill_and_verify(device, b, 333, 0x77);
  fill_and_verify(device, c, 65, 0xE3);
  // Re-verify A after B and C were written (offset isolation).
  fill_and_verify(device, a, 100, 0x11);
  device.destroy_buffer(a);
  device.destroy_buffer(b);
  device.destroy_buffer(c);
  REQUIRE(device.validation_error_count() == 0);
}

TEST_CASE("freed ranges are reused without growing blocks", "[unit]") {
  AllocFixture fixture;
  auto& device = *fixture.device;
  std::vector<wf::rhi::BufferHandle> buffers;
  for (int i = 0; i < 64; ++i) {
    buffers.push_back(make_buffer(device, 4096, true));
  }
  const std::uint64_t blocks_before = device.gpu_memory_stats().block_bytes;
  for (std::size_t i = 0; i < buffers.size(); i += 2) {
    device.destroy_buffer(buffers[i]);
  }
  const auto holed = device.gpu_memory_stats();
  REQUIRE(holed.free_bytes > 0);
  REQUIRE(holed.largest_free_range > 0);
  REQUIRE(holed.fragmentation_ratio > 0.0);
  REQUIRE(holed.fragmentation_ratio < 1.0);
  std::vector<wf::rhi::BufferHandle> refilled;
  for (int i = 0; i < 32; ++i) {
    refilled.push_back(make_buffer(device, 4096, true));
  }
  REQUIRE(device.gpu_memory_stats().block_bytes == blocks_before);
  for (std::size_t i = 1; i < buffers.size(); i += 2) {
    device.destroy_buffer(buffers[i]);
  }
  for (wf::rhi::BufferHandle buffer : refilled) {
    device.destroy_buffer(buffer);
  }
  const auto after = device.gpu_memory_stats();
  REQUIRE(after.allocated_bytes == 0);
  REQUIRE(after.suballocation_count == 0);
  REQUIRE(after.block_count <= 2);  // at most one cached empty block per pool
  REQUIRE(device.validation_error_count() == 0);
}

TEST_CASE("large allocations take the dedicated path", "[unit]") {
  AllocFixture fixture;
  auto& device = *fixture.device;
  device.set_dedicated_allocation_threshold(64 * 1024);
  const auto big = make_buffer(device, 128 * 1024, true);
  const auto stats = device.gpu_memory_stats();
  REQUIRE(stats.dedicated_allocation_count == 1);
  REQUIRE(stats.dedicated_bytes >= 128 * 1024);
  REQUIRE(stats.suballocation_count == 0);
  fill_and_verify(device, big, 128 * 1024, 0x42);
  device.destroy_buffer(big);
  const auto after = device.gpu_memory_stats();
  REQUIRE(after.dedicated_allocation_count == 0);
  REQUIRE(after.dedicated_bytes == 0);
  REQUIRE(after.block_count == 0);
  REQUIRE(device.validation_error_count() == 0);
}

TEST_CASE("gpu memory budget rejects over-budget allocations", "[unit][fault]") {
  AllocFixture fixture;
  auto& device = *fixture.device;
  device.set_gpu_memory_budget(1);
  wf::rhi::BufferDesc desc;
  desc.size = 256;
  desc.usage = wf::rhi::BufferUsage::Storage;
  desc.host_visible = true;
  auto rejected = device.create_buffer(desc);
  REQUIRE_FALSE(rejected.ok());
  REQUIRE(rejected.error().code == wf::ErrorCode::AllocationFailed);
  REQUIRE(device.gpu_memory_stats().budget_bytes == 1);
  device.set_gpu_memory_budget(0);
  auto accepted = device.create_buffer(desc);
  REQUIRE(accepted.ok());
  device.destroy_buffer(accepted.value());
  REQUIRE(device.validation_error_count() == 0);
}

TEST_CASE("images suballocate and recycle", "[unit]") {
  AllocFixture fixture;
  auto& device = *fixture.device;
  std::vector<wf::rhi::ImageHandle> images;
  for (int i = 0; i < 64; ++i) {
    wf::rhi::ImageDesc desc;
    desc.width = 128;
    desc.height = 128;
    desc.format = wf::rhi::Format::R8G8B8A8_SRGB;
    desc.usage = wf::rhi::ImageUsage::Sampled | wf::rhi::ImageUsage::TransferDst;
    auto image = device.create_image(desc);
    REQUIRE(image.ok());
    images.push_back(image.value());
  }
  const auto stats = device.gpu_memory_stats();
  REQUIRE(stats.suballocation_count == 64);
  REQUIRE(stats.block_count <= 2);
  for (wf::rhi::ImageHandle image : images) {
    device.destroy_image(image);
  }
  const auto after = device.gpu_memory_stats();
  REQUIRE(after.allocated_bytes == 0);
  REQUIRE(after.suballocation_count == 0);
  REQUIRE(device.live_allocation_count() == 0);
  REQUIRE(device.validation_error_count() == 0);
}

TEST_CASE("mixed multi-resource stress stays consistent", "[stress]") {
  AllocFixture fixture;
  auto& device = *fixture.device;
  std::vector<wf::rhi::BufferHandle> buffers;
  std::vector<wf::rhi::ImageHandle> images;
  for (int round = 0; round < 4; ++round) {
    for (int i = 0; i < 150; ++i) {
      buffers.push_back(make_buffer(device, 512 + (i % 7) * 128, i % 2 == 0));
    }
    for (int i = 0; i < 50; ++i) {
      wf::rhi::ImageDesc desc;
      desc.width = 64;
      desc.height = 64;
      desc.format = wf::rhi::Format::R8G8B8A8_UNORM;
      desc.usage = wf::rhi::ImageUsage::Sampled | wf::rhi::ImageUsage::TransferDst;
      auto image = device.create_image(desc);
      REQUIRE(image.ok());
      images.push_back(image.value());
    }
    const auto stats = device.gpu_memory_stats();
    REQUIRE(stats.allocated_bytes == device.live_allocation_bytes());
    REQUIRE(stats.suballocation_count + stats.dedicated_allocation_count ==
            device.live_allocation_count());
    REQUIRE(stats.block_count <= 8);
    // Destroy the oldest half to force reuse under churn.
    const std::size_t drop_buffers = buffers.size() / 2;
    for (std::size_t i = 0; i < drop_buffers; ++i) {
      device.destroy_buffer(buffers[i]);
    }
    buffers.erase(buffers.begin(), buffers.begin() + static_cast<std::ptrdiff_t>(drop_buffers));
    const std::size_t drop_images = images.size() / 2;
    for (std::size_t i = 0; i < drop_images; ++i) {
      device.destroy_image(images[i]);
    }
    images.erase(images.begin(), images.begin() + static_cast<std::ptrdiff_t>(drop_images));
  }
  for (wf::rhi::BufferHandle buffer : buffers) {
    device.destroy_buffer(buffer);
  }
  for (wf::rhi::ImageHandle image : images) {
    device.destroy_image(image);
  }
  const auto after = device.gpu_memory_stats();
  REQUIRE(after.allocated_bytes == 0);
  REQUIRE(after.suballocation_count == 0);
  REQUIRE(after.dedicated_allocation_count == 0);
  REQUIRE(device.live_allocation_count() == 0);
  REQUIRE(device.live_allocation_bytes() == 0);
  REQUIRE(device.validation_error_count() == 0);
}
