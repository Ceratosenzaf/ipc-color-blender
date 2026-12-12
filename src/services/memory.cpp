#include "./memory.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../types.h"
#include "../utils/lock.h"
#include "../utils/time.h"

SharedMemory* mem;
int memoryIndex = -1;

void upsertMemoryIndex() {
  if (memoryIndex != -1) return;

  Lock lock("upsertMemoryIndex");
  lock.lock();

  const int INIT_THRESHOLD = 1000;
  for (int i = 0; i < SHARED_MEMORY_PAGE_SIZE; i++) {
    if (getElapsed((mem->windows)[i].updatedAt) > INIT_THRESHOLD) {
      memoryIndex = i;
      (mem->windows)[memoryIndex].updatedAt = getNow();
      return;
    }
  }

  // no spot available
  exit(-1);
}

void upsertWindowInfo(WindowInfo* info) {
  upsertMemoryIndex();
  info->updatedAt = getNow();
  (mem->windows)[memoryIndex] = *info;
}

bool setupCommunication() {
  if (mem) return true;

  const char* SHARED_MEMORY_NAME = "/ipc-color-blender.data";
  const int MEMORY_SIZE = sizeof(SharedMemory);

  int fd = shm_open(SHARED_MEMORY_NAME, O_RDWR | O_CREAT, 0600);
  if (fd == -1) return false;

  if (ftruncate(fd, MEMORY_SIZE) == -1) return false;

  auto* pt = mmap(NULL, MEMORY_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (!pt || pt == MAP_FAILED) return false;

  close(fd);
  mem = static_cast<SharedMemory*>(pt);

  return true;
}

std::vector<WindowInfo> getWindowsInfo(WindowInfo* info) {
  std::vector<WindowInfo> windows;

  if (!setupCommunication()) return windows;

  upsertWindowInfo(info);

  const int RUNNING_THRESHOLD = 200;
  for (WindowInfo& win : mem->windows)
    if (getElapsed(win.updatedAt) <= RUNNING_THRESHOLD) windows.push_back(win);

  return windows;
}
