import std;
import m3;
import m3.test.glm;
import m3.test.directx;

namespace
{

using m3::Qualifier;
using m3::RotationError;

test::Runner runner;
test::directx::Runner dx_runner;

template <typename T>
concept QuaternionElement = requires { typename m3::Quat<T>; };

static_assert(QuaternionElement<double> && !QuaternionElement<int> && !QuaternionElement<bool>);
static_assert(!QuaternionElement<const float> && !QuaternionElement<volatile float>);
static_assert(std::same_as<m3::quat, m3::Quat<float>>);

template <typename T, Qualifier Q>
constexpr bool constant_algebra()
{
  using Quat = m3::Quat<T, Q>;
  using V = m3::Vec<3, T, Q>;
  using M3 = m3::Mat3<T, Q>;
  using M4 = m3::Mat4<T, Q>;
  using Components = std::array<T, 4>;
  const Quat identity{};
  const auto a = Quat::from_xyzw(T{1}, T{2}, T{3}, T{4});
  const auto b = Quat::from_xyzw(T{-2}, T{5}, T{-3}, T{1});
  const auto half_turn = Quat::from_xyzw(T{0}, T{0}, T{1}, T{0});
  constexpr T largest = std::numeric_limits<T>::max();
  const V v{T{2}, T{-3}, T{5}};
  static_assert(std::same_as<decltype(a.x()), T>);
  static_assert(std::same_as<decltype(a.to_xyzw()), Components>);
  static_assert(std::same_as<decltype(m3::rotate(a, v)), V>);
  static_assert(std::same_as<decltype(m3::to_mat3(a)), M3>);
  static_assert(std::same_as<decltype(m3::to_mat4(a)), M4>);
  return identity.to_xyzw() == Components{T{0}, T{0}, T{0}, T{1}} &&
         Components{a.x(), a.y(), a.z(), a.w()} == Components{T{1}, T{2}, T{3}, T{4}} &&
         a.to_xyzw() == Components{T{1}, T{2}, T{3}, T{4}} &&
         (a * b).to_xyzw() == Components{T{-28}, T{19}, T{0}, T{5}} &&
         (b * a).to_xyzw() == Components{T{14}, T{25}, T{-18}, T{5}} &&
         (identity * a).to_xyzw() == a.to_xyzw() && (a * identity).to_xyzw() == a.to_xyzw() &&
         m3::conjugate(a).to_xyzw() == Components{T{-1}, T{-2}, T{-3}, T{4}} &&
         (a * m3::conjugate(a)).to_xyzw() == Components{T{0}, T{0}, T{0}, T{30}} &&
         m3::rotate(identity, v) == v &&
         m3::rotate(half_turn, V{largest, T{0}, T{0}}) == V{-largest, T{0}, T{0}} &&
         m3::to_mat3(identity) == M3{T{1}} && m3::to_mat4(identity) == M4{T{1}};
}

template <typename T, Qualifier Q>
void rotation_cases()
{
  const auto context = runner.with_context(test::case_type<T>(4, Q));
  static_assert(constant_algebra<T, Q>());
  using Quat = m3::Quat<T, Q>;
  using V = m3::Vec<3, T, Q>;
  using G = test::GVec<3, T>;
  using Result = std::expected<Quat, RotationError>;
  static_assert(requires(const Quat &q, const V &axis, T angle) {
    { m3::try_normalize(q) } noexcept -> std::same_as<Result>;
    { m3::try_quat_from_axis_angle(axis, angle) } noexcept -> std::same_as<Result>;
  });
  constexpr T half_pi = std::numbers::pi_v<T> / T{2};
  const V x{T{1}, T{0}, T{0}}, y{T{0}, T{1}, T{0}}, z{T{0}, T{0}, T{1}};

  const auto qx = m3::try_quat_from_axis_angle(x, half_pi);
  const auto qy = m3::try_quat_from_axis_angle(y, half_pi);
  const auto qz = m3::try_quat_from_axis_angle(z * T{2}, half_pi);
  const auto negative_z = m3::try_quat_from_axis_angle(z, -half_pi);
  runner.truth(qx && qy && qz && negative_z, "finite axis-angle inputs accepted");
  if (!qx || !qy || !qz || !negative_z)
    return;

  runner.vector(m3::rotate(*qz, x), G{T{0}, T{1}, T{0}}, "positive Z rotation");
  runner.vector(m3::rotate(*negative_z, x), G{T{0}, T{-1}, T{0}}, "negative Z rotation");
  runner.vector(
    m3::rotate(m3::conjugate(*qz), y),
    G{T{1}, T{0}, T{0}},
    "unit conjugate undoes rotation");

  // At these angles sin(radians) rounds to radians in both float and double.
  for (const T radians : {T{0x1p-30}, T{-0x1p-30}})
  {
    const auto small = m3::try_quat_from_axis_angle(z, radians);
    runner.truth(small.has_value(), "tiny Z angle accepted");
    if (!small)
      continue;
    runner.relative(m3::rotate(*small, x).y(), radians, "tiny Z rotation, rotated X.y");
    const auto mat3 = m3::to_mat3(*small);
    runner.relative(mat3(0, 1), radians, "tiny Z rotation, Mat3(0,1)");
    runner.relative(mat3(1, 0), -radians, "tiny Z rotation, Mat3(1,0)");
    runner.relative(m3::to_mat4(*small)(0, 1), radians, "tiny Z rotation, Mat4(0,1)");
  }

  const auto combined = *qy * *qx;
  runner.vector(m3::rotate(combined, y), G{T{1}, T{0}, T{0}}, "X then Y");
  runner.vector(m3::rotate(*qx * *qy, y), G{T{0}, T{0}, T{1}}, "Y then X");
  const auto negated = Quat::from_xyzw(-combined.x(), -combined.y(), -combined.z(), -combined.w());
  runner.vector(
    m3::rotate(negated, y),
    G{T{1}, T{0}, T{0}},
    "opposite quaternion represents the same rotation");

  const auto matrix = m3::to_mat3(combined);
  const auto affine = m3::to_mat4(combined);
  runner.vector(matrix * y, G{T{1}, T{0}, T{0}}, "rotation matrix agrees with quaternion");
  runner.matrix(
    matrix,
    test::as_glm(m3::to_mat3(*qy) * m3::to_mat3(*qx)),
    "matrix composition order");
  for (int c = 0; c < 4; ++c)
    for (int r = 0; r < 4; ++r)
    {
      const T expected = c < 3 && r < 3 ? matrix(c, r) : static_cast<T>(c == 3 && r == 3);
      runner.check(affine(c, r), expected, "homogeneous rotation matrix");
    }
  runner.vector(
    m3::transform_direction(affine, y),
    G{T{1}, T{0}, T{0}},
    "Mat4 direction integration");

  const auto zero_angle = m3::try_quat_from_axis_angle(z, T{0});
  runner.truth(
    zero_angle && zero_angle->to_xyzw() == Quat{}.to_xyzw(),
    "zero angle with a valid axis");

  const V oblique_axis{T{2}, T{3}, T{-6}};
  const auto quarter_turn = m3::try_quat_from_axis_angle(oblique_axis, half_pi);
  runner.truth(quarter_turn.has_value(), "oblique quarter turn accepted");
  if (!quarter_turn)
    return;
  // For a quarter turn about u = (2,3,-6)/7, each column is u*u[i] +
  // cross(u,e[i]).
  const std::array basis{x, y, z};
  const std::array expected_columns{
    G{T{4}, T{-36}, T{-33}} / T{49},
    G{T{48}, T{9}, T{-4}} / T{49},
    G{T{9}, T{-32}, T{36}} / T{49}
  };
  const auto oblique3 = m3::to_mat3(*quarter_turn);
  const auto oblique4 = m3::to_mat4(*quarter_turn);
  for (std::size_t i = 0; i < basis.size(); ++i)
  {
    runner.vector(
      m3::rotate(*quarter_turn, basis[i]),
      expected_columns[i],
      std::format("oblique quarter turn, rotate basis {}", i));
    runner.vector(
      oblique3 * basis[i],
      expected_columns[i],
      std::format("oblique quarter turn, Mat3 times basis {}", i));
    runner.vector(
      m3::transform_direction(oblique4, basis[i]),
      expected_columns[i],
      std::format("oblique quarter turn, Mat4 direction basis {}", i));
  }

  const G glm_axis{T{2} / T{7}, T{3} / T{7}, T{-6} / T{7}};
  const G glm_input{T{2}, T{-3}, T{5}};
  const T angle = T{3} / T{10};
  const auto glm_q = glm::angleAxis(angle, glm_axis);
  const auto m3_q = m3::try_quat_from_axis_angle(oblique_axis, angle);
  runner.truth(m3_q.has_value(), "oblique axis accepted");
  if (!m3_q)
    return;
  runner.vector(
    m3::rotate(*m3_q, test::as_m3<Q>(glm_input)),
    glm_q * glm_input,
    "GLM oblique rotation");
  runner.matrix(m3::to_mat3(*m3_q), glm::mat3_cast(glm_q), "GLM oblique rotation matrix");
}

template <typename T, Qualifier Q>
void normalization_cases()
{
  const auto context = runner.with_context(test::case_type<T>(4, Q));
  using Quat = m3::Quat<T, Q>;
  using V = m3::Vec<3, T, Q>;
  using G = test::GVec<3, T>;
  constexpr auto inf = std::numeric_limits<T>::infinity();
  constexpr auto nan = std::numeric_limits<T>::quiet_NaN();
  constexpr auto largest = std::numeric_limits<T>::max();
  constexpr auto smallest = std::numeric_limits<T>::denorm_min();
  constexpr T half_pi = std::numbers::pi_v<T> / T{2};
  const T half_sqrt_two = std::sqrt(T{0.5});
  const V x{T{1}, T{0}, T{0}};

  constexpr int steps = 128;
  const auto step = m3::try_quat_from_axis_angle(V{T{0}, T{0}, T{1}}, half_pi / steps);
  runner.truth(step.has_value(), "pose update accepted");
  if (step)
  {
    Quat pose{};
    for (int i = 0; i < steps; ++i)
      pose = *step * pose;
    const auto normalized = m3::try_normalize(pose);
    runner.truth(normalized.has_value(), "128 successive pose updates can be normalized");
    if (normalized)
    {
      const auto [qx, qy, qz, qw] = normalized->to_xyzw();
      runner.check(qx * qx + qy * qy + qz * qz + qw * qw, T{1}, "normalized pose squared norm");
      runner.vector(
        m3::rotate(*normalized, x),
        G{T{0}, T{1}, T{0}},
        "normalized pose after 128 updates rotates X to Y");
    }
  }

  const auto zero = m3::try_normalize(Quat::from_xyzw(T{0}, -T{0}, T{0}, T{0}));
  runner.truth(!zero && zero.error() == RotationError::zero_norm, "all-zero quaternion rejected");
  const auto zero_axis = m3::try_quat_from_axis_angle(V{}, T{0});
  runner.truth(
    !zero_axis && zero_axis.error() == RotationError::zero_axis,
    "zero axis rejected at zero angle");
  const auto invalid_both = m3::try_quat_from_axis_angle(V{}, nan);
  runner.truth(
    !invalid_both && invalid_both.error() == RotationError::non_finite_input,
    "non-finite angle takes precedence over zero axis");
  for (T invalid : {inf, -inf, nan})
  {
    const auto q = m3::try_normalize(Quat::from_xyzw(T{0}, invalid, T{0}, T{1}));
    const auto axis = m3::try_quat_from_axis_angle(V{T{1}, invalid, T{0}}, half_pi);
    const auto angle = m3::try_quat_from_axis_angle(x, invalid);
    runner.truth(
      !q && q.error() == RotationError::non_finite_input,
      "non-finite quaternion rejected");
    runner.truth(
      !axis && axis.error() == RotationError::non_finite_input,
      "non-finite axis rejected");
    runner.truth(
      !angle && angle.error() == RotationError::non_finite_input,
      "non-finite angle rejected");
  }

  // Both a square-and-sum strategy and multiplying by 1/scale can fail at these
  // scales.
  for (T scale : {largest, smallest})
  {
    const auto q = m3::try_normalize(Quat::from_xyzw(T{0}, T{0}, -scale, -scale));
    const auto from_axis = m3::try_quat_from_axis_angle(V{T{0}, T{0}, scale}, half_pi);
    runner.truth(q.has_value(), "extreme finite quaternion accepted");
    runner.truth(from_axis.has_value(), "extreme finite axis accepted");
    if (q)
    {
      runner.check(q->z(), -half_sqrt_two, "normalization preserves vector sign");
      runner.check(q->w(), -half_sqrt_two, "normalization preserves scalar sign");
      runner.vector(
        m3::rotate(*q, x),
        G{T{0}, T{1}, T{0}},
        "extreme quaternion normalized before rotation");
    }
    if (from_axis)
      runner.vector(
        m3::rotate(*from_axis, x),
        G{T{0}, T{1}, T{0}},
        "extreme axis normalized before rotation");
  }
}

void directx_reference()
{
  namespace dx = test::dx_ref;
  const m3::vec3 axis_x{1.0f, 0.0f, 0.0f};
  const m3::vec3 axis_y{0.0f, 1.0f, 0.0f};
  const auto qx = m3::try_quat_from_axis_angle(axis_x, dx::half_pi);
  const auto qy = m3::try_quat_from_axis_angle(axis_y, dx::half_pi);
  dx_runner.truth(qx && qy, "DirectXMath comparison inputs accepted");
  if (!qx || !qy)
    return;
  const auto dx_x = dx::XMQuaternionRotationAxis(test::directx::as_dx(axis_x), dx::half_pi);
  const auto dx_y = dx::XMQuaternionRotationAxis(test::directx::as_dx(axis_y), dx::half_pi);
  const auto dx_q = dx::XMQuaternionMultiply(dx_x, dx_y);
  const auto m3_q = *qy * *qx;
  dx_runner.vector(
    m3::rotate(m3_q, axis_y),
    dx::XMVector3Rotate(test::directx::as_dx(axis_y), dx_q),
    "DirectXMath composition represents X then Y");
  dx_runner.matrix(
    m3::to_mat4(m3_q),
    dx::XMMatrixTranspose(dx::XMMatrixRotationQuaternion(dx_q)),
    "DirectXMath row-vector matrix transposed to column-vector convention");
}

template <Qualifier Q>
void qualifier_cases()
{
  rotation_cases<float, Q>();
  rotation_cases<double, Q>();
  normalization_cases<float, Q>();
  normalization_cases<double, Q>();
}

void check_formatting()
{
  runner.truth(std::format("{}", m3::quat{}) == "xyzw[0, 0, 0, 1]", "identity quaternion format");
  const auto raw = m3::Quat<double, Qualifier::aligned_high>::from_xyzw(1.25, -2.5, 3., -4.);
  runner.truth(
    std::format("{::.2f}", raw) == "xyzw[1.25, -2.50, 3.00, -4.00]",
    "format raw quaternion coefficients in xyzw order");
  runner.truth(
    std::format("{:n}", raw) == "1.25, -2.5, 3, -4",
    "omit quaternion prefix and brackets");

  bool rejected = false;
  try
  {
    (void)std::vformat("{:.2f}", std::make_format_args(raw));
  }
  catch (const std::format_error &)
  {
    rejected = true;
  }
  runner.truth(rejected, "reject scalar precision applied to the whole quaternion");
}

} // namespace

int main()
{
  check_formatting();
  qualifier_cases<Qualifier::aligned_none>();
  qualifier_cases<Qualifier::aligned_low>();
  qualifier_cases<Qualifier::aligned_medium>();
  qualifier_cases<Qualifier::aligned_high>();
  directx_reference();
  const int result = runner.finish("Quaternion rotation and numerical tests");
  const int dx_result = dx_runner.finish();
  return result != 0 || dx_result != 0;
}
