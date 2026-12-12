#pragma once

class Lock {
  const char* LOCK_FILE_PATH_PREFIX = "/tmp/ipc-color-blender.lock";
  int fd = -1;

 public:
  Lock(const char* lockName);
  ~Lock();
  bool tryLock();
  void lock();
  void unlock();
};
