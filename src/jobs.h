// Work beside the picture: one row of jobs that run one after the other (jobLater), and many equal jobs at once that are waited for (jobEach).
// Apple's own queues on the Mac and the phone, plain threads everywhere else. LB_PLAIN builds the plain way on a Mac too, to try it there.
#pragma once
#if defined(__APPLE__) && !defined(LB_PLAIN)
#include <dispatch/dispatch.h>
static dispatch_queue_t jobRow(){static dispatch_queue_t q=dispatch_queue_create("scenery",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_DEFAULT,0));return q;}
static void jobLater(void* what,void(*run)(void*)){dispatch_async_f(jobRow(),what,run);}
static void jobsDone(){dispatch_sync_f(jobRow(),nullptr,[](void*){});}   // returns when everything asked for so far has run
static void jobEach(size_t n,void* what,void(*run)(void*,size_t)){dispatch_apply_f(n,DISPATCH_APPLY_AUTO,what,run);}
#else
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
namespace jobs {
struct Row {
  std::mutex m;
  std::condition_variable more, empty;
  std::deque<std::pair<void*, void (*)(void*)>> list;
  bool busy = false;
  Row() {
    std::thread([this] {
      std::unique_lock<std::mutex> l(m);
      for (;;) {
        more.wait(l, [this] { return !list.empty(); });
        auto j = list.front();
        list.pop_front();
        busy = true;
        l.unlock();
        j.second(j.first);
        l.lock();
        busy = false;
        if (list.empty()) empty.notify_all();
      }
    }).detach();
  }
};
inline Row& row() { static Row* r = new Row; return *r; }   // never taken down: its thread lives as long as the program

// Threads that stay and wait, one for each core but the one that asks.
struct Many {
  struct Task { size_t n; void* what; void (*run)(void*, size_t); std::atomic<size_t> next{0}, done{0}; };
  std::mutex m;
  std::condition_variable more, ready;
  std::shared_ptr<Task> now;
  uint64_t round = 0;
  Many() {
    const unsigned c = std::thread::hardware_concurrency();
    for (unsigned i = 1; i < (c ? c : 4); i++) std::thread([this] {
      uint64_t seen = 0;
      for (;;) {
        std::shared_ptr<Task> t;
        { std::unique_lock<std::mutex> l(m); more.wait(l, [&] { return round != seen; }); seen = round; t = now; }
        if (t) help(*t);
      }
    }).detach();
  }
  void help(Task& t) {
    for (size_t i; (i = t.next++) < t.n;) {
      t.run(t.what, i);
      if (++t.done == t.n) { std::lock_guard<std::mutex> l(m); ready.notify_all(); }
    }
  }
  void each(size_t n, void* what, void (*run)(void*, size_t)) {
    auto t = std::make_shared<Task>();
    t->n = n; t->what = what; t->run = run;
    { std::lock_guard<std::mutex> l(m); now = t; round++; }
    more.notify_all();
    help(*t);
    std::unique_lock<std::mutex> l(m);
    ready.wait(l, [&] { return t->done == t->n; });
  }
};
inline Many& many() { static Many* p = new Many; return *p; }
}
static void jobLater(void* what, void (*run)(void*)) { auto& r = jobs::row(); { std::lock_guard<std::mutex> l(r.m); r.list.push_back({what, run}); } r.more.notify_one(); }
static void jobsDone() { auto& r = jobs::row(); std::unique_lock<std::mutex> l(r.m); r.empty.wait(l, [&] { return r.list.empty() && !r.busy; }); }
static void jobEach(size_t n, void* what, void (*run)(void*, size_t)) { if (n == 1) run(what, 0); else if (n) jobs::many().each(n, what, run); }
#endif
