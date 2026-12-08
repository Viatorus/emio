//
// Copyright (c) 2023 - present, Toni Neubert
// All rights reserved.
//
// For the license information refer to emio.hpp

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>

#include "validated_string_storage.hpp"

namespace emio::detail {

template <size_t Size, size_t Alignment>
struct byte_storage {
  alignas(Alignment) std::array<std::byte, Size> bytes;
};

template <typename... Models>
using storage_for = byte_storage<std::max({sizeof(Models)...}), std::max({alignof(Models)...})>;

/**
 * Type erased argument to validate.
 */
template <template <typename> typename Trait>
class validation_arg {
 public:
  template <typename T>
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): will be initialized in constructor
  explicit validation_arg(std::type_identity<T> /*unused*/) noexcept {
    using model_type = model_t<typename Trait<T>::unified_type>;
    static_assert(sizeof(model_type) <= sizeof(storage_.bytes));
    static_assert(alignof(model_type) <= alignof(decltype(storage_)));
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): only way to use the storage
    std::construct_at(reinterpret_cast<model_type*>(storage_.bytes.data()));
  }

  validation_arg(const validation_arg&) = delete;
  validation_arg(validation_arg&&) = delete;
  validation_arg& operator=(const validation_arg&) = delete;
  validation_arg& operator=(validation_arg&&) = delete;
  // No destructor & delete call to concept_t because model_t holds only a reference.
  ~validation_arg() = default;

  result<void> validate(reader& format_rdr) const noexcept {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): only way to get the object back
    return reinterpret_cast<const concept_t*>(storage_.bytes.data())->validate(format_rdr);
  }

 private:
  class concept_t {
   public:
    concept_t() = default;
    concept_t(const concept_t&) = delete;
    concept_t(concept_t&&) = delete;
    concept_t& operator=(const concept_t&) = delete;
    concept_t& operator=(concept_t&&) = delete;

    virtual result<void> validate(reader& format_rdr) const noexcept = 0;

   protected:
    ~concept_t() = default;
  };

  template <typename T>
  class model_t final : public concept_t {
   public:
    explicit model_t() noexcept = default;
    model_t(const model_t&) = delete;
    model_t(model_t&&) = delete;
    model_t& operator=(const model_t&) = delete;
    model_t& operator=(model_t&&) = delete;

    result<void> validate(reader& format_rdr) const noexcept override {
      return Trait<std::remove_cvref_t<T>>::validate(format_rdr);
    }

   protected:
    ~model_t() = default;
  };

  storage_for<model_t<int>> storage_;
};

/**
 * Type erased argument to parse and process.
 */
template <typename Input, template <typename> typename Trait>
class arg {
 public:
  template <typename T>
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): will be initialized in constructor
  explicit arg(T& value) noexcept {
    using model_type = model_t<typename Trait<T>::unified_type>;
    static_assert(sizeof(model_type) <= sizeof(storage_.bytes));
    static_assert(alignof(model_type) <= alignof(decltype(storage_)));
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): only way to use the storage
    std::construct_at(reinterpret_cast<model_type*>(storage_.bytes.data()), value);
  }

  arg(const arg&) = delete;
  arg(arg&&) = delete;
  arg& operator=(const arg&) = delete;
  arg& operator=(arg&&) = delete;
  ~arg() = default;  // No destructor & delete call to concept_t because model_t holds only a reference.

  result<void> process_arg(Input& input, reader& format_rdr) const noexcept {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): only way to get the object back
    return reinterpret_cast<const concept_t*>(storage_.bytes.data())->process_arg(input, format_rdr);
  }

 private:
  class concept_t {
   public:
    concept_t() = default;
    concept_t(const concept_t&) = delete;
    concept_t(concept_t&&) = delete;
    concept_t& operator=(const concept_t&) = delete;
    concept_t& operator=(concept_t&&) = delete;

    virtual result<void> process_arg(Input& input, reader& format_rdr) const noexcept = 0;

   protected:
    ~concept_t() = default;
  };

  template <typename T>
  class model_t final : public concept_t {
   public:
    explicit model_t(T value) noexcept : value_{value} {}

    model_t(const model_t&) = delete;
    model_t(model_t&&) = delete;
    model_t& operator=(const model_t&) = delete;
    model_t& operator=(model_t&&) = delete;

    result<void> process_arg(Input& input, reader& format_rdr) const noexcept override {
      return Trait<std::remove_cvref_t<T>>::process_arg(input, format_rdr, value_);
    }

   protected:
    ~model_t() = default;

   private:
    T value_;
  };

  storage_for<model_t<std::string_view>, model_t<double>, model_t<std::uint64_t>, model_t<void*>> storage_;
};

