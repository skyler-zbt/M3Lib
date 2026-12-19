export module m3.detail.constraints;

import std;

export namespace m3::detail {

template <typename P>
concept c_PointerArgument = std::is_pointer_v<std::remove_cvref_t<P>> ||
                            std::is_member_pointer_v<std::remove_cvref_t<P>> ||
                            std::is_null_pointer_v<std::remove_cvref_t<P>> ||
                            std::is_function_v<std::remove_reference_t<P>>;

} // namespace m3::detail
