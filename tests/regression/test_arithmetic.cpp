import std;
import m3;
import m3.test.glm;

namespace
{

test::Runner runner;
using test::Q;

template <typename V>
concept CanBorrowVector = requires(V &&value) { std::forward<V>(value).value_ptr(); };

template <typename M>
concept CanBorrowColumn = requires(M &&value) { std::forward<M>(value).column_span(0); };

template <typename Owner, typename Array>
constexpr bool rejects_array =
  !std::constructible_from<Owner, Array &> && !std::constructible_from<Owner, const Array &> &&
  !std::constructible_from<Owner, Array &&> && !std::constructible_from<Owner, const Array &&>;

static_assert(rejects_array<m3::vec3, float[]> && rejects_array<m3::vec3, float[2]>);
static_assert(rejects_array<m3::Vec<3, bool>, bool[]> && rejects_array<m3::Vec<3, bool>, bool[2]>);
static_assert(rejects_array<m3::Mat3<float>, float[]> && rejects_array<m3::Mat3<float>, float[8]>);
static_assert(rejects_array<m3::Mat2<bool>, bool[]> && rejects_array<m3::Mat2<bool>, bool[3]>);
static_assert(!std::constructible_from<m3::vec3, std::span<float, 2>>);
static_assert(!std::constructible_from<m3::Mat3<float>, std::span<const float, 8>>);
static_assert(!std::constructible_from<m3::vec3, std::span<float>>);
static_assert(!std::constructible_from<m3::Mat3<float>, std::span<const float>>);
static_assert(rejects_array<m3::vec3, int[3]> && rejects_array<m3::Mat3<float>, int[9]>);
static_assert(
  !std::convertible_to<float, m3::vec3> && !std::convertible_to<float, m3::Mat3<float>>);
static_assert(std::formattable<m3::vec3, char>);
static_assert(!std::formattable<m3::Vec<2, wchar_t>, char>);
static_assert(m3::c_VectorLike<m3::vec3> && m3::c_MatrixLike<m3::Mat3<float>>);
static_assert(m3::c_MatrixLike<m3::Mat2<double>>);
static_assert(!m3::c_ValidVecDimension<0> && !m3::c_ValidVecDimension<5>);
static_assert(!m3::c_ValidMatrixSize<2, 3>);
static_assert(!m3::c_DivisionInteger<bool>);

struct RuntimeVector : m3::vec2
{
  static inline int dimension = 2;
};

struct WrongColumn : m3::Mat2<float>
{
  using column_type = m3::vec3;
  column_type &operator[](std::size_t);
  const column_type &operator[](std::size_t) const;
};

static_assert(!m3::c_VectorLike<RuntimeVector>);
static_assert(!m3::c_MatrixLike<WrongColumn>);

template <typename T>
concept CanStoreVector = requires { typename m3::Vec<2, T>; };
template <typename T>
concept CanStoreMatrix = requires { typename m3::Mat2<T>; };
template <int C, int R>
concept CanMakeMatrix = requires { typename m3::Mat<C, R, int>; };
static_assert(
  CanStoreVector<float> && !CanStoreVector<const float> && !CanStoreVector<volatile int>);
static_assert(
  CanStoreMatrix<float> && !CanStoreMatrix<const float> && !CanStoreMatrix<volatile int>);
template <typename P>
concept CanMixPointerAndBraces = requires(P ptr) { m3::Vec<2, bool>(ptr, {}); };
static_assert(!CanMixPointerAndBraces<int *> && CanMixPointerAndBraces<bool>);

struct Flag
{
  bool value;
};

static_assert(!std::constructible_from<m3::Vec<2, bool>, int *, bool>);
static_assert(!std::constructible_from<m3::Vec<3, bool>, bool, bool *, bool>);
static_assert(!std::constructible_from<m3::Vec<4, bool>, bool, bool, bool, bool Flag::*>);
static_assert(!std::constructible_from<m3::Vec<2, bool>, int (&)[3], bool>);
template <typename Owner>
constexpr bool bool_inputs =
  std::constructible_from<Owner, bool> && !std::constructible_from<Owner, bool *> &&
  !std::constructible_from<Owner, const bool *&> && std::constructible_from<Owner, bool *, int> &&
  std::constructible_from<Owner, const bool *&, std::size_t> &&
  !std::constructible_from<Owner, int *, int> && !std::constructible_from<Owner, int *> &&
  !std::constructible_from<Owner, void *&> &&
  !std::constructible_from<Owner, const float *const &> &&
  !std::constructible_from<Owner, volatile bool *> &&
  !std::constructible_from<Owner, bool Flag::*> && !std::constructible_from<Owner, void (*)()> &&
  !std::constructible_from<Owner, void (&)()> && !std::constructible_from<Owner, std::nullptr_t>;
static_assert(!std::constructible_from<m3::vec3, float *>);
static_assert(!std::constructible_from<m3::Mat3<float>, const float *>);
static_assert(!std::constructible_from<m3::vec3, float (&)[2], int>);
static_assert(!std::constructible_from<m3::Mat3<float>, float (&)[8], int>);
static_assert(!std::constructible_from<m3::Vec<2, bool>, bool *, bool>);
static_assert(!std::constructible_from<m3::Vec<2, bool>, bool *, float>);
static_assert(bool_inputs<m3::Vec<2, bool>>);
static_assert(bool_inputs<m3::Vec<3, bool>> && bool_inputs<m3::Mat2<bool>>);
static_assert(m3::Vec<3, bool>{0} == m3::Vec<3, bool>{false});
static_assert(m3::Mat2<bool>{0} == m3::Mat2<bool>{false});
static_assert(CanMakeMatrix<2, 2> && !CanMakeMatrix<2, 3> && !CanMakeMatrix<1, 1>);
constexpr m3::Vec<1, std::uint16_t> max_u16{std::uint16_t{65535}};
static_assert((max_u16 * max_u16)[0] == 1);

constexpr bool bool_array_constructors()
{
  const bool flags[]{false, true, true, false};
  const bool (&external_flags)[] = flags;
  const m3::Vec<3, bool> vector{&external_flags[0], std::size(flags)};
  const m3::Mat2<bool> matrix{&external_flags[0], std::size(flags)};
  return vector == m3::Vec<3, bool>{false, true, true} &&
         matrix.to_column_major_array() == std::array{false, true, true, false} &&
         vector == m3::Vec<3, bool>{flags} && matrix == m3::Mat2<bool>{flags};
}

static_assert(bool_array_constructors());

constexpr bool short_buffers()
{
  const bool *flags = nullptr;
  float *values = nullptr;
  const bool flag[]{true};
  const float point[]{3.f, 4.f};
  const int column[]{1, 2, 3};
  return m3::Vec<3, bool>{flags, 3} == m3::Vec<3, bool>{} &&
         m3::Mat2<float>{values, 4} == m3::Mat2<float>{} &&
         m3::Vec<2, bool>{std::data(flag), 1} == m3::Vec<2, bool>{true, false} &&
         m3::vec3{std::data(point), 2} == m3::vec3{3.f, 4.f, 0.f} &&
         m3::Mat2<int>{std::data(column), 3}.to_column_major_array() == std::array{1, 2, 3, 0};
}

static_assert(short_buffers());

template <std::signed_integral T>
constexpr bool signed_endpoints()
{
  using V = m3::Vec<2, T>;
  using M = m3::Mat2<T>;
  constexpr T low = std::numeric_limits<T>::lowest();
  constexpr T high = std::numeric_limits<T>::max();
  constexpr V a{low, high}, b{high, low}, sum{T{-1}};
  V value = a;
  if (a + b != sum || T{-1} - a != b || sum - low != V{high} ||
      m3::add_into(value, value, b) != sum || m3::subtract_into(value, value, a) != b)
    return false;
  M left, right, expected;
  left[0] = a;
  right[0] = b;
  expected[0] = sum;
  if (left + right != expected || expected - left != right || (left += right) != expected ||
      (left -= right)[0] != a)
    return false;
  M diagonal{low};
  return (diagonal += high)(0, 0) == T{-1} && (diagonal -= high) == M{low};
}

static_assert(signed_endpoints<signed char>() && signed_endpoints<short>());
static_assert(signed_endpoints<int>() && signed_endpoints<long long>());

template <typename V>
constexpr bool negation_laws(const V &v)
{
  using T = typename V::value_type;
  const V negated = -v;
  V scaled = v;
  return negated == V{} - v && negated == v * T{-1} && v + negated == V{} && -negated == v &&
         (scaled *= T{-1}) == negated && (scaled += v) == V{};
}

template <Q Qualifier, std::signed_integral T>
constexpr bool signed_overflow(T low, T high)
{
  using V = m3::Vec<2, T, Qualifier>;
  using M = m3::Mat2<T, Qualifier>;
  const V a{low, high}, b{high, low}, delta{T{-1}, T{1}};
  if (a + delta != b || b - delta != a || high + V{T{1}} != V{low} || low - V{T{1}} != V{high} ||
      a * a != V{T{0}, T{1}} || -a != V{low, static_cast<T>(-high)} || !negation_laws(a))
    return false;
  V v = a;
  if ((v += delta) != b || (v -= delta) != a || (v *= v) != V{T{0}, T{1}})
    return false;
  M m, increment;
  m[0] = a;
  m[1] = delta;
  increment[0] = delta;
  if (!negation_laws(m) || (-m)[0] != -a || (m + increment)[0] != b || (m += increment)[0] != b ||
      (m - increment)[0] != a || (m -= increment)[0] != a)
    return false;
  return (m += T{1})(0, 1) == low && (m -= T{1})[0] == a;
}

template <std::signed_integral T, Q Qualifier>
void check_signed_overflow()
{
  using Limits = std::numeric_limits<T>;
  static_assert(signed_overflow<Qualifier>(Limits::lowest(), Limits::max()));
  const volatile T low = Limits::lowest(), high = Limits::max();
  runner.truth(
    signed_overflow<Qualifier>(low, high),
    std::format("signed low bits and negation laws {}", test::case_type<T>(2, Qualifier)));
  m3::Vec<1, T, Qualifier> v{T(low)};
  m3::Mat2<T, Qualifier> m;
  m(0, 0) = low;
  v = -v;
  m = -m;
  runner.truth(v[0] == low && m(0, 0) == low && m(1, 1) == 0, "negate minimum in place");
}

constexpr bool structured_bindings()
{
  m3::ivec3 value{1, 2, 3};
  auto &[x, y, z] = value;
  const auto &[cx, cy, cz] = value;
  auto [copy_x, copy_y, copy_z] = value;
  auto &&[tx, ty, tz] = m3::ivec3{4, 5, 6};
  if (&y != &value[1] || &y != &value.y() || &y != &value.g() || &y != &value.t() ||
      &y != &m3::get<1>(value) || &y != value.value_ptr() + 1)
    return false;
  x = 9;
  value.g() = 8;
  m3::get<2>(value) = 7;
  copy_x = 10;
  ty = 11;
  return &cx == &x && &cy == &y && &cz == &z && value == m3::ivec3{9, 8, 7} && y == 8 && z == 7 &&
         copy_x == 10 && copy_y == 2 && copy_z == 3 && tx == 4 && ty == 11 && tz == 6;
}

static_assert(structured_bindings());

template <int L, typename T, Q Qualifier>
constexpr bool vector_constructors()
{
  using V = m3::Vec<L, T, Qualifier>;
  constexpr V zero{0};
  constexpr T source[]{T{1}, T{2}, T{3}, T{4}};
  constexpr V from_const_array{source};
  constexpr V from_span{std::span{source}};
  static_assert(CanBorrowVector<V &> && CanBorrowVector<const V &>);
  static_assert(!CanBorrowVector<V> && !CanBorrowVector<const V>);
  static_assert(std::same_as<decltype(std::declval<V &>().r()), T &>);
  static_assert(std::same_as<decltype(std::declval<const V &>().r()), const T &>);
  static_assert(std::same_as<decltype(V{}.x()), T>);
  static_assert(std::same_as<decltype(std::declval<const V &&>()[0]), T>);
  static_assert(std::tuple_size_v<V> == L);
  static_assert(std::same_as<std::tuple_element_t<L - 1, V>, T>);
  static_assert(requires(V &v, const V &cv) {
    { m3::get<0>(v) } noexcept -> std::same_as<T &>;
    { m3::get<0>(cv) } noexcept -> std::same_as<const T &>;
    { m3::get<0>(std::move(v)) } noexcept -> std::same_as<T &&>;
    { m3::get<0>(std::move(cv)) } noexcept -> std::same_as<const T &&>;
  });
  T values[L]{};
  for (int i = 0; i < L; ++i)
    values[i] = source[i];
  T *mutable_ptr = values;
  const T *const_ptr = values;
  const V from_array{values}, from_mutable_ptr{mutable_ptr, std::size(values)},
    from_const_ptr{const_ptr, std::size(values)};
  if (V{nullptr, 1} != zero || V{const_ptr + L, 0} != zero || V{mutable_ptr, -1} != zero)
    return false;
  for (std::size_t count = 0; count <= std::size(source); ++count)
  {
    const V partial{std::data(source), count};
    for (std::size_t i = 0; i < L; ++i)
      if (partial[i] != (i < count ? source[i] : T{0}))
        return false;
  }
  for (int i = 0; i < L; ++i)
  {
    if (zero[i] != T{0} || from_const_array[i] != source[i] || from_span[i] != source[i] ||
        from_array[i] != source[i] || from_mutable_ptr[i] != source[i] ||
        from_const_ptr[i] != source[i])
      return false;
  }
  V aliases;
  aliases.r() = T{3};
  return aliases.x() == T{3} && aliases.s() == T{3} && aliases[0] == T{3};
}

template <int N, typename T, Q Qualifier>
constexpr bool matrix_constructors()
{
  using M = m3::Mat<N, N, T, Qualifier>;
  constexpr M zero{0};
  // clang-format off
  constexpr T source[]{
      T{1},  T{2},  T{3},  T{4},
      T{5},  T{6},  T{7},  T{8},
      T{9},  T{10}, T{11}, T{12},
      T{13}, T{14}, T{15}, T{16}
  };
  // clang-format on
  constexpr M from_const_array{source};
  constexpr M from_span{std::span{source}};
  static_assert(CanBorrowColumn<M &> && CanBorrowColumn<const M &>);
  static_assert(!CanBorrowColumn<M> && !CanBorrowColumn<const M>);
  static_assert(std::same_as<decltype(M{}[0]), typename M::column_type>);
  static_assert(std::same_as<decltype(std::declval<const M &&>()[0]), typename M::column_type>);
  static_assert(std::same_as<decltype(M{}(0, 0)), T>);
  static_assert(std::same_as<decltype(std::declval<const M &&>()(0, 0)), T>);
  static_assert(std::same_as<decltype(std::declval<M &>().column_span(0)), std::span<T, N>>);
  static_assert(
    std::same_as<decltype(std::declval<const M &>().column_span(0)), std::span<const T, N>>);
  M writable{source};
  const auto packed = std::as_const(writable).to_column_major_array();
  T values[N * N]{};
  for (int i = 0; i < N * N; ++i)
    values[i] = source[i];
  T *mutable_ptr = values;
  const T *const_ptr = values;
  const M from_array{values}, from_mutable_ptr{mutable_ptr, std::size(values)},
    from_const_ptr{const_ptr, std::size(values)};
  if (M{nullptr, 1} != zero || M{const_ptr + N * N, 0} != zero || M{mutable_ptr, -1} != zero)
    return false;
  for (std::size_t count = 0; count <= std::size(source); ++count)
  {
    const M partial{std::data(source), count};
    for (std::size_t i = 0; i < N * N; ++i)
      if (partial(i / N, i % N) != (i < count ? source[i] : T{0}))
        return false;
  }
  for (int c = 0; c < N; ++c)
  {
    for (int r = 0; r < N; ++r)
    {
      const T expected = source[c * N + r];
      if (zero(c, r) != T{0} || from_const_array(c, r) != expected || from_span(c, r) != expected ||
          packed[c * N + r] != expected || from_array(c, r) != expected ||
          from_mutable_ptr(c, r) != expected || from_const_ptr(c, r) != expected)
        return false;
    }
  }
  auto view = writable.column_span(1);
  const auto read_only = std::as_const(writable).column_span(1);
  view[0] = T{42};
  for (int i = 0; i < N * N; ++i)
    if (writable(i / N, i % N) != (i == N ? T{42} : source[i]))
      return false;
  writable(1, 1) = T{43};
  return read_only[0] == T{42} && view[1] == T{43} && read_only[1] == T{43} &&
         packed[N] == source[N] && packed[N + 1] == source[N + 1];
}

template <int L, typename T, Q Qualifier>
void vectors()
{
  static_assert(vector_constructors<L, T, Qualifier>());
  runner.truth(vector_constructors<L, T, Qualifier>(), "counted V input and zero fill");
  using V = m3::Vec<L, T, Qualifier>;
  using G = test::GVec<L, T>;
  const T scalar{3};
  runner.vector(V{}, G{T{0}}, "M3 default vector zero policy");
  runner.vector(V{scalar}, G{scalar}, "scalar vector constructor");
  constexpr auto seed = 0x41524954U + L;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> distribution{-12, 12};
  for (int sample = 0; sample < 12; ++sample)
  {
    G ga{T{0}}, gb{T{0}};
    for (int i = 0; i < L; ++i)
    {
      ga[i] = static_cast<T>(distribution(generator));
      gb[i] = static_cast<T>((i % 3 + 1) * (sample % 2 == 0 ? 1 : -1));
    }
    const V a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
    const auto context = runner.with_context(
      std::format(
        "{} seed={:#x} sample={} a={} b={} scalar={}",
        test::case_type<T>(L, Qualifier),
        seed,
        sample,
        a,
        b,
        scalar));
    runner.vector(a, ga, "vector reference conversion");
    runner.vector(V{a}, ga, "copy vector constructor");
    for (int i = 0; i < L; ++i)
      runner.check(a.value_ptr()[i], ga[i], std::format("vector value_ptr[{}]", i));
    runner.check(a.x(), ga.x, "x accessor");
    runner.check(a.r(), ga.r, "r accessor");
    runner.check(a.s(), ga.s, "s accessor");
    if constexpr (L >= 2)
    {
      runner.check(a.y(), ga.y, "y accessor");
      runner.check(a.g(), ga.g, "g accessor");
      runner.check(a.t(), ga.t, "t accessor");
    }
    if constexpr (L >= 3)
    {
      runner.check(a.z(), ga.z, "z accessor");
      runner.check(a.b(), ga.b, "b accessor");
      runner.check(a.p(), ga.p, "p accessor");
    }
    if constexpr (L == 4)
    {
      runner.check(a.w(), ga.w, "w accessor");
      runner.check(a.a(), ga.a, "a accessor");
      runner.check(a.q(), ga.q, "q accessor");
    }
    runner.vector(a + b, ga + gb, "vector + vector");
    runner.vector(a - b, ga - gb, "vector - vector");
    runner.vector(a * b, ga * gb, "vector * vector");
    runner.vector(-a, -ga, "vector negation");
    runner.vector(a + scalar, ga + scalar, "vector + scalar");
    runner.vector(scalar + a, scalar + ga, "scalar + vector");
    runner.vector(a - scalar, ga - scalar, "vector - scalar");
    runner.vector(scalar - a, scalar - ga, "scalar - vector");
    runner.vector(a * scalar, ga * scalar, "vector * scalar");
    runner.vector(scalar * a, scalar * ga, "scalar * vector");
    auto value = a;
    runner.truth(&(value += b) == &value, "vector += returns self");
    runner.vector(value, ga + gb, "vector += vector");
    value = a;
    value -= b;
    runner.vector(value, ga - gb, "vector -= vector");
    value = a;
    value *= b;
    runner.vector(value, ga * gb, "vector *= vector");
    value = a;
    value += scalar;
    runner.vector(value, ga + scalar, "vector += scalar");
    value = a;
    value -= scalar;
    runner.vector(value, ga - scalar, "vector -= scalar");
    value = a;
    value *= scalar;
    runner.vector(value, ga * scalar, "vector *= scalar");
    value = a;
    value += value;
    runner.vector(value, ga + ga, "self +=");
    value = a;
    value -= value;
    runner.vector(value, ga - ga, "self -=");
    value = a;
    value *= value;
    runner.vector(value, ga * ga, "self *=");
    runner.vector(a / b, ga / gb, "vector / vector");
    runner.vector(a / scalar, ga / scalar, "vector / scalar");
    value = a;
    value /= b;
    runner.vector(value, ga / gb, "vector /= vector");
    value = a;
    value /= scalar;
    runner.vector(value, ga / scalar, "vector /= scalar");
    value = b;
    value /= value;
    runner.vector(value, gb / gb, "self /=");
    if constexpr (std::integral<T>)
    {
      runner.quotient(m3::try_divide(a, b), ga / gb, "checked vector / vector");
      runner.quotient(m3::try_divide(a, scalar), ga / scalar, "checked vector / scalar");
    }
    runner.check(a == V{a}, ga == G{ga}, "vector equality");
    auto different = a;
    auto gdifferent = ga;
    different[L - 1] += T{1};
    gdifferent[L - 1] += T{1};
    runner.check(a != different, ga != gdifferent, "vector inequality last component");
  }
}

template <int N, typename T, Q Qualifier>
void matrices()
{
  static_assert(matrix_constructors<N, T, Qualifier>());
  runner.truth(matrix_constructors<N, T, Qualifier>(), "counted M input and zero fill");
  using M = m3::Mat<N, N, T, Qualifier>;
  using G = test::GMat<N, T>;
  const T scalar{3};
  runner.matrix(M{}, G{T{0}}, "M3 default matrix zero policy");
  runner.matrix(M{scalar}, G{scalar}, "diagonal matrix constructor");
  constexpr auto seed = 0x4d415448U + N;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> distribution{-12, 12};
  for (int sample = 0; sample < 12; ++sample)
  {
    G ga{T{0}}, gb{T{0}};
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r)
      {
        ga[c][r] = static_cast<T>(distribution(generator));
        gb[c][r] = static_cast<T>(((c * N + r) % 3 + 1) * (sample % 2 == 0 ? 1 : -1));
      }
    const M a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
    const auto context = runner.with_context(
      std::format(
        "{} seed={:#x} sample={} columns(a)={} columns(b)={} scalar={}",
        test::case_type<T>(N, Qualifier),
        seed,
        sample,
        a.to_column_major_array(),
        b.to_column_major_array(),
        scalar));
    runner.matrix(a, ga, "matrix reference conversion");
    runner.matrix(M{a}, ga, "copy matrix constructor");
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r)
        runner.check(a[c][r], ga[c][r], std::format("matrix column accessor[{}][{}]", c, r));
    const auto scalars = a.to_column_major_array();
    for (int c = 0; c < N; ++c)
    {
      const auto column = a.column_span(c);
      for (int r = 0; r < N; ++r)
      {
        runner.check(column[r], ga[c][r], std::format("matrix column span[{}][{}]", c, r));
        runner.check(
          scalars[c * N + r],
          ga[c][r],
          std::format("packed column-major export[{}]", c * N + r));
      }
    }
    runner.matrix(a + b, ga + gb, "matrix + matrix");
    runner.matrix(a - b, ga - gb, "matrix - matrix");
    runner.matrix(
      m3::component_multiply(a, b),
      glm::matrixCompMult(ga, gb),
      "component matrix multiplication");
    runner.matrix(-a, -ga, "matrix negation");
    runner.matrix(a + scalar, ga + scalar, "matrix + scalar");
    runner.matrix(scalar + a, scalar + ga, "scalar + matrix");
    runner.matrix(a - scalar, ga - scalar, "matrix - scalar");
    runner.matrix(a * scalar, ga * scalar, "matrix * scalar");
    runner.matrix(scalar * a, scalar * ga, "scalar * matrix");
    auto value = a;
    runner.truth(&(value += b) == &value, "matrix += returns self");
    runner.matrix(value, ga + gb, "matrix += matrix");
    value = a;
    value -= b;
    runner.matrix(value, ga - gb, "matrix -= matrix");
    value = a;
    value += scalar;
    runner.matrix(value, ga + scalar, "matrix += scalar");
    value = a;
    value -= scalar;
    runner.matrix(value, ga - scalar, "matrix -= scalar");
    value = a;
    value *= scalar;
    runner.matrix(value, ga * scalar, "matrix *= scalar");
    value = a;
    value += value;
    runner.matrix(value, ga + ga, "matrix self +=");
    value = a;
    value -= value;
    runner.matrix(value, ga - ga, "matrix self -=");
    runner.matrix(
      m3::component_divide(a, b),
      test::component_divide(ga, gb),
      "component matrix division");
    runner.matrix(a / scalar, ga / scalar, "matrix / scalar");
    value = a;
    value /= scalar;
    runner.matrix(value, ga / scalar, "matrix /= scalar");
    value = b;
    value = m3::component_divide(value, value);
    runner.matrix(value, test::component_divide(gb, gb), "component self division assignment");
    if constexpr (std::integral<T>)
    {
      runner.quotient(
        m3::try_component_divide(a, b),
        test::component_divide(ga, gb),
        "checked component matrix division");
      runner.quotient(m3::try_divide(a, scalar), ga / scalar, "checked matrix / scalar");
    }
    runner.check(a == M{a}, ga == G{ga}, "matrix equality");
    auto different = a;
    auto gdifferent = ga;
    different(N - 1, N - 1) += T{1};
    gdifferent[N - 1][N - 1] += T{1};
    runner.check(a != different, ga != gdifferent, "matrix inequality last element");
  }
}

