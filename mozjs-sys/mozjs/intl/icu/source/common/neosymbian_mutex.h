// SPDX-License-Identifier: Apache-2.0
// NeoSymbian (browser WB8a): std::mutex and std::condition_variable over P.I.P.S.'s pthreads. The SDK's libstdc++
// (arm-none-eabi, built without gthreads) has lock_guard, unique_lock and a single-threaded call_once, but neither
// of these. ICU's umutex and unifiedcache are their only users here. call_once stays single-threaded: ICU's first
// call (umtx_init) comes from JS_Init, before any other thread can use ICU.

#ifndef NEOSYMBIAN_MUTEX_H
#define NEOSYMBIAN_MUTEX_H

#include <pthread.h>

#include <mutex>

namespace std {

class mutex {
 public:
  mutex() noexcept { pthread_mutex_init(&m_, nullptr); }
  ~mutex() { pthread_mutex_destroy(&m_); }
  mutex(const mutex&) = delete;
  mutex& operator=(const mutex&) = delete;
  void lock() { pthread_mutex_lock(&m_); }
  bool try_lock() noexcept { return pthread_mutex_trylock(&m_) == 0; }
  void unlock() { pthread_mutex_unlock(&m_); }
  pthread_mutex_t* native_handle() noexcept { return &m_; }

 private:
  pthread_mutex_t m_;
};

class condition_variable {
 public:
  condition_variable() noexcept { pthread_cond_init(&c_, nullptr); }
  ~condition_variable() { pthread_cond_destroy(&c_); }
  condition_variable(const condition_variable&) = delete;
  condition_variable& operator=(const condition_variable&) = delete;
  void notify_one() noexcept { pthread_cond_signal(&c_); }
  void notify_all() noexcept { pthread_cond_broadcast(&c_); }
  void wait(unique_lock<mutex>& lock) { pthread_cond_wait(&c_, lock.mutex()->native_handle()); }

 private:
  pthread_cond_t c_;
};

}  // namespace std

#endif  // NEOSYMBIAN_MUTEX_H
