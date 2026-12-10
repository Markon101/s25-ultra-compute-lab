// SPDX-License-Identifier: MIT
#define VK_NO_PROTOTYPES
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

#include "matmul_fixture.h"

static void fail(const char *message) {
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(EXIT_FAILURE);
}

static void check(VkResult result, const char *stage) {
    if (result != VK_SUCCESS) {
        fprintf(stderr, "%s: Vulkan result %d\n", stage, (int)result);
        exit(EXIT_FAILURE);
    }
}

#define CHECK(call) check((call), #call)
#define LOAD(scope, name) \
    PFN_##name name = (PFN_##name)(scope); \
    if (!name) fail("Vulkan function unavailable: " #name)
#define INSTANCE(name) LOAD(resolve(instance, #name), name)
#define DEVICE(name) LOAD(vkGetDeviceProcAddr(device, #name), name)

static uint32_t *shader_words(const char *path, size_t *bytes) {
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END) != 0) fail("Cannot open shader file");
    const long size = ftell(f);
    if (size < 20 || size > 65536 || size % 4 || fseek(f, 0, SEEK_SET) != 0)
        fail("Invalid SPIR-V size");
    *bytes = (size_t)size;
    uint32_t *words = malloc(*bytes);
    if (!words || fread(words, 1, *bytes, f) != *bytes || words[0] != 0x07230203)
        fail("Invalid SPIR-V data");
    fclose(f);
    return words;
}

