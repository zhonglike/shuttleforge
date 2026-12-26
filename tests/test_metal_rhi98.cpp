// Ninety-eighth cut B group (X4): native Metal RHI
// first step -- device/queue/command-buffer data
// model + generational handles (metal_rhi98.h) and
// the APPLE-guarded Objective-C++ skeleton
// (src/render/metal_rhi98.mm). Single TU,
// header-only model; on non-Apple platforms the
// .mm is included directly (precedent:
// test_editor_cocoa90.cpp) so its named-unavailable
// branch is compiled and linked here. On APPLE the
// integration build must link metal_rhi98.mm
// (-fobjc-arc, Foundation + Metal) instead.
// No MTLDevice is created by this test on any
// platform it has run on; Mac real-machine run and
// real GPU NOT_VERIFIED.
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/render/metal_rhi98.h"

#if !defined(__APPLE__)
#include "../src/render/metal_rhi98.mm"
#endif

namespace m = wf::render::metal98;

static int g_checks = 0;
static int g_failures = 0;
#define CHECK(cond)                                       \
  do {                                                    \
    ++g_checks;                                           \
    if (!(cond)) {                                        \
      ++g_failures;                                       \
      std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,  \
                  #cond);                                 \
    }                                                     \
  } while (0)

static m::DeviceDesc good_device(const char* name,
                                 std::uint64_t registry_id) {
  m::DeviceDesc desc;
  desc.name = name;
  desc.registry_id = registry_id;
  desc.location = m::DeviceLocation::BuiltIn;
  desc.has_unified_memory = true;
  desc.recommended_max_working_set_bytes =
      8ull * 1024 * 1024 * 1024;
  desc.max_buffer_length = 1ull << 30;
  desc.max_threads_per_threadgroup = 1024;
  return desc;
}

