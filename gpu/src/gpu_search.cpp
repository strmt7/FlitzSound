#include "flitzsound/gpu_search.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <new>
#include <initializer_list>

#include "gpu_numeric.hpp"

#include <vulkan/vulkan.h>

#include "../autocorrelation_spv.h"
#include "../candidate_energy_spv.h"

namespace flitzsound::gpu {
namespace {

struct Buffer {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
};

struct PendingDispatch {
    VkShaderModule shader = VK_NULL_HANDLE;
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    VkCommandPool command_pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    std::array<Buffer, 3> buffers{};
};

struct Context {
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queue_family = 0;
    VkQueue queue = VK_NULL_HANDLE;
    std::array<char, VK_MAX_PHYSICAL_DEVICE_NAME_SIZE> name{};
    std::atomic<bool> ok{false};
    std::atomic<bool> quarantined{false};  // Written only with dispatch_mutex held.
    VkPhysicalDeviceLimits limits{};
    bool cpu_device = false;
    PendingDispatch pending{}; // Preallocated owner retained on ambiguous submission.

    Context() {
        VkApplicationInfo app{};
        app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app.pApplicationName = "FlitzSound";
        app.apiVersion = VK_API_VERSION_1_0;
        VkInstanceCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        ici.pApplicationInfo = &app;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) {
            instance = VK_NULL_HANDLE;
            return;
        }
        uint32_t count = 0;
        if (vkEnumeratePhysicalDevices(instance, &count, nullptr) != VK_SUCCESS ||
            count == 0 || count > 64) return;
        std::array<VkPhysicalDevice, 64> devices{};
        const uint32_t capacity = count;
        if (vkEnumeratePhysicalDevices(instance, &count, devices.data()) != VK_SUCCESS ||
            count == 0 || count > capacity) return;
        for (uint32_t dev = 0; dev < count; ++dev) {
            VkPhysicalDevice candidate = devices[dev];
            if (!candidate) continue;
            uint32_t families = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families, nullptr);
            if (families == 0 || families > 256) continue;
            const uint32_t family_capacity = families;
            std::array<VkQueueFamilyProperties, 256> props{};
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families, props.data());
            if (families > family_capacity) return;
            for (uint32_t i = 0; i < families; ++i) {
                if (props[i].queueCount && (props[i].queueFlags & VK_QUEUE_COMPUTE_BIT)) {
                    physical = candidate;
                    queue_family = i;
                    break;
                }
            }
            if (physical) break;
        }
        if (!physical) return;
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(physical, &props);
        std::copy_n(props.deviceName, name.size(), name.data());
        name.back() = '\0';
        limits = props.limits;
        if (limits.maxComputeWorkGroupInvocations < 256 ||
            limits.maxComputeWorkGroupSize[0] < 256 || limits.maxComputeSharedMemorySize < 1024) return;
        cpu_device = props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qci{};
        qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qci.queueFamilyIndex = queue_family;
        qci.queueCount = 1;
        qci.pQueuePriorities = &priority;
        VkDeviceCreateInfo dci{};
        dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        dci.queueCreateInfoCount = 1;
        dci.pQueueCreateInfos = &qci;
        if (vkCreateDevice(physical, &dci, nullptr, &device) != VK_SUCCESS) {
            device = VK_NULL_HANDLE;
            return;
        }
        vkGetDeviceQueue(device, queue_family, 0, &queue);
        ok.store(queue != VK_NULL_HANDLE);
    }
    ~Context() {
        // Never retire potentially in-use Vulkan objects after an ambiguous wait.
        if (quarantined.load()) return;
        if (device) vkDestroyDevice(device, nullptr);
        if (instance) vkDestroyInstance(instance, nullptr);
    }
};

Context& context() {
    static Context ctx;
    return ctx;
}

detail::ResultCategory result_category(VkResult r) noexcept {
    if (r == VK_SUCCESS) return detail::ResultCategory::success;
    if (r == VK_ERROR_OUT_OF_HOST_MEMORY || r == VK_ERROR_OUT_OF_DEVICE_MEMORY)
        return detail::ResultCategory::out_of_memory;
    if (r == VK_ERROR_DEVICE_LOST) return detail::ResultCategory::device_lost;
    return detail::ResultCategory::other;
}

bool vk_ok(Context& ctx, VkResult result) {
    if (result == VK_ERROR_DEVICE_LOST) ctx.ok.store(false);
    return result == VK_SUCCESS;
}