int main(int argc, char **argv) {
    const int cpu_control = argc == 4 && strcmp(argv[3], "--cpu-control") == 0;
    if (argc != 3 && !cpu_control)
        fail("usage: vulkan-compute /path/to/libvulkan.so matmul.spv [--cpu-control]");
    void *loader = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!loader) fail(dlerror());
    LOAD(dlsym(loader, "vkGetInstanceProcAddr"), vkGetInstanceProcAddr);
    const PFN_vkGetInstanceProcAddr resolve = vkGetInstanceProcAddr;
    LOAD(resolve(NULL, "vkCreateInstance"), vkCreateInstance);

    VkInstance instance;
    VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    CHECK(vkCreateInstance(&ici, NULL, &instance));
    INSTANCE(vkDestroyInstance);
    INSTANCE(vkEnumeratePhysicalDevices);
    INSTANCE(vkGetPhysicalDeviceProperties);
    INSTANCE(vkGetPhysicalDeviceQueueFamilyProperties);
    INSTANCE(vkGetPhysicalDeviceMemoryProperties);
    INSTANCE(vkCreateDevice);
    INSTANCE(vkGetDeviceProcAddr);

    uint32_t count = 0, family = UINT32_MAX;
    CHECK(vkEnumeratePhysicalDevices(instance, &count, NULL));
    if (!count) fail("No Vulkan devices");
    VkPhysicalDevice *devices = calloc(count, sizeof(*devices));
    if (!devices) fail("Cannot allocate device list");
    CHECK(vkEnumeratePhysicalDevices(instance, &count, devices));
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkPhysicalDeviceProperties properties;
    for (uint32_t i = 0; i < count && !physical; ++i) {
        vkGetPhysicalDeviceProperties(devices[i], &properties);
        const VkPhysicalDeviceType type = properties.deviceType;
        if (cpu_control ? type != VK_PHYSICAL_DEVICE_TYPE_CPU :
            type != VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU && type != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
            continue;
        uint32_t families = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &families, NULL);
        if (!families) continue;
        VkQueueFamilyProperties *queues = calloc(families, sizeof(*queues));
        if (!queues) fail("Cannot allocate queue list");
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &families, queues);
        for (uint32_t q = 0; q < families; ++q) {
            if (!queues[q].queueCount || !(queues[q].queueFlags & VK_QUEUE_COMPUTE_BIT)) continue;
            physical = devices[i];
            family = q;
            break;
        }
        free(queues);
    }
    free(devices);
    if (!physical) fail("Requested Vulkan compute device unavailable");

    const float priority = 1;
    VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = family, .queueCount = 1, .pQueuePriorities = &priority};
    VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci};
    VkDevice device;
    CHECK(vkCreateDevice(physical, &dci, NULL, &device));
    DEVICE(vkDestroyDevice);
    DEVICE(vkGetDeviceQueue);
    DEVICE(vkCreateBuffer);
    DEVICE(vkDestroyBuffer);
    DEVICE(vkGetBufferMemoryRequirements);
    DEVICE(vkAllocateMemory);
    DEVICE(vkFreeMemory);
    DEVICE(vkBindBufferMemory);
    DEVICE(vkMapMemory);
    DEVICE(vkUnmapMemory);
    DEVICE(vkCreateDescriptorSetLayout);
    DEVICE(vkDestroyDescriptorSetLayout);
    DEVICE(vkCreateDescriptorPool);
    DEVICE(vkDestroyDescriptorPool);
    DEVICE(vkAllocateDescriptorSets);
    DEVICE(vkUpdateDescriptorSets);
    DEVICE(vkCreateShaderModule);
    DEVICE(vkDestroyShaderModule);
    DEVICE(vkCreatePipelineLayout);
    DEVICE(vkDestroyPipelineLayout);
    DEVICE(vkCreateComputePipelines);
    DEVICE(vkDestroyPipeline);
    DEVICE(vkCreateCommandPool);
    DEVICE(vkDestroyCommandPool);
    DEVICE(vkAllocateCommandBuffers);
    DEVICE(vkBeginCommandBuffer);
    DEVICE(vkEndCommandBuffer);
    DEVICE(vkCmdBindPipeline);
    DEVICE(vkCmdBindDescriptorSets);
    DEVICE(vkCmdPushConstants);
    DEVICE(vkCmdDispatch);
    DEVICE(vkCmdPipelineBarrier);
    DEVICE(vkCreateFence);
    DEVICE(vkDestroyFence);
    DEVICE(vkQueueSubmit);
    DEVICE(vkWaitForFences);

    VkQueue queue;
    vkGetDeviceQueue(device, family, 0, &queue);
    const VkDeviceSize byte_count = 3 * MATRIX_COUNT * sizeof(float);
    VkBufferCreateInfo bci = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = byte_count, .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE};
    VkBuffer buffer;
    CHECK(vkCreateBuffer(device, &bci, NULL, &buffer));
    VkMemoryRequirements requirement;
    vkGetBufferMemoryRequirements(device, buffer, &requirement);
    VkPhysicalDeviceMemoryProperties mem;
    vkGetPhysicalDeviceMemoryProperties(physical, &mem);
    const VkMemoryPropertyFlags needed =
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    uint32_t memory_type = 0;
    while (memory_type < mem.memoryTypeCount &&
           (!(requirement.memoryTypeBits & (1u << memory_type)) ||
            (mem.memoryTypes[memory_type].propertyFlags & needed) != needed))
        ++memory_type;
    if (memory_type == mem.memoryTypeCount) fail("No compatible coherent memory for this fixture");
    VkMemoryAllocateInfo mai = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = requirement.size, .memoryTypeIndex = memory_type};
    VkDeviceMemory allocation;
    CHECK(vkAllocateMemory(device, &mai, NULL, &allocation));
    CHECK(vkBindBufferMemory(device, buffer, allocation, 0));
    void *mapped = NULL;
    CHECK(vkMapMemory(device, allocation, 0, byte_count, 0, &mapped));
    float *values = mapped;
    memset(mapped, 0, (size_t)byte_count);
    matrix_inputs(values, values + MATRIX_COUNT);

    VkDescriptorSetLayoutBinding binding = {.binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT};
    VkDescriptorSetLayoutCreateInfo lci = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1, .pBindings = &binding};
    VkDescriptorSetLayout set_layout;
    CHECK(vkCreateDescriptorSetLayout(device, &lci, NULL, &set_layout));
    VkDescriptorPoolSize pool_size = {.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, .descriptorCount = 1};
    VkDescriptorPoolCreateInfo dpci = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &pool_size};
    VkDescriptorPool descriptor_pool;
    CHECK(vkCreateDescriptorPool(device, &dpci, NULL, &descriptor_pool));
    VkDescriptorSetAllocateInfo dsai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = descriptor_pool, .descriptorSetCount = 1, .pSetLayouts = &set_layout};
    VkDescriptorSet set;
    CHECK(vkAllocateDescriptorSets(device, &dsai, &set));
    VkDescriptorBufferInfo dbi = {.buffer = buffer, .range = byte_count};
    VkWriteDescriptorSet write = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = set, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .pBufferInfo = &dbi};
    vkUpdateDescriptorSets(device, 1, &write, 0, NULL);

    size_t shader_size;
    uint32_t *words = shader_words(argv[2], &shader_size);
    VkShaderModuleCreateInfo smci = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = shader_size, .pCode = words};
    VkShaderModule shader;
    CHECK(vkCreateShaderModule(device, &smci, NULL, &shader));
    free(words);
    VkPushConstantRange push = {.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT, .size = sizeof(uint32_t)};
    VkPipelineLayoutCreateInfo plci = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1, .pSetLayouts = &set_layout, .pushConstantRangeCount = 1,
        .pPushConstantRanges = &push};
    VkPipelineLayout layout;
    CHECK(vkCreatePipelineLayout(device, &plci, NULL, &layout));
    VkComputePipelineCreateInfo cpci = {.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .stage = {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                  .stage = VK_SHADER_STAGE_COMPUTE_BIT, .module = shader, .pName = "main"},
        .layout = layout, .basePipelineIndex = -1};
    VkPipeline pipeline;
    CHECK(vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &cpci, NULL, &pipeline));

    VkCommandPoolCreateInfo pci = {.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = family};
    VkCommandPool command_pool;
    CHECK(vkCreateCommandPool(device, &pci, NULL, &command_pool));
    VkCommandBufferAllocateInfo cbai = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = command_pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1};
    VkCommandBuffer command;
    CHECK(vkAllocateCommandBuffers(device, &cbai, &command));
    VkCommandBufferBeginInfo cbbi = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    CHECK(vkBeginCommandBuffer(command, &cbbi));
    vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, NULL);
    const uint32_t side = MATRIX_N, groups = (MATRIX_N + 7) / 8;
    vkCmdPushConstants(command, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(side), &side);
    vkCmdDispatch(command, groups, groups, 1);
    VkMemoryBarrier barrier = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(command, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT,
                         0, 1, &barrier, 0, NULL, 0, NULL);
    CHECK(vkEndCommandBuffer(command));
    VkFenceCreateInfo fci = {.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence;
    CHECK(vkCreateFence(device, &fci, NULL, &fence));
    VkSubmitInfo submit = {.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1,
        .pCommandBuffers = &command};
    CHECK(vkQueueSubmit(queue, 1, &submit, fence));
    CHECK(vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_C(5000000000)));

    const int passed = matrix_matches(values, values + MATRIX_COUNT, values + 2 * MATRIX_COUNT);
    printf("%s | %dx%d FP32 | CPU parity %s\n", properties.deviceName, MATRIX_N, MATRIX_N,
           passed ? "exact" : "failed");
    vkDestroyFence(device, fence, NULL);
    vkDestroyCommandPool(device, command_pool, NULL);
    vkDestroyPipeline(device, pipeline, NULL);
    vkDestroyShaderModule(device, shader, NULL);
    vkDestroyDescriptorPool(device, descriptor_pool, NULL);
    vkDestroyPipelineLayout(device, layout, NULL);
    vkDestroyDescriptorSetLayout(device, set_layout, NULL);
    vkUnmapMemory(device, allocation);
    vkDestroyBuffer(device, buffer, NULL);
    vkFreeMemory(device, allocation, NULL);
    vkDestroyDevice(device, NULL);
    vkDestroyInstance(instance, NULL);
    dlclose(loader);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
