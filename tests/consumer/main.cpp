import std;
import m3;

int main() {
  const m3::vec3 v{1.f, 2.f, 3.f};
  std::println("{}", m3::dot(v, v));
}
