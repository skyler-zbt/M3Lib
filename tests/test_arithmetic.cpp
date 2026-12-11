import std;
import m3;
import m3.test.glm;

namespace {
test::Runner runner;
using test::Q;

template <typename V>
concept CanBorrowVector =
    requires(V &&value) { std::forward<V>(value).value_ptr(); };

template <typename M>
concept CanBorrowColumn =
    requires(M &&value) { std::forward<M>(value).column_span(0); };

template <typename Owner, typename Array>
constexpr bool rejects_array = !std::constructible_from<Owner, Array &> &&
                               !std::constructible_from<Owner, const Array &> &&
                               !std::constructible_from<Owner, Array &&> &&
                               !std::constructible_from<Owner, const Array &&>;

static_assert(rejects_array<m3::vec3, float[]> &&
              rejects_array<m3::vec3, float[2]>);
static_assert(rejects_array<m3::Vec<3, bool>, bool[]> &&
              rejects_array<m3::Vec<3, bool>, bool[2]>);
static_assert(rejects_array<m3::Mat3<float>, float[]> &&
              rejects_array<m3::Mat3<float>, float[8]>);
static_assert(rejects_array<m3::Mat2<bool>, bool[]> &&
              rejects_array<m3::Mat2<bool>, bool[3]>);
static_assert(!std::constructible_from<m3::vec3, std::span<float, 2>>);
static_assert(
    !std::constructible_from<m3::Mat3<float>, std::span<const float, 8>>);
static_assert(std::formattable<m3::vec3, char>);
static_assert(!std::formattable<m3::Vec<2, wchar_t>, char>);
static_assert(m3::c_VectorLike<m3::vec3> && m3::c_MatrixLike<m3::Mat3<float>>);
template <typename T>
concept CanStore = requires {
  typename m3::Vec<2, T>;
  typename m3::Mat2<T>;
};
template <int C, int R>
concept CanMakeMatrix = requires { typename m3::Mat<C, R, int>; };
static_assert(CanStore<float> && !CanStore<const float> &&
              !CanStore<volatile int>);
static_assert(CanMakeMatrix<2, 2> && !CanMakeMatrix<2, 3> &&
              !CanMakeMatrix<1, 1>);
constexpr m3::Vec<1, std::uint16_t> max_u16{std::uint16_t{65535}};
static_assert((max_u16 * max_u16)[0] == 1);

constexpr bool bool_array_constructors() {
  const bool flags[]{false, true, true, false};
  const bool (&external_flags)[] = flags;
  const m3::Vec<3, bool> vector{&external_flags[0]};
  const m3::Mat2<bool> matrix{&external_flags[0]};
  return vector == m3::Vec<3, bool>{false, true, true} &&
         matrix.to_column_major_array() ==
             std::array{false, true, true, false} &&
         vector == m3::Vec<3, bool>{flags} && matrix == m3::Mat2<bool>{flags};
}
static_assert(bool_array_constructors());

constexpr bool structured_bindings() {
  m3::ivec3 value{1, 2, 3};
  auto &[x, y, z] = value;
  const auto &[cx, cy, cz] = value;
  auto [copy_x, copy_y, copy_z] = value;
  auto &&[tx, ty, tz] = m3::ivec3{4, 5, 6};
  x = 9;
  value.g() = 8;
  z = 7;
  copy_x = 10;
  ty = 11;
  return &cx == &x && &cy == &y && &cz == &z && value == m3::ivec3{9, 8, 7} &&
         y == 8 && copy_x == 10 && copy_y == 2 && copy_z == 3 && tx == 4 &&
         ty == 11 && tz == 6;
}
static_assert(structured_bindings());

template <int L, typename T, Q Qualifier> constexpr bool vector_constructors() {
  using V = m3::Vec<L, T, Qualifier>;
  constexpr V zero{0};
  constexpr T source[]{T{1}, T{2}, T{3}, T{4}};
  constexpr V from_const_array{source};
  constexpr V from_span{std::span{source}};
  static_assert(CanBorrowVector<V &> && CanBorrowVector<const V &>);
  static_assert(!CanBorrowVector<V> && !CanBorrowVector<const V>);
  static_assert(std::same_as<decltype(std::declval<V &>().r()), T &>);
  static_assert(
      std::same_as<decltype(std::declval<const V &>().r()), const T &>);
  static_assert(std::same_as<decltype(V{}.x()), T>);
  static_assert(std::same_as<decltype(std::declval<const V &&>()[0]), T>);
  static_assert(std::same_as<decltype(m3::get<0>(V{})), T &&>);
  T values[L]{};
  for (int i = 0; i < L; ++i)
    values[i] = source[i];
  T *mutable_ptr = values;
  const T *const_ptr = values;
  const V from_array{values}, from_mutable_ptr{mutable_ptr},
      from_const_ptr{const_ptr};
  for (int i = 0; i < L; ++i) {
    if (zero[i] != T{0} || from_const_array[i] != source[i] ||
        from_span[i] != source[i] || from_array[i] != source[i] ||
        from_mutable_ptr[i] != source[i] || from_const_ptr[i] != source[i])
      return false;
  }
  V aliases;
  aliases.r() = T{3};
  return aliases.x() == T{3} && aliases.s() == T{3} && aliases[0] == T{3};
}

template <int N, typename T, Q Qualifier> constexpr bool matrix_constructors() {
  using M = m3::Mat<N, N, T, Qualifier>;
  constexpr M zero{0};
  constexpr T source[]{T{1}, T{2},  T{3},  T{4},  T{5},  T{6},  T{7},  T{8},
                       T{9}, T{10}, T{11}, T{12}, T{13}, T{14}, T{15}, T{16}};
  constexpr M from_const_array{source};
  constexpr M from_span{std::span{source}};
  static_assert(CanBorrowColumn<M &> && CanBorrowColumn<const M &>);
  static_assert(!CanBorrowColumn<M> && !CanBorrowColumn<const M>);
  static_assert(std::same_as<decltype(M{}[0]), typename M::column_type>);
  static_assert(std::same_as<decltype(std::declval<const M &&>()(0, 0)), T>);
  static_assert(std::same_as<decltype(std::declval<M &>().column_span(0)),
                             std::span<T, N>>);
  static_assert(std::same_as<decltype(std::declval<const M &>().column_span(0)),
                             std::span<const T, N>>);
  const auto packed = from_const_array.to_column_major_array();
  T values[N * N]{};
  for (int i = 0; i < N * N; ++i)
    values[i] = source[i];
  T *mutable_ptr = values;
  const T *const_ptr = values;
  const M from_array{values}, from_mutable_ptr{mutable_ptr},
      from_const_ptr{const_ptr};
  for (int c = 0; c < N; ++c) {
    for (int r = 0; r < N; ++r) {
      const T expected = source[c * N + r];
      if (zero(c, r) != T{0} || from_const_array(c, r) != expected ||
          from_span(c, r) != expected || packed[c * N + r] != expected ||
          from_array(c, r) != expected || from_mutable_ptr(c, r) != expected ||
          from_const_ptr(c, r) != expected)
        return false;
    }
  }
  M writable{source};
  writable.column_span(1)[0] = T{3};
  return writable(1, 0) == T{3};
}

template <int L, typename T, Q Qualifier> void vectors() {
  static_assert(vector_constructors<L, T, Qualifier>());
  using V = m3::Vec<L, T, Qualifier>;
  using G = test::GVec<L, T>;
  const T scalar{3};
  runner.vector(V{}, G{T{0}}, "M3 default vector zero policy");
  runner.vector(V{scalar}, G{scalar}, "scalar vector constructor");
  constexpr auto seed = 0x41524954U + L;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> distribution{-12, 12};
  for (int sample = 0; sample < 12; ++sample) {
    G ga{T{0}}, gb{T{0}};
    for (int i = 0; i < L; ++i) {
      ga[i] = static_cast<T>(distribution(generator));
      gb[i] = static_cast<T>((i % 3 + 1) * (sample % 2 == 0 ? 1 : -1));
    }
    const V a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
    const auto context = runner.with_context(std::format(
        "{} seed={:#x} sample={} a={} b={} scalar={}",
        test::case_type<T>(L, Qualifier), seed, sample, a, b, scalar));
    runner.vector(a, ga, "vector reference conversion");
    runner.vector(V{a}, ga, "copy vector constructor");
    for (int i = 0; i < L; ++i)
      runner.check(a.value_ptr()[i], ga[i],
                   std::format("vector value_ptr[{}]", i));
    runner.check(a.x(), ga.x, "x accessor");
    runner.check(a.r(), ga.r, "r accessor");
    runner.check(a.s(), ga.s, "s accessor");
    if constexpr (L >= 2) {
      runner.check(a.y(), ga.y, "y accessor");
      runner.check(a.g(), ga.g, "g accessor");
      runner.check(a.t(), ga.t, "t accessor");
    }
    if constexpr (L >= 3) {
      runner.check(a.z(), ga.z, "z accessor");
      runner.check(a.b(), ga.b, "b accessor");
      runner.check(a.p(), ga.p, "p accessor");
    }
    if constexpr (L == 4) {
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
    if constexpr (std::floating_point<T>) {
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
    } else {
      runner.quotient(m3::try_divide(a, b), ga / gb, "checked vector / vector");
      runner.quotient(m3::try_divide(a, scalar), ga / scalar,
                      "checked vector / scalar");
    }
    runner.check(a == V{a}, ga == G{ga}, "vector equality");
    auto different = a;
    auto gdifferent = ga;
    different[L - 1] += T{1};
    gdifferent[L - 1] += T{1};
    runner.check(a != different, ga != gdifferent,
                 "vector inequality last component");
  }
}

template <int N, typename T, Q Qualifier> void matrices() {
  static_assert(matrix_constructors<N, T, Qualifier>());
  using M = m3::Mat<N, N, T, Qualifier>;
  using G = test::GMat<N, T>;
  const T scalar{3};
  runner.matrix(M{}, G{T{0}}, "M3 default matrix zero policy");
  runner.matrix(M{scalar}, G{scalar}, "diagonal matrix constructor");
  constexpr auto seed = 0x4d415448U + N;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> distribution{-12, 12};
  for (int sample = 0; sample < 12; ++sample) {
    G ga{T{0}}, gb{T{0}};
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r) {
        ga[c][r] = static_cast<T>(distribution(generator));
        gb[c][r] =
            static_cast<T>(((c * N + r) % 3 + 1) * (sample % 2 == 0 ? 1 : -1));
      }
    const M a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
    const auto context = runner.with_context(std::format(
        "{} seed={:#x} sample={} columns(a)={} columns(b)={} scalar={}",
        test::case_type<T>(N, Qualifier), seed, sample,
        a.to_column_major_array(), b.to_column_major_array(), scalar));
    runner.matrix(a, ga, "matrix reference conversion");
    runner.matrix(M{a}, ga, "copy matrix constructor");
    for (int c = 0; c < N; ++c)
      for (int r = 0; r < N; ++r)
        runner.check(a[c][r], ga[c][r],
                     std::format("matrix column accessor[{}][{}]", c, r));
    const auto scalars = a.to_column_major_array();
    for (int c = 0; c < N; ++c) {
      const auto column = a.column_span(c);
      for (int r = 0; r < N; ++r) {
        runner.check(column[r], ga[c][r],
                     std::format("matrix column span[{}][{}]", c, r));
        runner.check(scalars[c * N + r], ga[c][r],
                     std::format("packed column-major export[{}]", c * N + r));
      }
    }
    runner.matrix(a + b, ga + gb, "matrix + matrix");
    runner.matrix(a - b, ga - gb, "matrix - matrix");
    runner.matrix(m3::component_multiply(a, b), glm::matrixCompMult(ga, gb),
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
    if constexpr (std::floating_point<T>) {
      runner.matrix(m3::component_divide(a, b), test::component_divide(ga, gb),
                    "component matrix division");
      runner.matrix(a / scalar, ga / scalar, "matrix / scalar");
      value = a;
      value /= scalar;
      runner.matrix(value, ga / scalar, "matrix /= scalar");
      value = b;
      value = m3::component_divide(value, value);
      runner.matrix(value, test::component_divide(gb, gb),
                    "component self division assignment");
    } else {
      runner.quotient(m3::try_component_divide(a, b),
                      test::component_divide(ga, gb),
                      "checked component matrix division");
      runner.quotient(m3::try_divide(a, scalar), ga / scalar,
                      "checked matrix / scalar");
    }
    runner.check(a == M{a}, ga == G{ga}, "matrix equality");
    auto different = a;
    auto gdifferent = ga;
    different(N - 1, N - 1) += T{1};
    gdifferent[N - 1][N - 1] += T{1};
    runner.check(a != different, ga != gdifferent,
                 "matrix inequality last element");
  }
}

template <typename T, Q Qualifier> void type() {
  vectors<1, T, Qualifier>();
  vectors<2, T, Qualifier>();
  vectors<3, T, Qualifier>();
  vectors<4, T, Qualifier>();
  matrices<2, T, Qualifier>();
  matrices<3, T, Qualifier>();
  matrices<4, T, Qualifier>();
}
template <Q Qualifier> void qualifier() {
  type<int, Qualifier>();
  type<float, Qualifier>();
  type<double, Qualifier>();
}
} // namespace

int main(int argc, char *argv[]) {
  if (argc == 2 && std::string_view{argv[1]} == "--matrix-negate-min")
    return test::expect_abort([] {
      m3::Mat2<int> value;
      value(0, 0) = std::numeric_limits<int>::lowest();
      value = -value;
      const volatile int observed = value(0, 0);
      (void)observed;
    });
  if (argc != 1)
    return 2;
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  return runner.finish("Arithmetic reference tests");
}