template <typename T, Q Qualifier>
void type()
{
  vectors<1, T, Qualifier>();
  vectors<2, T, Qualifier>();
  vectors<3, T, Qualifier>();
  vectors<4, T, Qualifier>();
  matrices<2, T, Qualifier>();
  matrices<3, T, Qualifier>();
  matrices<4, T, Qualifier>();
}

template <typename T, Q Qualifier>
constexpr auto alignment = Qualifier == Q::aligned_none     ? alignof(T)
                           : Qualifier == Q::aligned_low    ? alignof(std::max_align_t)
                           : Qualifier == Q::aligned_medium ? 16u
                                                            : 32u;

template <int N, typename T, Q Qualifier>
constexpr bool layout()
{
  using V = m3::Vec<N, T, Qualifier>;

  struct alignas(alignment<T, Qualifier>) Components
  {
    T values[N];
  };

  static_assert(m3::c_VectorLike<V> && V::dimension == N);
  static_assert(std::is_standard_layout_v<V> && std::is_trivially_copyable_v<V>);
  static_assert(alignof(V) == alignof(Components) && sizeof(V) == sizeof(Components));
  V vector{};
  for (int i = 0; i < N; ++i)
    if (&vector[i] != vector.value_ptr() + i)
      return false;
  if constexpr (N >= 2)
  {
    using M = m3::Mat<N, N, T, Qualifier>;
    static_assert(m3::c_MatrixLike<M> && std::same_as<typename M::column_type, V>);
    static_assert(std::is_standard_layout_v<M> && std::is_trivially_copyable_v<M>);
    static_assert(alignof(M) == alignof(V) && sizeof(M) == N * sizeof(V));
    M matrix{};
    for (int c = 0; c < N; ++c)
      if (&matrix[c] != &matrix[0] + c || matrix.column_span(c).data() != matrix[c].value_ptr() ||
          &matrix(c, 0) != &matrix[c][0])
        return false;
  }
  return true;
}

