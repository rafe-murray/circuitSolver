#pragma once
#include <google/protobuf/arena.h>

#include <cstddef>
#include <memory>
#include <memory_resource>
#include <utility>

namespace circuitsolver {
/// Allocates the objects used while solving a single request. Everything
/// allocated from an `Arena` is freed at once when the `Arena` is destroyed
///
/// Also usable as a `std::pmr::memory_resource` so standard containers can be
/// backed by the arena. Deallocation is a no-op
class Arena : public std::pmr::memory_resource {
 private:
  std::unique_ptr<google::protobuf::Arena> arena;

 protected:
  auto do_allocate(std::size_t bytes, std::size_t alignment) -> void* override {
    return arena->AllocateAligned(bytes, alignment);
  }
  void do_deallocate(void* ptr, std::size_t bytes,
                     std::size_t alignment) override {
    (void)ptr;
    (void)bytes;
    (void)alignment;
  }
  [[nodiscard]] auto do_is_equal(
      const std::pmr::memory_resource& other) const noexcept -> bool override {
    return this == &other;
  }

 public:
  Arena() : Arena(std::make_unique<google::protobuf::Arena>()) {}
  explicit Arena(std::unique_ptr<google::protobuf::Arena> arena)
      : arena(std::move(arena)) {}

  /// Constructs a `T` in the arena. Its destructor runs when the arena is
  /// cleared or destroyed
  template <typename T, typename... Args>
  auto create(Args&&... args) -> T* {
    return google::protobuf::Arena::Create<T>(arena.get(),
                                              std::forward<Args>(args)...);
  }
  void clear() { arena->Reset(); }
};
}  // namespace circuitsolver
