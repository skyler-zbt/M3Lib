export module m3.detail.constraints;

import std;

export namespace m3::detail
{

template <typename P>
concept c_PointerArgument =
  std::is_pointer_v<std::remove_cvref_t<P>> || std::is_member_pointer_v<std::remove_cvref_t<P>> ||
  std::is_null_pointer_v<std::remove_cvref_t<P>> || std::is_function_v<std::remove_reference_t<P>>;

// Keep arrays on their extent-checked overloads and distinguish a count from a bool component.
template <typename P, typename Size, typename T>
concept c_CountedPointer =
  (std::is_pointer_v<std::remove_cvref_t<P>> || std::is_null_pointer_v<std::remove_cvref_t<P>>) &&
  std::convertible_to<P, const T *> && std::integral<std::remove_cvref_t<Size>> &&
  !std::same_as<std::remove_cvref_t<Size>, bool>;

} // namespace m3::detail
