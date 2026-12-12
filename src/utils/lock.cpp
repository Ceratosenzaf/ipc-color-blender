#include "./lock.h"

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <cerrno>
#include <string>

Lock::Lock(const char* lockName) {
  std::string lockFile = LOCK_FILE_PATH_PREFIX;
  lockFile += ".";
  lockFile += lockName;
  fd = open(lockFile.c_str(), O_RDWR | O_CREAT, 0600);
}

Lock::~Lock() { unlock(); }

/// @return whether the lock got acquired
bool Lock::tryLock() { return flock(fd, LOCK_EX) != -1; }

void Lock::lock() {
  while (!tryLock() && errno == EINTR) {
  }
}

void Lock::unlock() { close(fd); }