int main() {
  // Caliber fields stay false.
  CHECK(!m::kMetalDeviceCreatedOnMac);
  CHECK(!m::kRealMacRunVerified);
  CHECK(!m::kRealGpuVerified);
#if defined(__APPLE__)
  CHECK(m::kPlatformIsApple);
#else
  CHECK(!m::kPlatformIsApple);
#endif

  // Every refusal has a distinct MetalRhi-prefixed
  // name (None excepted).
  {
    std::vector<std::string> names;
    for (int raw = 1;
         raw <= static_cast<int>(
                    m::Refusal::
                        NativeMetalCommandBufferCreationFailed);
         ++raw) {
      const std::string name = m::refusal_name(
          static_cast<m::Refusal>(raw));
      CHECK(name.rfind("MetalRhi", 0) == 0);
      for (const std::string& seen : names) {
        CHECK(seen != name);
      }
      names.push_back(name);
    }
    CHECK(std::string(m::refusal_name(m::Refusal::None)) ==
          "None");
  }

  // ---- Device description validation ----
  {
    const m::DeviceDesc good = good_device("Fixture GPU", 7);
    CHECK(m::validate_device_desc(good).ok);

    struct Case {
      m::DeviceDesc desc;
      m::Refusal want;
    };
    std::vector<Case> cases;
    m::DeviceDesc d = good;
    d.name = "";
    cases.push_back({d, m::Refusal::EmptyDeviceName});
    d = good;
    d.name = "  \t ";
    cases.push_back({d, m::Refusal::EmptyDeviceName});
    d = good;
    d.name = std::string(m::kMaxDeviceNameLength + 1, 'x');
    cases.push_back({d, m::Refusal::DeviceNameTooLong});
    d = good;
    d.registry_id = 0;
    cases.push_back({d, m::Refusal::ZeroRegistryId});
    d = good;
    d.location = static_cast<m::DeviceLocation>(99);
    cases.push_back({d, m::Refusal::InvalidDeviceLocation});
    d = good;
    d.max_buffer_length = 0;
    cases.push_back({d, m::Refusal::ZeroMaxBufferLength});
    d = good;
    d.max_threads_per_threadgroup = 0;
    cases.push_back(
        {d, m::Refusal::ZeroMaxThreadsPerThreadgroup});
    for (const Case& c : cases) {
      const m::Validation v = m::validate_device_desc(c.desc);
      CHECK(!v.ok);
      CHECK(v.refusal == c.want);
      CHECK(v.message.find(m::refusal_name(c.want)) == 0);
    }
    // Unknown working set (0) is allowed in a
    // description; it just satisfies no minimum.
    d = good;
    d.recommended_max_working_set_bytes = 0;
    CHECK(m::validate_device_desc(d).ok);
    CHECK(std::string(m::device_location_name(
              m::DeviceLocation::BuiltIn)) == "built-in");
    CHECK(std::string(m::device_location_name(
              static_cast<m::DeviceLocation>(99))) ==
          "unknown");
  }

  // ---- Device selection ----
  {
    const m::DevicePrefs prefs;
    // Empty candidate list refuses by name.
    {
      const auto sel = m::select_device({}, prefs);
      CHECK(!sel.ok);
      CHECK(sel.refusal == m::Refusal::NoDeviceCandidates);
      CHECK(sel.considered == 0);
    }
    // One invalid candidate poisons the whole list.
    {
      m::DeviceDesc bad = good_device("", 9);
      const auto sel = m::select_device(
          {good_device("Good", 1), bad}, prefs);
      CHECK(!sel.ok);
      CHECK(sel.refusal == m::Refusal::EmptyDeviceName);
    }
    // Duplicate registryID refuses.
    {
      const auto sel = m::select_device(
          {good_device("A", 5), good_device("B", 5)},
          prefs);
      CHECK(!sel.ok);
      CHECK(sel.refusal == m::Refusal::DuplicateRegistryId);
    }
    // Unified-memory built-in beats discrete external;
    // headless is excluded by default prefs.
    {
      m::DeviceDesc discrete = good_device("Discrete", 2);
      discrete.has_unified_memory = false;
      discrete.location = m::DeviceLocation::External;
      m::DeviceDesc headless = good_device("Headless", 3);
      headless.is_headless = true;
      const auto sel = m::select_device(
          {discrete, headless, good_device("Unified", 4)},
          prefs);
      CHECK(sel.ok);
      CHECK(sel.desc.name == "Unified");
      CHECK(sel.index == 2);
      CHECK(sel.considered == 3);
      CHECK(sel.rejected_by_prefs == 1);
      CHECK(sel.score ==
            m::device_score(sel.desc, prefs));
    }
    // Deterministic tie-break: lower registryID wins,
    // regardless of input order.
    {
      const auto a = m::select_device(
          {good_device("Same", 20), good_device("Same", 10)},
          prefs);
      const auto b = m::select_device(
          {good_device("Same", 10), good_device("Same", 20)},
          prefs);
      CHECK(a.ok && b.ok);
      CHECK(a.desc.registry_id == 10);
      CHECK(b.desc.registry_id == 10);
      CHECK(a.score == b.score);
    }
    // Low-power preference flips the winner.
    {
      m::DeviceDesc low = good_device("LowPower", 1);
      low.is_low_power = true;
      const m::DeviceDesc full = good_device("Full", 2);
      m::DevicePrefs lp;
      lp.prefer_low_power = true;
      const auto sel_lp = m::select_device({full, low}, lp);
      CHECK(sel_lp.ok);
      CHECK(sel_lp.desc.name == "LowPower");
      const auto sel_def =
          m::select_device({full, low}, prefs);
      CHECK(sel_def.ok);
      CHECK(sel_def.desc.name == "Full");
    }
    // Requirements nobody meets: named refusal, no
    // fallback half-selection.
    {
      m::DeviceDesc discrete = good_device("Discrete", 2);
      discrete.has_unified_memory = false;
      m::DevicePrefs req;
      req.require_unified_memory = true;
      const auto sel = m::select_device({discrete}, req);
      CHECK(!sel.ok);
      CHECK(sel.refusal ==
            m::Refusal::NoDeviceMeetsRequirements);
      CHECK(sel.rejected_by_prefs == 1);
      // Unknown working set fails a positive minimum.
      m::DeviceDesc unknown = good_device("Unknown", 6);
      unknown.recommended_max_working_set_bytes = 0;
      m::DevicePrefs min_ws;
      min_ws.min_working_set_bytes = 1;
      const auto sel2 = m::select_device({unknown}, min_ws);
      CHECK(!sel2.ok);
      CHECK(sel2.refusal ==
            m::Refusal::NoDeviceMeetsRequirements);
      // min_max_buffer_length gate.
      m::DevicePrefs min_buf;
      min_buf.min_max_buffer_length = (1ull << 31);
      const auto sel3 = m::select_device(
          {good_device("Small", 8)}, min_buf);
      CHECK(!sel3.ok);
    }
  }

  // ---- Queue families + plan ----
  {
    const m::QueueFamilyDesc canonical =
        m::canonical_metal_queue_family();
    CHECK(canonical.family_index == 0);
    CHECK(canonical.capabilities == m::kQueueCapAll);
    CHECK(canonical.max_command_buffers ==
          m::kDefaultMaxCommandBuffers);
    CHECK(m::validate_queue_family(canonical).ok);

    struct Case {
      m::QueueFamilyDesc desc;
      m::Refusal want;
    };
    std::vector<Case> cases;
    m::QueueFamilyDesc d = canonical;
    d.capabilities = 0;
    cases.push_back(
        {d, m::Refusal::QueueFamilyNoCapabilities});
    d = canonical;
    d.capabilities = m::kQueueCapAll | (1u << 9);
    cases.push_back(
        {d, m::Refusal::UnknownQueueCapabilityBits});
    d = canonical;
    d.queue_count = 0;
    cases.push_back({d, m::Refusal::ZeroQueueCount});
    d = canonical;
    d.queue_count = m::kMaxQueuesPerFamily + 1;
    cases.push_back({d, m::Refusal::QueueCountTooLarge});
    d = canonical;
    d.max_command_buffers = 0;
    cases.push_back({d, m::Refusal::ZeroMaxCommandBuffers});
    d = canonical;
    d.max_command_buffers = m::kMaxCommandBuffersCap + 1;
    cases.push_back(
        {d, m::Refusal::MaxCommandBuffersTooLarge});
    d = canonical;
    d.label = std::string(m::kMaxQueueLabelLength + 1, 'q');
    cases.push_back({d, m::Refusal::QueueLabelTooLong});
    for (const Case& c : cases) {
      const m::Validation v = m::validate_queue_family(c.desc);
      CHECK(!v.ok);
      CHECK(v.refusal == c.want);
    }

    // Empty plan input, duplicate family, missing
    // render/present, total cap: all named, and the
    // refused plan carries no partial queues.
    {
      const auto plan = m::plan_queues({});
      CHECK(!plan.ok);
      CHECK(plan.refusal == m::Refusal::NoQueueFamilies);
      CHECK(plan.queues.empty());
    }
    {
      const auto plan = m::plan_queues(
          {canonical, m::canonical_metal_queue_family(2)});
      CHECK(!plan.ok);
      CHECK(plan.refusal ==
            m::Refusal::DuplicateQueueFamilyIndex);
      CHECK(plan.queues.empty());
    }
    {
      m::QueueFamilyDesc compute_only = canonical;
      compute_only.capabilities =
          m::kQueueCapCompute | m::kQueueCapPresent;
      const auto plan = m::plan_queues({compute_only});
      CHECK(!plan.ok);
      CHECK(plan.refusal == m::Refusal::NoRenderQueueFamily);
      CHECK(plan.queues.empty());
    }
    {
      m::QueueFamilyDesc no_present = canonical;
      no_present.capabilities =
          m::kQueueCapRender | m::kQueueCapCompute;
      const auto plan = m::plan_queues({no_present});
      CHECK(!plan.ok);
      CHECK(plan.refusal ==
            m::Refusal::NoPresentQueueFamily);
      CHECK(plan.queues.empty());
    }
    {
      std::vector<m::QueueFamilyDesc> many;
      for (std::uint32_t i = 0; i < 3; ++i) {
        m::QueueFamilyDesc f =
            m::canonical_metal_queue_family(
                m::kMaxQueuesPerFamily);
        f.family_index = i;
        f.label = "fam" + std::to_string(i);
        many.push_back(f);
      }
      const auto plan = m::plan_queues(many);
      CHECK(!plan.ok);
      CHECK(plan.refusal == m::Refusal::TooManyQueuesTotal);
      CHECK(plan.queues.empty());
    }
    // Duplicate labels refuse with an empty plan.
    {
      m::QueueFamilyDesc a = canonical;
      a.label = "same";
      m::QueueFamilyDesc b = canonical;
      b.family_index = 1;
      b.label = "same";
      const auto plan = m::plan_queues({a, b});
      CHECK(!plan.ok);
      CHECK(plan.refusal == m::Refusal::DuplicateQueueLabel);
      CHECK(plan.queues.empty());
    }
    // Happy path: deterministic order and labels,
    // generated and explicit.
    {
      m::QueueFamilyDesc gen;
      gen.family_index = 2;
      gen.capabilities = m::kQueueCapCompute;
      gen.queue_count = 2;
      gen.max_command_buffers = 8;
      const auto plan = m::plan_queues(
          {m::canonical_metal_queue_family(2), gen});
      CHECK(plan.ok);
      CHECK(plan.queues.size() == 4);
      CHECK(plan.queues[0].label == "wf-metal-unified-0");
      CHECK(plan.queues[1].label == "wf-metal-unified-1");
      CHECK(plan.queues[2].label == "wf-metal-queue-f2-q0");
      CHECK(plan.queues[3].label == "wf-metal-queue-f2-q1");
      CHECK(plan.queues[2].family_index == 2);
      CHECK(plan.queues[2].queue_index == 0);
      CHECK(plan.queues[2].max_command_buffers == 8);
      // Same input, same plan (determinism).
      const auto again = m::plan_queues(
          {m::canonical_metal_queue_family(2), gen});
      CHECK(again.ok);
      CHECK(again.queues.size() == plan.queues.size());
      for (std::size_t i = 0; i < plan.queues.size(); ++i) {
        CHECK(again.queues[i].label ==
              plan.queues[i].label);
      }
      // Single explicit label is used verbatim.
      const auto single = m::plan_queues({canonical});
      CHECK(single.ok);
      CHECK(single.queues.size() == 1);
      CHECK(single.queues[0].label == "wf-metal-unified");
    }
  }

  // ---- Command-buffer state machine ----
  {
    using S = m::CommandBufferState;
    // Full happy path with two encoders + present.
    m::CommandBufferModel cb(1);
    CHECK(cb.state() == S::Created);
    CHECK(cb.open_encoder(m::EncoderKind::Render).ok);
    CHECK(cb.state() == S::Recording);
    CHECK(cb.open_encoder_kind() == m::EncoderKind::Render);
    // Second encoder while one is open: named, and
    // nothing changes.
    {
      const auto r = cb.open_encoder(m::EncoderKind::Blit);
      CHECK(!r.ok);
      CHECK(r.refusal == m::Refusal::EncoderAlreadyOpen);
      CHECK(r.state_before == S::Recording);
      CHECK(r.state_after == S::Recording);
      CHECK(cb.open_encoder_kind() ==
            m::EncoderKind::Render);
      CHECK(cb.encoder_count() == 0);
    }
    // Enqueue / present / commit with an open encoder.
    CHECK(cb.enqueue().refusal ==
          m::Refusal::EnqueueWithOpenEncoder);
    CHECK(cb.present_drawable(10).refusal ==
          m::Refusal::PresentWithOpenEncoder);
    CHECK(cb.commit().refusal ==
          m::Refusal::CommitWithOpenEncoder);
    CHECK(cb.state() == S::Recording);
    CHECK(cb.close_encoder().ok);
    CHECK(cb.state() == S::Encoded);
    CHECK(cb.encoder_count() == 1);
    CHECK(cb.close_encoder().refusal ==
          m::Refusal::NoEncoderOpen);
    // Second encoder sequentially is legal.
    CHECK(cb.open_encoder(m::EncoderKind::Compute).ok);
    CHECK(cb.close_encoder().ok);
    CHECK(cb.encoder_count() == 2);
    // Present: zero id, then ok, then duplicate.
    CHECK(cb.present_drawable(0).refusal ==
          m::Refusal::ZeroDrawableId);
    CHECK(cb.present_drawable(10).ok);
    CHECK(cb.present_count() == 1);
    CHECK(cb.state() == S::Encoded);
    CHECK(cb.present_drawable(10).refusal ==
          m::Refusal::DuplicateDrawablePresent);
    CHECK(cb.present_count() == 1);
    CHECK(cb.enqueue().ok);
    CHECK(cb.state() == S::Enqueued);
    CHECK(cb.enqueue().refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    // Present after enqueue, before commit, is legal.
    CHECK(cb.present_drawable(11).ok);
    CHECK(cb.commit().ok);
    CHECK(cb.state() == S::Committed);
    CHECK(cb.commit_count() == 1);
    CHECK(cb.present_drawable(12).refusal ==
          m::Refusal::PresentAfterCommit);
    CHECK(cb.commit().refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    CHECK(cb.commit_count() == 1);
    CHECK(cb.retire().refusal ==
          m::Refusal::RetireBeforeTerminal);
    CHECK(cb.mark_scheduled().ok);
    CHECK(cb.mark_scheduled().refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    CHECK(cb.mark_completed().ok);
    CHECK(cb.state() == S::Completed);
    CHECK(m::command_buffer_state_is_terminal(cb.state()));
    CHECK(cb.mark_error(1).refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    CHECK(cb.retire().ok);
    CHECK(cb.state() == S::Retired);
    CHECK(cb.open_encoder(m::EncoderKind::Render).refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    // Single-use: reset always refused by name.
    CHECK(cb.reset_for_reuse().refusal ==
          m::Refusal::CommandBufferNotReusable);
    CHECK(cb.state() == S::Retired);

    // Empty commit, invalid encoder, early terminal
    // marks: named, state untouched.
    m::CommandBufferModel empty(2);
    CHECK(empty.commit().refusal ==
          m::Refusal::CommitWithoutEncoding);
    CHECK(empty.state() == S::Created);
    CHECK(empty.open_encoder(m::EncoderKind::None).refusal ==
          m::Refusal::InvalidEncoderKind);
    CHECK(empty.state() == S::Created);
    CHECK(empty.mark_scheduled().refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    CHECK(empty.mark_completed().refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    CHECK(empty.present_drawable(1).refusal ==
          m::Refusal::IllegalCommandBufferTransition);
    CHECK(empty.reset_for_reuse().refusal ==
          m::Refusal::CommandBufferNotReusable);

    // Error path: zero code refused, then real code;
    // Completed straight from Committed is legal.
    m::CommandBufferModel failing(3);
    CHECK(failing.open_encoder(m::EncoderKind::Blit).ok);
    CHECK(failing.close_encoder().ok);
    CHECK(failing.commit().ok);
    CHECK(failing.mark_error(0).refusal ==
          m::Refusal::ZeroErrorCode);
    CHECK(failing.state() == S::Committed);
    CHECK(failing.error_code() == 0);
    CHECK(failing.mark_error(-42).ok);
    CHECK(failing.state() == S::Error);
    CHECK(failing.error_code() == -42);
    CHECK(failing.retire().ok);

    m::CommandBufferModel direct(4);
    CHECK(direct.open_encoder(m::EncoderKind::Render).ok);
    CHECK(direct.close_encoder().ok);
    CHECK(direct.commit().ok);
    CHECK(direct.mark_completed().ok);

    // Zero id: every operation refuses by name and
    // mutates nothing.
    m::CommandBufferModel zero(0);
    CHECK(zero.open_encoder(m::EncoderKind::Render).refusal ==
          m::Refusal::ZeroCommandBufferId);
    CHECK(zero.state() == S::Created);
    CHECK(zero.open_encoder_kind() == m::EncoderKind::None);
    CHECK(zero.close_encoder().refusal ==
          m::Refusal::ZeroCommandBufferId);
    CHECK(zero.commit().refusal ==
          m::Refusal::ZeroCommandBufferId);
    CHECK(zero.encoder_count() == 0);
    CHECK(zero.present_count() == 0);
    CHECK(zero.commit_count() == 0);

    CHECK(std::string(m::command_buffer_state_name(
              S::Recording)) == "Recording");
    CHECK(std::string(m::encoder_kind_name(
              m::EncoderKind::Blit)) == "Blit");
    CHECK(!m::command_buffer_state_is_terminal(S::Created));
  }

  // ---- Queue submission ordering ----
  {
    m::QueueSubmissionModel queue(0, 0);
    CHECK(queue.next_sequence() == 1);
    CHECK(queue.completed_watermark() == 0);
    CHECK(queue.submit(0).refusal ==
          m::Refusal::ZeroSubmissionSequence);
    CHECK(queue.submit(2).refusal ==
          m::Refusal::SubmissionSequenceGap);
    CHECK(queue.next_sequence() == 1);
    CHECK(queue.submit(1).ok);
    CHECK(queue.submit(1).refusal ==
          m::Refusal::DuplicateSubmissionSequence);
    CHECK(queue.submit(2).ok);
    CHECK(queue.submit(3).ok);
    CHECK(queue.in_flight() == 3);
    CHECK(queue.mark_completed(9).refusal ==
          m::Refusal::CompletionOfUnsubmittedSequence);
    // Out-of-order completion: watermark holds.
    CHECK(queue.mark_completed(2).ok);
    CHECK(queue.completed_watermark() == 0);
    CHECK(queue.mark_completed(2).refusal ==
          m::Refusal::DuplicateCompletionSequence);
    CHECK(queue.mark_completed(1).ok);
    CHECK(queue.completed_watermark() == 2);
    CHECK(queue.in_flight() == 1);
    CHECK(queue.mark_completed(3).ok);
    CHECK(queue.completed_watermark() == 3);
    CHECK(queue.in_flight() == 0);
    CHECK(queue.family_index() == 0);
    CHECK(queue.queue_index() == 0);
  }

  // ---- Generational resource handles ----
  {
    using K = m::ResourceKind;
    // Pack/unpack round trip and invalid forms.
    const m::ResourceHandle h{K::Texture, 12345, 678};
    CHECK(h.valid());
    CHECK(m::ResourceHandle::unpack(h.pack()) == h);
    CHECK(m::ResourceHandle{}.pack() == 0);
    CHECK(!m::ResourceHandle::unpack(0).valid());
    const m::ResourceHandle max_gen{
        K::Buffer, 0xFFFFFFFFu, m::kMaxHandleGeneration};
    CHECK(max_gen.valid());
    CHECK(m::ResourceHandle::unpack(max_gen.pack()) ==
          max_gen);
    m::ResourceHandle over_gen = max_gen;
    over_gen.generation = m::kMaxHandleGeneration + 1;
    CHECK(!over_gen.valid());
    CHECK(over_gen.pack() == 0);
    CHECK(!m::resource_kind_valid(K::Invalid));
    CHECK(m::resource_kind_valid(K::Fence));
    CHECK(!m::resource_kind_valid(static_cast<K>(99)));
    CHECK(std::string(m::resource_kind_name(K::Heap)) ==
          "Heap");

    m::ResourceRegistry registry(3);
    CHECK(registry.capacity() == 3);
    CHECK(registry.alive_count() == 0);
    CHECK(registry.allocate(K::Invalid).refusal ==
          m::Refusal::InvalidResourceKind);
    CHECK(registry.slot_count() == 0);

    const auto a = registry.allocate(K::Buffer);
    const auto b = registry.allocate(K::Texture);
    CHECK(a.ok && b.ok);
    CHECK(a.handle.index == 0);
    CHECK(b.handle.index == 1);
    CHECK(a.handle.generation == 1);
    CHECK(registry.validate(a.handle).ok);
    CHECK(registry.validate_as(a.handle, K::Buffer).ok);
    CHECK(registry.validate_as(a.handle, K::Texture)
              .refusal == m::Refusal::WrongResourceKind);
    // Forged kind with the live generation: wrong kind.
    m::ResourceHandle forged = a.handle;
    forged.kind = K::Texture;
    CHECK(registry.validate(forged).refusal ==
          m::Refusal::WrongResourceKind);
    // Unknown index / invalid handle.
    m::ResourceHandle unknown{K::Buffer, 99, 1};
    CHECK(registry.validate(unknown).refusal ==
          m::Refusal::UnknownHandleIndex);
    CHECK(registry.validate(m::ResourceHandle{}).refusal ==
          m::Refusal::InvalidHandle);

    // Free, double-free, stale after reuse.
    CHECK(registry.free(a.handle).ok);
    CHECK(registry.alive_count() == 1);
    CHECK(registry.validate(a.handle).refusal ==
          m::Refusal::HandleAlreadyFreed);
    CHECK(registry.free(a.handle).refusal ==
          m::Refusal::HandleAlreadyFreed);
    CHECK(registry.alive_count() == 1);
    const auto c = registry.allocate(K::Sampler);
    CHECK(c.ok);
    CHECK(c.handle.index == 0);  // lowest free slot reused
    CHECK(c.handle.generation == 2);
    CHECK(registry.validate(c.handle).ok);
    CHECK(registry.validate(a.handle).refusal ==
          m::Refusal::StaleHandleGeneration);
    CHECK(registry.free(a.handle).refusal ==
          m::Refusal::StaleHandleGeneration);
    CHECK(registry.alive_count() == 2);

    // Capacity: third slot fills, fourth refuses and
    // allocates nothing.
    const auto d = registry.allocate(K::Heap);
    CHECK(d.ok);
    CHECK(d.handle.index == 2);
    const auto e = registry.allocate(K::Event);
    CHECK(!e.ok);
    CHECK(e.refusal == m::Refusal::RegistryCapacityExhausted);
    CHECK(registry.slot_count() == 3);
    CHECK(registry.alive_count() == 3);
    CHECK(registry.retired_count() == 0);
    // Freeing makes room again, generation bumped.
    CHECK(registry.free(b.handle).ok);
    const auto f = registry.allocate(K::Event);
    CHECK(f.ok);
    CHECK(f.handle.index == 1);
    CHECK(f.handle.generation == 2);

    // Zero-capacity registry refuses by name.
    m::ResourceRegistry empty_registry(0);
    CHECK(empty_registry.allocate(K::Buffer).refusal ==
          m::Refusal::ZeroRegistryCapacity);
    CHECK(empty_registry.slot_count() == 0);

    // Determinism: same operation sequence on a fresh
    // registry yields identical handles.
    m::ResourceRegistry replay(3);
    const auto ra = replay.allocate(K::Buffer);
    const auto rb = replay.allocate(K::Texture);
    CHECK(ra.handle == a.handle);
    CHECK(rb.handle == b.handle);
    CHECK(replay.free(ra.handle).ok);
    const auto rc = replay.allocate(K::Sampler);
    CHECK(rc.handle == c.handle);
  }

  // ---- Native bridge skeleton ----
  {
    // Invalid queue description refuses first, on
    // every platform.
    m::QueueFamilyDesc bad = m::canonical_metal_queue_family();
    bad.max_command_buffers = 0;
    const auto bad_probe =
        m::probe_native_metal_device_queue(bad);
    CHECK(!bad_probe.ok);
    CHECK(bad_probe.refusal ==
          m::Refusal::ZeroMaxCommandBuffers);
    CHECK(!bad_probe.device_created);
    CHECK(!bad_probe.command_buffer_committed);

#if defined(__APPLE__)
    // On a real Mac this may create a device/queue/
    // uncommitted command buffer, or refuse by name
    // if no Metal device exists. Either way it must
    // never report a committed buffer. (This branch
    // has not run: Mac NOT_VERIFIED.)
    const auto probe = m::probe_native_metal_device_queue(
        m::canonical_metal_queue_family());
    CHECK(probe.compiled_with_apple);
    CHECK(!probe.command_buffer_committed);
    if (probe.ok) {
      CHECK(probe.device_created);
      CHECK(probe.queue_created);
      CHECK(probe.command_buffer_created);
      CHECK(probe.has_command_buffer_status);
      CHECK(m::validate_device_desc(probe.device).ok);
    } else {
      CHECK(probe.refusal ==
                m::Refusal::NativeMetalDeviceUnavailable ||
            probe.refusal ==
                m::Refusal::NativeMetalQueueCreationFailed ||
            probe.refusal ==
                m::Refusal::
                    NativeMetalCommandBufferCreationFailed);
    }
#else
    // Non-Apple: named unavailable, nothing created,
    // nothing simulated.
    const auto probe = m::probe_native_metal_device_queue(
        m::canonical_metal_queue_family());
    CHECK(!probe.ok);
    CHECK(probe.refusal ==
          m::Refusal::NativeUnavailableNonApple);
    CHECK(!probe.compiled_with_apple);
    CHECK(!probe.device_created);
    CHECK(!probe.queue_created);
    CHECK(!probe.command_buffer_created);
    CHECK(!probe.command_buffer_committed);
    CHECK(!probe.has_command_buffer_status);
    CHECK(probe.message.find("NOT_VERIFIED") !=
          std::string::npos);
#endif
  }

  std::printf("metal_rhi98: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
