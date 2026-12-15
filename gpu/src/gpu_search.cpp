#include "flitzsound/gpu_search.hpp"

#include <cmath>
#include <cstring>
#include <mutex>

#include <vulkan/vulkan.h>

#include "../autocorrelation_spv.h"
#include "../candidate_energy_spv.h"

namespace flitzsound::gpu {
namespace {

struct Context {
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queue_family = 0;
    VkQueue queue = VK_NULL_HANDLE;
    std::string name;
    bool ok = false;

    Context() {
        VkApplicationInfo app{};
        app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app.pApplicationName = "FlitzSound";
        app.apiVersion = VK_API_VERSION_1_0;
        VkInstanceCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        ici.pApplicationInfo = &app;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) return;
        uint32_t count = 0;
        vkEnumeratePhysicalDevices(instance, &count, nullptr);
        if (count == 0) return;
        std::vector<VkPhysicalDevice> devices(count);
        vkEnumeratePhysicalDevices(instance, &count, devices.data());
        for (VkPhysicalDevice candidate : devices) {
            uint32_t families = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families, nullptr);
            std::vector<VkQueueFamilyProperties> props(families);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &families, props.data());
            for (uint32_t i = 0; i < families; ++i) {
                if (props[i].queueFlags & VK_QUEUE_COMPUTE_BIT) {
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
        name = props.deviceName;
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
        if (vkCreateDevice(physical, &dci, nullptr, &device) != VK_SUCCESS) return;
        vkGetDeviceQueue(device, queue_family, 0, &queue);
        ok = true;
    }
    ~Context() {
        if (device) vkDestroyDevice(device, nullptr);
        if (instance) vkDestroyInstance(instance, nullptr);
    }
};

Context& context() {
    static Context ctx;
    return ctx;
}

struct Buffer {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
};

bool make_buffer(Context& ctx, VkDeviceSize size, Buffer& out) {
    VkBufferCreateInfo bci{};
    bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size = size;
    bci.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(ctx.device, &bci, nullptr, &out.buffer) != VK_SUCCESS) return false;
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(ctx.device, out.buffer, &req);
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
    if (vkAllocateMemory(ctx.device, &mai, nullptr, &out.memory) != VK_SUCCESS) return false;
    vkBindBufferMemory(ctx.device, out.buffer, out.memory, 0);
    out.size = size;
    return true;
}

void destroy_buffer(Context& ctx, Buffer& b) {
    if (b.buffer) vkDestroyBuffer(ctx.device, b.buffer, nullptr);
    if (b.memory) vkFreeMemory(ctx.device, b.memory, nullptr);
    b = {};
}

bool write_buffer(Context& ctx, Buffer& b, const void* data, size_t bytes) {
    void* mapped = nullptr;
    if (vkMapMemory(ctx.device, b.memory, 0, b.size, 0, &mapped) != VK_SUCCESS) return false;
    std::memcpy(mapped, data, bytes);
    vkUnmapMemory(ctx.device, b.memory);
    return true;
}

std::mutex& dispatch_mutex() {
    static std::mutex mutex;
    return mutex;
}

// Runs one compute dispatch over storage buffers (bindings 0..n-1).
// Caller holds dispatch_mutex() and owns the buffers.
bool run_compute(Context& ctx, const uint32_t* spv, size_t spv_bytes,
                 const std::vector<Buffer*>& buffers, const void* push_data,
                 uint32_t push_size, uint32_t groups) {
    VkShaderModuleCreateInfo smci{};
    smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    smci.codeSize = spv_bytes;
    smci.pCode = spv;
    VkShaderModule shader = VK_NULL_HANDLE;
    if (vkCreateShaderModule(ctx.device, &smci, nullptr, &shader) != VK_SUCCESS)
        return false;
    const uint32_t binding_count = static_cast<uint32_t>(buffers.size());
    std::vector<VkDescriptorSetLayoutBinding> bindings(binding_count);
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
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    if (vkCreateDescriptorSetLayout(ctx.device, &dslci, nullptr, &layout) != VK_SUCCESS) {
        vkDestroyShaderModule(ctx.device, shader, nullptr);
        return false;
    }
    VkPushConstantRange push{};
    push.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    push.size = push_size;
    VkPipelineLayoutCreateInfo plci{};
    plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1;
    plci.pSetLayouts = &layout;
    plci.pushConstantRangeCount = 1;
    plci.pPushConstantRanges = &push;
    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(ctx.device, &plci, nullptr, &pipeline_layout) !=
        VK_SUCCESS) {
        vkDestroyDescriptorSetLayout(ctx.device, layout, nullptr);
        vkDestroyShaderModule(ctx.device, shader, nullptr);
        return false;
    }
    VkComputePipelineCreateInfo cpci{};
    cpci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    cpci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    cpci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    cpci.stage.module = shader;
    cpci.stage.pName = "main";
    cpci.layout = pipeline_layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    if (vkCreateComputePipelines(ctx.device, VK_NULL_HANDLE, 1, &cpci, nullptr,
                                 &pipeline) != VK_SUCCESS ||
        pipeline == VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
        vkDestroyDescriptorSetLayout(ctx.device, layout, nullptr);
        vkDestroyShaderModule(ctx.device, shader, nullptr);
        return false;
    }