template <int N, typename T, Q Qualifier>
void check_layout()
{
  static_assert(layout<N, T, Qualifier>());
  runner.truth(
    layout<N, T, Qualifier>(),
    std::format("storage and borrowed views {}", test::case_type<T>(N, Qualifier)));
}

template <int N, Q Qualifier>
void check_layouts()
{
  check_layout<N, bool, Qualifier>();
  check_layout<N, int, Qualifier>();
  check_layout<N, float, Qualifier>();
  check_layout<N, double, Qualifier>();
  check_layout<N, long double, Qualifier>();
}

template <Q Qualifier>
void qualifier()
{
  static_assert(alignof(m3::Quat<float, Qualifier>) == alignment<float, Qualifier>);
  check_signed_overflow<signed char, Qualifier>();
  check_signed_overflow<short, Qualifier>();
  check_signed_overflow<int, Qualifier>();
  check_signed_overflow<long long, Qualifier>();
  check_layouts<1, Qualifier>();
  check_layouts<2, Qualifier>();
  check_layouts<3, Qualifier>();
  check_layouts<4, Qualifier>();
  type<int, Qualifier>();
  type<float, Qualifier>();
  type<double, Qualifier>();
}

void check_formatting()
{
  const m3::ivec3 sample{1, 2, 3};
  runner.truth(std::format("{}", sample) == "[1, 2, 3]", "default vector format");
  runner.truth(std::format("{:n}", sample) == "1, 2, 3", "omit vector brackets");
  runner.truth(std::format("{::x}", m3::ivec3{10, 11, 12}) == "[a, b, c]", "hex components");
  runner.truth(
    std::format("{}", m3::Vec<2, char>{'a', 'b'}) == "['a', 'b']",
    "character components use the default range quoting");

  const m3::Vec<3, float, Q::aligned_high> velocity{1.f, 1.25f, 2.5f};
  runner.truth(
    std::format("{:>20:.2f}", velocity) == "  [1.00, 1.25, 2.50]",
    "align the whole vector and format only its logical components");
  runner.truth(
    std::format("{::.{}f}", velocity, 2) == "[1.00, 1.25, 2.50]",
    "dynamic component precision");

  for (const auto spec : {"{:x}", "{::f}"})
  {
    bool rejected = false;
    try
    {
      (void)std::vformat(spec, std::make_format_args(sample));
    }
    catch (const std::format_error &)
    {
      rejected = true;
    }
    runner.truth(rejected, std::format("reject invalid vector format {}", spec));
  }
}

} // namespace

int main(int argc, char *[])
{
  if (argc != 1)
    return 2;
  runner.truth(short_buffers(), "null pointers and short buffers");
  check_formatting();
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  return runner.finish("Arithmetic reference tests");
}
