// vkprobe: what a Vulkan program on Android sees of the driver, step by
// step, with the result of each call: the instance, the physical devices
// with the extensions and external handle types that ANGLE relies on, a
// device with them, and a buffer. For bacon's Android images, where
// SurfaceFlinger's ANGLE crashes before it says why.
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int has(const VkExtensionProperties *e, uint32_t n, const char *name) {
	for (uint32_t i = 0; i < n; i++)
		if (!strcmp(e[i].extensionName, name))
			return 1;
	return 0;
}

#define STEP(what, call) do { VkResult r_ = (call); printf("%-40s %d\n", what, r_); fflush(stdout); if (r_ < 0) return 1; } while (0)

int main(void) {
	uint32_t n = 0;
	STEP("vkEnumerateInstanceExtensionProperties", vkEnumerateInstanceExtensionProperties(NULL, &n, NULL));
	VkExtensionProperties *ie = calloc(n, sizeof *ie);
	vkEnumerateInstanceExtensionProperties(NULL, &n, ie);
	for (uint32_t i = 0; i < n; i++)
		printf("  instance ext %s\n", ie[i].extensionName);

	VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_1};
	const char *iext[] = {"VK_KHR_surface", "VK_KHR_android_surface", "VK_KHR_get_physical_device_properties2",
		"VK_KHR_external_memory_capabilities", "VK_KHR_external_semaphore_capabilities", "VK_KHR_external_fence_capabilities"};
	uint32_t niext = 0;
	const char *use[8];
	for (uint32_t i = 0; i < sizeof iext / sizeof *iext; i++)
		if (has(ie, n, iext[i]))
			use[niext++] = iext[i];
	VkInstanceCreateInfo ici = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app,
		.enabledExtensionCount = niext, .ppEnabledExtensionNames = use};
	VkInstance inst;
	STEP("vkCreateInstance", vkCreateInstance(&ici, NULL, &inst));

	uint32_t np = 0;
	STEP("vkEnumeratePhysicalDevices (count)", vkEnumeratePhysicalDevices(inst, &np, NULL));
	printf("  %u physical devices\n", np);
	if (!np)
		return 1;
	VkPhysicalDevice pds[4];
	np = np > 4 ? 4 : np;
	STEP("vkEnumeratePhysicalDevices", vkEnumeratePhysicalDevices(inst, &np, pds));
	VkPhysicalDevice pd = pds[0];
	VkPhysicalDeviceProperties props;
	vkGetPhysicalDeviceProperties(pd, &props);
	printf("  device %s api %u.%u.%u driver %#x type %d\n", props.deviceName, VK_VERSION_MAJOR(props.apiVersion),
		VK_VERSION_MINOR(props.apiVersion), VK_VERSION_PATCH(props.apiVersion), props.driverVersion, props.deviceType);

	uint32_t nd = 0;
	STEP("vkEnumerateDeviceExtensionProperties", vkEnumerateDeviceExtensionProperties(pd, NULL, &nd, NULL));
	VkExtensionProperties *de = calloc(nd, sizeof *de);
	vkEnumerateDeviceExtensionProperties(pd, NULL, &nd, de);
	printf("  %u device extensions\n", nd);
	const char *want[] = {"VK_KHR_swapchain", "VK_ANDROID_native_buffer", "VK_ANDROID_external_memory_android_hardware_buffer",
		"VK_KHR_external_memory_fd", "VK_EXT_external_memory_dma_buf", "VK_EXT_image_drm_format_modifier",
		"VK_EXT_queue_family_foreign", "VK_KHR_external_semaphore_fd", "VK_KHR_external_fence_fd",
		"VK_KHR_sampler_ycbcr_conversion", "VK_KHR_dedicated_allocation", "VK_KHR_maintenance1",
		"VK_KHR_incremental_present", "VK_ANDROID_external_format_resolve"};
	for (uint32_t i = 0; i < sizeof want / sizeof *want; i++)
		printf("  %-52s %s\n", want[i], has(de, nd, want[i]) ? "yes" : "NO");

	// Sync fds, which Android's fences are.
	VkPhysicalDeviceExternalSemaphoreInfo si = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO,
		.handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT};
	VkExternalSemaphoreProperties sp = {.sType = VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES};
	vkGetPhysicalDeviceExternalSemaphoreProperties(pd, &si, &sp);
	printf("  semaphore sync fd: features %#x\n", sp.externalSemaphoreFeatures);
	VkPhysicalDeviceExternalFenceInfo fi = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_FENCE_INFO,
		.handleType = VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT};
	VkExternalFenceProperties fp = {.sType = VK_STRUCTURE_TYPE_EXTERNAL_FENCE_PROPERTIES};
	vkGetPhysicalDeviceExternalFenceProperties(pd, &fi, &fp);
	printf("  fence sync fd: features %#x\n", fp.externalFenceFeatures);

	uint32_t nq = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, NULL);
	VkQueueFamilyProperties qf[8];
	nq = nq > 8 ? 8 : nq;
	vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qf);
	for (uint32_t i = 0; i < nq; i++)
		printf("  queue family %u: flags %#x count %u\n", i, qf[i].queueFlags, qf[i].queueCount);

	const char *dext[16];
	uint32_t ndext = 0;
	for (uint32_t i = 0; i < sizeof want / sizeof *want; i++)
		if (has(de, nd, want[i]))
			dext[ndext++] = want[i];
	float prio = 1;
	VkDeviceQueueCreateInfo qci = {.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &prio};
	VkDeviceCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci,
		.enabledExtensionCount = ndext, .ppEnabledExtensionNames = dext};
	VkDevice dev = VK_NULL_HANDLE;
	VkResult r = vkCreateDevice(pd, &dci, NULL, &dev);
	printf("%-40s %d (device %p, with %u extensions)\n", "vkCreateDevice", r, (void *)dev, ndext);
	fflush(stdout);
	if (r < 0 || !dev)
		return 1;
	// As ANGLE makes it: every extension the device has, and the features
	// that it reports, given back (VkPhysicalDeviceFeatures2 and the 1.1
	// and 1.2 structs).
	{
		VkPhysicalDeviceVulkan12Features f12 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
		VkPhysicalDeviceVulkan11Features f11 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
			.pNext = props.apiVersion >= VK_API_VERSION_1_2 ? &f12 : NULL};
		VkPhysicalDeviceFeatures2 f2 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f11};
		vkGetPhysicalDeviceFeatures2(pd, &f2);
		const char **all = calloc(nd, sizeof *all);
		for (uint32_t i = 0; i < nd; i++)
			all[i] = de[i].extensionName;
		VkDeviceCreateInfo full = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .pNext = &f2, .queueCreateInfoCount = 1,
			.pQueueCreateInfos = &qci, .enabledExtensionCount = nd, .ppEnabledExtensionNames = all};
		VkDevice d2 = VK_NULL_HANDLE;
		VkResult r2 = vkCreateDevice(pd, &full, NULL, &d2);
		printf("%-40s %d (device %p, with all %u extensions and the features)\n", "vkCreateDevice as ANGLE", r2, (void *)d2, nd);
		fflush(stdout);
		if (r2 != VK_SUCCESS) {
			// Which extension: one at a time.
			for (uint32_t i = 0; i < nd; i++) {
				VkDeviceCreateInfo one = {.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1,
					.pQueueCreateInfos = &qci, .enabledExtensionCount = 1, .ppEnabledExtensionNames = &all[i]};
				VkDevice d3 = VK_NULL_HANDLE;
				VkResult r3 = vkCreateDevice(pd, &one, NULL, &d3);
				if (r3 != VK_SUCCESS || !d3)
					printf("  with only %s: %d (device %p)\n", all[i], r3, (void *)d3);
				else
					vkDestroyDevice(d3, NULL);
			}
			fflush(stdout);
		} else if (d2) {
			vkDestroyDevice(d2, NULL);
		}
	}
	VkBufferCreateInfo bci = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = 65536,
		.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT};
	VkBuffer buf;
	STEP("vkCreateBuffer", vkCreateBuffer(dev, &bci, NULL, &buf));
	VkMemoryRequirements mr;
	vkGetBufferMemoryRequirements(dev, buf, &mr);
	printf("  buffer needs %llu bytes, types %#x\n", (unsigned long long)mr.size, mr.memoryTypeBits);
	fflush(stdout);
	vkDestroyBuffer(dev, buf, NULL);
	vkDestroyDevice(dev, NULL);
	printf("destroying the instance\n");
	fflush(stdout);
	vkDestroyInstance(inst, NULL);
	printf("done\n");
	return 0;
}