    VkDescriptorPoolSize pool_size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, binding_count};
    VkDescriptorPoolCreateInfo dpci{};
    dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpci.maxSets = 1;
    dpci.poolSizeCount = 1;
    dpci.pPoolSizes = &pool_size;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    if (vkCreateDescriptorPool(ctx.device, &dpci, nullptr, &pool) != VK_SUCCESS) {
        vkDestroyPipeline(ctx.device, pipeline, nullptr);
        vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
        vkDestroyDescriptorSetLayout(ctx.device, layout, nullptr);
        vkDestroyShaderModule(ctx.device, shader, nullptr);
        return false;
    }
    VkDescriptorSetAllocateInfo dsai{};
    dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool = pool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts = &layout;
    VkDescriptorSet set = VK_NULL_HANDLE;
    if (vkAllocateDescriptorSets(ctx.device, &dsai, &set) != VK_SUCCESS) {
        vkDestroyDescriptorPool(ctx.device, pool, nullptr);
        vkDestroyPipeline(ctx.device, pipeline, nullptr);
        vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
        vkDestroyDescriptorSetLayout(ctx.device, layout, nullptr);
        vkDestroyShaderModule(ctx.device, shader, nullptr);
        return false;
    }
    std::vector<VkDescriptorBufferInfo> infos(binding_count);
    std::vector<VkWriteDescriptorSet> writes(binding_count);
    for (uint32_t i = 0; i < binding_count; ++i) {
        infos[i] = {buffers[i]->buffer, 0, VK_WHOLE_SIZE};
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet = set;
        writes[i].dstBinding = i;
        writes[i].descriptorCount = 1;
        writes[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[i].pBufferInfo = &infos[i];
    }
    vkUpdateDescriptorSets(ctx.device, binding_count, writes.data(), 0, nullptr);

    VkCommandPoolCreateInfo cpoolci{};
    cpoolci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpoolci.queueFamilyIndex = ctx.queue_family;
    VkCommandPool command_pool = VK_NULL_HANDLE;
    if (vkCreateCommandPool(ctx.device, &cpoolci, nullptr, &command_pool) !=
        VK_SUCCESS) {
        vkDestroyDescriptorPool(ctx.device, pool, nullptr);
        vkDestroyPipeline(ctx.device, pipeline, nullptr);
        vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
        vkDestroyDescriptorSetLayout(ctx.device, layout, nullptr);
        vkDestroyShaderModule(ctx.device, shader, nullptr);
        return false;
    }
    VkCommandBufferAllocateInfo cbai{};
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = command_pool;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    if (vkAllocateCommandBuffers(ctx.device, &cbai, &cmd) != VK_SUCCESS) {
        vkDestroyCommandPool(ctx.device, command_pool, nullptr);
        vkDestroyDescriptorPool(ctx.device, pool, nullptr);
        vkDestroyPipeline(ctx.device, pipeline, nullptr);
        vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
        vkDestroyDescriptorSetLayout(ctx.device, layout, nullptr);
        vkDestroyShaderModule(ctx.device, shader, nullptr);
        return false;
    }
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &begin);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_layout, 0, 1,
                            &set, 0, nullptr);
    vkCmdPushConstants(cmd, pipeline_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, push_size,
                       push_data);
    vkCmdDispatch(cmd, groups, 1, 1);
    vkEndCommandBuffer(cmd);
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    const bool ok = vkQueueSubmit(ctx.queue, 1, &submit, VK_NULL_HANDLE) == VK_SUCCESS &&
                    vkQueueWaitIdle(ctx.queue) == VK_SUCCESS;
    vkDestroyCommandPool(ctx.device, command_pool, nullptr);
    vkDestroyDescriptorPool(ctx.device, pool, nullptr);
    vkDestroyPipeline(ctx.device, pipeline, nullptr);
    vkDestroyPipelineLayout(ctx.device, pipeline_layout, nullptr);
    vkDestroyDescriptorSetLayout(ctx.device, layout, nullptr);
    vkDestroyShaderModule(ctx.device, shader, nullptr);
    return ok;
}

template <typename T>
bool read_buffer(Context& ctx, Buffer& b, std::vector<T>& out, size_t count) {
    void* mapped = nullptr;
    if (vkMapMemory(ctx.device, b.memory, 0, b.size, 0, &mapped) != VK_SUCCESS)
        return false;
    out.assign(static_cast<T*>(mapped), static_cast<T*>(mapped) + count);
    vkUnmapMemory(ctx.device, b.memory);
    return true;
}

} // namespace

bool available() { return context().ok; }
std::string device_name() { return context().ok ? context().name : std::string(); }

std::vector<uint32_t> candidate_energy_cpu(const std::vector<int32_t>& stream,
                                           const std::vector<Candidate>& candidates,
                                           uint32_t order) {
    std::vector<uint32_t> out(candidates.size(), 0);
    for (size_t c = 0; c < candidates.size(); ++c) {
        uint64_t sum = 0;
        for (size_t n = order; n < stream.size(); ++n) {
            float pred = 0.0f;
            for (uint32_t i = 0; i < order; ++i)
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
    Context& ctx = context();
    if (!ctx.ok || candidates.empty() || stream.size() <= order || order > 32) return {};
    std::lock_guard<std::mutex> lock(dispatch_mutex());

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
    if (run_compute(ctx, kCandidateEnergySpv, sizeof(kCandidateEnergySpv),
                    {&stream_buf, &coeff_buf, &out_buf}, params, sizeof(params),
                    static_cast<uint32_t>(candidates.size())))
        read_buffer(ctx, out_buf, result, candidates.size());
    cleanup();
    return result;
}


std::vector<double> autocorrelation_cpu(const std::vector<int32_t>& stream,
                                        uint32_t max_lag) {
    if (max_lag > 32) return {};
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
    Context& ctx = context();
    if (!ctx.ok || stream.empty() || max_lag > 32) return {};
    std::lock_guard<std::mutex> lock(dispatch_mutex());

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
    std::vector<double> out(sums.size());
    for (size_t i = 0; i < sums.size(); ++i) out[i] = sums[i] * scale * scale;
    return out;
}

} // namespace flitzsound::gpu
