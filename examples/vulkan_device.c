// SPDX-License-Identifier: MIT
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>

int main(int argc, char **argv) {
    if (argc != 2) {
        fputs("usage: vulkan-device /path/to/libvulkan.so\n", stderr);
        return EXIT_FAILURE;
    }
    void *loader = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!loader) {
        fprintf(stderr, "%s\n", dlerror());
        return EXIT_FAILURE;
    }
    PFN_vkGetInstanceProcAddr resolve = (PFN_vkGetInstanceProcAddr)dlsym(loader, "vkGetInstanceProcAddr");
    PFN_vkCreateInstance create = resolve ? (PFN_vkCreateInstance)resolve(NULL, "vkCreateInstance") : NULL;
    VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                             .pApplicationName = "S25 Ultra Compute Lab",
                             .apiVersion = VK_API_VERSION_1_0};
    VkInstanceCreateInfo info = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                                 .pApplicationInfo = &app};
    VkInstance instance;
    if (!create || create(&info, NULL, &instance) != VK_SUCCESS) {
        fputs("Vulkan instance initialization failed\n", stderr);
        dlclose(loader);
        return EXIT_FAILURE;
    }

    PFN_vkDestroyInstance destroy = (PFN_vkDestroyInstance)resolve(instance, "vkDestroyInstance");
    PFN_vkEnumeratePhysicalDevices enumerate =
        (PFN_vkEnumeratePhysicalDevices)resolve(instance, "vkEnumeratePhysicalDevices");
    PFN_vkGetPhysicalDeviceProperties properties =
        (PFN_vkGetPhysicalDeviceProperties)resolve(instance, "vkGetPhysicalDeviceProperties");
    uint32_t count = 0;
    int exit_status = EXIT_FAILURE;
    if (enumerate && properties && enumerate(instance, &count, NULL) == VK_SUCCESS && count) {
        VkPhysicalDevice *devices = calloc(count, sizeof(*devices));
        if (devices && enumerate(instance, &count, devices) == VK_SUCCESS && count) {
            for (uint32_t i = 0; i < count; i++) {
                VkPhysicalDeviceProperties p;
                properties(devices[i], &p);
                printf("%s | type=%u | vendor=%04x | device=%08x | Vulkan %u.%u.%u | driver=%u\n",
                       p.deviceName, (unsigned)p.deviceType, p.vendorID, p.deviceID,
                       VK_API_VERSION_MAJOR(p.apiVersion), VK_API_VERSION_MINOR(p.apiVersion),
                       VK_API_VERSION_PATCH(p.apiVersion), p.driverVersion);
            }
            exit_status = EXIT_SUCCESS;
        }
        free(devices);
    }
    if (exit_status != EXIT_SUCCESS) fputs("No Vulkan physical device enumerated\n", stderr);
    if (destroy) destroy(instance, NULL);
    dlclose(loader);
    return exit_status;
}
