#pragma once

#include <QObject>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

/*
  Runs slow calculations on a separate thread, one at a time, in order to keep
  the GUI responsive.

  All member functions must be called on the GUI thread. The task should be a
  member of `receiver`.
*/
class BackgroundTask {
public:
  // Called on the GUI thread to use the result of a job
  using Completion = std::function<void()>;

  // Runs on the background thread, so must only use its own data. Should return
  // promptly once `stop` is set.
  using Job = std::function<Completion(std::atomic<bool> &stop)>;

  explicit BackgroundTask(QObject *receiver)
      : receiver(receiver), thread([this] { run(); }) {}

  ~BackgroundTask() {
    {
      std::lock_guard<std::mutex> lock(mutex);
      shutdown = true;
      stop = true;
    }
    condition.notify_one();
    thread.join();
  }

  BackgroundTask(const BackgroundTask &) = delete;
  BackgroundTask &operator=(const BackgroundTask &) = delete;

  // Runs a job after the current job (if any) has finished. This replaces a job
  // that hasn't started yet, whose completion is then never called.
  void submit(Job job) {
    {
      std::lock_guard<std::mutex> lock(mutex);
      pending = std::move(job);
    }
    condition.notify_one();
  }

  // Abandons all jobs. Their completions are never called.
  void cancel() {
    std::lock_guard<std::mutex> lock(mutex);
    pending.reset();
    finished = nullptr;
    stop = true;
    ++generation;
  }

private:
  // Called on the GUI thread when a job has finished
  void deliver() {
    Completion completion;
    {
      std::lock_guard<std::mutex> lock(mutex);
      std::swap(completion, finished);
    }
    // Empty if it was cancelled or already delivered
    if (completion)
      completion();
  }

  void run() {
    std::unique_lock<std::mutex> lock(mutex);
    while (true) {
      condition.wait(lock, [this] { return shutdown || pending; });
      if (shutdown)
        return;

      auto job = std::move(*pending);
      pending.reset();
      stop = false;
      auto job_generation = generation;

      lock.unlock();
      auto completion = job(stop);
      lock.lock();

      if (job_generation == generation) {
        finished = std::move(completion);
        // If the receiver is destroyed then Qt discards this
        QMetaObject::invokeMethod(
            receiver, [this] { deliver(); }, Qt::QueuedConnection);
      }
    }
  }

  QObject *const receiver;

  std::mutex mutex;
  std::condition_variable condition;

  // Protected by mutex
  std::optional<Job> pending;
  Completion finished; // Waiting for deliver()
  bool shutdown = false;
  std::uint64_t generation = 0; // Incremented by cancel()

  std::atomic<bool> stop = false;

  std::thread thread; // Must be last because it uses the other members
};