bool make_buffer(Context& ctx, VkDeviceSize size, Buffer& out) {
    if (!size || size > ctx.limits.maxStorageBufferRange) return false;
    VkBufferCreateInfo bci{};
    bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size = size;
    bci.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (!vk_ok(ctx, vkCreateBuffer(ctx.device, &bci, nullptr, &out.buffer))) {
        out.buffer = VK_NULL_HANDLE;
        return false;
    }
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(ctx.device, out.buffer, &req);
    if (req.size < size || req.size > (UINT64_C(64) << 20)) return false;
    VkPhysicalDeviceMemoryProperties mem{};
    vkGetPhysicalDeviceMemoryProperties(ctx.physical, &mem);
    uint32_t type = UINT32_MAX;
    for (uint32_t i = 0; i < mem.memoryTypeCount; ++i) {
        const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                           VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        if ((req.memoryTypeBits & (1u << i)) &&
            (mem.memoryTypes[i].propertyFlags & want) == want) {
            type = i;
            break;
        }
    }
    if (type == UINT32_MAX) return false;
    VkMemoryAllocateInfo mai{};
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = type;
    if (!vk_ok(ctx, vkAllocateMemory(ctx.device, &mai, nullptr, &out.memory))) {
        out.memory = VK_NULL_HANDLE;
        return false;
    }
    if (!vk_ok(ctx, vkBindBufferMemory(ctx.device, out.buffer, out.memory, 0)))
        return false;
    out.size = size;
    return true;
}

void destroy_buffer(Context& ctx, Buffer& b) {
    if (b.buffer) vkDestroyBuffer(ctx.device, b.buffer, nullptr);
    if (b.memory) vkFreeMemory(ctx.device, b.memory, nullptr);
    b = {};
}

bool write_buffer(Context& ctx, Buffer& b, const void* data, size_t bytes) {
    if (!data || !bytes || bytes > b.size) return false;
    void* mapped = nullptr;
    if (!vk_ok(ctx, vkMapMemory(ctx.device, b.memory, 0, b.size, 0, &mapped))) return false;
    if (!mapped) { vkUnmapMemory(ctx.device, b.memory); return false; }
    std::memcpy(mapped, data, bytes);
    vkUnmapMemory(ctx.device, b.memory);
    return true;
}

std::mutex& dispatch_mutex() {
    static std::mutex mutex;
    return mutex;
}