template <typename Arg>
class args_span {
 public:
  args_span() = default;
  args_span(const args_span&) = delete;
  args_span(args_span&&) = delete;
  args_span& operator=(const args_span&) = delete;
  args_span& operator=(args_span&&) = delete;
  ~args_span() = default;

  [[nodiscard]] std::span<const Arg> get_args() const noexcept {
    return args_;
  }

 protected:
  args_span(std::span<const Arg> args) : args_{args} {}

 private:
  std::span<const Arg> args_{};
};

template <typename Arg>
class args_span_with_str : public args_span<Arg> {
 public:
  args_span_with_str() = default;
  args_span_with_str(const args_span_with_str&) = delete;
  args_span_with_str(args_span_with_str&&) = delete;
  args_span_with_str& operator=(const args_span_with_str&) = delete;
  args_span_with_str& operator=(args_span_with_str&&) = delete;
  ~args_span_with_str() = default;

  /**
   * Returns the validated format/scan string.
   * @return The view or invalid_format if the validation failed.
   */
  [[nodiscard]] result<std::string_view> get_str() const noexcept {
    return str_.get();
  }

  /**
   * Returns if it is just a plain string without arguments.
   * @return True, if the string does not contain any escape sequences, replacement fields or arguments, otherwise
   * false.
   */
  [[nodiscard]] constexpr bool is_plain_str() const noexcept {
    return str_.is_plain_str();
  }

  /**
   * Returns if it is an empty string without arguments.
   * @return True, if the string is empty without any arguments, otherwise false.
   */
  [[nodiscard]] constexpr bool empty() const noexcept {
    return str_.empty();
  }

 protected:
  // NOLINTNEXTLINE(modernize-pass-by-value): false-positive since no dynamic allocation takes place
  args_span_with_str(const validated_string_storage& str, std::span<const Arg> args)
      : args_span<Arg>(args), str_{str} {}

 private:
  validated_string_storage str_{};
};

template <typename Arg, size_t NbrOfArgs>
class args_storage : public args_span_with_str<Arg> {
 public:
  template <typename... Args>
  // NOLINTNEXTLINE(modernize-pass-by-value): false-positive since no dynamic allocation takes place
  args_storage(const validated_string_storage& str, Args&&... args) noexcept
      : args_span_with_str<Arg>{str, args_storage_}, args_storage_{Arg{std::forward<Args>(args)}...} {}

  args_storage(const args_storage&) = delete;
  args_storage(args_storage&&) = delete;
  args_storage& operator=(const args_storage&) = delete;
  args_storage& operator=(args_storage&&) = delete;
  ~args_storage() = default;

 private:
  std::array<Arg, NbrOfArgs> args_storage_;
};

template <typename Arg, size_t NbrOfArgs>
class validation_args_storage : public args_span<Arg> {
 public:
  template <typename... Args>
  validation_args_storage(Args&&... args) noexcept
      : args_span<Arg>{args_storage_}, args_storage_{Arg{std::forward<Args>(args)}...} {}

  validation_args_storage(const validation_args_storage&) = delete;
  validation_args_storage(validation_args_storage&&) = delete;
  validation_args_storage& operator=(const validation_args_storage&) = delete;
  validation_args_storage& operator=(validation_args_storage&&) = delete;
  ~validation_args_storage() = default;

 private:
  std::array<Arg, NbrOfArgs> args_storage_;
};

template <typename T, typename... Args>
validation_args_storage<T, sizeof...(Args)> make_validation_args() noexcept {
  return {std::type_identity<Args>{}...};
}

}  // namespace emio::detail
