import m3.math;

static_assert(m3::InverseError::singular !=
              m3::InverseError::numerical_failure);
static_assert(m3::clamp(5, 0, 4) == 4);
static_assert(m3::step(2.f, 2.f) == 1.f);

int main() { return m3::sqrt(4.f) != 2.f || m3::sin(0.f) != 0.f; }