// Runs one compute dispatch over storage buffers (bindings 0..n-1).
// Caller holds dispatch_mutex() and owns the buffers until a completed fence
// or a failed submission with guaranteed unchanged resources. A timeout or
// ambiguous submit retains the entire original owner for process lifetime.
bool run_compute(Context& ctx, const uint32_t* spv, size_t spv_bytes,
                 std::initializer_list<Buffer*> buffers, const void* push_data,
                 uint32_t push_size, uint32_t groups) {
    if (!ctx.ok.load() || !groups || groups > ctx.limits.maxComputeWorkGroupCount[0] ||
        buffers.size() < 2 || buffers.size() > 3 ||
        buffers.size() > ctx.limits.maxPerStageDescriptorStorageBuffers ||
        !push_data || !push_size || push_size > ctx.limits.maxPushConstantsSize)
        return false;
    PendingDispatch owned{};
    const auto dispose = [&] {
        if (owned.fence) vkDestroyFence(ctx.device, owned.fence, nullptr);
        if (owned.command_pool) vkDestroyCommandPool(ctx.device, owned.command_pool, nullptr);
        if (owned.pool) vkDestroyDescriptorPool(ctx.device, owned.pool, nullptr);
        if (owned.pipeline) vkDestroyPipeline(ctx.device, owned.pipeline, nullptr);
        if (owned.pipeline_layout) vkDestroyPipelineLayout(ctx.device, owned.pipeline_layout, nullptr);
        if (owned.layout) vkDestroyDescriptorSetLayout(ctx.device, owned.layout, nullptr);
        if (owned.shader) vkDestroyShaderModule(ctx.device, owned.shader, nullptr);
    };
    const auto refuse = [&] { dispose(); return false; };
    const auto quarantine = [&] {
        // No driver calls, allocations, retries, or output reads here.
        size_t i = 0;
        for (auto* buffer : buffers) {
            owned.buffers[i++] = *buffer;
            *buffer = {};
        }
        ctx.pending = owned;
        ctx.quarantined.store(true);
        ctx.ok.store(false);
        return false;
    };
    VkShaderModuleCreateInfo smci{};
    smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    smci.codeSize = spv_bytes;
    smci.pCode = spv;
    if (!vk_ok(ctx, vkCreateShaderModule(ctx.device, &smci, nullptr, &owned.shader))) {
        owned.shader = VK_NULL_HANDLE;
        return refuse();
    }
    const uint32_t binding_count = static_cast<uint32_t>(buffers.size());
    std::array<VkDescriptorSetLayoutBinding, 3> bindings{};
    for (uint32_t i = 0; i < binding_count; ++i) {
        bindings[i].binding = i;
        bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        bindings[i].descriptorCount = 1;
        bindings[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    }
    VkDescriptorSetLayoutCreateInfo dslci{};
    dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dslci.bindingCount = binding_count;
    dslci.pBindings = bindings.data();
    if (!vk_ok(ctx, vkCreateDescriptorSetLayout(ctx.device, &dslci, nullptr, &owned.layout))) {
        owned.layout = VK_NULL_HANDLE;
        return refuse();
    }
    VkPushConstantRange push{};
    push.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    push.size = push_size;
    VkPipelineLayoutCreateInfo plci{};
    plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1;
    plci.pSetLayouts = &owned.layout;
    plci.pushConstantRangeCount = 1;
    plci.pPushConstantRanges = &push;
    if (!vk_ok(ctx, vkCreatePipelineLayout(ctx.device, &plci, nullptr, &owned.pipeline_layout))) {
        owned.pipeline_layout = VK_NULL_HANDLE;
        return refuse();
    }
    VkComputePipelineCreateInfo cpci{};
    cpci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    cpci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    cpci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    cpci.stage.module = owned.shader;
    cpci.stage.pName = "main";
    cpci.layout = owned.pipeline_layout;
    if (!vk_ok(ctx, vkCreateComputePipelines(ctx.device, VK_NULL_HANDLE, 1, &cpci, nullptr,
                                 &owned.pipeline)) || !owned.pipeline)
        return refuse();
    VkDescriptorPoolSize pool_size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, binding_count};
    VkDescriptorPoolCreateInfo dpci{};
    dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpci.maxSets = 1;
    dpci.poolSizeCount = 1;
    dpci.pPoolSizes = &pool_size;
    if (!vk_ok(ctx, vkCreateDescriptorPool(ctx.device, &dpci, nullptr, &owned.pool))) {
        owned.pool = VK_NULL_HANDLE;
        return refuse();
    }
    VkDescriptorSetAllocateInfo dsai{};
    dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool = owned.pool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts = &owned.layout;
    if (!vk_ok(ctx, vkAllocateDescriptorSets(ctx.device, &dsai, &owned.set)))
        return refuse();
    std::array<VkDescriptorBufferInfo, 3> infos{};
    std::array<VkWriteDescriptorSet, 3> writes{};
    uint32_t index = 0;
    for (auto* buffer : buffers) {
        infos[index] = {buffer->buffer, 0, buffer->size};
        writes[index].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[index].dstSet = owned.set;
        writes[index].dstBinding = index;
        writes[index].descriptorCount = 1;
        writes[index].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[index].pBufferInfo = &infos[index];
        ++index;
    }
    vkUpdateDescriptorSets(ctx.device, binding_count, writes.data(), 0, nullptr);

    VkCommandPoolCreateInfo cpoolci{};
    cpoolci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpoolci.queueFamilyIndex = ctx.queue_family;
    if (!vk_ok(ctx, vkCreateCommandPool(ctx.device, &cpoolci, nullptr, &owned.command_pool))) {
        owned.command_pool = VK_NULL_HANDLE;
        return refuse();
    }
    VkCommandBufferAllocateInfo cbai{};
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = owned.command_pool;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = 1;
    if (!vk_ok(ctx, vkAllocateCommandBuffers(ctx.device, &cbai, &owned.cmd)))
        return refuse();
    VkFenceCreateInfo fci{};
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (!vk_ok(ctx, vkCreateFence(ctx.device, &fci, nullptr, &owned.fence))) {
        owned.fence = VK_NULL_HANDLE;
        return refuse();
    }
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!vk_ok(ctx, vkBeginCommandBuffer(owned.cmd, &begin))) return refuse();
    vkCmdBindPipeline(owned.cmd, VK_PIPELINE_BIND_POINT_COMPUTE, owned.pipeline);
    vkCmdBindDescriptorSets(owned.cmd, VK_PIPELINE_BIND_POINT_COMPUTE, owned.pipeline_layout, 0, 1,
                            &owned.set, 0, nullptr);
    vkCmdPushConstants(owned.cmd, owned.pipeline_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0,
                       push_size, push_data);
    vkCmdDispatch(owned.cmd, groups, 1, 1);
    // Host-coherent memory still requires a shader-write -> host-read dependency.
    VkMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(owned.cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT,
                         0, 1, &barrier, 0, nullptr, 0, nullptr);
    if (!vk_ok(ctx, vkEndCommandBuffer(owned.cmd))) return refuse();
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &owned.cmd;
    const VkResult submitted = vkQueueSubmit(ctx.queue, 1, &submit, owned.fence);
    const auto submission = detail::submission_ownership(result_category(submitted));
    if (submission == detail::Ownership::retire_refused)
        return refuse(); // Vulkan explicitly guarantees no affected resource state on these errors.
    if (submission != detail::Ownership::pending) return quarantine();
    constexpr uint64_t kFenceTimeoutNs = UINT64_C(2000000000);
    const VkResult waited = vkWaitForFences(ctx.device, 1, &owned.fence, VK_TRUE, kFenceTimeoutNs);
    const auto completion = detail::wait_ownership(result_category(waited));
    if (completion == detail::Ownership::retire_complete) {
        dispose();
        return true;
    }
    if (completion == detail::Ownership::retire_refused) {
        // A wait returning device lost is success-equivalent only for ownership.
        // Never consume poisoned outputs or attempt another submission.
        ctx.ok.store(false);
        return refuse();
    }
    return quarantine();
}

