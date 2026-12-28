import std;
import m3;
import m3.test.glm;

namespace
{

test::Runner runner;
using test::Q;

// A foreign matrix can satisfy the shape constraints through column references.
struct ExternalColumn
{
  using value_type = float;
  using qualifier_type = Q;
  static constexpr int dimension = 2;
  float values[dimension]{};

  constexpr float &operator[](std::size_t i)
  {
    return values[i];
  }

  constexpr const float &operator[](std::size_t i) const
  {
    return values[i];
  }
};

struct ExternalMatrix
{
  using value_type = float;
  using qualifier_type = Q;
  using column_type = ExternalColumn;
  static constexpr int columns = 2, rows = 2;
  column_type data[columns]{};

  constexpr column_type &operator[](std::size_t i)
  {
    return data[i];
  }

  constexpr const column_type &operator[](std::size_t i) const
  {
    return data[i];
  }
};

struct DetachedColumns : ExternalMatrix
{
  constexpr column_type operator[](std::size_t i) const
  {
    return data[i];
  }
};

template <typename A, typename B>
concept Comparable = requires(const A &a, const B &b) { a == b; };

static_assert(m3::c_VectorLike<ExternalColumn>);
static_assert(m3::c_MatrixLike<ExternalMatrix>);
static_assert(!m3::c_MatrixLike<DetachedColumns>);
static_assert(!Comparable<ExternalColumn, m3::vec2>);
static_assert(!Comparable<ExternalMatrix, m3::Mat2<float>>);

template <m3::c_MatrixLike M>
requires(M::columns == 2 && M::rows == 2)
constexpr bool matches(const M &a, const m3::Mat2<float> &b)
{
  for (int c = 0; c < M::columns; ++c)
    for (int r = 0; r < M::rows; ++r)
      if (a[c][r] != b[c][r])
        return false;
  return true;
}

static_assert(
  []
  {
    ExternalMatrix a;
    m3::Mat2<float> b;
    a[1][0] = 2.f;
    if (matches(a, b))
      return false;
    b[1].x() = 2.f;
    return matches(a, b);
  }());

template <typename M>
concept MatrixDivision = requires(const M &a, const M &b) { a / b; };

template <typename M>
concept MatrixDivisionAssignment = requires(M &a, const M &b) { a /= b; };

template <typename T, Q Qualifier>
constexpr bool matrix_api()
{
  using M = m3::Mat3<T, Qualifier>;
  using Result = std::expected<M, m3::DivideError>;
  static_assert(!MatrixDivision<M>);
  static_assert(!MatrixDivisionAssignment<M>);
  static_assert(requires(const M &a) {
    { m3::component_multiply(a, a) } noexcept -> std::same_as<M>;
  });
  if constexpr (!std::same_as<T, bool>)
  {
    static_assert(requires(M &a, T s) {
      { a / s } noexcept -> std::same_as<M>;
      { a /= s } noexcept -> std::same_as<M &>;
      { m3::component_divide(a, a) } noexcept -> std::same_as<M>;
    });
  }
  else
  {
    static_assert(!requires(M &a, T s) { a / s; });
    static_assert(!requires(M &a, T s) { a /= s; });
    static_assert(!requires(const M &a) { m3::component_divide(a, a); });
  }
  if constexpr (std::integral<T> && !std::same_as<T, bool>)
  {
    static_assert(requires(const M &a, T s) {
      { m3::try_divide(a, s) } noexcept -> std::same_as<Result>;
      { m3::try_component_divide(a, a) } noexcept -> std::same_as<Result>;
    });
  }
  else
  {
    static_assert(!requires(const M &a, T s) { m3::try_divide(a, s); });
    static_assert(!requires(const M &a) { m3::try_component_divide(a, a); });
  }
  return true;
}

constexpr m3::Mat2<int> constant_product()
{
  m3::Mat2<int> a, b;
  a(0, 0) = 1;
  a(1, 0) = 2;
  a(0, 1) = 3;
  a(1, 1) = 4;
  b(0, 0) = 5;
  b(1, 0) = 6;
  b(0, 1) = 7;
  b(1, 1) = 8;
  return a * b;
}

template <typename T>
constexpr bool cancelling_products()
{
  const T large = std::numeric_limits<T>::max();
  const m3::Vec<3, T> row{large, T{2}, large};
  const m3::Vec<3, T> column{T{2}, T{1}, T{-2}};
  m3::Mat3<T> a, b;
  for (int k = 0; k < 3; ++k)
    a(k, 0) = row[k];
  b[0] = column;
  // The exact sum 2 * large + 2 - 2 * large is representable.
  const m3::Vec<3, T> expected{T{2}, T{0}, T{0}};
  m3::Mat3<T> product;
  product[0] = expected;
  return a * column == expected && row * b == expected && a * b == product && (a *= b) == product;
}

static_assert(cancelling_products<int>());
static_assert(cancelling_products<long long>());
static_assert(matrix_api<bool, Q::aligned_none>());

constexpr bool narrow_scalar_products(std::uint16_t factor)
{
  using M = m3::Mat2<std::uint16_t>;
  constexpr M expected{std::uint16_t{1}};
  M matrix{std::uint16_t{65535}};
  const auto left = factor * matrix;
  const auto product = matrix * factor;
  matrix *= factor;
  return left == expected && product == expected && matrix == expected;
}

static_assert(narrow_scalar_products(65535));

constexpr auto constant_components()
{
  m3::Mat2<double> a, b;
  a(0, 0) = 1;
  a(1, 0) = 2;
  a(0, 1) = 3;
  a(1, 1) = 4;
  b(0, 0) = 5;
  b(1, 0) = 6;
  b(0, 1) = 7;
  b(1, 1) = 8;
  return std::array{m3::component_multiply(a, b), m3::component_divide(a, b)};
}

template <int N, typename T, Q Qualifier>
void products()
{
  using G = test::GMat<N, T>;
  constexpr auto seed = 0x4d334cU + N;
  std::mt19937 generator{seed};
  std::uniform_int_distribution<int> distribution{-6, 6};
  for (int sample = 0; sample < 16; ++sample)
  {
    G ga{T{0}}, gb{T{0}};
    test::GVec<N, T> gv{T{0}};
    for (int c = 0; c < N; ++c)
    {
      gv[c] = static_cast<T>(distribution(generator));
      for (int r = 0; r < N; ++r)
      {
        const T divisor = std::is_integral_v<T> ? T{1} : T{4};
        ga[c][r] = static_cast<T>(distribution(generator)) / divisor;
        gb[c][r] = static_cast<T>(distribution(generator)) / divisor;
      }
    }
    const auto a = test::as_m3<Qualifier>(ga), b = test::as_m3<Qualifier>(gb);
    const auto v = test::as_m3<Qualifier>(gv);
    const auto context = runner.with_context(
      std::format(
        "{} seed={:#x} sample={} columns(a)={} columns(b)={} v={}",
        test::case_type<T>(N, Qualifier),
        seed,
        sample,
        a.to_column_major_array(),
        b.to_column_major_array(),
        v));
    runner.matrix(a * b, ga * gb, "A * B");
    runner.matrix(b * a, gb * ga, "B * A");
    runner.matrix(a * m3::Mat<N, N, T, Qualifier>{T{1}}, ga * G{T{1}}, "A * I");
    runner.matrix(m3::Mat<N, N, T, Qualifier>{T{1}} * a, G{T{1}} * ga, "I * A");
    runner.matrix(a * m3::Mat<N, N, T, Qualifier>{}, ga * G{T{0}}, "A * zero");
    auto compound = a;
    compound *= b;
    runner.matrix(compound, ga * gb, "A *= B");
    compound = a;
    compound *= compound;
    runner.matrix(compound, ga * ga, "A *= A alias");
    runner.vector(a * v, ga * gv, "matrix * column vector");
    if constexpr (std::is_integral_v<T>)
    {
      // GLM's row-vector path uses dot(), which accepts floating point only.
      // The bounded integral fixtures are exactly representable in long double.
      runner.vector(
        v * a,
        test::as_glm<long double>(v) * test::as_glm<long double>(a),
        "integer row vector * matrix (widened GLM)");
    }
    else
    {
      runner.vector(v * a, gv * ga, "row vector * matrix");
    }
    runner.vector((a * b) * v, (ga * gb) * gv, "composed matrix-vector product");
  }
}

template <typename T, Q Qualifier>
void transforms()
{
  test::GMat<4, T> translation{T{1}}, scale{T{1}};
  translation[3] = test::GVec<4, T>{T{10}, T{20}, T{30}, T{1}};
  scale[0][0] = T{2};
  scale[1][1] = T{3};
  scale[2][2] = T{4};
  const test::GVec<3, T> gp{T{1}, T{2}, T{3}};
  const auto p = test::as_m3<Qualifier>(gp);
  const auto mt = test::as_m3<Qualifier>(translation), ms = test::as_m3<Qualifier>(scale);
  const auto expected_point = (translation * scale) * test::GVec<4, T>{gp, T{1}};
  const auto expected_reverse = (scale * translation) * test::GVec<4, T>{gp, T{1}};
  runner.vector(
    m3::transform_point(mt * ms, p),
    test::GVec<3, T>{expected_point} / expected_point.w,
    "translate * scale point");
  runner.vector(
    m3::transform_point(ms * mt, p),
    test::GVec<3, T>{expected_reverse} / expected_reverse.w,
    "scale * translate point");
  runner.vector(
    m3::transform_direction(mt * ms, p),
    test::GVec<3, T>{(translation * scale) * test::GVec<4, T>{gp, T{0}}},
    "composed direction transform");
}

template <typename T, Q Qualifier>
void type()
{
  static_assert(matrix_api<T, Qualifier>());
  products<2, T, Qualifier>();
  products<3, T, Qualifier>();
  products<4, T, Qualifier>();
  if constexpr (std::is_floating_point_v<T>)
    transforms<T, Qualifier>();
}

template <Q Qualifier>
void qualifier()
{
  type<int, Qualifier>();
  type<float, Qualifier>();
  type<double, Qualifier>();
}

void check_formatting()
{
  const int values[]{1, 2, 3, 4};
  const m3::Mat2<int> sample{values};
  runner.truth(std::format("{}", sample) == "cols[[1, 2], [3, 4]]", "matrix in column order");
  runner.truth(
    std::format("{:n}", sample) == "[1, 2], [3, 4]",
    "omit matrix prefix and outer brackets only");

  const float data[]{1.25f, 2.f, 3.f, 4.f, -5.5f, 6.f, 7.f, 8.f, 9.f};
  const m3::Mat3<float, Q::aligned_high> aligned{data};
  runner.truth(
    std::format("{:::.{}f}", aligned, 2) ==
      "cols[[1.25, 2.00, 3.00], [4.00, -5.50, 6.00], [7.00, 8.00, 9.00]]",
    "dynamic precision for matrix elements excludes column padding");

  bool rejected = false;
  try
  {
    (void)std::vformat("{::.2f}", std::make_format_args(aligned));
  }
  catch (const std::format_error &)
  {
    rejected = true;
  }
  runner.truth(rejected, "reject scalar precision applied to a matrix column");
}

} // namespace

int main()
{
  check_formatting();
  // Read at runtime so a sanitizer can observe the integer promotions in *=.
  const volatile std::uint16_t factor = 65535;
  runner.truth(narrow_scalar_products(factor), "Mat2<uint16_t> diagonal 65535 times 65535");
  constexpr auto compiled = constant_product();
  const test::GMat<2, int> ga{1, 3, 2, 4}, gb{5, 7, 6, 8};
  runner.matrix(compiled, ga * gb, "constexpr noncommuting matrix product");
  runner.truth(ga * gb != gb * ga, "fixture matrices do not commute");
  constexpr auto components = constant_components();
  const test::GMat<2, double> gca{1, 3, 2, 4}, gcb{5, 7, 6, 8};
  runner.matrix(components[0], glm::matrixCompMult(gca, gcb), "constexpr component multiplication");
  runner.matrix(components[1], test::component_divide(gca, gcb), "constexpr component division");
  qualifier<Q::aligned_none>();
  qualifier<Q::aligned_low>();
  qualifier<Q::aligned_medium>();
  qualifier<Q::aligned_high>();
  return runner.finish("Matrix reference tests");
}
