/* Loads the package as bacon does: virglrenderer with Venus in its render
 * server, a context there, and MoltenVK under the name libvulkan.dylib.
 *
 *   check DIRECTORY_OF_THE_LIBRARIES
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* As in virglrenderer.h. */
#define VENUS (1 << 6)
#define NO_VIRGL (1 << 7)
#define ASYNC_FENCE_CB (1 << 8)
#define RENDER_SERVER (1 << 9)
#define CAPSET_VENUS 4

struct callbacks {
	int version;
	void (*write_fence)(void *, uint32_t);
	void *gl[3];
	int (*get_drm_fd)(void *);
	void (*write_context_fence)(void *, uint32_t, uint32_t, uint64_t);
	int (*get_server_fd)(void *, uint32_t);
	void *(*get_egl_display)(void *);
};

static void fence(void *c, uint32_t f) {}
static void context_fence(void *c, uint32_t ctx, uint32_t ring, uint64_t id) {}

static void *open_lib(const char *dir, const char *name) {
	char path[4096];
	snprintf(path, sizeof path, "%s/%s", dir, name);
	void *h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
	if (!h)
		printf("%s\n", dlerror());
	return h;
}

int main(int argc, char **argv) {
	if (argc != 2)
		return 2;
	void *vk = open_lib(argv[1], "libvulkan.dylib");
	void *vr = open_lib(argv[1], "libvirglrenderer.1.dylib");
	if (!vk || !vr)
		return 1;

	/* A Vulkan instance, and the GPUs. A machine may have none. */
	struct { int type; const void *next; int flags; const void *app; uint32_t nl; const void *l; uint32_t ne; const void *e; }
		info = { .type = 1 /* VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO */ };
	void *instance = NULL;
	uint32_t gpus = 0;
	int (*create)(const void *, const void *, void **) = dlsym(vk, "vkCreateInstance");
	int (*enumerate)(void *, uint32_t *, void *) = dlsym(vk, "vkEnumeratePhysicalDevices");
	if (!create || !enumerate || !dlsym(vk, "vkGetInstanceProcAddr")) {
		printf("libvulkan.dylib has no Vulkan\n");
		return 1;
	}
	int r = create(&info, NULL, &instance);
	if (r != 0) {
		printf("vkCreateInstance: %d\n", r);
		return 1;
	}
	enumerate(instance, &gpus, NULL);
	printf("MoltenVK: %u GPUs\n", gpus);

	int (*init)(void *, int, struct callbacks *) = dlsym(vr, "virgl_renderer_init");
	void (*cap)(uint32_t, uint32_t *, uint32_t *) = dlsym(vr, "virgl_renderer_get_cap_set");
	int (*context)(uint32_t, uint32_t, uint32_t, const char *) = dlsym(vr, "virgl_renderer_context_create_with_flags");
	void (*destroy)(uint32_t) = dlsym(vr, "virgl_renderer_context_destroy");
	if (!init || !cap || !context || !destroy) {
		printf("libvirglrenderer.1.dylib lacks a function\n");
		return 1;
	}
	static struct callbacks cbs = { .version = 3, .write_fence = fence, .write_context_fence = context_fence };
	if ((r = init(NULL, VENUS | NO_VIRGL | RENDER_SERVER | ASYNC_FENCE_CB, &cbs))) {
		printf("virgl_renderer_init: %d\n", r);
		return 1;
	}
	uint32_t version = 0, size = 0;
	cap(CAPSET_VENUS, &version, &size);
	if (!size) {
		printf("no Venus\n");
		return 1;
	}
	if ((r = context(1, CAPSET_VENUS, strlen("check"), "check"))) {
		printf("virgl_renderer_context_create_with_flags: %d\n", r);
		return 1;
	}
	destroy(1);
	printf("virglrenderer: Venus, %u bytes of capabilities, a context in the render server\n", size);
	return 0;
}