template <typename T>
bool read_buffer(Context& ctx, Buffer& b, std::vector<T>& out, size_t count) {
    if (!count || count > b.size / sizeof(T)) return false;
    std::vector<T> incoming;
    try { incoming.resize(count); }
    catch (const std::bad_alloc&) { return false; }
    void* mapped = nullptr;
    if (!vk_ok(ctx, vkMapMemory(ctx.device, b.memory, 0, b.size, 0, &mapped)))
        return false;
    if (!mapped) { vkUnmapMemory(ctx.device, b.memory); return false; }
    std::memcpy(incoming.data(), mapped, count * sizeof(T));
    vkUnmapMemory(ctx.device, b.memory);
    out.swap(incoming);
    return true;
}

} // namespace

bool available() { return context().ok.load(); }
std::string device_name() { return context().ok.load() ? std::string(context().name.data()) : std::string(); }
bool device_is_cpu() { return context().ok.load() && context().cpu_device; }

std::vector<uint32_t> candidate_energy_cpu(const std::vector<int32_t>& stream,
                                           const std::vector<Candidate>& candidates,
                                           uint32_t order) {
    if (!detail::candidate_input(stream.size(), candidates, order)) return {};
    std::vector<uint32_t> out(candidates.size(), 0);
    for (size_t c = 0; c < candidates.size(); ++c) {
        uint64_t sum = 0;
        for (size_t n = order; n < stream.size(); ++n) {
            float pred = 0.0f;
            for (uint32_t i = 0; i < order && i < candidates[c].coeffs.size(); ++i)
                pred += candidates[c].coeffs[i] * static_cast<float>(stream[n - 1 - i]);
            const float r = std::fabs(static_cast<float>(stream[n]) - pred);
            sum += static_cast<uint32_t>(std::log2(r + 1.0f)) + 1;
        }
        out[c] = static_cast<uint32_t>(sum);
    }
    return out;
}

