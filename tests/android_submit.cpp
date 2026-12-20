// Isolate Android Vulkan transfer paths on a single-GPU AVD with queue family
// 0. Arguments: no argument = fill, map = flush and fill, update = inline
// upload.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vulkan/vulkan.h>
#define VK(x)                                                                  \
  do {                                                                         \
    auto err = (x);                                                            \
    if (err) {                                                                 \
      printf("%s failed %d\n", #x, err);                                       \
      return 1;                                                                \
    }                                                                          \
  } while (0)
int main(int argc, char **argv) {
  setbuf(stdout, nullptr);
  bool update = argc > 1 && !strcmp(argv[1], "update");
  bool mapped = argc > 1 && !strcmp(argv[1], "map");
  uint32_t bytes = update ? 1048576 : 4096;
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "SubmitCheck";
  app.apiVersion = VK_API_VERSION_1_1;
  VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ci.pApplicationInfo = &app;
  VkInstance instance;
  VK(vkCreateInstance(&ci, nullptr, &instance));
  VkPhysicalDevice gpu;
  uint32_t n = 1;
  VK(vkEnumeratePhysicalDevices(instance, &n, &gpu));
  VkPhysicalDeviceMemoryProperties mem;
  vkGetPhysicalDeviceMemoryProperties(gpu, &mem);
  float priority = 1.f;
  VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  qi.queueCount = 1;
  qi.pQueuePriorities = &priority;
  VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  di.queueCreateInfoCount = 1;
  di.pQueueCreateInfos = &qi;
  VkDevice device;
  VK(vkCreateDevice(gpu, &di, nullptr, &device));
  VkQueue queue;
  vkGetDeviceQueue(device, 0, 0, &queue);
  VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bci.size = bytes;
  bci.usage =
      VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  VkBuffer b;
  VK(vkCreateBuffer(device, &bci, nullptr, &b));
  VkMemoryRequirements req;
  vkGetBufferMemoryRequirements(device, b, &req);
  VkMemoryPropertyFlags flags = mapped ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
                                       : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  int type = -1;
  for (uint32_t i = 0; i < mem.memoryTypeCount; i++)
    if ((req.memoryTypeBits & (1u << i)) &&
        (mem.memoryTypes[i].propertyFlags & flags) == flags) {
      type = i;
      break;
    }
  if (type < 0) {
    puts("No memory type");
    return 2;
  }
  printf("memory type=%d flags=%u mapped=%d bytes=%u\n", type,
         mem.memoryTypes[type].propertyFlags, int(mapped), bytes);
  VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = req.size;
  ai.memoryTypeIndex = type;
  VkDeviceMemory storage;
  VK(vkAllocateMemory(device, &ai, nullptr, &storage));
  VK(vkBindBufferMemory(device, b, storage, 0));
  VkMappedMemoryRange range{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
  range.memory = storage;
  range.size = VK_WHOLE_SIZE;
  void *p = nullptr;
  if (mapped) {
    VK(vkMapMemory(device, storage, 0, VK_WHOLE_SIZE, 0, &p));
    memset(p, 0x11, bytes);
    puts("mapped");
  }
  VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  VkCommandPool pool;
  VK(vkCreateCommandPool(device, &pi, nullptr, &pool));
  VkCommandBufferAllocateInfo ca{
      VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  ca.commandPool = pool;
  ca.commandBufferCount = 1;
  VkCommandBuffer cmd;
  VK(vkAllocateCommandBuffers(device, &ca, &cmd));
  VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VK(vkBeginCommandBuffer(cmd, &bi));
  if (update) {
    uint32_t data[65536 / 4];
    for (uint32_t i = 0; i < 16384; i++)
      data[i] = i * 11u;
    for (unsigned offset = 0; offset < bytes; offset += sizeof(data)) {
      vkCmdUpdateBuffer(cmd, b, offset, sizeof(data), data);
    }
    puts("recorded 16 updates");
  } else {
    vkCmdFillBuffer(cmd, b, 0, VK_WHOLE_SIZE, 0xabcd1234u);
  }
  VK(vkEndCommandBuffer(cmd));
  VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};
  sub.commandBufferCount = 1;
  sub.pCommandBuffers = &cmd;
  if (mapped) {
    VK(vkFlushMappedMemoryRanges(device, 1, &range));
    puts("flushed");
  }
  puts("submit");
  VK(vkQueueSubmit(queue, 1, &sub, VK_NULL_HANDLE));
  puts("wait idle");
  VK(vkQueueWaitIdle(queue));
  puts("done");
  if (mapped) {
    VK(vkInvalidateMappedMemoryRanges(device, 1, &range));
    printf("result=%08x\n", *static_cast<unsigned *>(p));
    vkUnmapMemory(device, storage);
  }
  vkDestroyCommandPool(device, pool, nullptr);
  vkDestroyBuffer(device, b, nullptr);
  vkFreeMemory(device, storage, nullptr);
  vkDestroyDevice(device, nullptr);
  vkDestroyInstance(instance, nullptr);
}