std::vector<uint32_t> candidate_energy(const std::vector<int32_t>& stream,
                                       const std::vector<Candidate>& candidates,
                                       uint32_t order) {
    if (!detail::candidate_input(stream.size(), candidates, order)) return {};
    Context& ctx = context();
    std::lock_guard<std::mutex> lock(dispatch_mutex());
    if (!ctx.ok.load() || candidates.size() > ctx.limits.maxComputeWorkGroupCount[0]) return {};

    std::vector<float> coeffs(candidates.size() * 32, 0.0f);
    for (size_t c = 0; c < candidates.size(); ++c)
        for (uint32_t i = 0; i < order && i < candidates[c].coeffs.size(); ++i)
            coeffs[c * 32 + i] = candidates[c].coeffs[i];

    Buffer stream_buf, coeff_buf, out_buf;
    auto cleanup = [&] {
        destroy_buffer(ctx, stream_buf);
        destroy_buffer(ctx, coeff_buf);
        destroy_buffer(ctx, out_buf);
    };
    if (!make_buffer(ctx, stream.size() * sizeof(int32_t), stream_buf) ||
        !make_buffer(ctx, coeffs.size() * sizeof(float), coeff_buf) ||
        !make_buffer(ctx, candidates.size() * sizeof(uint32_t), out_buf) ||
        !write_buffer(ctx, stream_buf, stream.data(), stream.size() * sizeof(int32_t)) ||
        !write_buffer(ctx, coeff_buf, coeffs.data(), coeffs.size() * sizeof(float))) {
        cleanup();
        return {};
    }

    const uint32_t params[2] = {static_cast<uint32_t>(stream.size()), order};
    std::vector<uint32_t> result;
    const bool read_ok =
        run_compute(ctx, kCandidateEnergySpv, sizeof(kCandidateEnergySpv),
                    {&stream_buf, &coeff_buf, &out_buf}, params, sizeof(params),
                    static_cast<uint32_t>(candidates.size())) &&
        read_buffer(ctx, out_buf, result, candidates.size());
    cleanup();
    if (!read_ok) return {};
    if (!detail::candidate_energy_valid(result, stream.size(), candidates.size(), order)) {
        // The fence and read closed, but the result is impossible. Retire
        // normally, disable further dispatch, and leave the CPU authoritative.
        ctx.ok.store(false);
        return {};
    }
    return result;
}


std::vector<double> autocorrelation_cpu(const std::vector<int32_t>& stream,
                                        uint32_t max_lag) {
    if (!detail::stream_shape(stream.size(), max_lag)) return {};
    std::vector<double> out(max_lag + 1, 0.0);
    for (uint32_t lag = 0; lag <= max_lag; ++lag) {
        long double sum = 0;
        for (size_t n = lag; n < stream.size(); ++n)
            sum += static_cast<long double>(stream[n]) * stream[n - lag];
        out[lag] = static_cast<double>(sum);
    }
    return out;
}

std::vector<double> autocorrelation(const std::vector<int32_t>& stream,
                                    uint32_t max_lag) {
    if (!detail::stream_shape(stream.size(), max_lag)) return {};
    Context& ctx = context();
    std::lock_guard<std::mutex> lock(dispatch_mutex());
    if (!ctx.ok.load() || max_lag + 1 > ctx.limits.maxComputeWorkGroupCount[0]) return {};

    // Pre-scale to [-1, 1] so float accumulation cannot overflow;
    // rescale sums by scale^2 on return.
    int64_t peak = 1;
    for (int32_t v : stream) {
        const int64_t a = v < 0 ? -static_cast<int64_t>(v) : v;
        if (a > peak) peak = a;
    }
    const double scale = static_cast<double>(peak);
    std::vector<float> scaled(stream.size());
    for (size_t i = 0; i < stream.size(); ++i)
        scaled[i] = static_cast<float>(stream[i] / scale);

    Buffer stream_buf, out_buf;
    auto cleanup = [&] {
        destroy_buffer(ctx, stream_buf);
        destroy_buffer(ctx, out_buf);
    };
    if (!make_buffer(ctx, scaled.size() * sizeof(float), stream_buf) ||
        !make_buffer(ctx, (max_lag + 1) * sizeof(float), out_buf) ||
        !write_buffer(ctx, stream_buf, scaled.data(), scaled.size() * sizeof(float))) {
        cleanup();
        return {};
    }
    const uint32_t sample_count = static_cast<uint32_t>(stream.size());
    std::vector<float> sums;
    const bool ok =
        run_compute(ctx, kAutocorrelationSpv, sizeof(kAutocorrelationSpv),
                    {&stream_buf, &out_buf}, &sample_count, sizeof(sample_count),
                    max_lag + 1) &&
        read_buffer(ctx, out_buf, sums, max_lag + 1);
    cleanup();
    if (!ok) return {};
    if (!detail::correlation_sums_valid(sums, stream.size(), max_lag)) {
        ctx.ok.store(false);
        return {};
    }
    std::vector<double> out(sums.size());
    for (size_t i = 0; i < sums.size(); ++i) {
        out[i] = sums[i] * scale * scale;
        if (!std::isfinite(out[i])) {
            ctx.ok.store(false);
            return {};
        }
    }
    return out;
}

} // namespace flitzsound::gpu
