#define _USE_MATH_DEFINES
#include "Process.h"
#include "imgui.h"
#include <MinHook.h>
#include <Psapi.h>
#include <Windows.h>
#include <chrono>
#include <codecvt>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <math.h>
#include <mutex>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <thread>
#include <tlhelp32.h>
#include <unordered_map>
#include <unordered_set>

#define _WIN32_WINNT 0x0600
#define SMALL_float 0.0000000001
#include <algorithm>
#include <xhash>

struct Vector2 {
  union {
    struct {
      float x;
      float y;
    };
    float data[2];
  };

  /**
   * Constructors.
   */
  inline Vector2();
  inline Vector2(float data[]);
  inline Vector2(float value);
  inline Vector2(float x, float y);

  /**
   * Constants for common vectors.
   */
  static inline Vector2 Zero();
  static inline Vector2 One();
  static inline Vector2 Right();
  static inline Vector2 Left();
  static inline Vector2 Up();
  static inline Vector2 Down();

  /**
   * Returns the angle between two vectors in radians.
   * @param a: The first vector.
   * @param b: The second vector.
   * @return: A scalar value.
   */
  static inline float Angle(Vector2 a, Vector2 b);

  /**
   * Returns a vector with its magnitude clamped to maxLength.
   * @param vector: The target vector.
   * @param maxLength: The maximum length of the return vector.
   * @return: A new vector.
   */
  static inline Vector2 ClampMagnitude(Vector2 vector, float maxLength);

  /**
   * Returns the component of a in the direction of b (scalar projection).
   * @param a: The target vector.
   * @param b: The vector being compared against.
   * @return: A scalar value.
   */
  static inline float Component(Vector2 a, Vector2 b);

  /**
   * Returns the distance between a and b.
   * @param a: The first point.
   * @param b: The second point.
   * @return: A scalar value.
   */
  static inline float Distance(Vector2 a, Vector2 b);

  /**
   * Returns the dot product of two vectors.
   * @param lhs: The left side of the multiplication.
   * @param rhs: The right side of the multiplication.
   * @return: A scalar value.
   */
  static inline float Dot(Vector2 lhs, Vector2 rhs);

  /**
   * Converts a polar representation of a vector into cartesian
   * coordinates.
   * @param rad: The magnitude of the vector.
   * @param theta: The angle from the X axis.
   * @return: A new vector.
   */
  static inline Vector2 FromPolar(float rad, float theta);

  /**
   * Returns a vector linearly interpolated between a and b, moving along
   * a straight line. The vector is clamped to never go beyond the end points.
   * @param a: The starting point.
   * @param b: The ending point.
   * @param t: The interpolation value [0-1].
   * @return: A new vector.
   */
  static inline Vector2 Lerp(Vector2 a, Vector2 b, float t);

  /**
   * Returns a vector linearly interpolated between a and b, moving along
   * a straight line.
   * @param a: The starting point.
   * @param b: The ending point.
   * @param t: The interpolation value [0-1] (no actual bounds).
   * @return: A new vector.
   */
  static inline Vector2 LerpUnclamped(Vector2 a, Vector2 b, float t);

  /**
   * Returns the magnitude of a vector.
   * @param v: The vector in question.
   * @return: A scalar value.
   */
  static inline float Magnitude(Vector2 v);

  /**
   * Returns a vector made from the largest components of two other vectors.
   * @param a: The first vector.
   * @param b: The second vector.
   * @return: A new vector.
   */
  static inline Vector2 Max(Vector2 a, Vector2 b);

  /**
   * Returns a vector made from the smallest components of two other vectors.
   * @param a: The first vector.
   * @param b: The second vector.
   * @return: A new vector.
   */
  static inline Vector2 Min(Vector2 a, Vector2 b);

  /**
   * Returns a vector "maxDistanceDelta" units closer to the target. This
   * interpolation is in a straight line, and will not overshoot.
   * @param current: The current position.
   * @param target: The destination position.
   * @param maxDistanceDelta: The maximum distance to move.
   * @return: A new vector.
   */
  static inline Vector2 MoveTowards(Vector2 current, Vector2 target,
                                    float maxDistanceDelta);

  /**
   * Returns a new vector with magnitude of one.
   * @param v: The vector in question.
   * @return: A new vector.
   */
  static inline Vector2 Normalized(Vector2 v);

  /**
   * Creates a new coordinate system out of the two vectors.
   * Normalizes "normal" and normalizes "tangent" and makes it orthogonal to
   * "normal"..
   * @param normal: A reference to the first axis vector.
   * @param tangent: A reference to the second axis vector.
   */
  static inline void OrthoNormalize(Vector2 &normal, Vector2 &tangent);

  /**
   * Returns the vector projection of a onto b.
   * @param a: The target vector.
   * @param b: The vector being projected onto.
   * @return: A new vector.
   */
  static inline Vector2 Project(Vector2 a, Vector2 b);

  /**
   * Returns a vector reflected about the provided line.
   * This behaves as if there is a plane with the line as its normal, and the
   * vector comes in and bounces off this plane.
   * @param vector: The vector traveling inward at the imaginary plane.
   * @param line: The line about which to reflect.
   * @return: A new vector pointing outward from the imaginary plane.
   */
  static inline Vector2 Reflect(Vector2 vector, Vector2 line);

  /**
   * Returns the vector rejection of a on b.
   * @param a: The target vector.
   * @param b: The vector being projected onto.
   * @return: A new vector.
   */
  static inline Vector2 Reject(Vector2 a, Vector2 b);

  /**
   * Rotates vector "current" towards vector "target" by "maxRadiansDelta".
   * This treats the vectors as directions and will linearly interpolate
   * between their magnitudes by "maxMagnitudeDelta". This function does not
   * overshoot. If a negative delta is supplied, it will rotate away from
   * "target" until it is pointing the opposite direction, but will not
   * overshoot that either.
   * @param current: The starting direction.
   * @param target: The destination direction.
   * @param maxRadiansDelta: The maximum number of radians to rotate.
   * @param maxMagnitudeDelta: The maximum delta for magnitude interpolation.
   * @return: A new vector.
   */
  static inline Vector2 RotateTowards(Vector2 current, Vector2 target,
                                      float maxRadiansDelta,
                                      float maxMagnitudeDelta);

  /**
   * Multiplies two vectors component-wise.
   * @param a: The lhs of the multiplication.
   * @param b: The rhs of the multiplication.
   * @return: A new vector.
   */
  static inline Vector2 Scale(Vector2 a, Vector2 b);

  /**
   * Returns a vector rotated towards b from a by the percent t.
   * Since interpolation is done spherically, the vector moves at a constant
   * angular velocity. This rotation is clamped to 0 <= t <= 1.
   * @param a: The starting direction.
   * @param b: The ending direction.
   * @param t: The interpolation value [0-1].
   */
  static inline Vector2 Slerp(Vector2 a, Vector2 b, float t);

  /**
   * Returns a vector rotated towards b from a by the percent t.
   * Since interpolation is done spherically, the vector moves at a constant
   * angular velocity. This rotation is unclamped.
   * @param a: The starting direction.
   * @param b: The ending direction.
   * @param t: The interpolation value [0-1].
   */
  static inline Vector2 SlerpUnclamped(Vector2 a, Vector2 b, float t);

  /**
   * Returns the squared magnitude of a vector.
   * This is useful when comparing relative lengths, where the exact length
   * is not important, and much time can be saved by not calculating the
   * square root.
   * @param v: The vector in question.
   * @return: A scalar value.
   */
  static inline float SqrMagnitude(Vector2 v);

  /**
   * Calculates the polar coordinate space representation of a vector.
   * @param vector: The vector to convert.
   * @param rad: The magnitude of the vector.
   * @param theta: The angle from the X axis.
   */
  static inline void ToPolar(Vector2 vector, float &rad, float &theta);

  /**
   * Operator overloading.
   */
  inline struct Vector2 &operator+=(const float rhs);
  inline struct Vector2 &operator-=(const float rhs);
  inline struct Vector2 &operator*=(const float rhs);
  inline struct Vector2 &operator/=(const float rhs);
  inline struct Vector2 &operator+=(const Vector2 rhs);
  inline struct Vector2 &operator-=(const Vector2 rhs);
};

inline Vector2 operator-(Vector2 rhs);
inline Vector2 operator+(Vector2 lhs, const float rhs);
inline Vector2 operator-(Vector2 lhs, const float rhs);
inline Vector2 operator*(Vector2 lhs, const float rhs);
inline Vector2 operator/(Vector2 lhs, const float rhs);
inline Vector2 operator+(const float lhs, Vector2 rhs);
inline Vector2 operator-(const float lhs, Vector2 rhs);
inline Vector2 operator*(const float lhs, Vector2 rhs);
inline Vector2 operator/(const float lhs, Vector2 rhs);
inline Vector2 operator+(Vector2 lhs, const Vector2 rhs);
inline Vector2 operator-(Vector2 lhs, const Vector2 rhs);
inline bool operator==(const Vector2 lhs, const Vector2 rhs);
inline bool operator!=(const Vector2 lhs, const Vector2 rhs);

Vector2::Vector2() : x(0), y(0) {}
Vector2::Vector2(float data[]) : x(data[0]), y(data[1]) {}
Vector2::Vector2(float value) : x(value), y(value) {}
Vector2::Vector2(float x, float y) : x(x), y(y) {}

Vector2 Vector2::Zero() { return Vector2(0, 0); }
Vector2 Vector2::One() { return Vector2(1, 1); }
Vector2 Vector2::Right() { return Vector2(1, 0); }
Vector2 Vector2::Left() { return Vector2(-1, 0); }
Vector2 Vector2::Up() { return Vector2(0, 1); }
Vector2 Vector2::Down() { return Vector2(0, -1); }

float Vector2::Angle(Vector2 a, Vector2 b) {
  float v = Dot(a, b) / (Magnitude(a) * Magnitude(b));
  v = fmax(v, -1.0);
  v = fmin(v, 1.0);
  return acos(v);
}

Vector2 Vector2::ClampMagnitude(Vector2 vector, float maxLength) {
  float length = Magnitude(vector);
  if (length > maxLength)
    vector *= maxLength / length;
  return vector;
}

float Vector2::Component(Vector2 a, Vector2 b) {
  return Dot(a, b) / Magnitude(b);
}

float Vector2::Distance(Vector2 a, Vector2 b) {
  return Vector2::Magnitude(a - b);
}

float Vector2::Dot(Vector2 lhs, Vector2 rhs) {
  return lhs.x * rhs.x + lhs.y * rhs.y;
}

Vector2 Vector2::FromPolar(float rad, float theta) {
  Vector2 v;
  v.x = rad * cos(theta);
  v.y = rad * sin(theta);
  return v;
}

Vector2 Vector2::Lerp(Vector2 a, Vector2 b, float t) {
  if (t < 0)
    return a;
  else if (t > 1)
    return b;
  return LerpUnclamped(a, b, t);
}

Vector2 Vector2::LerpUnclamped(Vector2 a, Vector2 b, float t) {
  return (b - a) * t + a;
}

float Vector2::Magnitude(Vector2 v) { return sqrt(SqrMagnitude(v)); }

Vector2 Vector2::Max(Vector2 a, Vector2 b) {
  float x = a.x > b.x ? a.x : b.x;
  float y = a.y > b.y ? a.y : b.y;
  return Vector2(x, y);
}

Vector2 Vector2::Min(Vector2 a, Vector2 b) {
  float x = a.x > b.x ? b.x : a.x;
  float y = a.y > b.y ? b.y : a.y;
  return Vector2(x, y);
}

Vector2 Vector2::MoveTowards(Vector2 current, Vector2 target,
                             float maxDistanceDelta) {
  Vector2 d = target - current;
  float m = Magnitude(d);
  if (m < maxDistanceDelta || m == 0)
    return target;
  return current + (d * maxDistanceDelta / m);
}

Vector2 Vector2::Normalized(Vector2 v) {
  float mag = Magnitude(v);
  if (mag == 0)
    return Vector2::Zero();
  return v / mag;
}

void Vector2::OrthoNormalize(Vector2 &normal, Vector2 &tangent) {
  normal = Normalized(normal);
  tangent = Reject(tangent, normal);
  tangent = Normalized(tangent);
}

Vector2 Vector2::Project(Vector2 a, Vector2 b) {
  float m = Magnitude(b);
  return Dot(a, b) / (m * m) * b;
}

Vector2 Vector2::Reflect(Vector2 vector, Vector2 planeNormal) {
  return vector - 2 * Project(vector, planeNormal);
}

Vector2 Vector2::Reject(Vector2 a, Vector2 b) { return a - Project(a, b); }

Vector2 Vector2::RotateTowards(Vector2 current, Vector2 target,
                               float maxRadiansDelta, float maxMagnitudeDelta) {
  float magCur = Magnitude(current);
  float magTar = Magnitude(target);
  float newMag =
      magCur + maxMagnitudeDelta * ((magTar > magCur) - (magCur > magTar));
  newMag = fmin(newMag, fmax(magCur, magTar));
  newMag = fmax(newMag, fmin(magCur, magTar));

  float totalAngle = Angle(current, target) - maxRadiansDelta;
  if (totalAngle <= 0)
    return Normalized(target) * newMag;
  else if (totalAngle >= M_PI)
    return Normalized(-target) * newMag;

  float axis = current.x * target.y - current.y * target.x;
  axis = axis / fabs(axis);
  if (!(1 - fabs(axis) < 0.00001))
    axis = 1;
  current = Normalized(current);
  Vector2 newVector =
      current * cos(maxRadiansDelta) +
      Vector2(-current.y, current.x) * sin(maxRadiansDelta) * axis;
  return newVector * newMag;
}

Vector2 Vector2::Scale(Vector2 a, Vector2 b) {
  return Vector2(a.x * b.x, a.y * b.y);
}

Vector2 Vector2::Slerp(Vector2 a, Vector2 b, float t) {
  if (t < 0)
    return a;
  else if (t > 1)
    return b;
  return SlerpUnclamped(a, b, t);
}

Vector2 Vector2::SlerpUnclamped(Vector2 a, Vector2 b, float t) {
  float magA = Magnitude(a);
  float magB = Magnitude(b);
  a /= magA;
  b /= magB;
  float dot = Dot(a, b);
  dot = fmax(dot, -1.0);
  dot = fmin(dot, 1.0);
  float theta = acos(dot) * t;
  Vector2 relativeVec = Normalized(b - a * dot);
  Vector2 newVec = a * cos(theta) + relativeVec * sin(theta);
  return newVec * (magA + (magB - magA) * t);
}

float Vector2::SqrMagnitude(Vector2 v) { return v.x * v.x + v.y * v.y; }

void Vector2::ToPolar(Vector2 vector, float &rad, float &theta) {
  rad = Magnitude(vector);
  theta = atan2(vector.y, vector.x);
}

struct Vector2 &Vector2::operator+=(const float rhs) {
  x += rhs;
  y += rhs;
  return *this;
}

struct Vector2 &Vector2::operator-=(const float rhs) {
  x -= rhs;
  y -= rhs;
  return *this;
}

struct Vector2 &Vector2::operator*=(const float rhs) {
  x *= rhs;
  y *= rhs;
  return *this;
}

struct Vector2 &Vector2::operator/=(const float rhs) {
  x /= rhs;
  y /= rhs;
  return *this;
}

struct Vector2 &Vector2::operator+=(const Vector2 rhs) {
  x += rhs.x;
  y += rhs.y;
  return *this;
}

struct Vector2 &Vector2::operator-=(const Vector2 rhs) {
  x -= rhs.x;
  y -= rhs.y;
  return *this;
}

Vector2 operator-(Vector2 rhs) { return rhs * -1; }
Vector2 operator+(Vector2 lhs, const float rhs) { return lhs += rhs; }
Vector2 operator-(Vector2 lhs, const float rhs) { return lhs -= rhs; }
Vector2 operator*(Vector2 lhs, const float rhs) { return lhs *= rhs; }
Vector2 operator/(Vector2 lhs, const float rhs) { return lhs /= rhs; }
Vector2 operator+(const float lhs, Vector2 rhs) { return rhs += lhs; }
Vector2 operator-(const float lhs, Vector2 rhs) { return rhs -= lhs; }
Vector2 operator*(const float lhs, Vector2 rhs) { return rhs *= lhs; }
Vector2 operator/(const float lhs, Vector2 rhs) { return rhs /= lhs; }
Vector2 operator+(Vector2 lhs, const Vector2 rhs) { return lhs += rhs; }
Vector2 operator-(Vector2 lhs, const Vector2 rhs) { return lhs -= rhs; }

bool operator==(const Vector2 lhs, const Vector2 rhs) {
  return lhs.x == rhs.x && lhs.y == rhs.y;
}

bool operator!=(const Vector2 lhs, const Vector2 rhs) { return !(lhs == rhs); }

struct Vector3 {
  union {
    struct {
      float x;
      float y;
      float z;
    };
    float data[3];
  };

  /**
   * Constructors.
   */
  inline Vector3();
  inline Vector3(float data[]);
  inline Vector3(float value);
  inline Vector3(float x, float y);
  inline Vector3(float x, float y, float z);

  /**
   * Constants for common vectors.
   */
  static inline Vector3 Zero();
  static inline Vector3 One();
  static inline Vector3 Right();
  static inline Vector3 Left();
  static inline Vector3 Up();
  static inline Vector3 Down();
  static inline Vector3 Forward();
  static inline Vector3 Backward();

  /**
   * Returns the angle between two vectors in radians.
   * @param a: The first vector.
   * @param b: The second vector.
   * @return: A scalar value.
   */
  static inline float Vector3::Angle(Vector3 a, Vector3 b) {
    float v =
        Vector3::Dot(a, b) / (Vector3::Magnitude(a) * Vector3::Magnitude(b));
    v = fmax(v, -1.0f);
    v = fmin(v, 1.0f);
    return acosf(v);
  }

  /**
   * Returns a vector with its magnitude clamped to maxLength.
   * @param vector: The target vector.
   * @param maxLength: The maximum length of the return vector.
   * @return: A new vector.
   */
  static inline Vector3 ClampMagnitude(Vector3 vector, float maxLength);

  /**
   * Retorna o componente de a na dire  o de b (proje  o escalar).
   * @param a: O vetor de destino.
   * @param b: O vetor que est  sendo comparado.
   * @return: Um valor escalar.
   */
  static inline float Component(Vector3 a, Vector3 b);

  /**
   * Retorna o produto vetorial de dois vetores.
   * @param lhs: O lado esquerdo da multiplica  o.
   * @param rhs: O lado direito da multiplica  o.
   * @return: Um novo vetor.
   */
  static inline Vector3 Cross(Vector3 lhs, Vector3 rhs);

  /**
   * Retorna o produto vetorial de dois vetores.
   * @param lhs: O lado esquerdo da multiplica  o.
   * @param rhs: O lado direito da multiplica  o.
   * @return: Um novo vetor.
   */
  static inline float Distance(const Vector3 &a, const Vector3 &b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dz = b.z - a.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
  }

  /**
   * Retorna o produto vetorial de dois vetores.
   * @param lhs: O lado esquerdo da multiplica  o.
   * @param rhs: O lado direito da multiplica  o.
   * @return: Um novo vetor.
   */
  static inline float SqrDistance(const Vector3 &a, const Vector3 &b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dz = b.z - a.z;
    return dx * dx + dy * dy + dz * dz;
  }

  /**
   * Retorna o produto vetorial de dois vetores.
   * @param lhs: O lado esquerdo da multiplica  o.
   * @param rhs: O lado direito da multiplica  o.
   * @return: Um novo vetor.
   */
  static inline float Dot(const Vector3 &lhs, const Vector3 &rhs) {
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
  }

  /**
   * Converte uma representa  o esf rica de um vetor em cartesiano
   * coordenadas.
   * Isso usa a conven  o ISO (raio r, inclina  o theta, azimute phi).
   * @param rad: A magnitude do vetor.
   * @param theta: O  ngulo no plano XY do eixo X.
   * @param phi: O  ngulo do eixo Z positivo para o vetor.
   * @return: Um novo vetor.
   */
  static inline Vector3 FromSpherical(float rad, float theta, float phi);

  /**
   * Returns a vector linearly interpolated between a and b, moving along
   * a straight line. The vector is clamped to never go beyond the end points.
   * @param a: The starting point.
   * @param b: The ending point.
   * @param t: The interpolation value [0-1].
   * @return: A new vector.
   */
  static inline Vector3 Lerp(Vector3 a, Vector3 b, float t);

  /**
   * Returns a vector linearly interpolated between a and b, moving along
   * a straight line.
   * @param a: The starting point.
   * @param b: The ending point.
   * @param t: The interpolation value [0-1] (no actual bounds).
   * @return: A new vector.
   */
  static inline Vector3 LerpUnclamped(Vector3 a, Vector3 b, float t);

  /**
   * Returns the magnitude of a vector.
   * @param v: The vector in question.
   * @return: A scalar value.
   */
  static inline float Magnitude(Vector3 v);

  // Normalizes the vector to have a magnitude of one.
  inline void Normalize() {
    float mag = Vector3::Magnitude(*this);
    if (mag != 0) {
      x /= mag;
      y /= mag;
      z /= mag;
    }
  }

  /**
   * Returns a vector made from the largest components of two other vectors.
   * @param a: The first vector.
   * @param b: The second vector.
   * @return: A new vector.
   */
  static inline Vector3 Max(Vector3 a, Vector3 b);

  /**
   * Returns a vector made from the smallest components of two other vectors.
   * @param a: The first vector.
   * @param b: The second vector.
   * @return: A new vector.
   */
  static inline Vector3 Min(Vector3 a, Vector3 b);

  /**
   * Returns a vector "maxDistanceDelta" units closer to the target. This
   * interpolation is in a straight line, and will not overshoot.
   * @param current: The current position.
   * @param target: The destination position.
   * @param maxDistanceDelta: The maximum distance to move.
   * @return: A new vector.
   */
  static inline Vector3 MoveTowards(Vector3 current, Vector3 target,
                                    float maxDistanceDelta);

  /**
   * Returns a new vector with magnitude of one.
   * @param v: The vector in question.
   * @return: A new vector.
   */
  static inline Vector3 Normalized(Vector3 v);

  /**
   * Returns an arbitrary vector orthogonal to the input.
   * This vector is not normalized.
   * @param v: The input vector.
   * @return: A new vector.
   */
  static inline Vector3 Orthogonal(Vector3 v);

  /**
   * Creates a new coordinate system out of the three vectors.
   * Normalizes "normal", normalizes "tangent" and makes it orthogonal to
   * "normal" and normalizes "binormal" and makes it orthogonal to both
   * "normal" and "tangent".
   * @param normal: A reference to the first axis vector.
   * @param tangent: A reference to the second axis vector.
   * @param binormal: A reference to the third axis vector.
   */
  static inline void OrthoNormalize(Vector3 &normal, Vector3 &tangent,
                                    Vector3 &binormal);

  /**
   * Returns the vector projection of a onto b.
   * @param a: The target vector.
   * @param b: The vector being projected onto.
   * @return: A new vector.
   */
  static inline Vector3 Project(Vector3 a, Vector3 b);

  /**
   * Returns a vector projected onto a plane orthogonal to "planeNormal".
   * This can be visualized as the shadow of the vector onto the plane, if
   * the light source were in the direction of the plane normal.
   * @param vector: The vector to project.
   * @param planeNormal: The normal of the plane onto which to project.
   * @param: A new vector.
   */
  static inline Vector3 ProjectOnPlane(Vector3 vector, Vector3 planeNormal);

  /**
   * Returns a vector reflected off the plane orthogonal to the normal.
   * The input vector is pointed inward, at the plane, and the return vector
   * is pointed outward from the plane, like a beam of light hitting and then
   * reflecting off a mirror.
   * @param vector: The vector traveling inward at the plane.
   * @param planeNormal: The normal of the plane off of which to reflect.
   * @return: A new vector pointing outward from the plane.
   */
  static inline Vector3 Reflect(Vector3 vector, Vector3 planeNormal);

  /**
   * Returns the vector rejection of a on b.
   * @param a: The target vector.
   * @param b: The vector being projected onto.
   * @return: A new vector.
   */
  static inline Vector3 Reject(Vector3 a, Vector3 b);

  /**
   * Rotates vector "current" towards vector "target" by "maxRadiansDelta".
   * This treats the vectors as directions and will linearly interpolate
   * between their magnitudes by "maxMagnitudeDelta". This function does not
   * overshoot. If a negative delta is supplied, it will rotate away from
   * "target" until it is pointing the opposite direction, but will not
   * overshoot that either.
   * @param current: The starting direction.
   * @param target: The destination direction.
   * @param maxRadiansDelta: The maximum number of radians to rotate.
   * @param maxMagnitudeDelta: The maximum delta for magnitude interpolation.
   * @return: A new vector.
   */
  static inline Vector3 RotateTowards(Vector3 current, Vector3 target,
                                      float maxRadiansDelta,
                                      float maxMagnitudeDelta);

  /**
   * Multiplies two vectors element-wise.
   * @param a: The lhs of the multiplication.
   * @param b: The rhs of the multiplication.
   * @return: A new vector.
   */
  static inline Vector3 Scale(Vector3 a, Vector3 b);

  /**
   * Returns a vector rotated towards b from a by the percent t.
   * Since interpolation is done spherically, the vector moves at a constant
   * angular velocity. This rotation is clamped to 0 <= t <= 1.
   * @param a: The starting direction.
   * @param b: The ending direction.
   * @param t: The interpolation value [0-1].
   */
  static inline Vector3 Slerp(Vector3 a, Vector3 b, float t);

  /**
   * Returns a vector rotated towards b from a by the percent t.
   * Since interpolation is done spherically, the vector moves at a constant
   * angular velocity. This rotation is unclamped.
   * @param a: The starting direction.
   * @param b: The ending direction.
   * @param t: The interpolation value [0-1].
   */
  static inline Vector3 SlerpUnclamped(Vector3 a, Vector3 b, float t);

  /**
   * Returns the squared magnitude of a vector.
   * This is useful when comparing relative lengths, where the exact length
   * is not important, and much time can be saved by not calculating the
   * square root.
   * @param v: The vector in question.
   * @return: A scalar value.
   */
  static inline float SqrMagnitude(Vector3 v);

  /**
   * Calculates the spherical coordinate space representation of a vector.
   * This uses the ISO convention (radius r, inclination theta, azimuth phi).
   * @param vector: The vector to convert.
   * @param rad: The magnitude of the vector.
   * @param theta: The angle in the XY plane from the X axis.
   * @param phi: The angle from the positive Z axis to the vector.
   */
  static inline void ToSpherical(Vector3 vector, float &rad, float &theta,
                                 float &phi);

  /**
   * Operator overloading.
   */
  inline struct Vector3 &operator+=(const float rhs);
  inline struct Vector3 &operator-=(const float rhs);
  inline struct Vector3 &operator*=(const float rhs);
  inline struct Vector3 &operator/=(const float rhs);
  inline struct Vector3 &operator+=(const Vector3 rhs);
  inline struct Vector3 &operator-=(const Vector3 rhs);
};

inline Vector3 operator-(Vector3 rhs);
inline Vector3 operator+(Vector3 lhs, const float rhs);
inline Vector3 operator-(Vector3 lhs, const float rhs);
inline Vector3 operator*(Vector3 lhs, const float rhs);
inline Vector3 operator/(Vector3 lhs, const float rhs);
inline Vector3 operator+(const float lhs, Vector3 rhs);
inline Vector3 operator-(const float lhs, Vector3 rhs);
inline Vector3 operator*(const float lhs, Vector3 rhs);
inline Vector3 operator/(const float lhs, Vector3 rhs);
inline Vector3 operator+(Vector3 lhs, const Vector3 rhs);
inline Vector3 operator-(Vector3 lhs, const Vector3 rhs);
inline bool operator==(const Vector3 lhs, const Vector3 rhs);
inline bool operator!=(const Vector3 lhs, const Vector3 rhs);

Vector3::Vector3() : x(0), y(0), z(0) {}
Vector3::Vector3(float data[]) : x(data[0]), y(data[1]), z(data[2]) {}
Vector3::Vector3(float value) : x(value), y(value), z(value) {}
Vector3::Vector3(float x, float y) : x(x), y(y), z(0) {}
Vector3::Vector3(float x, float y, float z) : x(x), y(y), z(z) {}

Vector3 Vector3::Zero() { return Vector3(0, 0, 0); }
Vector3 Vector3::One() { return Vector3(1, 1, 1); }
Vector3 Vector3::Right() { return Vector3(1, 0, 0); }
Vector3 Vector3::Left() { return Vector3(-1, 0, 0); }
Vector3 Vector3::Up() { return Vector3(0, 1, 0); }
Vector3 Vector3::Down() { return Vector3(0, -1, 0); }
Vector3 Vector3::Forward() { return Vector3(0, 0, 1); }
Vector3 Vector3::Backward() { return Vector3(0, 0, -1); }

static inline float Angle(const Vector3 &a, const Vector3 &b) {
  float dot = a.x * b.x + a.y * b.y + a.z * b.z;

  float magA = sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
  float magB = sqrtf(b.x * b.x + b.y * b.y + b.z * b.z);

  if (magA == 0.0f || magB == 0.0f)
    return 0.0f;

  float v = dot / (magA * magB);
  v = std::fmaxf(-1.0f, std::fminf(1.0f, v));
  return acosf(v);
}

Vector3 Vector3::ClampMagnitude(Vector3 vector, float maxLength) {
  float length = Magnitude(vector);
  if (length > maxLength)
    vector *= maxLength / length;
  return vector;
}

float Vector3::Component(Vector3 a, Vector3 b) {
  return Dot(a, b) / Magnitude(b);
}

Vector3 Vector3::Cross(Vector3 lhs, Vector3 rhs) {
  float x = lhs.y * rhs.z - lhs.z * rhs.y;
  float y = lhs.z * rhs.x - lhs.x * rhs.z;
  float z = lhs.x * rhs.y - lhs.y * rhs.x;
  return Vector3(x, y, z);
}

Vector3 Vector3::FromSpherical(float rad, float theta, float phi) {
  Vector3 v;
  v.x = rad * sin(theta) * cos(phi);
  v.y = rad * sin(theta) * sin(phi);
  v.z = rad * cos(theta);
  return v;
}

Vector3 Vector3::Lerp(Vector3 a, Vector3 b, float t) {
  if (t < 0)
    return a;
  else if (t > 1)
    return b;
  return LerpUnclamped(a, b, t);
}

Vector3 Vector3::LerpUnclamped(Vector3 a, Vector3 b, float t) {
  return (b - a) * t + a;
}

float Vector3::Magnitude(Vector3 v) { return sqrt(SqrMagnitude(v)); }

Vector3 Vector3::Max(Vector3 a, Vector3 b) {
  float x = a.x > b.x ? a.x : b.x;
  float y = a.y > b.y ? a.y : b.y;
  float z = a.z > b.z ? a.z : b.z;
  return Vector3(x, y, z);
}

Vector3 Vector3::Min(Vector3 a, Vector3 b) {
  float x = a.x > b.x ? b.x : a.x;
  float y = a.y > b.y ? b.y : a.y;
  float z = a.z > b.z ? b.z : a.z;
  return Vector3(x, y, z);
}

Vector3 Vector3::MoveTowards(Vector3 current, Vector3 target,
                             float maxDistanceDelta) {
  Vector3 d = target - current;
  float m = Magnitude(d);
  if (m < maxDistanceDelta || m == 0)
    return target;
  return current + (d * maxDistanceDelta / m);
}

Vector3 Vector3::Normalized(Vector3 v) {
  float mag = Magnitude(v);
  if (mag == 0)
    return Vector3::Zero();
  return v / mag;
}

Vector3 Vector3::Orthogonal(Vector3 v) {
  return v.z < v.x ? Vector3(v.y, -v.x, 0) : Vector3(0, -v.z, v.y);
}

void Vector3::OrthoNormalize(Vector3 &normal, Vector3 &tangent,
                             Vector3 &binormal) {
  normal = Normalized(normal);
  tangent = ProjectOnPlane(tangent, normal);
  tangent = Normalized(tangent);
  binormal = ProjectOnPlane(binormal, tangent);
  binormal = ProjectOnPlane(binormal, normal);
  binormal = Normalized(binormal);
}

Vector3 Vector3::Project(Vector3 a, Vector3 b) {
  float m = Magnitude(b);
  return Dot(a, b) / (m * m) * b;
}

Vector3 Vector3::ProjectOnPlane(Vector3 vector, Vector3 planeNormal) {
  return Reject(vector, planeNormal);
}

Vector3 Vector3::Reflect(Vector3 vector, Vector3 planeNormal) {
  return vector - 2 * Project(vector, planeNormal);
}

Vector3 Vector3::Reject(Vector3 a, Vector3 b) { return a - Project(a, b); }

Vector3 Vector3::RotateTowards(Vector3 current, Vector3 target,
                               float maxRadiansDelta, float maxMagnitudeDelta) {
  float magCur = Magnitude(current);
  float magTar = Magnitude(target);
  float newMag =
      magCur + maxMagnitudeDelta * ((magTar > magCur) - (magCur > magTar));
  newMag = fmin(newMag, fmax(magCur, magTar));
  newMag = fmax(newMag, fmin(magCur, magTar));

  float totalAngle = Angle(current, target) - maxRadiansDelta;
  if (totalAngle <= 0)
    return Normalized(target) * newMag;
  else if (totalAngle >= M_PI)
    return Normalized(-target) * newMag;

  Vector3 axis = Cross(current, target);
  float magAxis = Magnitude(axis);
  if (magAxis == 0)
    axis = Normalized(Cross(current, current + Vector3(3.95, 5.32, -4.24)));
  else
    axis /= magAxis;
  current = Normalized(current);
  Vector3 newVector = current * cos(maxRadiansDelta) +
                      Cross(axis, current) * sin(maxRadiansDelta);
  return newVector * newMag;
}

Vector3 Vector3::Scale(Vector3 a, Vector3 b) {
  return Vector3(a.x * b.x, a.y * b.y, a.z * b.z);
}

Vector3 Vector3::Slerp(Vector3 a, Vector3 b, float t) {
  if (t < 0)
    return a;
  else if (t > 1)
    return b;
  return SlerpUnclamped(a, b, t);
}

Vector3 Vector3::SlerpUnclamped(Vector3 a, Vector3 b, float t) {
  float magA = Magnitude(a);
  float magB = Magnitude(b);
  a /= magA;
  b /= magB;
  float dot = Dot(a, b);
  dot = fmax(dot, -1.0);
  dot = fmin(dot, 1.0);
  float theta = acos(dot) * t;
  Vector3 relativeVec = Normalized(b - a * dot);
  Vector3 newVec = a * cos(theta) + relativeVec * sin(theta);
  return newVec * (magA + (magB - magA) * t);
}

float Vector3::SqrMagnitude(Vector3 v) {
  return v.x * v.x + v.y * v.y + v.z * v.z;
}

void Vector3::ToSpherical(Vector3 vector, float &rad, float &theta,
                          float &phi) {
  rad = Magnitude(vector);
  float v = vector.z / rad;
  v = fmax(v, -1.0);
  v = fmin(v, 1.0);
  theta = acos(v);
  phi = atan2(vector.y, vector.x);
}

struct Vector3 &Vector3::operator+=(const float rhs) {
  x += rhs;
  y += rhs;
  z += rhs;
  return *this;
}

struct Vector3 &Vector3::operator-=(const float rhs) {
  x -= rhs;
  y -= rhs;
  z -= rhs;
  return *this;
}

struct Vector3 &Vector3::operator*=(const float rhs) {
  x *= rhs;
  y *= rhs;
  z *= rhs;
  return *this;
}

struct Vector3 &Vector3::operator/=(const float rhs) {
  x /= rhs;
  y /= rhs;
  z /= rhs;
  return *this;
}

struct Vector3 &Vector3::operator+=(const Vector3 rhs) {
  x += rhs.x;
  y += rhs.y;
  z += rhs.z;
  return *this;
}

struct Vector3 &Vector3::operator-=(const Vector3 rhs) {
  x -= rhs.x;
  y -= rhs.y;
  z -= rhs.z;
  return *this;
}

Vector3 operator-(Vector3 rhs) { return rhs * -1; }
Vector3 operator+(Vector3 lhs, const float rhs) { return lhs += rhs; }
Vector3 operator-(Vector3 lhs, const float rhs) { return lhs -= rhs; }
Vector3 operator*(Vector3 lhs, const float rhs) { return lhs *= rhs; }
Vector3 operator/(Vector3 lhs, const float rhs) { return lhs /= rhs; }
Vector3 operator+(const float lhs, Vector3 rhs) { return rhs += lhs; }
Vector3 operator-(const float lhs, Vector3 rhs) { return rhs -= lhs; }
Vector3 operator*(const float lhs, Vector3 rhs) { return rhs *= lhs; }
Vector3 operator/(const float lhs, Vector3 rhs) { return rhs /= lhs; }
Vector3 operator+(Vector3 lhs, const Vector3 rhs) { return lhs += rhs; }
Vector3 operator-(Vector3 lhs, const Vector3 rhs) { return lhs -= rhs; }

bool operator==(const Vector3 lhs, const Vector3 rhs) {
  return lhs.x == rhs.x && lhs.y == rhs.y && lhs.z == rhs.z;
}

bool operator!=(const Vector3 lhs, const Vector3 rhs) { return !(lhs == rhs); }

struct Quaternion {
  union {
    struct {
      float x;
      float y;
      float z;
      float w;
    };
    float data[4];
  };

  /**
   * Constructors.
   */
  inline Quaternion();
  inline Quaternion(float data[]);
  inline Quaternion(Vector3 vector, float scalar);
  inline Quaternion(float x, float y, float z, float w);

  /**
   * Constants for common quaternions.
   */
  static inline Quaternion Identity();

  /**
   * Returns the angle between two quaternions.
   * The quaternions must be normalized.
   * @param a: The first quaternion.
   * @param b: The second quaternion.
   * @return: A scalar value.
   */
  static inline float Angle(Quaternion a, Quaternion b);

  /**
   * Returns the conjugate of a quaternion.
   * @param rotation: The quaternion in question.
   * @return: A new quaternion.
   */
  static inline Quaternion Conjugate(Quaternion rotation);

  /**
   * Returns the dot product of two quaternions.
   * @param lhs: The left side of the multiplication.
   * @param rhs: The right side of the multiplication.
   * @return: A scalar value.
   */
  static inline float Dot(Quaternion lhs, Quaternion rhs);

  /**
   * Creates a new quaternion from the angle-axis representation of
   * a rotation.
   * @param angle: The rotation angle in radians.
   * @param axis: The vector about which the rotation occurs.
   * @return: A new quaternion.
   */
  static inline Quaternion FromAngleAxis(float angle, Vector3 axis);

  /**
   * Create a new quaternion from the euler angle representation of
   * a rotation. The z, x and y values represent rotations about those
   * axis in that respective order.
   * @param rotation: The x, y and z rotations.
   * @return: A new quaternion.
   */
  static inline Quaternion FromEuler(Vector3 rotation);

  /**
   * Create a new quaternion from the euler angle representation of
   * a rotation. The z, x and y values represent rotations about those
   * axis in that respective order.
   * @param x: The rotation about the x-axis in radians.
   * @param y: The rotation about the y-axis in radians.
   * @param z: The rotation about the z-axis in radians.
   * @return: A new quaternion.
   */
  static inline Quaternion FromEuler(float x, float y, float z);

  /**
   * Create a quaternion rotation which rotates "fromVector" to "toVector".
   * @param fromVector: The vector from which to start the rotation.
   * @param toVector: The vector at which to end the rotation.
   * @return: A new quaternion.
   */
  static inline Quaternion FromToRotation(Vector3 fromVector, Vector3 toVector);

  /**
   * Returns the inverse of a rotation.
   * @param rotation: The quaternion in question.
   * @return: A new quaternion.
   */
  static inline Quaternion Inverse(Quaternion rotation);

  /**
   * Interpolates between a and b by t, which is clamped to the range [0-1].
   * The result is normalized before being returned.
   * @param a: The starting rotation.
   * @param b: The ending rotation.
   * @return: A new quaternion.
   */
  static inline Quaternion Lerp(Quaternion a, Quaternion b, float t);

  /**
   * Interpolates between a and b by t. This normalizes the result when
   * complete.
   * @param a: The starting rotation.
   * @param b: The ending rotation.
   * @param t: The interpolation value.
   * @return: A new quaternion.
   */
  static inline Quaternion LerpUnclamped(Quaternion a, Quaternion b, float t);

  /**
   * Creates a rotation with the specified forward direction. This is the
   * same as calling LookRotation with (0, 1, 0) as the upwards vector.
   * The output is undefined for parallel vectors.
   * @param forward: The forward direction to look toward.
   * @return: A new quaternion.
   */
  static inline Quaternion LookRotation(Vector3 forward);

  /**
   * Creates a rotation with the specified forward and upwards directions.
   * The output is undefined for parallel vectors.
   * @param forward: The forward direction to look toward.
   * @param upwards: The direction to treat as up.
   * @return: A new quaternion.
   */
  static inline Quaternion LookRotation(Vector3 forward, Vector3 upwards);

  /**
   * Returns the norm of a quaternion.
   * @param rotation: The quaternion in question.
   * @return: A scalar value.
   */
  static inline float Norm(Quaternion rotation);

  /**
   * Returns a quaternion with identical rotation and a norm of one.
   * @param rotation: The quaternion in question.
   * @return: A new quaternion.
   */
  static inline Quaternion Normalized(Quaternion rotation);

  /**
   * Returns a new Quaternion created by rotating "from" towards "to" by
   * "maxRadiansDelta". This will not overshoot, and if a negative delta is
   * applied, it will rotate till completely opposite "to" and then stop.
   * @param from: The rotation at which to start.
   * @param to: The rotation at which to end.
   # @param maxRadiansDelta: The maximum number of radians to rotate.
   * @return: A new Quaternion.
   */
  static inline Quaternion RotateTowards(Quaternion from, Quaternion to,
                                         float maxRadiansDelta);

  /**
   * Returns a new quaternion interpolated between a and b, using spherical
   * linear interpolation. The variable t is clamped to the range [0-1]. The
   * resulting quaternion will be normalized.
   * @param a: The starting rotation.
   * @param b: The ending rotation.
   * @param t: The interpolation value.
   * @return: A new quaternion.
   */
  static inline Quaternion Slerp(Quaternion a, Quaternion b, float t);

  /**
   * Returns a new quaternion interpolated between a and b, using spherical
   * linear interpolation. The resulting quaternion will be normalized.
   * @param a: The starting rotation.
   * @param b: The ending rotation.
   * @param t: The interpolation value.
   * @return: A new quaternion.
   */
  static inline Quaternion SlerpUnclamped(Quaternion a, Quaternion b, float t);

  /**
   * Outputs the angle axis representation of the provided quaternion.
   * @param rotation: The input quaternion.
   * @param angle: The output angle.
   * @param axis: The output axis.
   */
  static inline void ToAngleAxis(Quaternion rotation, float &angle,
                                 Vector3 &axis);

  /**
   * Returns the Euler angle representation of a rotation. The resulting
   * vector contains the rotations about the z, x and y axis, in that order.
   * @param rotation: The quaternion to convert.
   * @return: A new vector.
   */
  static inline Vector3 ToEuler(Quaternion rotation);

  /**
   * Operator overloading.
   */
  inline struct Quaternion &operator+=(const float rhs);
  inline struct Quaternion &operator-=(const float rhs);
  inline struct Quaternion &operator*=(const float rhs);
  inline struct Quaternion &operator/=(const float rhs);
  inline struct Quaternion &operator+=(const Quaternion rhs);
  inline struct Quaternion &operator-=(const Quaternion rhs);
  inline struct Quaternion &operator*=(const Quaternion rhs);
};

inline Quaternion operator-(Quaternion rhs);
inline Quaternion operator+(Quaternion lhs, const float rhs);
inline Quaternion operator-(Quaternion lhs, const float rhs);
inline Quaternion operator*(Quaternion lhs, const float rhs);
inline Quaternion operator/(Quaternion lhs, const float rhs);
inline Quaternion operator+(const float lhs, Quaternion rhs);
inline Quaternion operator-(const float lhs, Quaternion rhs);
inline Quaternion operator*(const float lhs, Quaternion rhs);
inline Quaternion operator/(const float lhs, Quaternion rhs);
inline Quaternion operator+(Quaternion lhs, const Quaternion rhs);
inline Quaternion operator-(Quaternion lhs, const Quaternion rhs);
inline Quaternion operator*(Quaternion lhs, const Quaternion rhs);
inline Vector3 operator*(Quaternion lhs, const Vector3 rhs);
inline bool operator==(const Quaternion lhs, const Quaternion rhs);
inline bool operator!=(const Quaternion lhs, const Quaternion rhs);

Quaternion::Quaternion() : x(0), y(0), z(0), w(1) {}
Quaternion::Quaternion(float data[])
    : x(data[0]), y(data[1]), z(data[2]), w(data[3]) {}
Quaternion::Quaternion(Vector3 vector, float scalar)
    : x(vector.x), y(vector.y), z(vector.z), w(scalar) {}
Quaternion::Quaternion(float x, float y, float z, float w)
    : x(x), y(y), z(z), w(w) {}

Quaternion Quaternion::Identity() { return Quaternion(0, 0, 0, 1); }

float Quaternion::Angle(Quaternion a, Quaternion b) {
  float dot = Dot(a, b);
  return acos(fmin(fabs(dot), 1)) * 2;
}

Quaternion Quaternion::Conjugate(Quaternion rotation) {
  return Quaternion(-rotation.x, -rotation.y, -rotation.z, rotation.w);
}

float Quaternion::Dot(Quaternion lhs, Quaternion rhs) {
  return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z + lhs.w * rhs.w;
}

Quaternion Quaternion::FromAngleAxis(float angle, Vector3 axis) {
  Quaternion q;
  float m = sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
  float s = sin(angle / 2) / m;
  q.x = axis.x * s;
  q.y = axis.y * s;
  q.z = axis.z * s;
  q.w = cos(angle / 2);
  return q;
}

Quaternion Quaternion::FromEuler(Vector3 rotation) {
  return FromEuler(rotation.x, rotation.y, rotation.z);
}

Quaternion Quaternion::FromEuler(float x, float y, float z) {
  float cx = cos(x * 0.5);
  float cy = cos(y * 0.5);
  float cz = cos(z * 0.5);
  float sx = sin(x * 0.5);
  float sy = sin(y * 0.5);
  float sz = sin(z * 0.5);
  Quaternion q;
  q.x = cx * sy * sz + cy * cz * sx;
  q.y = cx * cz * sy - cy * sx * sz;
  q.z = cx * cy * sz - cz * sx * sy;
  q.w = sx * sy * sz + cx * cy * cz;
  return q;
}

Quaternion Quaternion::FromToRotation(Vector3 fromVector, Vector3 toVector) {
  float dot = Vector3::Dot(fromVector, toVector);
  float k =
      sqrt(Vector3::SqrMagnitude(fromVector) * Vector3::SqrMagnitude(toVector));
  if (fabs(dot / k + 1) < 0.00001) {
    Vector3 ortho = Vector3::Orthogonal(fromVector);
    return Quaternion(Vector3::Normalized(ortho), 0);
  }
  Vector3 cross = Vector3::Cross(fromVector, toVector);
  return Normalized(Quaternion(cross, dot + k));
}

Quaternion Quaternion::Inverse(Quaternion rotation) {
  float n = Norm(rotation);
  return Conjugate(rotation) / (n * n);
}

Quaternion Quaternion::Lerp(Quaternion a, Quaternion b, float t) {
  if (t < 0)
    return Normalized(a);
  else if (t > 1)
    return Normalized(b);
  return LerpUnclamped(a, b, t);
}

Quaternion Quaternion::LerpUnclamped(Quaternion a, Quaternion b, float t) {
  Quaternion quaternion;
  if (Dot(a, b) >= 0)
    quaternion = a * (1 - t) + b * t;
  else
    quaternion = a * (1 - t) - b * t;
  return Normalized(quaternion);
}

Quaternion Quaternion::LookRotation(Vector3 forward) {
  return LookRotation(forward, Vector3(0, 1, 0));
}

Quaternion Quaternion::LookRotation(Vector3 forward, Vector3 upwards) {
  // Normalize inputs
  forward = Vector3::Normalized(forward);
  upwards = Vector3::Normalized(upwards);
  // Don't allow zero vectors
  if (Vector3::SqrMagnitude(forward) < SMALL_float ||
      Vector3::SqrMagnitude(upwards) < SMALL_float)
    return Quaternion::Identity();
  // Handle alignment with up direction
  if (1 - fabs(Vector3::Dot(forward, upwards)) < SMALL_float)
    return FromToRotation(Vector3::Forward(), forward);
  // Get orthogonal vectors
  Vector3 right = Vector3::Normalized(Vector3::Cross(upwards, forward));
  upwards = Vector3::Cross(forward, right);
  // Calculate rotation
  Quaternion quaternion;
  float radicand = right.x + upwards.y + forward.z;
  if (radicand > 0) {
    quaternion.w = sqrt(1.0 + radicand) * 0.5;
    float recip = 1.0 / (4.0 * quaternion.w);
    quaternion.x = (upwards.z - forward.y) * recip;
    quaternion.y = (forward.x - right.x) * recip;
    quaternion.z = (right.y - upwards.x) * recip;
  } else if (right.x >= upwards.y && right.x >= forward.z) {
    quaternion.x = sqrt(1.0 + right.x - upwards.y - forward.z) * 0.5;
    float recip = 1.0 / (4.0 * quaternion.x);
    quaternion.w = (upwards.z - forward.y) * recip;
    quaternion.z = (forward.x + right.z) * recip;
    quaternion.y = (right.y + upwards.x) * recip;
  } else if (upwards.y > forward.z) {
    quaternion.y = sqrt(1.0 - right.x + upwards.y - forward.z) * 0.5;
    float recip = 1.0 / (4.0 * quaternion.y);
    quaternion.z = (upwards.z + forward.y) * recip;
    quaternion.w = (forward.x - right.z) * recip;
    quaternion.x = (right.y + upwards.x) * recip;
  } else {
    quaternion.z = sqrt(1.0 - right.x - upwards.y + forward.z) * 0.5;
    float recip = 1.0 / (4.0 * quaternion.z);
    quaternion.y = (upwards.z + forward.y) * recip;
    quaternion.x = (forward.x + right.z) * recip;
    quaternion.w = (right.y - upwards.x) * recip;
  }
  return quaternion;
}

float Quaternion::Norm(Quaternion rotation) {
  return sqrt(rotation.x * rotation.x + rotation.y * rotation.y +
              rotation.z * rotation.z + rotation.w * rotation.w);
}

Quaternion Quaternion::Normalized(Quaternion rotation) {
  return rotation / Norm(rotation);
}

Quaternion Quaternion::RotateTowards(Quaternion from, Quaternion to,
                                     float maxRadiansDelta) {
  float angle = Quaternion::Angle(from, to);
  if (angle == 0)
    return to;
  maxRadiansDelta = fmax(maxRadiansDelta, angle - M_PI);
  float t = fmin(1, maxRadiansDelta / angle);
  return Quaternion::SlerpUnclamped(from, to, t);
}

Quaternion Quaternion::Slerp(Quaternion a, Quaternion b, float t) {
  if (t < 0)
    return Normalized(a);
  else if (t > 1)
    return Normalized(b);
  return SlerpUnclamped(a, b, t);
}

Quaternion Quaternion::SlerpUnclamped(Quaternion a, Quaternion b, float t) {
  float n1;
  float n2;
  float n3 = Dot(a, b);
  bool flag = false;
  if (n3 < 0) {
    flag = true;
    n3 = -n3;
  }
  if (n3 > 0.999999) {
    n2 = 1 - t;
    n1 = flag ? -t : t;
  } else {
    float n4 = acos(n3);
    float n5 = 1 / sin(n4);
    n2 = sin((1 - t) * n4) * n5;
    n1 = flag ? -sin(t * n4) * n5 : sin(t * n4) * n5;
  }
  Quaternion quaternion;
  quaternion.x = (n2 * a.x) + (n1 * b.x);
  quaternion.y = (n2 * a.y) + (n1 * b.y);
  quaternion.z = (n2 * a.z) + (n1 * b.z);
  quaternion.w = (n2 * a.w) + (n1 * b.w);
  return Normalized(quaternion);
}

void Quaternion::ToAngleAxis(Quaternion rotation, float &angle, Vector3 &axis) {
  if (rotation.w > 1)
    rotation = Normalized(rotation);
  angle = 2 * acos(rotation.w);
  float s = sqrt(1 - rotation.w * rotation.w);
  if (s < 0.00001) {
    axis.x = 1;
    axis.y = 0;
    axis.z = 0;
  } else {
    axis.x = rotation.x / s;
    axis.y = rotation.y / s;
    axis.z = rotation.z / s;
  }
}

Vector3 Quaternion::ToEuler(Quaternion rotation) {
  float sqw = rotation.w * rotation.w;
  float sqx = rotation.x * rotation.x;
  float sqy = rotation.y * rotation.y;
  float sqz = rotation.z * rotation.z;
  // If normalized is one, otherwise is correction factor
  float unit = sqx + sqy + sqz + sqw;
  float test = rotation.x * rotation.w - rotation.y * rotation.z;
  Vector3 v;
  // Singularity at north pole
  if (test > 0.4995f * unit) {
    v.y = 2 * atan2(rotation.y, rotation.x);
    v.x = M_PI_2;
    v.z = 0;
    return v;
  }
  // Singularity at south pole
  if (test < -0.4995f * unit) {
    v.y = -2 * atan2(rotation.y, rotation.x);
    v.x = -M_PI_2;
    v.z = 0;
    return v;
  }
  // Yaw
  v.y = atan2(2 * rotation.w * rotation.y + 2 * rotation.z * rotation.x,
              1 - 2 * (rotation.x * rotation.x + rotation.y * rotation.y));
  // Pitch
  v.x = asin(2 * (rotation.w * rotation.x - rotation.y * rotation.z));
  // Roll
  v.z = atan2(2 * rotation.w * rotation.z + 2 * rotation.x * rotation.y,
              1 - 2 * (rotation.z * rotation.z + rotation.x * rotation.x));
  return v;
}

struct Quaternion &Quaternion::operator+=(const float rhs) {
  x += rhs;
  y += rhs;
  z += rhs;
  w += rhs;
  return *this;
}

struct Quaternion &Quaternion::operator-=(const float rhs) {
  x -= rhs;
  y -= rhs;
  z -= rhs;
  w -= rhs;
  return *this;
}

struct Quaternion &Quaternion::operator*=(const float rhs) {
  x *= rhs;
  y *= rhs;
  z *= rhs;
  w *= rhs;
  return *this;
}

struct Quaternion &Quaternion::operator/=(const float rhs) {
  x /= rhs;
  y /= rhs;
  z /= rhs;
  w /= rhs;
  return *this;
}

struct Quaternion &Quaternion::operator+=(const Quaternion rhs) {
  x += rhs.x;
  y += rhs.y;
  z += rhs.z;
  w += rhs.w;
  return *this;
}

struct Quaternion &Quaternion::operator-=(const Quaternion rhs) {
  x -= rhs.x;
  y -= rhs.y;
  z -= rhs.z;
  w -= rhs.w;
  return *this;
}

struct Quaternion &Quaternion::operator*=(const Quaternion rhs) {
  Quaternion q;
  q.w = w * rhs.w - x * rhs.x - y * rhs.y - z * rhs.z;
  q.x = x * rhs.w + w * rhs.x + y * rhs.z - z * rhs.y;
  q.y = w * rhs.y - x * rhs.z + y * rhs.w + z * rhs.x;
  q.z = w * rhs.z + x * rhs.y - y * rhs.x + z * rhs.w;
  *this = q;
  return *this;
}

Quaternion operator-(Quaternion rhs) { return rhs * -1; }
Quaternion operator+(Quaternion lhs, const float rhs) { return lhs += rhs; }
Quaternion operator-(Quaternion lhs, const float rhs) { return lhs -= rhs; }
Quaternion operator*(Quaternion lhs, const float rhs) { return lhs *= rhs; }
Quaternion operator/(Quaternion lhs, const float rhs) { return lhs /= rhs; }
Quaternion operator+(const float lhs, Quaternion rhs) { return rhs += lhs; }
Quaternion operator-(const float lhs, Quaternion rhs) { return rhs -= lhs; }
Quaternion operator*(const float lhs, Quaternion rhs) { return rhs *= lhs; }
Quaternion operator/(const float lhs, Quaternion rhs) { return rhs /= lhs; }
Quaternion operator+(Quaternion lhs, const Quaternion rhs) {
  return lhs += rhs;
}
Quaternion operator-(Quaternion lhs, const Quaternion rhs) {
  return lhs -= rhs;
}
Quaternion operator*(Quaternion lhs, const Quaternion rhs) {
  return lhs *= rhs;
}

Vector3 operator*(Quaternion lhs, const Vector3 rhs) {
  Vector3 u = Vector3(lhs.x, lhs.y, lhs.z);
  float s = lhs.w;
  return u * (Vector3::Dot(u, rhs) * 2) + rhs * (s * s - Vector3::Dot(u, u)) +
         Vector3::Cross(u, rhs) * (2.0 * s);
}

bool operator==(const Quaternion lhs, const Quaternion rhs) {
  return lhs.x == rhs.x && lhs.y == rhs.y && lhs.z == rhs.z && lhs.w == rhs.w;
}

bool operator!=(const Quaternion lhs, const Quaternion rhs) {
  return !(lhs == rhs);
}

struct MathZ {
  static float Abs(float value) { return value < 0.0f ? -value : value; }

  static Vector2 Abs(const Vector2 &v) { return Vector2(Abs(v.x), Abs(v.y)); }
};

struct Vector4 {
  float x, y, z, w;

  Vector4() : x(0), y(0), z(0), w(0) {}

  Vector4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

  void print() const {
    std::cout << "Vector4(" << x << ", " << y << ", " << z << ", " << w
              << ")\n";
  }
};

struct Matrix4x4 {
  float m00, m01, m02, m03;
  float m10, m11, m12, m13;
  float m20, m21, m22, m23;
  float m30, m31, m32, m33;

  Matrix4x4()
      : m00(0), m01(0), m02(0), m03(0), m10(0), m11(0), m12(0), m13(0), m20(0),
        m21(0), m22(0), m23(0), m30(0), m31(0), m32(0), m33(0) {}
};

static inline Matrix4x4 QuaternionToMatrix(const Quaternion &q) {
  Matrix4x4 m;
  float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
  float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
  float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;

  m.m00 = 1 - 2 * (yy + zz);
  m.m01 = 2 * (xy - wz);
  m.m02 = 2 * (xz + wy);
  m.m03 = 0;
  m.m10 = 2 * (xy + wz);
  m.m11 = 1 - 2 * (xx + zz);
  m.m12 = 2 * (yz - wx);
  m.m13 = 0;
  m.m20 = 2 * (xz - wy);
  m.m21 = 2 * (yz + wx);
  m.m22 = 1 - 2 * (xx + yy);
  m.m23 = 0;
  m.m30 = 0;
  m.m31 = 0;
  m.m32 = 0;
  m.m33 = 1;

  return m;
}

float GetCameraYaw(const Matrix4x4 &matrix) {
  float m20 = matrix.m20;  // fila 3, columna 1
  float m22 = matrix.m22;  // fila 3, columna 3
  return atan2f(m20, m22); // Devuelve yaw en radianes
}

inline bool ProjectWorldClip(const Matrix4x4 &viewMatrix, const Vector3 &pos,
                             int width, int height, ImVec2 &outPt,
                             float &outClipW) {
  outPt = ImVec2(-1.0f, -1.0f);
  outClipW = (pos.x * viewMatrix.m03) + (pos.y * viewMatrix.m13) +
             (pos.z * viewMatrix.m23) + viewMatrix.m33;
  if (!std::isfinite(outClipW) || outClipW < 0.15f)
    return false;

  float v9 = (pos.x * viewMatrix.m00) + (pos.y * viewMatrix.m10) +
             (pos.z * viewMatrix.m20) + viewMatrix.m30;
  float v10 = (pos.x * viewMatrix.m01) + (pos.y * viewMatrix.m11) +
              (pos.z * viewMatrix.m21) + viewMatrix.m31;
  float invW = 1.0f / outClipW;
  float halfW = static_cast<float>(width) * 0.5f;
  float halfH = static_cast<float>(height) * 0.5f;

  float sx = halfW + (halfW * v9) * invW;
  float sy = halfH - (halfH * v10) * invW;
  if (!std::isfinite(sx) || !std::isfinite(sy))
    return false;
  outPt = ImVec2(sx, sy);
  return true;
}

// Esta funci n convierte las coordenadas del mundo a las coordenadas de
// pantalla
inline Vector2 WorldToScreen(const Matrix4x4 &viewMatrix, const Vector3 &pos,
                             int width, int height) {
  Vector2 result(-1, -1);

  float v12 = (pos.x * viewMatrix.m03) + (pos.y * viewMatrix.m13) +
              (pos.z * viewMatrix.m23) + viewMatrix.m33;

  if (v12 >= 0.15f) {
    float v9 = (pos.x * viewMatrix.m00) + (pos.y * viewMatrix.m10) +
               (pos.z * viewMatrix.m20) + viewMatrix.m30;
    float v10 = (pos.x * viewMatrix.m01) + (pos.y * viewMatrix.m11) +
                (pos.z * viewMatrix.m21) + viewMatrix.m31;
    float invW = 1.0f / v12;
    float halfW = static_cast<float>(width) * 0.5f;
    float halfH = static_cast<float>(height) * 0.5f;

    result.x = halfW + (halfW * v9) * invW;
    result.y = halfH - (halfH * v10) * invW;
  }

  return result;
}

// Esta funci n convierte las coordenadas del mundo a las coordenadas de
// pantalla
inline ImVec2 WorldToScreenImVec2(const Matrix4x4 &viewMatrix,
                                  const Vector3 &pos, int width, int height) {
  Vector2 result = WorldToScreen(viewMatrix, pos, width, height);
  return ImVec2(result.x, result.y); // Convertir Vector2 a ImVec2
}

class AimBZ {
private:
  static constexpr float SMALL_FLOAT = 0.0000000001f;

public:
  static Quaternion GetRotationToLocation(const Vector3 &targetLocation,
                                          float y_bias, const Vector3 &myLoc) {
    Vector3 forwards = targetLocation + Vector3(0, y_bias, 0) - myLoc;
    Vector3 upwards(0, 1, 0);

    return LookRotation(forwards, upwards);
  }

private:
  static Quaternion LookRotation(Vector3 forwards, Vector3 upwards) {
    forwards = Normalized(forwards);
    upwards = Normalized(upwards);

    if (SqrMagnitude(forwards) < SMALL_FLOAT ||
        SqrMagnitude(upwards) < SMALL_FLOAT)
      return Quaternion::Identity();

    if (1 - std::abs(Vector3::Dot(forwards, upwards)) < SMALL_FLOAT)
      return FromToRotation(forwards, upwards);

    Vector3 right = Normalized(Vector3::Cross(upwards, forwards));
    upwards = Vector3::Cross(forwards, right);

    Quaternion quaternion;
    float radicand = right.x + upwards.y + forwards.z;

    if (radicand > 0) {
      quaternion.w = std::sqrt(1.0f + radicand) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.w);
      quaternion.x = (upwards.z - forwards.y) * recip;
      quaternion.y = (forwards.x - right.z) * recip;
      quaternion.z = (right.y - upwards.x) * recip;
    } else if (right.x >= upwards.y && right.x >= forwards.z) {
      quaternion.x = std::sqrt(1.0f + right.x - upwards.y - forwards.z) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.x);
      quaternion.w = (upwards.z - forwards.y) * recip;
      quaternion.z = (forwards.x + right.z) * recip;
      quaternion.y = (right.y + upwards.x) * recip;
    } else if (upwards.y > forwards.z) {
      quaternion.y = std::sqrt(1.0f - right.x + upwards.y - forwards.z) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.y);
      quaternion.z = (upwards.z + forwards.y) * recip;
      quaternion.w = (forwards.x - right.z) * recip;
      quaternion.x = (right.y + upwards.x) * recip;
    } else {
      quaternion.z = std::sqrt(1.0f - right.x - upwards.y + forwards.z) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.z);
      quaternion.y = (upwards.z + forwards.y) * recip;
      quaternion.x = (forwards.x + right.z) * recip;
      quaternion.w = (right.y - upwards.x) * recip;
    }
    return quaternion;
  }

  static Quaternion FromToRotation(const Vector3 &forwards,
                                   const Vector3 &upwards) {
    float dot = Vector3::Dot(forwards, upwards);
    float k = std::sqrt(SqrMagnitude(forwards) * SqrMagnitude(upwards));

    if (std::abs(dot / k + 1) < 0.00001) {
      Vector3 ortho = Orthogonal(forwards);
      return Quaternion(Normalized(ortho).x, Normalized(ortho).y,
                        Normalized(ortho).z, 0);
    }
    Vector3 cross = Vector3::Cross(forwards, upwards);
    return Normalized(Quaternion(cross.x, cross.y, cross.z, dot + k));
  }

  static Quaternion Normalized(const Quaternion &rotation) {
    float norm = Norm(rotation);
    return Quaternion(rotation.x / norm, rotation.y / norm, rotation.z / norm,
                      rotation.w / norm);
  }

  static float Norm(const Quaternion &rotation) {
    return std::sqrt(rotation.x * rotation.x + rotation.y * rotation.y +
                     rotation.z * rotation.z + rotation.w * rotation.w);
  }

  static Vector3 Orthogonal(const Vector3 &v) {
    return v.z < v.x ? Vector3(v.y, -v.x, 0) : Vector3(0, -v.z, v.y);
  }

  static Vector3 Normalized(const Vector3 &vector) {
    float mag = Magnitude(vector);

    if (mag == 0)
      return Vector3::Zero();
    return vector / mag;
  }

  static float Magnitude(const Vector3 &vector) {
    return std::sqrt(SqrMagnitude(vector));
  }

  static float SqrMagnitude(const Vector3 &v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
  }
};

class AimBZv2 {
private:
  static constexpr float SMALL_FLOAT = 0.0000000001f;

public:
  static Quaternion GetRotationToLocation(const Vector3 &targetLocation,
                                          float y_bias, const Vector3 &myLoc) {
    Vector3 direction = targetLocation - myLoc;
    direction.y += y_bias; // Aplica el sesgo en Y si es necesario
    direction = Normalized(direction);

    Vector3 upwards(0, 1, 0);

    return LookRotation(direction, upwards);
  }

  // Mueve la funci n Normalized a la secci n public para que sea accesible
  static Vector3 Normalized(const Vector3 &vector) {
    float mag = Magnitude(vector);
    return (mag == 0) ? Vector3::Zero() : vector / mag;
  }

private:
  static Quaternion LookRotation(Vector3 direction, Vector3 upwards) {
    direction = Normalized(direction);
    upwards = Normalized(upwards);

    if (SqrMagnitude(direction) < SMALL_FLOAT ||
        SqrMagnitude(upwards) < SMALL_FLOAT)
      return Quaternion::Identity();

    if (1 - std::abs(Vector3::Dot(direction, upwards)) < SMALL_FLOAT)
      return FromToRotation(direction, upwards);

    Vector3 right = Normalized(Vector3::Cross(upwards, direction));
    upwards = Vector3::Cross(direction, right);

    Quaternion quaternion;
    float radicand = right.x + upwards.y + direction.z;

    if (radicand > 0) {
      quaternion.w = std::sqrt(1.0f + radicand) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.w);
      quaternion.x = (upwards.z - direction.y) * recip;
      quaternion.y = (direction.x - right.z) * recip;
      quaternion.z = (right.y - upwards.x) * recip;
    } else if (right.x >= upwards.y && right.x >= direction.z) {
      quaternion.x = std::sqrt(1.0f + right.x - upwards.y - direction.z) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.x);
      quaternion.w = (upwards.z - direction.y) * recip;
      quaternion.z = (direction.x + right.z) * recip;
      quaternion.y = (right.y + upwards.x) * recip;
    } else if (upwards.y > direction.z) {
      quaternion.y = std::sqrt(1.0f - right.x + upwards.y - direction.z) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.y);
      quaternion.z = (upwards.z + direction.y) * recip;
      quaternion.w = (direction.x - right.z) * recip;
      quaternion.x = (right.y + upwards.x) * recip;
    } else {
      quaternion.z = std::sqrt(1.0f - right.x - upwards.y + direction.z) * 0.5f;
      float recip = 1.0f / (4.0f * quaternion.z);
      quaternion.y = (upwards.z + direction.y) * recip;
      quaternion.x = (direction.x + right.z) * recip;
      quaternion.w = (right.y - upwards.x) * recip;
    }
    return quaternion;
  }

  static Quaternion FromToRotation(const Vector3 &from, const Vector3 &to) {
    float dot = Vector3::Dot(from, to);
    float k = std::sqrt(SqrMagnitude(from) * SqrMagnitude(to));

    if (std::abs(dot / k + 1) < SMALL_FLOAT) {
      Vector3 ortho = Orthogonal(from);
      return Quaternion(Normalized(ortho).x, Normalized(ortho).y,
                        Normalized(ortho).z, 0);
    }
    Vector3 cross = Vector3::Cross(from, to);
    return Normalized(Quaternion(cross.x, cross.y, cross.z, dot + k));
  }

  static Quaternion Normalized(const Quaternion &rotation) {
    float norm = Norm(rotation);
    return Quaternion(rotation.x / norm, rotation.y / norm, rotation.z / norm,
                      rotation.w / norm);
  }

  static float Norm(const Quaternion &rotation) {
    return std::sqrt(rotation.x * rotation.x + rotation.y * rotation.y +
                     rotation.z * rotation.z + rotation.w * rotation.w);
  }

  static Vector3 Orthogonal(const Vector3 &v) {
    return v.z < v.x ? Vector3(v.y, -v.x, 0) : Vector3(0, -v.z, v.y);
  }

  static float Magnitude(const Vector3 &vector) {
    return std::sqrt(SqrMagnitude(vector));
  }

  static float SqrMagnitude(const Vector3 &v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
  }
};

// Definición del enum para los estados de la partida
enum MatchStatusEnum {
  MATCH_NOT_STARTED = 0,
  MATCH_RUNNING = 1,
  MATCH_PAUSED = 2,
  MATCH_ENDED = 3
};

// Proccess
DWORD GetProcZ(const char *processName) {
  DWORD processID = 0;
  HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnapshot != INVALID_HANDLE_VALUE) {
    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);
    if (Process32First(hSnapshot, &pe32)) {
      do {
        if (strcmp(pe32.szExeFile, processName) == 0) {
          processID = pe32.th32ProcessID;
          break;
        }
      } while (Process32Next(hSnapshot, &pe32));
    }
    CloseHandle(hSnapshot);
  }
  return processID;
}

bool CheckProcessInstancesZ(const char *processName, int &count) {
  HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnapshot == INVALID_HANDLE_VALUE) {
    return false;
  }

  PROCESSENTRY32 pe32;
  pe32.dwSize = sizeof(PROCESSENTRY32);

  if (Process32First(hSnapshot, &pe32)) {
    do {
      if (pe32.szExeFile == processName) {
        count++;
      }
    } while (Process32Next(hSnapshot, &pe32));
  }

  CloseHandle(hSnapshot);
  return true;
}

bool KillProcZ(DWORD processID) {
  HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, processID);
  if (hProcess == NULL) {
    return false;
  }
  bool result = TerminateProcess(hProcess, 0);
  CloseHandle(hProcess);
  return result;
}

bool IsProcRunZ(const char *processName, DWORD &processID) {
  bool isRunning = false;
  processID = 0;
  HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnapshot == INVALID_HANDLE_VALUE) {
    return false;
  }
  PROCESSENTRY32 pe32;
  pe32.dwSize = sizeof(PROCESSENTRY32);

  if (Process32First(hSnapshot, &pe32)) {
    do {
      if (strcmp(pe32.szExeFile, processName) == 0) {
        isRunning = true;
        processID = pe32.th32ProcessID;
        break;
      }
    } while (Process32Next(hSnapshot, &pe32));
  }
  CloseHandle(hSnapshot);

  return isRunning;
}

bool ForgeKillProcZ(DWORD processID) {
  HWND hwnd = NULL;
  DWORD dwPID = 0;
  do {
    hwnd = FindWindowEx(NULL, hwnd, NULL, NULL);
    GetWindowThreadProcessId(hwnd, &dwPID);
  } while (dwPID != processID && hwnd != NULL);

  if (hwnd != NULL) {
    PostMessage(hwnd, WM_CLOSE, 0, 0);
    return true;
  }
  return false;
}

static auto lastCleanTime = std::chrono::steady_clock::now();
std::mutex cacheMutex; // Protección para acceso concurrente al caché
std::atomic<bool> runningxd2(true);

// Estructura de caché optimizada
struct zCacheT {
  uintptr_t page = 0;
  uintptr_t phys = 0;
  uint32_t gen = 0;
};

static constexpr size_t kL2PageSlots = 8192; // Potencia de 2 (~192 KB fija, sin heap churn)
static zCacheT g_l2Pages[kL2PageSlots]{};
static SRWLOCK g_l2PageLock = SRWLOCK_INIT;
inline std::atomic<uint32_t> g_cacheGenZ{1};

inline void ClearEspCacheZ() {
  g_cacheGenZ.fetch_add(1, std::memory_order_relaxed);
}
std::unordered_map<uintptr_t, Vector3> enemiesSunk;
std::unordered_set<uintptr_t> enemiesAlreadySunk;
const auto zTimeMs = std::chrono::milliseconds(300);

enum class AimKey {
  RightMouseButton,
  LeftMouseButton,
  MiddleMouseButton,
  ShiftKey,
  ControlKey,
  AltKey
};

AimKey selectedKey = AimKey::LeftMouseButton;
MatchStatusEnum currentMatchStatus = MATCH_NOT_STARTED;

struct BonePositions {
  // Parte superior
  Vector3 Cabeza, Columna, Raiz, Cadera;

  // Brazos
  Vector3 HombroIzquierdo, HombroDerecho;
  Vector3 CodoIzquierdo, CodoDerecho;
  Vector3 MuñecaIzquierda, MuñecaDerecha;
  Vector3 ManoIzquierda, ManoDerecha;

  // Piernas
  Vector3 PantorrillaIzquierda, PantorrillaDerecha;
  Vector3 PieIzquierdo, PieDerecho;
};

BonePositions bonePositions;

// Variables globales optimizadas
void *vmPtr = nullptr;
void *pVMAddr = nullptr;
void *cpuAddr = nullptr;
int zCacheSize = 5000; // Reducido para gama baja

// Tipos de funciones optimizadas
typedef int(__cdecl *PGMPhysReadFunc)(void *, uintptr_t, void *, size_t);
typedef int(__cdecl *PGMPhysSimpleWriteGCPhysFunc)(void *, uintptr_t, void *,
                                                   size_t);
typedef int(__cdecl *PGMPhysGCPtr2GCPhysFunc)(void *, uintptr_t, uintptr_t *);
typedef void *(__cdecl *VMMGetCpuByIdFunc)(void *, int);

// Funciones originales
PGMPhysReadFunc ogPhysRead = nullptr;
VMMGetCpuByIdFunc ogCPU = nullptr;
PGMPhysGCPtr2GCPhysFunc ogCast = nullptr;
PGMPhysSimpleWriteGCPhysFunc ogWrite = nullptr;

// Función de escritura optimizada
size_t WriteCallback(void *contents, size_t size, size_t nmemb,
                     std::string *buffer) {
  size_t total = size * nmemb;
  buffer->append((char *)contents, total);
  return total;
}

// Hooks optimizados
int __cdecl HookedPGMPhysRead(void *pVM, uintptr_t GCPhys, void *pvBuf,
                              size_t cbRead) {
  if (!vmPtr)
    vmPtr = pVM;
  return ogPhysRead(pVM, GCPhys, pvBuf, cbRead);
}

int zHookWrite(void *pVM, uintptr_t GCPhys, void *pvBuf, size_t cbRead) {
  return ogWrite(pVM, GCPhys, pvBuf, cbRead);
}

int zHookRead(void *pVM, uintptr_t GCPhys, void *pvBuf, size_t cbRead) {
  return ogPhysRead(pVM, GCPhys, pvBuf, cbRead);
}

void *CPU(void *pVM, int cpuId) { return ogCPU(pVM, cpuId); }

int Cast(void *pVCpu, uintptr_t address, uintptr_t *physAddress) {
  return ogCast(pVCpu, address, physAddress);
}

void InitializeZ(void *pVM) {
  pVMAddr = pVM;
  cpuAddr = CPU(pVM, 0);
}

static int g_lastGameCpuIdx = 0;
extern uintptr_t Il2Cpp;
extern uintptr_t InitBase;
extern uintptr_t StaticClass;
static std::string g_activeAdbDevice = "";
static std::atomic<uintptr_t> g_diagGf{0};
static std::atomic<uintptr_t> g_diagSf{0};
static std::atomic<int> g_diagElf{0};

inline bool ValidateIl2CppCandidateInVmm(uintptr_t candBase, int &outCpuIdx,
                                         uintptr_t &outGf, uintptr_t &outSf,
                                         bool &outElfOk) {
  outCpuIdx = -1;
  outGf = 0;
  outSf = 0;
  outElfOk = false;
  if (!pVMAddr || !ogCPU || !ogCast || !ogPhysRead || candBase < 0x10000ULL)
    return false;

  for (int i = 0; i < 16; ++i) {
    void *cpu = ogCPU(pVMAddr, i);
    if (reinterpret_cast<uintptr_t>(cpu) <= 0x10000ULL)
      continue;
    uintptr_t p = 0;
    uintptr_t gf = 0;
    if (ogCast(cpu, candBase + InitBase, &p) == 0 &&
        ogPhysRead(pVMAddr, p, &gf, sizeof(gf)) == 0 && gf != 0) {
      outGf = gf;
      if (gf >= 0x10000000ULL && gf <= 0x00007FFFFFFFFFFFULL) {
        uintptr_t p2 = 0;
        uintptr_t sf = 0;
        if (ogCast(cpu, gf + StaticClass, &p2) == 0 &&
            ogPhysRead(pVMAddr, p2, &sf, sizeof(sf)) == 0 && sf != 0) {
          outSf = sf;
          if (sf >= 0x10000000ULL && sf <= 0x00007FFFFFFFFFFFULL) {
            outCpuIdx = i;
            outElfOk = true;
            return true;
          }
        }
      }
    }
    uintptr_t pElf = 0;
    uint32_t magic = 0;
    if (ogCast(cpu, candBase, &pElf) == 0 &&
        ogPhysRead(pVMAddr, pElf, &magic, sizeof(magic)) == 0 &&
        magic == 0x464C457F) {
      outElfOk = true;
      if (outCpuIdx < 0)
        outCpuIdx = i;
    }
  }
  return false;
}

inline bool IsCpuInTargetGame(void *cpu) {
  if (!cpu || !pVMAddr || !ogCast || !ogPhysRead || Il2Cpp == 0)
    return false;

  uintptr_t p = 0;
  uintptr_t gf = 0;
  if (ogCast(cpu, Il2Cpp + InitBase, &p) == 0 &&
      ogPhysRead(pVMAddr, p, &gf, sizeof(gf)) == 0 && gf >= 0x10000000ULL &&
      gf <= 0x00007FFFFFFFFFFFULL) {
    g_diagGf.store(gf, std::memory_order_relaxed);
    uintptr_t p2 = 0;
    uintptr_t sf = 0;
    if (ogCast(cpu, gf + StaticClass, &p2) == 0 &&
        ogPhysRead(pVMAddr, p2, &sf, sizeof(sf)) == 0 &&
        sf >= 0x10000000ULL && sf <= 0x00007FFFFFFFFFFFULL) {
      g_diagSf.store(sf, std::memory_order_relaxed);
      g_diagElf.store(1, std::memory_order_relaxed);
      return true;
    }
    g_diagSf.store(sf, std::memory_order_relaxed);
    return false;
  }

  if (gf == 0 && ogCast(cpu, Il2Cpp, &p) == 0) {
    uint32_t magic = 0;
    if (ogPhysRead(pVMAddr, p, &magic, sizeof(magic)) == 0 &&
        magic == 0x464C457F) {
      g_diagElf.store(1, std::memory_order_relaxed);
      return true;
    }
  }
  return false;
}

inline void *FindVerifiedGameCpu() {
  if (!pVMAddr || !ogCPU)
    return nullptr;

  void *lastCpu = ogCPU(pVMAddr, g_lastGameCpuIdx);
  if (IsCpuInTargetGame(lastCpu)) {
    return lastCpu;
  }

  for (int i = 0; i < 16; ++i) {
    if (i == g_lastGameCpuIdx)
      continue;
    void *cpu = ogCPU(pVMAddr, i);
    if (reinterpret_cast<uintptr_t>(cpu) <= 0x10000ULL)
      continue;
    if (IsCpuInTargetGame(cpu)) {
      g_lastGameCpuIdx = i;
      return cpu;
    }
  }
  return nullptr;
}

// Traduccion por pagina 4KB optimizada: L1 TLB por hilo + tabla fija L2 (sin
// expiraciones cada 1.5s ni Clear() masivo).
inline bool ConvertZ(uintptr_t address, uintptr_t &phys) {
  if (address < 0x10000 || !pVMAddr || !ogCPU || !ogCast)
    return false;

  const uintptr_t page = address & ~static_cast<uintptr_t>(0xFFF);
  const uintptr_t pageOffset = address & static_cast<uintptr_t>(0xFFF);
  const uint32_t curGen = g_cacheGenZ.load(std::memory_order_relaxed);

  struct FastTlbSlot {
    uintptr_t page = 0;
    uintptr_t phys = 0;
    uint32_t gen = 0;
  };
  thread_local FastTlbSlot tl_tlb[256];
  FastTlbSlot &slot = tl_tlb[(page >> 12) & 255u];
  if (slot.gen == curGen && slot.page == page) {
    phys = slot.phys + pageOffset;
    return true;
  }

  const size_t l2Idx = static_cast<size_t>((page >> 12) & (kL2PageSlots - 1));
  {
    AcquireSRWLockShared(&g_l2PageLock);
    const zCacheT &l2 = g_l2Pages[l2Idx];
    const bool hit = (l2.gen == curGen && l2.page == page);
    const uintptr_t hitPhys = l2.phys;
    ReleaseSRWLockShared(&g_l2PageLock);
    if (hit) {
      slot = {page, hitPhys, curGen};
      phys = hitPhys + pageOffset;
      return true;
    }
  }

  thread_local void *tl_gameCpu = nullptr;
  uintptr_t newPagePhys = 0;
  bool translated = false;

  if (tl_gameCpu && IsCpuInTargetGame(tl_gameCpu)) {
    if (ogCast(tl_gameCpu, page, &newPagePhys) == 0 && newPagePhys != 0) {
      translated = true;
    }
  } else {
    void *gameCpu = FindVerifiedGameCpu();
    if (gameCpu) {
      tl_gameCpu = gameCpu;
      if (ogCast(gameCpu, page, &newPagePhys) == 0 && newPagePhys != 0) {
        translated = true;
      }
    } else {
      tl_gameCpu = nullptr;
    }
  }

  if (translated) {
    AcquireSRWLockExclusive(&g_l2PageLock);
    g_l2Pages[l2Idx] = {page, newPagePhys, curGen};
    ReleaseSRWLockExclusive(&g_l2PageLock);
    slot = {page, newPagePhys, curGen};
    phys = newPagePhys + pageOffset;
    return true;
  }

  return false;
}

inline bool ReadBytesZ(uintptr_t address, void *outBuf, size_t totalBytes) {
  if (!outBuf || totalBytes == 0)
    return false;
  size_t pageAvail0 = 0x1000 - (address & 0xFFF);
  if (totalBytes <= pageAvail0) {
    uintptr_t physAddress = 0;
    return ConvertZ(address, physAddress) &&
           zHookRead(pVMAddr, physAddress, outBuf, totalBytes) == 0;
  }

  uint8_t *dst = reinterpret_cast<uint8_t *>(outBuf);
  size_t remaining = totalBytes;
  uintptr_t cur = address;

  while (remaining > 0) {
    size_t pageAvail = 0x1000 - (cur & 0xFFF);
    size_t chunk = (remaining < pageAvail) ? remaining : pageAvail;
    uintptr_t physAddress = 0;
    if (!ConvertZ(cur, physAddress))
      return false;
    if (zHookRead(pVMAddr, physAddress, dst, chunk) != 0)
      return false;
    dst += chunk;
    cur += chunk;
    remaining -= chunk;
  }
  return true;
}

inline bool WriteBytesZ(uintptr_t address, const void *inBuf,
                        size_t totalBytes) {
  if (!inBuf || totalBytes == 0)
    return false;
  size_t pageAvail0 = 0x1000 - (address & 0xFFF);
  if (totalBytes <= pageAvail0) {
    uintptr_t physAddress = 0;
    return ConvertZ(address, physAddress) &&
           zHookWrite(pVMAddr, physAddress, const_cast<void *>(inBuf),
                      totalBytes) == 0;
  }

  const uint8_t *src = reinterpret_cast<const uint8_t *>(inBuf);
  size_t remaining = totalBytes;
  uintptr_t cur = address;

  while (remaining > 0) {
    size_t pageAvail = 0x1000 - (cur & 0xFFF);
    size_t chunk = (remaining < pageAvail) ? remaining : pageAvail;
    uintptr_t physAddress = 0;
    if (!ConvertZ(cur, physAddress))
      return false;
    if (zHookWrite(pVMAddr, physAddress, const_cast<uint8_t *>(src), chunk) !=
        0)
      return false;
    src += chunk;
    cur += chunk;
    remaining -= chunk;
  }
  return true;
}

// Lectura optimizada
template <typename T> bool ReadZ(uintptr_t address, T &data) {
  return ReadBytesZ(address, &data, sizeof(T));
}

// Lectura de arrays optimizada
template <typename T>
bool ReadArrayZ(uintptr_t address, std::vector<T> &array) {
  if (array.empty())
    return true;
  return ReadBytesZ(address, array.data(), sizeof(T) * array.size());
}

template <typename T>
bool ReadArrayZ2(uintptr_t address, std::vector<T> &array) {
  if (array.empty())
    return true;
  return ReadBytesZ(address, array.data(), sizeof(T) * array.size());
}

// Conversión de wstring a string optimizada
std::string WideStringToString(const std::wstring &wideString) {
  if (wideString.empty()) {
    return std::string();
  }

  int sizeNeeded =
      WideCharToMultiByte(CP_UTF8, 0, wideString.c_str(),
                          (int)wideString.length(), NULL, 0, NULL, NULL);

  std::string result(sizeNeeded, 0);

  WideCharToMultiByte(CP_UTF8, 0, wideString.c_str(), (int)wideString.length(),
                      &result[0], sizeNeeded, NULL, NULL);

  return result;
}

// Lectura de strings optimizada
std::string ReadStringZ2(uintptr_t address, int size, bool unicode = true) {
  std::vector<uint8_t> stringBytes(size);

  bool read = ReadArrayZ2(address, stringBytes);

  if (!read)
    return "";

  std::string readString;
  if (unicode) {

    std::wstring wideString(reinterpret_cast<wchar_t *>(stringBytes.data()),
                            size / 2);
    readString = WideStringToString(wideString);
  } else {

    readString = std::string(stringBytes.begin(), stringBytes.end());
  }

  auto nullTerminator = readString.find('\0');
  if (nullTerminator != std::string::npos)
    readString = readString.substr(0, nullTerminator);

  return readString;
}

// Escritura optimizada
template <typename T> void WriteZ(uintptr_t address, const T &value) {
  WriteBytesZ(address, &value, sizeof(T));
}

// Estructuras de datos optimizadas
struct TMatrix {
  Vector4 position;
  Quaternion rotation;
  Vector4 scale;
};

struct ShieldData {
  float escudoPorcentaje;
  std::string escudoStr;
};

struct HealthData {
  float vidaPorcentaje;
  std::string vidaStr;
};

struct BoxData {
  ImVec2 topLeft;
  ImVec2 bottomRight;
};
static uint32_t g_tfMatOff = 0x38;
static uint32_t g_tfIdxOff = 0x40;
static uint32_t g_hlListOff = 0x18;
static uint32_t g_hlIndicesOff = 0x20;
static bool g_tfProbed = false;
static int g_tfFailStep = 0;
static uintptr_t g_tfLastObj = 0;
uintptr_t Weapon = 0;
uintptr_t isFiringOffset = 0;

inline bool IsValidGuestPtrZ(uintptr_t ptr) {
  return ptr >= 0x10000000ULL && ptr <= 0x00007FFFFFFFFFFFULL &&
         (ptr & 3u) == 0u;
}

template <typename V, size_t CapPow2> struct FixedAddrGenMap {
  struct Slot {
    uintptr_t key = 0;
    V val{};
    uint32_t gen = 0;
  };
  Slot slots[CapPow2]{};
  uint32_t curGen = 1;

  static inline size_t hashAddr(uintptr_t a) {
    uint64_t x = static_cast<uint64_t>(a);
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    return static_cast<size_t>(x) & (CapPow2 - 1);
  }

  void clearFast() {
    if (++curGen == 0) {
      for (size_t i = 0; i < CapPow2; ++i)
        slots[i].gen = 0;
      curGen = 1;
    }
  }

  bool find(uintptr_t key, V &out) const {
    const size_t base = hashAddr(key);
    for (size_t p = 0; p < 8; ++p) {
      const Slot &s = slots[(base + p) & (CapPow2 - 1)];
      if (s.gen != curGen)
        return false;
      if (s.key == key) {
        out = s.val;
        return true;
      }
    }
    return false;
  }

  void emplace(uintptr_t key, const V &val) {
    const size_t base = hashAddr(key);
    for (size_t p = 0; p < 8; ++p) {
      Slot &s = slots[(base + p) & (CapPow2 - 1)];
      if (s.gen != curGen || s.key == key) {
        s.key = key;
        s.val = val;
        s.gen = curGen;
        return;
      }
    }
    Slot &ev = slots[base];
    ev.key = key;
    ev.val = val;
    ev.gen = curGen;
  }
};

struct EspFrameTransformCache {
  bool active = false;
  FixedAddrGenMap<Vector3, 1024> tfObjPos;
  FixedAddrGenMap<TMatrix, 2048> tMatrixByAddr;
  FixedAddrGenMap<int32_t, 2048> parentIdxByAddr;
  void begin() {
    active = true;
    tfObjPos.clearFast();
    tMatrixByAddr.clearFast();
    parentIdxByAddr.clearFast();
  }
  void invalidate() {
    tfObjPos.clearFast();
    tMatrixByAddr.clearFast();
    parentIdxByAddr.clearFast();
  }
};
inline thread_local EspFrameTransformCache g_espTfCache;

inline void BeginEspFrameCache() { g_espTfCache.begin(); }
inline void InvalidateEspFrameCache() { g_espTfCache.invalidate(); }

inline bool ReadTMatrixCached(uintptr_t addr, TMatrix &outMat) {
  if (g_espTfCache.active && g_espTfCache.tMatrixByAddr.find(addr, outMat))
    return true;
  if (!ReadZ(addr, outMat))
    return false;
  if (g_espTfCache.active)
    g_espTfCache.tMatrixByAddr.emplace(addr, outMat);
  return true;
}

inline bool ReadParentIndexCached(uintptr_t addr, int32_t &outIdx) {
  if (g_espTfCache.active && g_espTfCache.parentIdxByAddr.find(addr, outIdx))
    return true;
  if (!ReadZ(addr, outIdx))
    return false;
  if (g_espTfCache.active)
    g_espTfCache.parentIdxByAddr.emplace(addr, outIdx);
  return true;
}

bool GetPositionWithOffsets(uintptr_t transformObjValue, Vector3 &pos,
                            uint32_t matOff, uint32_t idxOff, uint32_t listOff,
                            uint32_t indicesOff, bool validateQuat = false) {
  pos = Vector3::Zero();

  if (!validateQuat && g_espTfCache.active &&
      g_espTfCache.tfObjPos.find(transformObjValue, pos)) {
    g_tfFailStep = 0;
    return true;
  }

  int32_t indexValue = -1;
  uintptr_t matrixValue = 0;
  if (idxOff >= matOff && (idxOff - matOff) <= 0x20u) {
    uint8_t tfPair[0x30] = {};
    const uint32_t span = (idxOff - matOff) + sizeof(int32_t);
    if (!ReadBytesZ(transformObjValue + matOff, tfPair, span)) {
      g_tfFailStep = 2;
      return false;
    }
    memcpy(&matrixValue, tfPair, sizeof(uintptr_t));
    memcpy(&indexValue, tfPair + (idxOff - matOff), sizeof(int32_t));
  } else {
    if (!ReadZ(transformObjValue + idxOff, indexValue)) {
      g_tfFailStep = 2;
      return false;
    }
    if (!ReadZ(transformObjValue + matOff, matrixValue)) {
      g_tfFailStep = 3;
      return false;
    }
  }

  if (indexValue < 0 || indexValue >= 4096) {
    g_tfFailStep = 2;
    return false;
  }
  if (!IsValidGuestPtrZ(matrixValue)) {
    g_tfFailStep = 3;
    return false;
  }

  uintptr_t matrixListValue = 0;
  uintptr_t matrixIndicesValue = 0;
  if (indicesOff >= listOff && (indicesOff - listOff) <= 0x18u) {
    uint8_t hlPair[0x20] = {};
    const uint32_t span = (indicesOff - listOff) + sizeof(uintptr_t);
    if (!ReadBytesZ(matrixValue + listOff, hlPair, span)) {
      g_tfFailStep = 4;
      return false;
    }
    memcpy(&matrixListValue, hlPair, sizeof(uintptr_t));
    memcpy(&matrixIndicesValue, hlPair + (indicesOff - listOff),
           sizeof(uintptr_t));
  } else {
    if (!ReadZ(matrixValue + listOff, matrixListValue)) {
      g_tfFailStep = 4;
      return false;
    }
    if (!ReadZ(matrixValue + indicesOff, matrixIndicesValue)) {
      g_tfFailStep = 5;
      return false;
    }
  }

  if (!IsValidGuestPtrZ(matrixListValue)) {
    g_tfFailStep = 4;
    return false;
  }
  if (!IsValidGuestPtrZ(matrixIndicesValue)) {
    g_tfFailStep = 5;
    return false;
  }

  if (validateQuat) {
    int32_t rootParent = 0;
    if (!ReadParentIndexCached(matrixIndicesValue, rootParent) ||
        rootParent != -1) {
      g_tfFailStep = 6;
      return false;
    }
  }

  TMatrix selfMat = {};
  if (!ReadTMatrixCached(
          matrixListValue + static_cast<uintptr_t>(indexValue) * 0x30ULL,
          selfMat)) {
    g_tfFailStep = 7;
    return false;
  }

  if (validateQuat) {
    float qn = selfMat.rotation.x * selfMat.rotation.x +
               selfMat.rotation.y * selfMat.rotation.y +
               selfMat.rotation.z * selfMat.rotation.z +
               selfMat.rotation.w * selfMat.rotation.w;
    if (!std::isfinite(qn) || fabsf(qn - 1.0f) > 0.08f) {
      g_tfFailStep = 8;
      return false;
    }
    if (!std::isfinite(selfMat.position.x) ||
        !std::isfinite(selfMat.position.y) ||
        !std::isfinite(selfMat.position.z) ||
        fabsf(selfMat.position.x) > 20000.0f ||
        fabsf(selfMat.position.y) > 20000.0f ||
        fabsf(selfMat.position.z) > 20000.0f) {
      g_tfFailStep = 9;
      return false;
    }
  }

  Vector3 resultValue(selfMat.position.x, selfMat.position.y,
                      selfMat.position.z);

  int maxTries = 50;
  int tries = 0;
  int32_t transformIndexValue = -1;
  if (!ReadParentIndexCached(
          matrixIndicesValue + static_cast<uintptr_t>(indexValue) * 0x4ULL,
          transformIndexValue)) {
    g_tfFailStep = 10;
    return false;
  }

  while (transformIndexValue >= 0) {
    if (transformIndexValue >= 4096) {
      g_tfFailStep = 11;
      return false;
    }
    tries++;
    if (tries == maxTries)
      break;

    TMatrix tMatrixValue;
    if (!ReadTMatrixCached(matrixListValue +
                               static_cast<uintptr_t>(transformIndexValue) *
                                   0x30ULL,
                           tMatrixValue)) {
      g_tfFailStep = 12;
      return false;
    }

    if (validateQuat) {
      float qn = tMatrixValue.rotation.x * tMatrixValue.rotation.x +
                 tMatrixValue.rotation.y * tMatrixValue.rotation.y +
                 tMatrixValue.rotation.z * tMatrixValue.rotation.z +
                 tMatrixValue.rotation.w * tMatrixValue.rotation.w;
      if (!std::isfinite(qn) || fabsf(qn - 1.0f) > 0.08f) {
        g_tfFailStep = 13;
        return false;
      }
    }

    float rotX = tMatrixValue.rotation.x;
    float rotY = tMatrixValue.rotation.y;
    float rotZ = tMatrixValue.rotation.z;
    float rotW = tMatrixValue.rotation.w;

    float scaleX = resultValue.x * tMatrixValue.scale.x;
    float scaleY = resultValue.y * tMatrixValue.scale.y;
    float scaleZ = resultValue.z * tMatrixValue.scale.z;

    resultValue.x =
        (float)(tMatrixValue.position.x + scaleX +
                (scaleX * ((rotY * rotY * -2.0) - (rotZ * rotZ * 2.0))) +
                (scaleY * ((rotW * rotZ * -2.0) - (rotY * rotX * -2.0))) +
                (scaleZ * ((rotZ * rotX * 2.0) - (rotW * rotY * -2.0))));
    resultValue.y =
        (float)(tMatrixValue.position.y + scaleY +
                (scaleX * ((rotX * rotY * 2.0) - (rotW * rotZ * -2.0))) +
                (scaleY * ((rotZ * rotZ * -2.0) - (rotX * rotX * 2.0))) +
                (scaleZ * ((rotW * rotX * -2.0) - (rotZ * rotY * -2.0))));
    resultValue.z =
        (float)(tMatrixValue.position.z + scaleZ +
                (scaleX * ((rotW * rotY * -2.0) - (rotX * rotZ * -2.0))) +
                (scaleY * ((rotY * rotZ * 2.0) - (rotW * rotX * -2.0))) +
                (scaleZ * ((rotX * rotX * -2.0) - (rotY * rotY * 2.0))));

    if (!ReadParentIndexCached(matrixIndicesValue +
                                   static_cast<uintptr_t>(transformIndexValue) *
                                       0x4ULL,
                               transformIndexValue)) {
      g_tfFailStep = 14;
      return false;
    }
  }

  if (tries == maxTries) {
    g_tfFailStep = 15;
    return false;
  }
  if (!std::isfinite(resultValue.x) || !std::isfinite(resultValue.y) ||
      !std::isfinite(resultValue.z) || fabsf(resultValue.x) > 20000.0f ||
      fabsf(resultValue.y) > 20000.0f || fabsf(resultValue.z) > 20000.0f) {
    g_tfFailStep = 16;
    return false;
  }

  pos = resultValue;
  if (!validateQuat && g_espTfCache.active)
    g_espTfCache.tfObjPos.emplace(transformObjValue, pos);
  g_tfFailStep = 0;
  return true;
}

bool ProbeTransformOffsets(uintptr_t transformObjValue, Vector3 &outPos) {
  uint8_t tfBuf[0x80] = {};
  if (!ReadBytesZ(transformObjValue, tfBuf, sizeof(tfBuf)))
    return false;

  static const uint32_t matCandidates[] = {0x38, 0x30, 0x40, 0x28, 0x20,
                                           0x48, 0x50, 0x18, 0x58, 0x60};
  static const std::pair<uint32_t, uint32_t> hlCandidates[] = {
      {0x18, 0x20}, {0x10, 0x18}, {0x20, 0x28}, {0x28, 0x30}, {0x18, 0x1C},
      {0x20, 0x24}, {0x10, 0x14}, {0x08, 0x10}, {0x30, 0x38}};

  for (uint32_t matOff : matCandidates) {
    if (matOff + sizeof(uintptr_t) > sizeof(tfBuf))
      continue;
    uintptr_t matrixValue = 0;
    memcpy(&matrixValue, tfBuf + matOff, sizeof(uintptr_t));
    if (!IsValidGuestPtrZ(matrixValue))
      continue;

    uint32_t idxOffsets[2] = {matOff + 8,
                              (matOff >= 8) ? (matOff - 8) : (matOff + 4)};
    for (uint32_t idxOff : idxOffsets) {
      if (idxOff + 4 > sizeof(tfBuf))
        continue;
      uint32_t indexValue = 0;
      memcpy(&indexValue, tfBuf + idxOff, 4);
      if (indexValue >= 2048u)
        continue;

      uint8_t hlBuf[0x50] = {};
      if (!ReadBytesZ(matrixValue, hlBuf, sizeof(hlBuf)))
        continue;

      for (const auto &[lOff, iOff] : hlCandidates) {
        if (lOff + sizeof(uintptr_t) > sizeof(hlBuf) ||
            iOff + sizeof(uintptr_t) > sizeof(hlBuf))
          continue;
        uintptr_t listPtr = 0, indPtr = 0;
        memcpy(&listPtr, hlBuf + lOff, sizeof(uintptr_t));
        memcpy(&indPtr, hlBuf + iOff, sizeof(uintptr_t));
        if (!IsValidGuestPtrZ(listPtr) || !IsValidGuestPtrZ(indPtr) ||
            listPtr == indPtr)
          continue;

        Vector3 candPos = {};
        if (GetPositionWithOffsets(transformObjValue, candPos, matOff, idxOff,
                                   lOff, iOff, true)) {
          if (candPos.x != 0.0f || candPos.y != 0.0f || candPos.z != 0.0f) {
            g_tfMatOff = matOff;
            g_tfIdxOff = idxOff;
            g_hlListOff = lOff;
            g_hlIndicesOff = iOff;
            g_tfProbed = true;
            outPos = candPos;
            return true;
          }
        }
      }
    }
  }
  return false;
}

// Función GetPosition optimizada (64-bit: m_CachedPtr = 0x10)
bool GetPosition(uintptr_t transform, Vector3 &pos) {
  pos = Vector3::Zero();

  uintptr_t transformObjValue = 0;
  if (!ReadZ(transform + 0x10, transformObjValue) ||
      !IsValidGuestPtrZ(transformObjValue)) {
    g_tfLastObj = transformObjValue;
    g_tfFailStep = 1;
    return false;
  }
  g_tfLastObj = transformObjValue;

  if (GetPositionWithOffsets(transformObjValue, pos, g_tfMatOff, g_tfIdxOff,
                             g_hlListOff, g_hlIndicesOff, false)) {
    g_tfProbed = true;
    return true;
  }

  if (!g_tfProbed) {
    static auto lastProbe = std::chrono::steady_clock::time_point{};
    auto now = std::chrono::steady_clock::now();
    if (lastProbe.time_since_epoch().count() == 0 ||
        std::chrono::duration_cast<std::chrono::milliseconds>(now - lastProbe)
                .count() > 500) {
      lastProbe = now;
      if (ProbeTransformOffsets(transformObjValue, pos)) {
        return true;
      }
    }
  }

  return false;
}

bool GetNodePosition(uintptr_t nodeTransform, Vector3 &result) {
  uintptr_t transformValue = 0;
  return ReadZ(nodeTransform + 0x10, transformValue) &&
         GetPosition(transformValue, result);
}

inline bool ResolveNodeTransformSlot(uintptr_t nodeTransform,
                                     uintptr_t &outSlotAddr,
                                     bool climbToTop = false) {
  outSlotAddr = 0;
  if (!g_tfProbed || !IsValidGuestPtrZ(nodeTransform))
    return false;
  uintptr_t transformValue = 0, transformObj = 0, matrixHierarchy = 0,
            listPtr = 0, indicesPtr = 0;
  uint32_t idx = 0;
  if (!ReadZ(nodeTransform + 0x10, transformValue) ||
      !IsValidGuestPtrZ(transformValue))
    return false;
  if (!ReadZ(transformValue + 0x10, transformObj) ||
      !IsValidGuestPtrZ(transformObj))
    return false;
  if (!ReadZ(transformObj + g_tfMatOff, matrixHierarchy) ||
      !IsValidGuestPtrZ(matrixHierarchy))
    return false;
  if (!ReadZ(transformObj + g_tfIdxOff, idx) || idx >= 4096u)
    return false;
  if (!ReadZ(matrixHierarchy + g_hlListOff, listPtr) ||
      !IsValidGuestPtrZ(listPtr))
    return false;
  if (climbToTop && ReadZ(matrixHierarchy + g_hlIndicesOff, indicesPtr) &&
      IsValidGuestPtrZ(indicesPtr)) {
    for (int step = 0; step < 50; ++step) {
      int32_t parentIdx = -1;
      if (!ReadZ(indicesPtr + static_cast<uintptr_t>(idx) * 0x4ULL, parentIdx))
        break;
      if (parentIdx < 0)
        break;
      if (parentIdx >= 4096)
        return false;
      idx = static_cast<uint32_t>(parentIdx);
    }
  }
  outSlotAddr = listPtr + static_cast<uintptr_t>(idx) * 0x30ULL;
  return true;
}

inline bool IsLocalPlayerFiring(uintptr_t localPlayer) {
  if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
    return true;
  bool firingFlag = false;
  if (localPlayer != 0 && ReadZ(localPlayer + isFiringOffset, firingFlag) &&
      firingFlag)
    return true;
  static float s_lastFireBtnDown = 0.0f;
  static auto s_lastFireChange = std::chrono::steady_clock::time_point{};
  float curFireBtnDown = 0.0f;
  if (localPlayer != 0 && ReadZ(localPlayer + 0x10F8, curFireBtnDown) &&
      std::isfinite(curFireBtnDown) && curFireBtnDown > 0.0f) {
    if (fabsf(curFireBtnDown - s_lastFireBtnDown) > 0.0001f) {
      s_lastFireBtnDown = curFireBtnDown;
      s_lastFireChange = std::chrono::steady_clock::now();
      return true;
    }
    if (s_lastFireChange.time_since_epoch().count() != 0) {
      auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - s_lastFireChange)
                    .count();
      if (ms < 180)
        return true;
    }
  }
  return false;
}

inline bool IsLocalPlayerScoping(uintptr_t localPlayer) {
  if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
    return true;
  // Player::ActiveUISightingWeapon (0x600) non-null while aiming with scope
  uintptr_t sightWpn = 0;
  if (localPlayer != 0 && ReadZ(localPlayer + 0x600u, sightWpn) &&
      IsValidGuestPtrZ(sightWpn))
    return true;
  return false;
}

inline Quaternion LerpQuatNormalized(const Quaternion &a, const Quaternion &b,
                                     float t) {
  float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  Quaternion tb = (dot < 0.0f) ? Quaternion(-b.x, -b.y, -b.z, -b.w) : b;
  Quaternion r(a.x + (tb.x - a.x) * t, a.y + (tb.y - a.y) * t,
               a.z + (tb.z - a.z) * t, a.w + (tb.w - a.w) * t);
  float norm = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
  if (norm > 0.0001f) {
    r.x /= norm;
    r.y /= norm;
    r.z /= norm;
    r.w /= norm;
  }
  return r;
}

// Función para encontrar ventana HD-Player optimizada
BOOL CALLBACK GetPosEmlBS(HWND hWnd, LPARAM lParam) {
  char title[256];
  GetWindowTextA(hWnd, title, sizeof(title));
  std::string windowName(title);

  if (windowName == "HD-Player" || windowName == "_ctl.Window") {
    *reinterpret_cast<HWND *>(lParam) = hWnd;
    return FALSE;
  }
  return TRUE;
}

HWND FindHDPlayerWindow(HWND parent) {
  HWND renderWindow = nullptr;
  EnumChildWindows(parent, GetPosEmlBS,
                   reinterpret_cast<LPARAM>(&renderWindow));
  return renderWindow;
}

std::string ErrorLoadAdb = "NUll";

std::string GetExeDirectoryZ() {
  char path[MAX_PATH];
  GetModuleFileNameA(NULL, path, MAX_PATH);

  std::string fullPath(path);
  size_t lastSlashIndex = fullPath.find_last_of("\\/");
  if (lastSlashIndex != std::string::npos) {
    return fullPath.substr(0, lastSlashIndex);
  }
  return "";
}

std::string GetExeDirectoryPIDZ(DWORD processID) {
  char path[MAX_PATH];
  HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                FALSE, processID);

  if (hProcess) {
    if (GetModuleFileNameExA(hProcess, NULL, path, MAX_PATH)) {
      std::string fullPath(path);
      size_t lastSlashIndex = fullPath.find_last_of("\\/");
      CloseHandle(hProcess);
      if (lastSlashIndex != std::string::npos) {
        return fullPath.substr(0, lastSlashIndex);
      }
    }
    CloseHandle(hProcess);
  }

  return "";
}

bool CambiarDirectoryZ(const std::string &path) {
  return SetCurrentDirectoryA(path.c_str());
}

void KillAdbZ() {
  DWORD ProcIdAdb = GetProcZ("adb.exe");
  DWORD ProcIdAdb2 = 0;
  KillProcZ(ProcIdAdb);
  if (IsProcRunZ("adb.exe", ProcIdAdb2)) {
    ForgeKillProcZ(ProcIdAdb2);
  }
  DWORD ProcIdAdbHD = GetProcZ("HD-Adb.exe");
  DWORD ProcIdAdbHD2 = 0;
  KillProcZ(ProcIdAdbHD);
  if (IsProcRunZ("HD-Adb.exe", ProcIdAdbHD2)) {
    ForgeKillProcZ(ProcIdAdbHD2);
  }

  // Esperar reducida para no causar delays innecesarios
  Sleep(50);
}

std::string ExtraerLibAddressZ(const std::string &input) {
  std::size_t pos = input.find('-');
  if (pos == std::string::npos || pos == 0)
    return "";
  std::size_t start = pos;
  while (start > 0 &&
         std::isxdigit(static_cast<unsigned char>(input[start - 1]))) {
    --start;
  }
  if (pos > start) {
    return input.substr(start, pos - start);
  }
  return "";
}

inline uintptr_t uIntExtrZ(std::string c, int base = 16) {
  static_assert(
      sizeof(uintptr_t) == sizeof(unsigned long) ||
          sizeof(uintptr_t) == sizeof(unsigned long long),
      "Please add string to handle conversion for this architecture.");
  if (sizeof(uintptr_t) == sizeof(unsigned long)) {
    return strtoul(c.c_str(), nullptr, base);
  }
  return strtoull(c.c_str(), nullptr, base);
}

// Función duplicada para libunity.so
inline uintptr_t uIntExtrZ2(std::string c, int base = 16) {
  static_assert(
      sizeof(uintptr_t) == sizeof(unsigned long) ||
          sizeof(uintptr_t) == sizeof(unsigned long long),
      "Please add string to handle conversion for this architecture.");
  if (sizeof(uintptr_t) == sizeof(unsigned long)) {
    return strtoul(c.c_str(), nullptr, base);
  }
  return strtoull(c.c_str(), nullptr, base);
}

static std::string ResolveHdAdbExePath() {
  static std::string s_cachedAdb;
  if (!s_cachedAdb.empty())
    return s_cachedAdb;

  std::vector<std::string> candidates;
  candidates.push_back(GetExeDirectoryZ() + "\\HD-Adb.exe");

  auto hdPids = GetProcessIdsByName(L"HD-Player.exe");
  for (DWORD pid : hdPids) {
    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (hProc) {
      char exePath[MAX_PATH] = {};
      DWORD sz = MAX_PATH;
      if (QueryFullProcessImageNameA(hProc, 0, exePath, &sz) && sz > 0) {
        std::string p(exePath, sz);
        size_t sl = p.find_last_of("\\/");
        if (sl != std::string::npos)
          candidates.push_back(p.substr(0, sl) + "\\HD-Adb.exe");
      }
      CloseHandle(hProc);
    }
  }

  candidates.push_back("C:\\Program Files\\BlueStacks_nxt\\HD-Adb.exe");
  candidates.push_back("C:\\Program Files\\BlueStacks\\HD-Adb.exe");
  candidates.push_back("C:\\Program Files (x86)\\BlueStacks_nxt\\HD-Adb.exe");

  for (const auto &c : candidates) {
    if (GetFileAttributesA(c.c_str()) != INVALID_FILE_ATTRIBUTES) {
      s_cachedAdb = "\"" + c + "\" ";
      return s_cachedAdb;
    }
  }
  return "\"" + candidates[0] + "\" ";
}

static void AdbStartServer_NoBlock() {
  std::string cmdLine = ResolveHdAdbExePath() + "start-server";
  STARTUPINFOA si{};
  si.cb = sizeof(si);
  si.dwFlags = STARTF_USESHOWWINDOW;
  si.wShowWindow = SW_HIDE;
  PROCESS_INFORMATION pi{};
  // bInheritHandles = FALSE para que el daemon fork-server no herede ningun pipe
  if (CreateProcessA(NULL, const_cast<LPSTR>(cmdLine.c_str()), NULL, NULL,
                     FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
    WaitForSingleObject(pi.hProcess, 2500);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
  }
}

static std::string AdbRunCapture_NoWindow(const std::string &args,
                                          DWORD timeoutMs = 3500) {
  if (args == "start-server") {
    AdbStartServer_NoBlock();
    return "";
  }

  std::string adbExe = ResolveHdAdbExePath();
  std::string cmdLine = adbExe + args;

  SECURITY_ATTRIBUTES sa{};
  sa.nLength = sizeof(sa);
  sa.bInheritHandle = TRUE;

  HANDLE hStdOutRead = NULL, hStdOutWrite = NULL;
  if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0))
    return "";
  SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0);

  HANDLE hStdInRead = NULL, hStdInWrite = NULL;
  if (!CreatePipe(&hStdInRead, &hStdInWrite, &sa, 0)) {
    CloseHandle(hStdOutRead);
    CloseHandle(hStdOutWrite);
    return "";
  }
  SetHandleInformation(hStdInWrite, HANDLE_FLAG_INHERIT, 0);

  STARTUPINFOA si{};
  si.cb = sizeof(si);
  si.hStdOutput = hStdOutWrite;
  si.hStdError = hStdOutWrite;
  si.hStdInput = hStdInRead;
  si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
  si.wShowWindow = SW_HIDE;

  PROCESS_INFORMATION pi{};
  if (!CreateProcessA(NULL, const_cast<LPSTR>(cmdLine.c_str()), NULL, NULL,
                      TRUE,             // heredar handles
                      CREATE_NO_WINDOW, // sin consola
                      NULL, NULL, &si, &pi)) {
    CloseHandle(hStdOutRead);
    CloseHandle(hStdOutWrite);
    CloseHandle(hStdInRead);
    CloseHandle(hStdInWrite);
    return "";
  }

  CloseHandle(hStdInRead);
  CloseHandle(hStdInWrite);
  CloseHandle(hStdOutWrite);

  std::string output;
  CHAR buffer[4096];
  const ULONGLONG startMs = GetTickCount64();
  while (true) {
    DWORD avail = 0;
    if (!PeekNamedPipe(hStdOutRead, nullptr, 0, nullptr, &avail, nullptr))
      break;
    if (avail > 0) {
      DWORD toRead =
          (avail < sizeof(buffer) - 1) ? avail : static_cast<DWORD>(sizeof(buffer) - 1);
      DWORD read = 0;
      if (ReadFile(hStdOutRead, buffer, toRead, &read, NULL) && read > 0) {
        buffer[read] = '\0';
        output += buffer;
      }
      continue;
    }

    DWORD waitRes = WaitForSingleObject(pi.hProcess, 15);
    if (waitRes == WAIT_OBJECT_0) {
      // Drenar ultimo bloque pendiente tras terminar el proceso
      while (PeekNamedPipe(hStdOutRead, nullptr, 0, nullptr, &avail, nullptr) &&
             avail > 0) {
        DWORD toRead = (avail < sizeof(buffer) - 1)
                           ? avail
                           : static_cast<DWORD>(sizeof(buffer) - 1);
        DWORD read = 0;
        if (!ReadFile(hStdOutRead, buffer, toRead, &read, NULL) || read == 0)
          break;
        buffer[read] = '\0';
        output += buffer;
      }
      break;
    }

    if ((GetTickCount64() - startMs) >= timeoutMs) {
      TerminateProcess(pi.hProcess, 1);
      break;
    }
  }

  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  CloseHandle(hStdOutRead);

  return output;
}

static std::vector<std::string> ParseAdbDevices_List(const std::string &out) {
  std::vector<std::string> devices;
  std::istringstream iss(out);
  std::string line;
  while (std::getline(iss, line)) {
    if (line.find("List of devices") != std::string::npos)
      continue;
    // Formato: "<deviceId>\tdevice"
    auto tab = line.find('\t');
    if (tab != std::string::npos) {
      auto id = line.substr(0, tab);
      if (!id.empty() && line.find("device") != std::string::npos)
        devices.push_back(id);
    }
  }
  return devices;
}

static std::vector<int> GetSelfOwnedTcpPorts() {
  std::vector<int> ports;
  HMODULE hIp = LoadLibraryA("iphlpapi.dll");
  if (!hIp)
    return ports;

  struct TcpRowOwnerPid {
    DWORD dwState;
    DWORD dwLocalAddr;
    DWORD dwLocalPort;
    DWORD dwRemoteAddr;
    DWORD dwRemotePort;
    DWORD dwOwningPid;
  };
  struct TcpTableOwnerPid {
    DWORD dwNumEntries;
    TcpRowOwnerPid table[1];
  };
  typedef DWORD(WINAPI * PFN_GetExtendedTcpTable)(PVOID, PDWORD, BOOL, ULONG,
                                                  int, ULONG);
  auto fnGetTcp = reinterpret_cast<PFN_GetExtendedTcpTable>(
      GetProcAddress(hIp, "GetExtendedTcpTable"));
  if (!fnGetTcp)
    return ports;

  DWORD selfPid = GetCurrentProcessId();
  DWORD size = 0;
  fnGetTcp(nullptr, &size, FALSE, 2 /*AF_INET*/,
           3 /*TCP_TABLE_OWNER_PID_LISTENER*/, 0);
  if (size == 0)
    return ports;

  std::vector<uint8_t> buf(size);
  if (fnGetTcp(buf.data(), &size, FALSE, 2, 3, 0) == NO_ERROR) {
    auto *tbl = reinterpret_cast<TcpTableOwnerPid *>(buf.data());
    for (DWORD i = 0; i < tbl->dwNumEntries; ++i) {
      if (tbl->table[i].dwOwningPid == selfPid) {
        DWORD raw = tbl->table[i].dwLocalPort;
        int port =
            static_cast<int>(((raw & 0xFFu) << 8) | ((raw >> 8) & 0xFFu));
        if (port >= 5000 && port <= 6500) {
          if (std::find(ports.begin(), ports.end(), port) == ports.end())
            ports.push_back(port);
        }
      }
    }
  }
  return ports;
}

static std::string GetBlueStacksInstanceFromCmdLine() {
  const char *cmd = GetCommandLineA();
  if (!cmd)
    return "";
  std::string s(cmd);
  size_t pos = s.find("--instance");
  if (pos == std::string::npos)
    return "";
  pos += 10;
  while (pos < s.size() &&
         (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '"' || s[pos] == '='))
    ++pos;
  size_t end = pos;
  while (end < s.size() && s[end] != ' ' && s[end] != '\t' && s[end] != '"')
    ++end;
  return (end > pos) ? s.substr(pos, end - pos) : "";
}

static std::string GetCurrentBlueStacksWindowTitle() {
  HWND rw = RenderWindow;
  if (!rw || !IsWindow(rw))
    rw = FindRenderWindow();
  if (!rw || !IsWindow(rw))
    return "";
  HWND top = GetAncestor(rw, GA_ROOT);
  if (!top)
    top = rw;
  char title[256] = {};
  if (GetWindowTextA(top, title, sizeof(title)) > 0)
    return std::string(title);
  return "";
}

static std::vector<int>
GetBlueStacksConfAdbPorts(const std::string &instanceName,
                          const std::string &windowTitle = "") {
  std::vector<int> ports;
  auto pushUniqueTo = [](std::vector<int> &dst, int p) {
    if (p >= 5000 && p <= 6500 &&
        std::find(dst.begin(), dst.end(), p) == dst.end())
      dst.push_back(p);
  };

  std::vector<std::string> confPaths;
  char progData[MAX_PATH] = {};
  if (GetEnvironmentVariableA("ALLUSERSPROFILE", progData, MAX_PATH) > 0) {
    confPaths.push_back(std::string(progData) +
                        "\\BlueStacks_nxt\\bluestacks.conf");
    confPaths.push_back(std::string(progData) +
                        "\\BlueStacks\\bluestacks.conf");
  }
  confPaths.push_back("C:\\ProgramData\\BlueStacks_nxt\\bluestacks.conf");

  HKEY hKey = nullptr;
  if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\BlueStacks_nxt", 0, KEY_READ,
                    &hKey) == ERROR_SUCCESS) {
    char udDir[MAX_PATH] = {};
    DWORD sz = sizeof(udDir);
    if (RegQueryValueExA(hKey, "UserDefinedDir", nullptr, nullptr,
                         reinterpret_cast<LPBYTE>(udDir),
                         &sz) == ERROR_SUCCESS) {
      confPaths.insert(confPaths.begin(),
                       std::string(udDir) + "\\bluestacks.conf");
    }
    RegCloseKey(hKey);
  }

  auto extractQuotedStr = [](const std::string &line, std::string &outStr) -> bool {
    size_t q1 = line.find('"');
    size_t q2 =
        (q1 != std::string::npos) ? line.find('"', q1 + 1) : std::string::npos;
    if (q1 == std::string::npos || q2 == std::string::npos || q2 <= q1)
      return false;
    outStr = line.substr(q1 + 1, q2 - q1 - 1);
    return !outStr.empty();
  };

  struct InstInfo {
    std::string displayName;
    int statusPort = 0;
    int cfgPort = 0;
  };

  for (const auto &path : confPaths) {
    HANDLE hFile = CreateFileA(path.c_str(), GENERIC_READ,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE)
      continue;
    DWORD fileSz = GetFileSize(hFile, nullptr);
    if (fileSz > 0 && fileSz < 4 * 1024 * 1024) {
      std::string content(fileSz, '\0');
      DWORD readBytes = 0;
      if (ReadFile(hFile, &content[0], fileSz, &readBytes, nullptr) &&
          readBytes > 0) {
        content.resize(readBytes);
        std::unordered_map<std::string, InstInfo> instMap;
        std::vector<std::string> instOrder;
        std::istringstream iss(content);
        std::string line;
        while (std::getline(iss, line)) {
          const std::string prefix = "bst.instance.";
          size_t pPos = line.find(prefix);
          if (pPos == std::string::npos)
            continue;
          size_t dotAfter = line.find('.', pPos + prefix.size());
          if (dotAfter == std::string::npos)
            continue;
          std::string inst =
              line.substr(pPos + prefix.size(), dotAfter - (pPos + prefix.size()));
          if (inst.empty())
            continue;
          if (instMap.find(inst) == instMap.end())
            instOrder.push_back(inst);
          std::string val;
          if (!extractQuotedStr(line, val))
            continue;
          if (line.find(".status.adb_port=") != std::string::npos)
            instMap[inst].statusPort = atoi(val.c_str());
          else if (line.find(".adb_port=") != std::string::npos)
            instMap[inst].cfgPort = atoi(val.c_str());
          else if (line.find(".display_name=") != std::string::npos)
            instMap[inst].displayName = val;
        }

        // 1) Coincidencia exacta por --instance o titulo de ventana ("BlueStacks App Player 7")
        for (const auto &inst : instOrder) {
          const auto &info = instMap[inst];
          bool matchInst = (!instanceName.empty() && inst == instanceName);
          bool matchTitle =
              (!windowTitle.empty() && !info.displayName.empty() &&
               (windowTitle == info.displayName ||
                windowTitle.find(info.displayName) != std::string::npos));
          if (matchInst || matchTitle) {
            pushUniqueTo(ports, info.statusPort);
            pushUniqueTo(ports, info.cfgPort);
          }
        }
        // 2) Resto de instancias (priorizando Pie64*)
        for (const auto &inst : instOrder) {
          if (inst.find("Pie64") != std::string::npos) {
            pushUniqueTo(ports, instMap[inst].statusPort);
            pushUniqueTo(ports, instMap[inst].cfgPort);
          }
        }
        for (const auto &inst : instOrder) {
          pushUniqueTo(ports, instMap[inst].statusPort);
          pushUniqueTo(ports, instMap[inst].cfgPort);
        }
        CloseHandle(hFile);
        break;
      }
    }
    CloseHandle(hFile);
  }
  return ports;
}

static std::string ExtractPortToken(const std::string &devId) {
  size_t colon = devId.rfind(':');
  if (colon != std::string::npos && colon + 1 < devId.size())
    return devId.substr(colon + 1);
  size_t dash = devId.rfind('-');
  if (dash != std::string::npos && dash + 1 < devId.size())
    return devId.substr(dash + 1);
  return "";
}

static std::vector<std::string> GetCandidateAdbDeviceIds() {
  std::vector<int> selfPorts = GetSelfOwnedTcpPorts();
  std::string instName = GetBlueStacksInstanceFromCmdLine();
  std::string winTitle = GetCurrentBlueStacksWindowTitle();
  std::vector<int> confPorts = GetBlueStacksConfAdbPorts(instName, winTitle);

  std::vector<int> targetPorts;
  auto addPort = [&](int p) {
    if (p > 0 && std::find(targetPorts.begin(), targetPorts.end(), p) ==
                     targetPorts.end())
      targetPorts.push_back(p);
  };
  // Prioridad principal solicitada: 5555
  addPort(5555);
  for (int p : selfPorts)
    addPort(p);
  for (int p : confPorts)
    addPort(p);
  static const int fallbackPorts[] = {5555, 5565, 5575, 5585, 5595,
                                      5605, 5606, 5615, 5625, 5635,
                                      5645, 5655, 5556, 5557, 5558,
                                      5559, 5510};
  for (int p : fallbackPorts)
    addPort(p);

  // Conectar primero a 127.0.0.1:5555 y luego puertos propios/configurados si aun no estan en `adb devices`
  EspADB = "ADB: listando dispositivos...";
  auto curList = ParseAdbDevices_List(AdbRunCapture_NoWindow("devices", 2000));
  auto hasPortInList = [&](int port, const std::vector<std::string> &devs) {
    std::string sp = std::to_string(port);
    for (const auto &d : devs) {
      if (ExtractPortToken(d) == sp)
        return true;
    }
    return false;
  };

  if (!hasPortInList(5555, curList)) {
    EspADB = "ADB: conectando 127.0.0.1:5555...";
    AdbRunCapture_NoWindow("connect 127.0.0.1:5555", 900);
    curList = ParseAdbDevices_List(AdbRunCapture_NoWindow("devices", 2000));
  }

  for (int p : selfPorts) {
    if (!hasPortInList(p, curList)) {
      EspADB = "ADB: conectando 127.0.0.1:" + std::to_string(p) + "...";
      AdbRunCapture_NoWindow("connect 127.0.0.1:" + std::to_string(p), 900);
    }
  }
  for (int p : confPorts) {
    if (!hasPortInList(p, curList)) {
      EspADB = "ADB: conectando conf 127.0.0.1:" + std::to_string(p) + "...";
      AdbRunCapture_NoWindow("connect 127.0.0.1:" + std::to_string(p), 900);
    }
  }
  curList = ParseAdbDevices_List(AdbRunCapture_NoWindow("devices", 2000));
  if (curList.empty()) {
    for (int p : fallbackPorts) {
      EspADB = "ADB: probando puerto " + std::to_string(p) + "...";
      AdbRunCapture_NoWindow("connect 127.0.0.1:" + std::to_string(p), 750);
      auto chk = ParseAdbDevices_List(AdbRunCapture_NoWindow("devices", 1500));
      if (!chk.empty()) {
        curList = std::move(chk);
        break;
      }
    }
  }

  std::vector<std::string> ordered;
  auto pushDev = [&](const std::string &d) {
    if (!d.empty() &&
        std::find(ordered.begin(), ordered.end(), d) == ordered.end())
      ordered.push_back(d);
  };
  for (int p : targetPorts) {
    std::string sp = std::to_string(p);
    for (const auto &d : curList) {
      if (ExtractPortToken(d) == sp)
        pushDev(d);
    }
  }
  for (const auto &d : curList)
    pushDev(d);
  return ordered;
}

static std::string GetFirstAdbDeviceId() {
  auto all = GetCandidateAdbDeviceIds();
  return all.empty() ? std::string() : all[0];
}

std::string ShellGetAddressZ(const std::string &firstCommand,
                             const std::string &secondCommand) {
  HANDLE hStdOutRead, hStdOutWrite;
  HANDLE hStdInRead, hStdInWrite;

  SECURITY_ATTRIBUTES sa;
  sa.nLength = sizeof(SECURITY_ATTRIBUTES);
  sa.bInheritHandle = TRUE;
  sa.lpSecurityDescriptor = NULL;

  if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0))
    return "";
  if (!SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0))
    return "";
  if (!CreatePipe(&hStdInRead, &hStdInWrite, &sa, 0))
    return "";
  if (!SetHandleInformation(hStdInWrite, HANDLE_FLAG_INHERIT, 0))
    return "";

  STARTUPINFOA si;
  ZeroMemory(&si, sizeof(si));
  si.cb = sizeof(si);
  si.hStdError = hStdOutWrite;
  si.hStdOutput = hStdOutWrite;
  si.hStdInput = hStdInRead;
  si.dwFlags |= STARTF_USESTDHANDLES;
  si.wShowWindow = SW_HIDE;

  PROCESS_INFORMATION pi;
  ZeroMemory(&pi, sizeof(pi));

  std::string deviceId = GetFirstAdbDeviceId();
  std::string fullCommand = deviceId.empty()
                                ? ".\\HD-Adb shell"
                                : ".\\HD-Adb -s " + deviceId + " shell";

  if (!CreateProcessA(NULL, (LPSTR)fullCommand.c_str(), NULL, NULL, TRUE,
                      CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
    return "";
  }

  CloseHandle(hStdOutWrite);
  CloseHandle(hStdInRead);

  DWORD written;
  std::string commands = firstCommand + "\n" + secondCommand + "\n";
  if (!WriteFile(hStdInWrite, commands.c_str(), commands.length(), &written,
                 NULL))
    return "";
  CloseHandle(hStdInWrite);

  CHAR buffer[128];
  DWORD read;
  std::string output;
  while (ReadFile(hStdOutRead, buffer, sizeof(buffer) - 1, &read, NULL) &&
         read > 0) {
    buffer[read] = '\0';
    output += buffer;
  }

  WaitForSingleObject(pi.hProcess, INFINITE);
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  CloseHandle(hStdOutRead);

  return ExtraerLibAddressZ(output);
}

std::string ShellGetAddressNoSuZ(const std::string &comand) {
  HANDLE hStdOutRead, hStdOutWrite;
  HANDLE hStdInRead, hStdInWrite;
  SECURITY_ATTRIBUTES sa;
  sa.nLength = sizeof(SECURITY_ATTRIBUTES);
  sa.bInheritHandle = TRUE;
  sa.lpSecurityDescriptor = NULL;

  if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0))
    return "";
  if (!SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0))
    return "";
  if (!CreatePipe(&hStdInRead, &hStdInWrite, &sa, 0))
    return "";
  if (!SetHandleInformation(hStdInWrite, HANDLE_FLAG_INHERIT, 0))
    return "";

  STARTUPINFOA si;
  ZeroMemory(&si, sizeof(si));
  si.cb = sizeof(si);
  si.hStdError = hStdOutWrite;
  si.hStdOutput = hStdOutWrite;
  si.hStdInput = hStdInRead;
  si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
  si.wShowWindow = SW_HIDE;

  PROCESS_INFORMATION pi;
  ZeroMemory(&pi, sizeof(pi));

  std::string deviceId = GetFirstAdbDeviceId();
  std::string adbExe = "\"" + GetExeDirectoryZ() + "\\HD-Adb.exe\" ";
  std::string fullCommand =
      deviceId.empty() ? adbExe + "shell \"getprop ro.secure ; "
                                  "/boot/android/android/system/xbin/bstk/su\""
                       : adbExe + "-s " + deviceId +
                             " shell \"getprop ro.secure ; "
                             "/boot/android/android/system/xbin/bstk/su\"";

  if (!CreateProcessA(NULL, (LPSTR)fullCommand.c_str(), NULL, NULL, TRUE,
                      CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
    return "";
  }

  CloseHandle(hStdOutWrite);
  CloseHandle(hStdInRead);

  DWORD written;
  std::string commands = comand + "\n";
  if (!WriteFile(hStdInWrite, commands.c_str(), commands.length(), &written,
                 NULL))
    return "";
  CloseHandle(hStdInWrite);

  CHAR buffer[128];
  DWORD read;
  std::string output;
  while (ReadFile(hStdOutRead, buffer, sizeof(buffer) - 1, &read, NULL) &&
         read > 0) {
    buffer[read] = '\0';
    output += buffer;
  }

  WaitForSingleObject(pi.hProcess, INFINITE);
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  CloseHandle(hStdOutRead);

  return ExtraerLibAddressZ(output);
}

// Función duplicada para libunity.so
std::string ShellGetAddressNoSuZ2(const std::string &comand) {
  HANDLE hStdOutRead, hStdOutWrite;
  HANDLE hStdInRead, hStdInWrite;
  SECURITY_ATTRIBUTES sa;
  sa.nLength = sizeof(SECURITY_ATTRIBUTES);
  sa.bInheritHandle = TRUE;
  sa.lpSecurityDescriptor = NULL;

  if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0))
    return "";
  if (!SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0))
    return "";
  if (!CreatePipe(&hStdInRead, &hStdInWrite, &sa, 0))
    return "";
  if (!SetHandleInformation(hStdInWrite, HANDLE_FLAG_INHERIT, 0))
    return "";

  STARTUPINFOA si;
  ZeroMemory(&si, sizeof(si));
  si.cb = sizeof(si);
  si.hStdError = hStdOutWrite;
  si.hStdOutput = hStdOutWrite;
  si.hStdInput = hStdInRead;
  si.dwFlags |= STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
  si.wShowWindow = SW_HIDE;

  PROCESS_INFORMATION pi;
  ZeroMemory(&pi, sizeof(pi));

  std::string deviceId = GetFirstAdbDeviceId();
  std::string adbExe = "\"" + GetExeDirectoryZ() + "\\HD-Adb.exe\" ";
  std::string fullCommand =
      deviceId.empty() ? adbExe + "shell \"getprop ro.secure ; "
                                  "/boot/android/android/system/xbin/bstk/su\""
                       : adbExe + "-s " + deviceId +
                             " shell \"getprop ro.secure ; "
                             "/boot/android/android/system/xbin/bstk/su\"";

  if (!CreateProcessA(NULL, (LPSTR)fullCommand.c_str(), NULL, NULL, TRUE,
                      CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
    return "";
  }

  CloseHandle(hStdOutWrite);
  CloseHandle(hStdInRead);

  DWORD written;
  std::string commands = comand + "\n";
  if (!WriteFile(hStdInWrite, commands.c_str(), commands.length(), &written,
                 NULL))
    return "";
  CloseHandle(hStdInWrite);

  CHAR buffer[128];
  DWORD read;
  std::string output;
  while (ReadFile(hStdOutRead, buffer, sizeof(buffer) - 1, &read, NULL) &&
         read > 0) {
    buffer[read] = '\0';
    output += buffer;
  }

  WaitForSingleObject(pi.hProcess, INFINITE);
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  CloseHandle(hStdOutRead);

  return ExtraerLibAddressZ(output);
}

void ComdADBZ(const std::string &command) {
  std::string deviceId = GetFirstAdbDeviceId();
  std::string fullCommand =
      deviceId.empty() ? ".\\HD-Adb shell " + command
                       : ".\\HD-Adb -s " + deviceId + " shell " + command;

  STARTUPINFOA si;
  PROCESS_INFORMATION pi;
  ZeroMemory(&si, sizeof(si));
  si.cb = sizeof(si);
  si.wShowWindow = SW_HIDE;
  ZeroMemory(&pi, sizeof(pi));
  if (!CreateProcessA(NULL, const_cast<LPSTR>(fullCommand.c_str()), NULL, NULL,
                      TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
    std::cerr << "Failed to start process. Error: " << GetLastError()
              << std::endl;
    return;
  }
  WaitForSingleObject(pi.hProcess, INFINITE);
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
}

#ifndef BOOL3_H
#define BOOL3_H

enum class Bool3 { True, False, Unknown };

#endif

// ClipGuard para manejar el recorte en ImGui
struct ClipGuard {
  ImDrawList *a;
  ImDrawList *b;
  ClipGuard(ImDrawList *a_, ImDrawList *b_, ImVec2 mn, ImVec2 mx)
      : a(a_), b(b_) {
    if (a)
      a->PushClipRect(mn, mx, true);
    if (b)
      b->PushClipRect(mn, mx, true);
  }
  ~ClipGuard() {
    if (b)
      b->PopClipRect();
    if (a)
      a->PopClipRect();
  }
};

// Dibuja un polígono con efecto de resplandor (glow) alrededor
static inline void PolyGlow(ImDrawList *dl, const ImVec2 *pts, int count,
                            ImU32 color, float strength = 6.0f,
                            int layers = 6) {
  if (!dl || !pts || count <= 1 || layers <= 0 || strength <= 0.0f)
    return;
  for (int i = 1; i <= layers; ++i) {
    float t = (float)i / (float)layers;
    int a = (int)(255.0f * (0.10f * (1.0f - t)));
    ImU32 c = (color & 0x00FFFFFFu) | ((ImU32)a << 24);
    dl->AddPolyline(pts, count, c, ImDrawFlags_Closed,
                    1.0f + t * (strength * 0.15f));
  }
}

// Dibuja un rectángulo con efecto de resplandor (glow) alrededor
static inline void DrawGlowRect(ImDrawList *dl, ImVec2 a, ImVec2 b, ImU32 color,
                                float strength = 12.0f, int layers = 8,
                                float rounding = 0.0f) {
  if (!dl)
    return;
  if (!(std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(b.x) &&
        std::isfinite(b.y)))
    return;
  if (a.x >= b.x || a.y >= b.y || strength <= 0.0f || layers <= 0)
    return;

  // preserva el alpha de 'color'
  const int base_a = (int)((color >> IM_COL32_A_SHIFT) & 0xFF);

  for (int i = 1; i <= layers; ++i) {
    const float t = (float)i / (float)layers;
    const float inflate = t * strength;
    // desvanecido y respetar alpha base
    int alpha = (int)(base_a * (0.10f * (1.0f - t)));
    ImU32 c = (color & 0x00FFFFFFu) | ((ImU32)alpha << IM_COL32_A_SHIFT);

    // grosor 1.0f, flags modernos (no usar corner-flags legacy)
    dl->AddRect(
        ImVec2(a.x - inflate, a.y - inflate),
        ImVec2(b.x + inflate, b.y + inflate), c,
        rounding, // puedes hacer rounding + inflate*0.3f si quieres que crezca
        ImDrawFlags_None, 1.0f);
  }
}

// Font ESPWeapon
namespace weaponfont {
inline ImFont *WeaponsIco = nullptr;
}

// Kill Process
void KillProcessByFenix(const wchar_t *processNameW) {
  HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (hSnap == INVALID_HANDLE_VALUE)
    return;

  PROCESSENTRY32W pe32{};
  pe32.dwSize = sizeof(pe32);

  if (Process32FirstW(hSnap, &pe32)) {
    do {
      if (_wcsicmp(pe32.szExeFile, processNameW) == 0) {
        HANDLE hProcess =
            OpenProcess(PROCESS_TERMINATE, FALSE, pe32.th32ProcessID);
        if (hProcess) {
          TerminateProcess(hProcess, 0);
          CloseHandle(hProcess);
          wprintf(L"Proceso %s cerrado exitosamente.\n", processNameW);
        }
      }
    } while (Process32NextW(hSnap, &pe32));
  }
  CloseHandle(hSnap);
}

// Leer cadena wide (UTF-16) desde memoria del juego (IL2CPP 64-bit: _firstChar
// = 0x14) en bloques seguros por página.
std::wstring ReadWideString(uintptr_t nameAddr, size_t maxLength = 64) {
  std::wstring result;
  if (!IsValidGuestPtrZ(nameAddr) || maxLength == 0)
    return result;

  int32_t strLen = 0;
  if (ReadZ(nameAddr + 0x10, strLen) && strLen > 0) {
    if (static_cast<size_t>(strLen) < maxLength)
      maxLength = static_cast<size_t>(strLen);
  } else if (strLen == 0) {
    return result;
  }

  uint16_t buf[64];
  size_t remaining = (maxLength <= 64) ? maxLength : 64;
  uintptr_t cur = nameAddr + 0x14;

  while (remaining > 0) {
    size_t pageAvailBytes = 0x1000 - (cur & 0xFFF);
    size_t chunkChars = pageAvailBytes / sizeof(uint16_t);
    if (chunkChars == 0) {
      uint16_t ch = 0;
      if (!ReadZ(cur, ch) || ch == 0)
        break;
      result += static_cast<wchar_t>(ch);
      cur += 2;
      --remaining;
      continue;
    }
    if (chunkChars > remaining)
      chunkChars = remaining;
    if (!ReadBytesZ(cur, buf, chunkChars * sizeof(uint16_t)))
      break;
    for (size_t i = 0; i < chunkChars; ++i) {
      if (buf[i] == 0x0000)
        return result;
      result += static_cast<wchar_t>(buf[i]);
    }
    cur += chunkChars * sizeof(uint16_t);
    remaining -= chunkChars;
  }

  return result;
}

// Convertir UTF-16 (std::wstring) a UTF-8 (std::string)
std::string ConvertUTF16ToUTF8(const std::wstring &wstr) {
  if (wstr.empty())
    return "";

  int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr,
                                        0, nullptr, nullptr);
  if (size_needed <= 0)
    return "[InvalidName]";

  std::string utf8Str(size_needed - 1, 0);
  if (!WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &utf8Str[0],
                           size_needed, nullptr, nullptr)) {
    return "[InvalidName]";
  }

  return utf8Str;
}

// Convertir cadena ANSI a UTF-8
std::string ANSItoUTF8(const std::string &ansiStr) {
  int wideLen = MultiByteToWideChar(CP_ACP, 0, ansiStr.c_str(), -1, nullptr, 0);
  std::wstring wideStr(wideLen, 0);
  MultiByteToWideChar(CP_ACP, 0, ansiStr.c_str(), -1, &wideStr[0], wideLen);

  int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wideStr.c_str(), -1, nullptr, 0,
                                    nullptr, nullptr);
  std::string utf8Str(utf8Len, 0);
  WideCharToMultiByte(CP_UTF8, 0, wideStr.c_str(), -1, &utf8Str[0], utf8Len,
                      nullptr, nullptr);

  return utf8Str;
}

static Vector3 Normalize(const Vector3 &v) {
  float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
  if (length == 0)
    return Vector3{0, 0, 0};
  return Vector3{v.x / length, v.y / length, v.z / length};
}

// Leer nombre del jugador desde memoria y convertirlo a UTF-8
std::string ReadPlayerName(uintptr_t nameAddr) {
  return ConvertUTF16ToUTF8(ReadWideString(nameAddr));
}

// Obtener ID del arma equipada (64-bit: Player -> Weapon(0x740) ->
// ActiveSlot(0xA8/0xA0) -> WeaponID(0x3C))
uint32_t zGetInfoW(uintptr_t player, bool zWOnScan = true) {
  if (!zWOnScan || !IsValidGuestPtrZ(player))
    return 0;

  uintptr_t weaponBag = 0;
  if (ReadZ(player + Weapon, weaponBag) && IsValidGuestPtrZ(weaponBag)) {
    uintptr_t activeWpn = 0;
    if ((!ReadZ(weaponBag + 0xA8, activeWpn) || !IsValidGuestPtrZ(activeWpn)) &&
        (!ReadZ(weaponBag + 0xA0, activeWpn) || !IsValidGuestPtrZ(activeWpn))) {
      activeWpn = 0;
    }
    if (activeWpn != 0) {
      uint32_t wid = 0;
      if (ReadZ(activeWpn + 0x3C, wid) && wid > 0) {
        return wid;
      }
    }
  }
  return 0;
}

static bool s_weapons[7] = {
    false, false, false, false, false, false, false,
};
static const char *i_weapons[7] = {
    "AWM", "KAR98K", "M828", "AWM-Y", "M24", "KORD", "VSK94",
};

const char *AimKeyNames[] = {"Left Mouse", "Right Mouse", "Middle Mouse",
                             "Shift",      "Control",     "Alt"};

// =========== Esp Armas Nombres ===========
const char *zGetWName(uint32_t ID) {
  switch (ID) {
  case 0:
    return "AK47";
  case 1:
    return "Punos";
  case 2:
    return "M4A1";
  case 3:
    return "USP";
  case 4:
    return "AWM";
  case 5:
    return "M1014";
  case 6:
    return "AK47";
  case 7:
    return "UMP";
  case 8:
    return "MP5";
  case 9:
    return "DESERT EAGLE";
  case 10:
    return "G18";
  case 11:
    return "M14";
  case 12:
    return "SCAR";
  case 13:
    return "VSS";
  case 14:
    return "GROZA";
  case 15:
    return "MP40";
  case 16:
    return "SARTEN";
  case 17:
    return "MACHETE";
  case 18:
    return "SKS";
  case 19:
    return "M249";
  case 20:
    return "M1873";
  case 21:
    return "KAR98K";
  case 24:
    return "FAMAS";
  case 25:
    return "M500";
  case 26:
    return "SVD";
  case 27:
    return "BATE";
  case 28:
    return "XM8";
  case 29:
    return "SPAS12";
  case 30:
    return "M60";
  case 32:
    return "P90";
  case 33:
    return "AN94";
  case 34:
    return "KATANA";
  case 35:
    return "CG15";
  case 39:
    return "PLASMA";
  case 41:
    return "M1887";
  case 43:
    return "THOMPSON";
  case 45:
    return "M828";
  case 46:
    return "AUG";
  case 47:
    return "PARAFAL";
  case 48:
    return "WOODPECKER";
  case 49:
    return "VECTOR";
  case 50:
    return "MAG-7";
  case 51:
    return "HOZ";
  case 54:
    return "KORD";
  case 55:
    return "M1917";
  case 56:
    return "USP-2";
  case 57:
    return "KINGFISHER";
  case 58:
    return "MINI UZI";
  case 60:
    return "MP5 1";
  case 62:
    return "VSS 1";
  case 65:
    return "AWM-Y";
  case 67:
    return "FAMAS 1";
  case 70:
    return "GROZA-X";
  case 71:
    return "M249-X";
  case 72:
    return "SVD-Y";
  case 73:
    return "G36";
  case 75:
    return "M24";
  case 78:
    return "RIFLE CURATIVO";
  case 80:
    return "M4A1 1";
  case 81:
    return "M4A1 2";
  case 82:
    return "M4A1 3";
  case 86:
    return "CHARGE BUSTER";
  case 88:
    return "MAC10";
  case 89:
    return "AC80";
  case 93:
    return "PISTOLA CURATIVA";
  case 99:
    return "ARMA ESCUDO";
  case 100:
    return "LANZALLAMAS";
  case 119:
    return "M1887-X";
  case 120:
    return "MP5 2";
  case 121:
    return "MP5 3";
  case 124:
    return "VSS 2";
  case 125:
    return "VSS 3";
  case 130:
    return "FAMAS 2";
  case 131:
    return "FAMAS 3";
  case 150:
    return "BIZON";
  case 178:
    return "SCAR 1";
  case 179:
    return "SCAR 2";
  case 180:
    return "SCAR 3";
  case 181:
    return "TROGON";
  case 182:
    return "TROGON - GRANADA";
  case 184:
    return "M1014 1";
  case 185:
    return "M1014 2";
  case 186:
    return "M1014 3";
  case 193:
    return "AUG 1";
  case 194:
    return "AUG 2";
  case 195:
    return "AUG 3";
  case 197:
    return "VSK94";
  case 228:
    return "MAC10 1";
  case 229:
    return "MAC10 2";
  case 230:
    return "MAC10 3";
  case 602:
    return "GRANADA CEGADORA";
  case 608:
    return "GRANADA HIELO";
  case 1204:
    return "PARED GLOO";
  case 10449:
    return "TRIPLE SHURIKEN";
  case 21001:
    return "PISTOLA CURATIVA-Y";
  case 21002:
    return "M590";
  case 21003:
    return "HEAVY SHURIKEN";
  case 21004:
    return "LIGHT SHURIKEN";
  default:
    return "Desconocido";
  }
}
const char *zGetWIcon(uint32_t ID) {
  switch (ID) {
  case 0:
    return "K";
  case 1:
    return "h";
  case 2:
    return "b";
  case 3:
    return "+";
  case 4:
    return "L";
  case 5:
    return "j";
  case 6:
    return "K";
  case 7:
    return "3";
  case 8:
    return "f";
  case 9:
    return "9";
  case 10:
    return "A";
  case 11:
    return "&";
  case 12:
    return "-";
  case 13:
    return "5";
  case 14:
    return "P";
  case 15:
    return "W";
  case 16:
    return ".";
  case 17:
    return ":";
  case 18:
    return "U";
  case 19:
    return "M";
  case 20:
    return "=";
  case 21:
    return "i";
  case 24:
    return "E";
  case 25:
    return "B";
  case 26:
    return "[";
  case 27:
    return "F";
  case 28:
    return "`";
  case 29:
    return ")";
  case 30:
    return "'";
  case 32:
    return "4";
  case 33:
    return "/";
  case 34:
    return ">";
  case 35:
    return "]";
  case 39:
    return "R";
  case 41:
    return "S";
  case 43:
    return "<";
  case 45:
    return "#";
  case 46:
    return "e";
  case 47:
    return "I";
  case 48:
    return "C";
  case 49:
    return "N";
  case 50:
    return "Q";
  case 51:
    return "V";
  case 54:
    return ";";
  case 55:
    return "c";
  case 56:
    return "+";
  case 57:
    return ",";
  case 58:
    return "O";
  case 60:
    return "f";
  case 62:
    return "5";
  case 65:
    return "L";
  case 67:
    return "E";
  case 70:
    return "P";
  case 72:
    return "[";
  case 71:
    return "M";
  case 73:
    return "D";
  case 75:
    return "8";
  case 78:
    return "(";
  case 80:
    return "b";
  case 81:
    return "b";
  case 82:
    return "b";
  case 86:
    return "T";
  case 88:
    return "%";
  case 89:
    return "G";
  case 93:
    return "_";
  case 99:
    return "$";
  case 100:
    return "Y";
  case 119:
    return "S";
  case 120:
    return "f";
  case 121:
    return "f";
  case 124:
    return "5";
  case 125:
    return "5";
  case 130:
    return "E";
  case 131:
    return "E";
  case 150:
    return "a";
  case 178:
    return "-";
  case 179:
    return "-";
  case 180:
    return "-";
  case 181:
    return "*";
  case 182:
    return "*";
  case 184:
    return "j";
  case 185:
    return "j";
  case 186:
    return "j";
  case 193:
    return "e";
  case 194:
    return "e";
  case 195:
    return "e";
  case 197:
    return "Z";
  case 228:
    return "%";
  case 229:
    return "%";
  case 230:
    return "%";
  case 602:
    return "1";
  case 608:
    return "1";
  case 1204:
    return "g";
  case 10449:
    return "m";
  case 21001:
    return "_";
  case 21002:
    return "?";
  case 21003:
    return "k";
  case 21004:
    return "l";
  default:
    return "n";
  }
}
void zRenderWeapon(const ImFont *zFont, ImVec2 Pos, ImColor Color, bool borde,
                   float size, const char *zIDW) {
  auto DrawList = ImGui::GetForegroundDrawList();
  if (borde) {
    ImU32 black = IM_COL32(0, 0, 0, 255);
    DrawList->AddText(zFont, size, ImVec2(Pos.x - 1, Pos.y - 1), black, zIDW);
    DrawList->AddText(zFont, size, ImVec2(Pos.x + 1, Pos.y - 1), black, zIDW);
    DrawList->AddText(zFont, size, ImVec2(Pos.x - 1, Pos.y + 1), black, zIDW);
    DrawList->AddText(zFont, size, ImVec2(Pos.x + 1, Pos.y + 1), black, zIDW);
  }

  DrawList->AddText(zFont, size, Pos, Color, zIDW);
}

bool IsWeaponSelected(uint32_t weaponId) {
  if (weaponId == 0)
    return false;

  switch (weaponId) {
  case 4:
    return s_weapons[0]; // AWM
  case 21:
    return s_weapons[1]; // KAR98K
  case 45:
    return s_weapons[2]; // M828
  case 65:
    return s_weapons[3]; // AWM-Y
  case 75:
    return s_weapons[4]; // M24
  case 54:
    return s_weapons[5]; // KORD
  case 197:
    return s_weapons[6]; // VSK94
  default:
    return false;
  }
}

// Esp Team
Bool3 IsTeamVar = Bool3::Unknown;

// Definiciones de Juegos
std::string GamePackage;

// Offsets Principales
uintptr_t Il2Cpp;
uintptr_t InitBase;
uintptr_t StaticClass;
uintptr_t DictionaryEntities;
uintptr_t WukongOrion;
uintptr_t ViewMatrix;

// Offsets Partida
uintptr_t MatchStatus;
uintptr_t CurrentMatch;
uintptr_t LockedAimingCollider;

// Offsets Jugador
uintptr_t LocalPlayer;
uintptr_t Player_IsDead;
uintptr_t Player_Name;
uintptr_t Player_Data;
uintptr_t Player_ShadowBase;
uintptr_t AvatarManager;
uintptr_t Avatar;
uintptr_t Avatar_IsVisible;
uintptr_t Avatar_Data;
uintptr_t Avatar_Data_IsTeam;
uintptr_t HealdShieldEP;
uintptr_t XPose;

// Offsets de la Camara
uintptr_t FollowCamera;
uintptr_t Camera;
uintptr_t AimRotation;
uintptr_t MainCameraTransform;

// Offsets de Armas
uintptr_t WeaponData;
uintptr_t WeaponRecoil;

// Offsets de Exploits
uintptr_t LocalPlayerAttributes;
uintptr_t NoReloadOffset;
uintptr_t MedikitOffset;
uintptr_t Speed;
uintptr_t RageCollider;
uintptr_t BaseProfileInfo;
uintptr_t PlayerIDOffset;
uintptr_t AmmoOffs;
uintptr_t FasFireOffs;
uintptr_t OffsQuickSwitch;
uintptr_t AimSilent1;
uintptr_t AimSilent2;
uintptr_t AimSilent3;

// Offsets de Huesos
uintptr_t Head;

// === Torso / Core ===
uintptr_t Spine;
uintptr_t Root;
uintptr_t Hip;

// === Left Arm ===
uintptr_t LeftSholder;
uintptr_t LeftElbow;
uintptr_t LeftWrist;
uintptr_t LeftHand;

// === Right Arm ===
uintptr_t RightSholder;
uintptr_t RightElbow;
uintptr_t RightWrist;
uintptr_t RightHand;

// === Left Leg ===
uintptr_t LeftCalf;
uintptr_t LeftFoot;

// === Right Leg ===
uintptr_t RightCalf;
uintptr_t RightFoot;

// Inicializar offsets según el juego
void initOffsets(int game) {
  if (game == 0) {
    // FF Normal (Pie64 / ARM64 v2.120.1)
    GamePackage = "com.dts.freefireth";

    // Offsets Principales
    Il2Cpp = 0x0;
    InitBase =
        0xAC1E768; // COW.GameFacade_TypeInfo (.got 0xA72E4E0 -> .bss 0xAC1E768)
    StaticClass = 0xB8; // Il2CppClass::static_fields
    DictionaryEntities =
        0x140; // JMAGGLCNGIG::GOFLDILNLBA (Dictionary<PlayerID, Player>)
    WukongOrion = 0x14A0; // Player::get_AvatarTransformTargetModelType
    ViewMatrix = 0x188;   // Unity::Camera WorldToClipMatrix

    // Offsets Partida
    MatchStatus = 0xCC;  // JMAGGLCNGIG::LOEPAKMFNJO (KEAPJFONHFM)
    CurrentMatch = 0x90; // MatchGame::m_Match
    LockedAimingCollider =
        0x80; // AttackableEntity::<AONPKGBGHHI>k__BackingField

    // Offsets Jugador
    LocalPlayer = 0xD8;         // JMAGGLCNGIG::MHJCLOPOBAA
    Player_IsDead = 0x7C;       // AttackableEntity::CGJLEBOGBNP
    Player_Name = 0x490;        // Player::BDHGDLFDHAL
    Player_Data = 0x70;         // ReplicationEntity::m_PRIDataPool
    Player_ShadowBase = 0x24A8; // PlayerNetwork::m_ShadowState
    AvatarManager = 0x770;      // Player::GGJOLDEEIEN
    Avatar = 0x138;             // AvatarManager::LHEDBMJJOLM (UmaAvatarSimple)
    Avatar_IsVisible = 0x101;   // UmaAvatarSimple::IsVisible
    Avatar_Data = 0x28;         // UMAAvatarBase::umaData
    Avatar_Data_IsTeam = 0x81;  // UMAData::isTeammate
    HealdShieldEP =
        0x18;     // ReplicationDataPool Int32 offset (unsafe deref if ptr)
    XPose = 0x7C; // FCIFKKJNAJF::PPICJIABHON

    // Offsets de la Camara
    FollowCamera = 0x690; // Player::AHNCPOJPPCL
    Camera = 0x30;        // CameraControllerBase::AFMGCAELKBD
    AimRotation =
        0x614; // Player::<AKKPEKIHGAH>k__BackingField (GetAimRotation)
    MainCameraTransform = 0x3E8; // Player::MainCameraTransform

    // Offsets de Armas
    Weapon =
        0x740; // Player::BKEPAKCAGNJ (WeaponBag -> +0xA8/+0xA0 HBIBDMMOOOK)
    WeaponData = 0x80; // HBIBDMMOOOK::LIOAEBKKBFH
    WeaponRecoil = 0x10;

    // Offsets de Exploits
    LocalPlayerAttributes = 0x768; // Player::IODLOCEJIOK
    NoReloadOffset = 0x111;        // PlayerAttributes::ShootNoReload
    Speed = 0x2C0;                 // PlayerAttributes::RunSpeedUpScale
    RageCollider = 0xB58;          // Player::DKJDPLPJNOO
    isFiringOffset = 0x848;        // Player::<AHDLLHMLNFI>k__BackingField
    BaseProfileInfo = 0x24D0; // PlayerNetwork::GFBBIPJFPAD (BaseProfileInfo)
    PlayerIDOffset = 0x418;   // Player::MHGFKKALMDK + 0x10 (IKNFINCJNLH)
    AmmoOffs = 0x608;
    AimSilent1 = 0xE50; // Player::FDMIEDDNCEC (LastAimingInfoFromWeapon)
    AimSilent2 = 0x40;  // CGKJLKPMGDJ::HLDECMJFKJK
    AimSilent3 = 0x34;  // CGKJLKPMGDJ::DOJDNHCGFGK

    // Offsets de Huesos
    Head = 0x6A0; // Player::GBKFHDFCPMD

    // === Torso / Core ===
    Spine = 0x6B0; // Player::FFFPCADFFGA
    Root = 0x6C8;  // Player::IIPBIDIBJDK
    Hip = 0x6A8;   // Player::COBFGNOIPMF

    // === Left Arm ===
    LeftSholder = 0x708; // Player::FFDPGNIKAEK
    LeftElbow = 0x730;   // Player::IMLDFGHNLBP
    LeftWrist = 0x720;   // Player::CLCEEJMGBGE
    LeftHand = 0x6F8;    // Player::ONEIIEEJLOC

    // === Right Arm ===
    RightSholder = 0x710; // Player::FOELKAHABCD
    RightElbow = 0x728;   // Player::DJAOGHBOBOJ
    RightWrist = 0x718;   // Player::JLAECGNPCHC
    RightHand = 0x698;    // Player::EPDCPFACIPG

    // === Left Leg ===
    LeftCalf = 0x6D8; // Player::GPIBDOCMHBE
    LeftFoot = 0x6E8; // Player::GMJLIMFHMAE

    // === Right Leg ===
    RightCalf = 0x6E0; // Player::EMNIJJCEKDD
    RightFoot = 0x6F0; // Player::JMHBBGIKBNO
  } else if (game == 1) {
    // FF MAX
    GamePackage = "com.dts.freefiremax";

    // Offsets Principales
    Il2Cpp = 0x0;
    InitBase = 0xA3F438C;
    StaticClass = 0x5C;
    DictionaryEntities = 0x68;
    WukongOrion = 0xB5C;
    ViewMatrix = 0x15E8;

    // Offsets Partida
    MatchStatus = 0x3C;
    CurrentMatch = 0x50;
    LockedAimingCollider = 0x50;

    // Offsets Jugador
    LocalPlayer = 0x7C;
    Player_IsDead = 0x4C;
    Player_Name = 0x28C;
    Player_Data = 0x44;
    Player_ShadowBase = 0x15E8;
    AvatarManager = 0x460;
    Avatar = 0x94;
    Avatar_IsVisible = 0x7C;
    Avatar_Data = 0x10;
    Avatar_Data_IsTeam = 0x51;
    HealdShieldEP = 0x10;
    XPose = 0x78;

    // Offsets de la Camara
    FollowCamera = 0x3F0;
    Camera = 0x14;
    AimRotation = 0x3A8;
    MainCameraTransform = 0x1C0;

    // Offsets de Armas
    Weapon = 0x39C;
    WeaponData = 0x58;
    WeaponRecoil = 0xC;

    // Offsets de Exploits
    LocalPlayerAttributes = 0x424;
    NoReloadOffset = 0x89;
    Speed = 0x1C0;
    RageCollider = 0x40C;
    isFiringOffset = 0x4A8;
    BaseProfileInfo = 0x14B8;
    PlayerIDOffset = 0x1C8;
    AmmoOffs = 0x3F8;
    AimSilent1 = 0x87C;
    AimSilent2 = 0x38;
    AimSilent3 = 0x2C;

    // Offsets de Huesos
    Head = 0x3F8;

    // === Torso / Core ===
    Spine = 0x3C8;
    Root = 0x40C;
    Hip = 0x408;

    // === Left Arm ===
    LeftSholder = 0x42C;
    LeftElbow = 0x43C;
    LeftWrist = 0x3BC;
    LeftHand = 0x424;

    // === Right Arm ===
    RightSholder = 0x430;
    RightElbow = 0x440;
    RightWrist = 0x420;
    RightHand = 0x3FC;

    // === Left Leg ===
    LeftCalf = 0x414;
    LeftFoot = 0x41C;

    // === Right Leg ===
    RightCalf = 0x410;
    RightFoot = 0x418;

    //// Offsets Principales
    // Il2Cpp = 0x0;
    // InitBase = 0x9AF9D60;
    // StaticClass = 0x5C;
    // DictionaryEntities = 0x68;
    // WukongOrion = 0xB5C;
    // ViewMatrix = 0xBC;

    //// Offsets Partida
    // MatchStatus = 0x3C;
    // CurrentMatch = 0x50;
    // LockedAimingCollider = 0x50;

    //// Offsets Jugador
    // LocalPlayer = 0x44;
    // Player_IsDead = 0x4C;
    // Player_Name = 0x254;
    // Player_Data = 0x44;
    // Player_ShadowBase = 0x14AC;
    // AvatarManager = 0x428;
    // Avatar = 0x94;
    // Avatar_IsVisible = 0x7C;
    // Avatar_Data = 0x10;
    // Avatar_Data_IsTeam = 0x51;
    // HealdShieldEP = 0x10;
    // XPose = 0x78;

    //// Offsets de la Camara
    // FollowCamera = 0x3B8;
    // Camera = 0x14;
    // AimRotation = 0x370;
    // MainCameraTransform = 0x1C0;

    //// Offsets de Armas
    // Weapon = 0x364;
    // WeaponData = 0x54;
    // WeaponRecoil = 0xC;

    //// Offsets de Exploits
    // LocalPlayerAttributes = 0x424;
    // NoReloadOffset = 0x89;
    // Speed = 0x1C0;
    // RageCollider = 0x40C;
    // isFiringOffset = 0x4A8;
    // BaseProfileInfo = 0x14B8;
    // PlayerIDOffset = 0x1C8;
    // AmmoOffs = 0x3F8;
    // AimSilent1 = 0x87C;
    // AimSilent2 = 0x38;
    // AimSilent3 = 0x2C;

    //// Offsets de Huesos
    // Head = 0x3C0;

    //// === Torso / Core ===
    // Spine = 0x3C8;
    // Root = 0x3D4;
    // Hip = 0x3D0;

    //// === Left Arm ===
    // LeftSholder = 0x3F4;
    // LeftElbow = 0x408;
    // LeftWrist = 0x3BC;
    // LeftHand = 0x3EC;

    //// === Right Arm ===
    // RightSholder = 0x3F8;
    // RightElbow = 0x404;
    // RightWrist = 0x3D8;
    // RightHand = 0x3FC;

    //// === Left Leg ===
    // LeftCalf = 0x3DC;
    // LeftFoot = 0x3E4;

    //// === Right Leg ===
    // RightCalf = 0x3E0;
    // RightFoot = 0x3E8;
  } else if (game == 2) {
    // FF MAX TELA
    GamePackage = "com.dts.freefiremax";

    // Offsets Principales
    Il2Cpp = 0x0;
    InitBase = 0xA6C4F7C;
    StaticClass = 0x5C;
    DictionaryEntities = 0x68;
    WukongOrion = 0xB3C;
    ViewMatrix = 0xBC;

    // Offsets Partida
    MatchStatus = 0x74;
    CurrentMatch = 0x50;
    LockedAimingCollider = 0x50;

    // Offsets Jugador
    LocalPlayer = 0x7C;
    Player_IsDead = 0x4C;
    Player_Name = 0x294;
    Player_Data = 0x44;
    Player_ShadowBase = 0x15F0;
    AvatarManager = 0x468;
    Avatar = 0x94;
    Avatar_IsVisible = 0x7C;
    Avatar_Data = 0x10;
    Avatar_Data_IsTeam = 0x51;
    HealdShieldEP = 0xC;
    XPose = 0x78;

    // Offsets de la Camara
    FollowCamera = 0x3f8;
    Camera = 0x14;
    AimRotation = 0x3B0;
    MainCameraTransform = 0x200;

    // Offsets de Armas
    Weapon = 0x3A4;
    WeaponData = 0x58;
    WeaponRecoil = 0xC;

    // Offsets de Exploits
    LocalPlayerAttributes = 0x45C;
    NoReloadOffset = 0x91;
    Speed = 0x1C0;
    RageCollider = 0x44C;
    AmmoOffs = 0x3F8;
    isFiringOffset = 0x4A8;
    BaseProfileInfo = 0x0;
    PlayerIDOffset = 0x00;
    AimSilent1 = 0x87C;
    AimSilent2 = 0x38;
    AimSilent3 = 0x2C;

    // Offsets de Huesos
    Head = 0x400;

    // === Torso / Core ===
    Spine = 0x408;
    Root = 0x414;
    Hip = 0x410;

    // === Left Arm ===
    LeftSholder = 0x434;
    LeftElbow = 0x444;
    LeftWrist = 0x3FC;
    LeftHand = 0x42C;

    // === Right Arm ===
    RightSholder = 0x438;
    RightElbow = 0x448;
    RightWrist = 0x428;
    RightHand = 0x3E4;

    // === Left Leg ===
    LeftCalf = 0x41C;
    LeftFoot = 0x424;

    // === Right Leg ===
    RightCalf = 0x418;
    RightFoot = 0x420;
  }
}

uintptr_t currentPullTarget = 0;
std::unordered_map<uintptr_t, Vector3>
    originalPositions; // Corregí el nombre "originalPositons"

namespace Fakelag {
static std::atomic<bool> activo{false};
static std::atomic<bool> threadRunning{false};
static std::atomic<bool> forceOff{false};

static std::condition_variable cv;
static std::mutex cv_m;

static std::atomic<uint64_t> lastStopMs{0};

static std::thread worker;

static HANDLE hFreezeThread = nullptr;

static uint64_t nowMs() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
      .count();
}

static void StartFreezeThread() {
  if (hFreezeThread == nullptr) {
    AutoFreeze = true;
    hFreezeThread =
        CreateThread(nullptr, 0, ThreadFreezeAuto, nullptr, 0, nullptr);
    if (!hFreezeThread) {
      AutoFreeze = false;
      throw std::runtime_error("CreateThread(FreezeThreadKyro) failed");
    }
    SetThreadPriority(hFreezeThread, THREAD_PRIORITY_BELOW_NORMAL);
  }
}

// Parar el hilo “freeze” limpiamente
static void StopFreezeThread() {
  if (hFreezeThread) {
    AutoFreeze = false;
    DWORD wait = WaitForSingleObject(hFreezeThread, 200);
    CloseHandle(hFreezeThread);
    hFreezeThread = nullptr;
  } else {
    AutoFreeze = false;
  }
}

// Forzador público (interrumpe sleeps y apaga freeze)
inline void ForceOff() {
  forceOff.store(true, std::memory_order_relaxed);
  cv.notify_all();
  StopFreezeThread();
}
} // namespace Fakelag

float VelocidadMagnet = 0.016f;
float FuerzaMagnet = 0.05f;
int HuesoMagnetIndex = 0;
uintptr_t objetivoMagnetActual = 0;
std::unordered_map<uintptr_t, Vector3> posicionesOriginalesMagnet;
float tiempoAtraccionMagnet = 0.0f;
std::chrono::steady_clock::time_point ultimoDisparoMagnet;
int cooldownDisparoMagnet = 500.0f;

uintptr_t offsetsHuesosMagnet[] = {Head, Spine, Hip};

// Obtener la posición del nodo (hueso) de una entidad
Vector3 GetEntityRootPosition(uintptr_t entity) {
  Vector3 pos = Vector3::Zero();
  uintptr_t rootTransform;
  if (ReadZ(entity + Root, rootTransform)) {
    GetNodePosition(rootTransform, pos);
  }
  return pos;
}

struct ColorRGBA {
  float r, g, b, a;
  ColorRGBA(float r = 0, float g = 0, float b = 0, float a = 1)
      : r(r), g(g), b(b), a(a) {}
};

ColorRGBA CustomSkyColor(0.0f, 0.0f, 0.0f, 1.0f); // Negro
ColorRGBA OriginalSkyColor(0.0f, 0.0f, 0.0f, 1.0f);
bool firstTimeNightMode = true;

Vector3 GetLocalPlayerPosition() {
  Vector3 pos{};
  uintptr_t localPlayer;
  if (ReadZ(Il2Cpp + InitBase + LocalPlayer, localPlayer))
    ReadZ(localPlayer + Player_Data + XPose, pos);
  return pos;
}

float GetDistance(ImVec2 a, ImVec2 b) {
  float dx = a.x - b.x;
  float dy = a.y - b.y;
  return sqrtf(dx * dx + dy * dy);
}

// Thread para inicializar ADB en background sin afectar FPS
static std::atomic<bool> adbThreadRunning = false;
static std::atomic<bool> adbInitialized = false;

static std::vector<uintptr_t>
ExtractIl2CppCandidatesFromMaps(const std::string &mapsOut,
                                const char *targetLib = "libil2cpp.so") {
  struct MapSeg {
    uintptr_t start = 0;
    uintptr_t end = 0;
    uintptr_t fileOff = 0;
    bool isRw = false;
    bool isRx = false;
  };

  std::vector<MapSeg> segs;
  std::istringstream iss(mapsOut);
  std::string line;
  while (std::getline(iss, line)) {
    if (targetLib && line.find(targetLib) == std::string::npos)
      continue;
    std::istringstream ls(line);
    std::string rangeTok, permsTok, offTok;
    if (!(ls >> rangeTok >> permsTok >> offTok))
      continue;
    size_t dash = rangeTok.find('-');
    if (dash == std::string::npos || dash == 0)
      continue;

    MapSeg seg;
    seg.start = strtoull(rangeTok.substr(0, dash).c_str(), nullptr, 16);
    seg.end = strtoull(rangeTok.substr(dash + 1).c_str(), nullptr, 16);
    seg.fileOff = strtoull(offTok.c_str(), nullptr, 16);
    seg.isRw =
        (permsTok.size() >= 2 && permsTok[0] == 'r' && permsTok[1] == 'w');
    seg.isRx =
        (permsTok.size() >= 3 && permsTok[0] == 'r' && permsTok[2] == 'x');
    if (seg.start >= 0x10000ULL && seg.end > seg.start) {
      segs.push_back(seg);
    }
  }

  struct Candidate {
    uintptr_t base = 0;
    int score = 0;
  };
  std::vector<Candidate> cands;
  for (size_t i = 0; i < segs.size(); ++i) {
    if (segs[i].fileOff != 0)
      continue;
    uintptr_t b = segs[i].start;
    bool dup = false;
    for (const auto &c : cands) {
      if (c.base == b) {
        dup = true;
        break;
      }
    }
    if (dup)
      continue;

    int rwCount = 0;
    int rxCount = 0;
    int groupSegs = 0;
    // En ARM64 Free Fire libil2cpp ocupa ~0xAF85000..0xB200000 bytes contiguos;
    // ignorar mmaps aislados de solo lectura (offset 0 sin segmentos rw-p
    // siguientes).
    for (const auto &s : segs) {
      if (s.start >= b && s.start < b + 0x15000000ULL) {
        ++groupSegs;
        if (s.isRw)
          ++rwCount;
        if (s.isRx)
          ++rxCount;
      }
    }
    int score = (rwCount > 0 ? 1000 : 0) + (rxCount > 0 ? 100 : 0) +
                groupSegs * 10 + rwCount;
    cands.push_back({b, score});
  }

  std::stable_sort(
      cands.begin(), cands.end(),
      [](const Candidate &a, const Candidate &b) { return a.score > b.score; });

  std::vector<uintptr_t> result;
  for (const auto &c : cands)
    result.push_back(c.base);
  if (result.empty()) {
    std::string single = ExtraerLibAddressZ(mapsOut);
    if (!single.empty()) {
      uintptr_t val = uIntExtrZ(single);
      if (val != 0)
        result.push_back(val);
    }
  }
  return result;
}

DWORD WINAPI ADBInitThread(LPVOID lpParam) {
  (void)lpParam;

  EspADB = "Iniciando ADB (server)...";
  AdbStartServer_NoBlock();
  Sleep(100);

  // Esperar brevemente pVMAddr para validar candidatos contra la RAM del emulador actual
  for (int w = 0; w < 20 && pVMAddr == nullptr; ++w)
    Sleep(100);

  std::string chosenDevice;
  for (int attempt = 0; attempt < 60 && Il2Cpp == 0; ++attempt) {
    auto devices = GetCandidateAdbDeviceIds();
    if (devices.empty()) {
      EspADB = "ADB sin dispositivo (activa ADB en ajustes)";
      Sleep(1000);
      continue;
    }

    uintptr_t elfFallbackCand = 0;
    std::string elfFallbackDev;
    uintptr_t rawFallbackCand = 0;
    std::string rawFallbackDev;
    bool anyPidFound = false;

    for (const auto &deviceId : devices) {
      EspADB = "ADB " + deviceId + ": pidof...";
      std::string pidOut = AdbRunCapture_NoWindow(
          "-s " + deviceId + " shell \"pidof " + GamePackage + "\"", 2500);
      std::string gamePid;
      {
        std::istringstream piss(pidOut);
        std::string tok;
        while (piss >> tok) {
          bool digits = !tok.empty() &&
                        std::all_of(tok.begin(), tok.end(), [](unsigned char c) {
                          return std::isdigit(c) != 0;
                        });
          if (digits)
            gamePid = tok;
        }
      }
      if (gamePid.empty())
        continue;
      anyPidFound = true;
      EspADB = "ADB " + deviceId + " pid=" + gamePid + " maps...";

      std::string mapsOut;
      static const char *suPaths[] = {"/system/xbin/bstk/su",
                                      "/boot/android/android/system/xbin/bstk/su",
                                      "su"};
      for (const char *suBin : suPaths) {
        std::string cmd = "-s " + deviceId + " shell \"" + std::string(suBin) +
                          " -c 'grep libil2cpp.so /proc/" + gamePid + "/maps'\"";
        std::string out = AdbRunCapture_NoWindow(cmd, 3000);
        if (out.find("libil2cpp.so") != std::string::npos &&
            out.find('-') != std::string::npos) {
          mapsOut = out;
          break;
        }
      }
      if (mapsOut.empty()) {
        std::string directOut = AdbRunCapture_NoWindow(
            "-s " + deviceId + " shell \"grep libil2cpp.so /proc/" + gamePid +
            "/maps\"", 3000);
        if (directOut.find("libil2cpp.so") != std::string::npos &&
            directOut.find('-') != std::string::npos) {
          mapsOut = directOut;
        }
      }

      std::vector<uintptr_t> cands;
      if (!mapsOut.empty()) {
        cands = ExtractIl2CppCandidatesFromMaps(mapsOut, "libil2cpp.so");
      } else {
        std::string legacyAddr =
            ShellGetAddressNoSuZ("grep libil2cpp.so /proc/" + gamePid + "/maps");
        if (!legacyAddr.empty()) {
          uintptr_t val = uIntExtrZ(legacyAddr);
          if (val != 0)
            cands.push_back(val);
        }
      }

      for (uintptr_t cand : cands) {
        if (rawFallbackCand == 0) {
          rawFallbackCand = cand;
          rawFallbackDev = deviceId;
        }
        int vCpu = -1;
        uintptr_t vGf = 0, vSf = 0;
        bool vElf = false;
        if (ValidateIl2CppCandidateInVmm(cand, vCpu, vGf, vSf, vElf)) {
          Il2Cpp = cand;
          chosenDevice = deviceId;
          g_lastGameCpuIdx = (vCpu >= 0) ? vCpu : 0;
          g_diagGf.store(vGf, std::memory_order_relaxed);
          g_diagSf.store(vSf, std::memory_order_relaxed);
          g_diagElf.store(1, std::memory_order_relaxed);
          break;
        }
        if (vElf && elfFallbackCand == 0) {
          elfFallbackCand = cand;
          elfFallbackDev = deviceId;
          g_diagGf.store(vGf, std::memory_order_relaxed);
          g_diagSf.store(vSf, std::memory_order_relaxed);
          g_diagElf.store(1, std::memory_order_relaxed);
        }
      }
      if (Il2Cpp != 0)
        break;
    }

    if (Il2Cpp == 0 && elfFallbackCand != 0) {
      Il2Cpp = elfFallbackCand;
      chosenDevice = elfFallbackDev;
    } else if (Il2Cpp == 0 && rawFallbackCand != 0) {
      Il2Cpp = rawFallbackCand;
      chosenDevice = rawFallbackDev;
    }

    if (Il2Cpp == 0) {
      EspADB = anyPidFound
                   ? ("ADB " + devices[0] + " sin libil2cpp/root")
                   : ("ADB " + devices[0] + ": abre Free Fire");
      Sleep(1000);
    }
  }

  g_activeAdbDevice = chosenDevice;
  if (Il2Cpp != 0) {
    ClearEspCacheZ();
    EspADB = "The Abd is active! (" + chosenDevice + ")";
    std::ostringstream oss;
    oss << "Motor listo (" << chosenDevice << " libil2cpp: 0x" << std::hex
        << Il2Cpp << ")";
    MemoryLogs = oss.str();
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 3000,
        GetColorU32(c::element::notify::green_status));
  } else {
    EspADB = "ADB Failed";
    MemoryLogs =
        "Error: No se pudo obtener libil2cpp.so (abre la partida / activa ADB)";
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 4000,
        GetColorU32(c::element::notify::red_status));
  }

  adbInitialized = true;
  adbThreadRunning = false;
  return 0;
}

HWND INJECTESPADB() {
  static bool initialized = false;
  static HWND cachedHwnd = NULL;

  if (initialized && cachedHwnd != NULL) {
    return cachedHwnd;
  }

  auto vmm = GetModuleHandleA("BstkVMM.dll");
  if (!vmm) {
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(), "Error: BstkVMM.dll no cargado", 3000,
        GetColorU32(c::element::notify::red_status));
    return NULL;
  }

  auto readFunc = (PGMPhysReadFunc)GetProcAddress(vmm, "PGMPhysRead");
  if (!readFunc) {
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(), "Error: PGMPhysRead no encontrado",
        3000, GetColorU32(c::element::notify::red_status));
    return NULL;
  }

  static bool hooksInitialized = false;
  if (!hooksInitialized) {
    MH_Initialize();
    MH_STATUS st = MH_CreateHook((LPVOID)readFunc, HookedPGMPhysRead,
                                 (LPVOID *)&ogPhysRead);
    if (st != MH_OK && st != MH_ERROR_ALREADY_CREATED) {
      notificationSystem.AddNotification(
          ICON_WARNING, TituloVynx.c_str(), "Error creando hook BstkVMM", 3000,
          GetColorU32(c::element::notify::red_status));
      return NULL;
    }
    st = MH_EnableHook((LPVOID)readFunc);
    if (st != MH_OK && st != MH_ERROR_ENABLED) {
      notificationSystem.AddNotification(
          ICON_WARNING, TituloVynx.c_str(), "Error activando hook BstkVMM",
          3000, GetColorU32(c::element::notify::red_status));
      return NULL;
    }
    hooksInitialized = true;
  }

  int attempts = 0;
  while (vmPtr == nullptr && attempts < 300) {
    Sleep(10);
    attempts++;
  }

  if (vmPtr == nullptr) {
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(),
        "Error: vmPtr nulo al leer memoria VM", 3000,
        GetColorU32(c::element::notify::red_status));
    return NULL;
  }

  ogCPU = (VMMGetCpuByIdFunc)GetProcAddress(vmm, "VMMGetCpuById");
  ogCast = (PGMPhysGCPtr2GCPhysFunc)GetProcAddress(vmm, "PGMPhysGCPtr2GCPhys");
  ogWrite = (PGMPhysSimpleWriteGCPhysFunc)GetProcAddress(
      vmm, "PGMPhysSimpleWriteGCPhys");

  if (!ogCPU || !ogCast || !ogWrite) {
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(), "Error: exports VMM faltantes", 3000,
        GetColorU32(c::element::notify::red_status));
    return NULL;
  }

  InitializeZ(vmPtr);
  CambiarDirectoryZ(GetExeDirectoryZ());

  if (!adbThreadRunning && !adbInitialized) {
    adbThreadRunning = true;
    HANDLE hThread = CreateThread(NULL, 0, ADBInitThread, NULL, 0, NULL);
    if (hThread) {
      CloseHandle(hThread);
    }
  }

  cachedHwnd = FindRenderWindow();

  if (!initialized && cachedHwnd != NULL) {
    EspMode = true;
    MemoryLogs = "BstkVMM listo, buscando libil2cpp...";
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(), MemoryLogs.c_str(), 2000,
        GetColorU32(c::element::notify::green_status));
  } else if (cachedHwnd == NULL) {
    notificationSystem.AddNotification(
        ICON_WARNING, TituloVynx.c_str(),
        "Aviso: ventana HD-Player no detectada", 3000,
        GetColorU32(c::element::notify::red_status));
  }

  initialized = true;

  return cachedHwnd;
}

bool FovShow = false;
int Fovcosmos = 200.f;

// Declaraciones externas de variables de configuración de Aimbot y ESP
extern bool Aimlock;
extern float DisRage;
extern float FovIA;
extern ImVec4 lineColorEnemy;
extern bool ScopeSniperEnable;
extern int SelectBoneAI;
extern bool bSpinbotActive;
extern bool Flywall;
extern bool hasAscended;
extern float lockedY;

// Declaraciones externas de variables adicionales para Keybind.h y main.cpp
extern std::string nameop;
extern bool TptoplayerActivate;
extern bool GhostLagActivate;
extern int AimbotMode;
extern const char *AimbotSelected[];
extern bool AimbotStatus;
extern int AimbotKey;
extern bool AimbotActive;
extern bool g_isInMatch;
extern int Cameraleft;
extern bool SpeedHackEnable;
extern float SpeedHackScale;
extern bool CamFovEnable;
extern float CamFovOffset;
extern float CamBackOffset;
extern bool CamLeftActive;
extern bool MouseAimEnable;
extern float MouseAimSmooth;
extern int MouseAimKey;
extern int ExtAimBone;
extern int ExtAimTrigger;
extern bool ExtAimVisCheck;
extern bool ExtAimIgnoreKnocked;
extern float FlyHeightOffset;
extern bool TeleportV2Enable;
extern int TeleportV2Key;
extern float TeleportV2Speed;
extern bool BrutalSilentEnable;
extern int BrutalSilentKey;
extern int BrutalSilentHeadRate;
extern bool BrutalSilentLead;
extern bool BrutalSilentAggressive;
extern bool ComboSilentTpEnable;
extern int ComboSilentTpKey;
extern int ComboSilentTpMode;
extern bool ComboSilentLagEnable;
extern int ComboSilentLagKey;
extern int ComboLagMode;
extern float ComboLagMaxSec;
extern float RecoilPercent;
extern bool AimOnFire;
extern bool AimOnScope;
extern bool AimStickyLock;
extern bool AttrWeapon2Plus;
extern bool SkylerInfinitEnable;
extern bool BackJumpEnable;
extern bool FreezeCamEnable;
extern bool QuickSwitchEnable;
extern bool NoRecoilV1Flags;
extern bool NoRecoilV2Floats;
extern bool NoRecoilV4AntiKick;
extern bool NoRecoilV5Curves;
extern bool NightModeDumpEnable;
extern bool QuickSwitchAwmEnable;
extern bool SniperScopeDumpEnable;

namespace DumpFeatures {
// Offsets verificados en dump.cs + 754a64e00000-libil2cpp.so (ARM64 v2.120.1)
constexpr uintptr_t kEngineSwitchMgrTypeInfo = 0xAC1CF48; // .got 0xA7BFDF0
constexpr uintptr_t kGameVarDefTypeInfo = 0xAC1E810;      // .got 0xA72E9C8
constexpr uintptr_t kGameModeMgrTypeInfo = 0xACA9D80;     // .got 0xA7BD790
constexpr uintptr_t kGameModeMgrAltTypeInfo = 0xACAAB48;  // .got 0xA72EE08

constexpr uint32_t kShaderKwBrNightOnBit = (1u << 2);     // BRNIGHT_ON = 2
constexpr uintptr_t kGameFacadeLevelVisualStyle = 0x20C;  // SceneGraphics check
constexpr uintptr_t kBaseGameNightMode = 0xE0;            // BaseGame::<NightMode>
constexpr uintptr_t kGameVarAnimSpeedRunAWM = 0x3E8;      // GameVarDef::AnimSpeedRunAWM
constexpr uintptr_t kGameVarSwitchWpnInterval = 0x478;    // GameVarDef::SwitchWeaponInterval
constexpr uintptr_t kGameVarNightModeRestore = 0x4123;    // EnableEnvWeatherZoneNightModeRestore
constexpr uintptr_t kPlayerPullBoltTimer = 0x16CC;        // Player::OnSniperPullBoltStarted
constexpr uintptr_t kSniperShowCrosshair = 0xAC4;         // GameModeSetting::IsNormalUseSniperShowCrosshair

inline bool ReadStaticFields(uintptr_t typeInfoRva, uintptr_t &outSf) {
  outSf = 0;
  if (StaticClass != 0xB8 || typeInfoRva == 0)
    return false;
  uintptr_t klass = 0;
  if (!ReadZ(Il2Cpp + typeInfoRva, klass) || !IsValidGuestPtrZ(klass))
    return false;
  uintptr_t sf = 0;
  if (!ReadZ(klass + StaticClass, sf) || !IsValidGuestPtrZ(sf))
    return false;
  outSf = sf;
  return true;
}

inline void ApplyNoRecoilV5Curves(uintptr_t localPlayer, bool enable,
                                  float recoilPercent) {
  static std::unordered_map<uintptr_t, std::vector<float>> s_savedArrays;
  static std::unordered_map<uintptr_t, std::pair<uint8_t, uint8_t>> s_savedFlags;
  static bool s_wasOn = false;

  if (!enable) {
    if (s_wasOn) {
      s_wasOn = false;
      for (const auto &kv : s_savedArrays) {
        if (!IsValidGuestPtrZ(kv.first))
          continue;
        for (size_t i = 0; i < kv.second.size(); ++i)
          WriteZ<float>(kv.first + 0x20u + i * sizeof(float), kv.second[i]);
      }
      for (const auto &kv : s_savedFlags) {
        if (!IsValidGuestPtrZ(kv.first))
          continue;
        WriteZ<uint8_t>(kv.first + 0x214u, kv.second.first);
        WriteZ<uint8_t>(kv.first + 0x215u, kv.second.second);
      }
      s_savedArrays.clear();
      s_savedFlags.clear();
    }
    return;
  }

  s_wasOn = true;
  if (!IsValidGuestPtrZ(localPlayer))
    return;

  uintptr_t weaponBag = 0;
  if (!ReadZ(localPlayer + Weapon, weaponBag) || !IsValidGuestPtrZ(weaponBag))
    return;
  uintptr_t activeWpn = 0;
  if (!ReadZ(weaponBag + 0xA8u, activeWpn) || !IsValidGuestPtrZ(activeWpn)) {
    if (!ReadZ(weaponBag + 0xA0u, activeWpn) || !IsValidGuestPtrZ(activeWpn))
      return;
  }

  uintptr_t profiles[3] = {0, 0, 0};
  int profCount = 0;
  uintptr_t pMain = 0;
  if (ReadZ(activeWpn + 0x4A0u, pMain) && IsValidGuestPtrZ(pMain))
    profiles[profCount++] = pMain;
  uintptr_t pWrap = 0;
  if (ReadZ(activeWpn + 0x498u, pWrap) && IsValidGuestPtrZ(pWrap)) {
    uintptr_t pHip = 0, pAds = 0;
    if (ReadZ(pWrap + 0x18u, pHip) && IsValidGuestPtrZ(pHip) && pHip != pMain)
      profiles[profCount++] = pHip;
    if (ReadZ(pWrap + 0x20u, pAds) && IsValidGuestPtrZ(pAds) && pAds != pMain)
      profiles[profCount++] = pAds;
  }

  const float clampedPct = (std::max)(0.0f, (std::min)(100.0f, recoilPercent));
  const float scale = 1.0f - (clampedPct / 100.0f);
  static const uintptr_t kCurveOffsets[] = {
      0x10u, // adsRecoilPitchCurve
      0x40u, // adsRecoilYawCurve
      0x48u, // recoilReturnCurve
      0x68u, // hipRecoilPitchCurve
      0x80u, // hipRecoilYawCurve
  };

  for (int p = 0; p < profCount; ++p) {
    uintptr_t prof = profiles[p];
    if (s_savedFlags.find(prof) == s_savedFlags.end()) {
      uint8_t bRec = 1, bVis = 1;
      ReadZ(prof + 0x214u, bRec);
      ReadZ(prof + 0x215u, bVis);
      s_savedFlags.emplace(prof, std::make_pair(bRec, bVis));
      if (s_savedFlags.size() > 64)
        s_savedFlags.clear();
    }
    uint8_t curRec = 1, curVis = 1;
    if (ReadZ(prof + 0x214u, curRec) && curRec != 0)
      WriteZ<uint8_t>(prof + 0x214u, 0);
    if (ReadZ(prof + 0x215u, curVis) && curVis != 0)
      WriteZ<uint8_t>(prof + 0x215u, 0);

    for (uintptr_t off : kCurveOffsets) {
      uintptr_t arr = 0;
      if (!ReadZ(prof + off, arr) || !IsValidGuestPtrZ(arr))
        continue;
      uint32_t len = 0;
      if (!ReadZ(arr + 0x18u, len) || len == 0 || len > 128)
        continue;

      auto it = s_savedArrays.find(arr);
      if (it == s_savedArrays.end() || it->second.size() != len) {
        std::vector<float> orig(len, 0.0f);
        bool valid = true;
        for (uint32_t i = 0; i < len; ++i) {
          if (!ReadZ(arr + 0x20u + i * sizeof(float), orig[i]) ||
              !std::isfinite(orig[i]) || fabsf(orig[i]) > 10000.0f) {
            valid = false;
            break;
          }
        }
        if (!valid)
          continue;
        if (s_savedArrays.size() > 256)
          s_savedArrays.clear();
        it = s_savedArrays.emplace(arr, std::move(orig)).first;
      }

      const std::vector<float> &orig = it->second;
      for (uint32_t i = 0; i < len; ++i) {
        const float target = orig[i] * scale;
        float cur = 0.0f;
        const uintptr_t elemAddr = arr + 0x20u + i * sizeof(float);
        if (!ReadZ(elemAddr, cur) || fabsf(cur - target) > 0.0005f)
          WriteZ<float>(elemAddr, target);
      }
    }
  }
}

inline void ApplyNightModeDump(bool enable) {
  static bool s_wasOn = false;
  static bool s_hasVisual = false;
  static uint32_t s_origVisualStyle = 0;
  static bool s_hasKw = false;
  static uint32_t s_origKw = 0;
  static bool s_hasRestore = false;
  static uint8_t s_origRestore = 0;
  static uintptr_t s_savedBaseGame = 0;
  static uint8_t s_origBaseNight = 0;

  uintptr_t gfSf = 0, swSf = 0, gvSf = 0;
  if (!enable) {
    if (s_wasOn) {
      s_wasOn = false;
      if (s_hasVisual && ReadStaticFields(InitBase, gfSf))
        WriteZ<uint32_t>(gfSf + kGameFacadeLevelVisualStyle, s_origVisualStyle);
      if (s_hasKw && ReadStaticFields(kEngineSwitchMgrTypeInfo, swSf))
        WriteZ<uint32_t>(swSf + 0x0u, s_origKw);
      if (s_hasRestore && ReadStaticFields(kGameVarDefTypeInfo, gvSf))
        WriteZ<uint8_t>(gvSf + kGameVarNightModeRestore, s_origRestore);
      if (IsValidGuestPtrZ(s_savedBaseGame))
        WriteZ<uint8_t>(s_savedBaseGame + kBaseGameNightMode, s_origBaseNight);
      s_hasVisual = s_hasKw = s_hasRestore = false;
      s_savedBaseGame = 0;
    }
    return;
  }

  s_wasOn = true;
  if (ReadStaticFields(InitBase, gfSf)) {
    uint32_t vs = 0;
    if (ReadZ(gfSf + kGameFacadeLevelVisualStyle, vs)) {
      if (!s_hasVisual) {
        s_hasVisual = true;
        s_origVisualStyle = vs;
      }
      if ((vs & 1u) == 0u)
        WriteZ<uint32_t>(gfSf + kGameFacadeLevelVisualStyle, vs | 1u);
    }
    uintptr_t curGame = 0;
    if (ReadZ(gfSf + 0x0u, curGame) && IsValidGuestPtrZ(curGame)) {
      if (s_savedBaseGame != curGame) {
        s_savedBaseGame = curGame;
        ReadZ(curGame + kBaseGameNightMode, s_origBaseNight);
      }
      uint8_t bNight = 0;
      if (ReadZ(curGame + kBaseGameNightMode, bNight) && bNight == 0)
        WriteZ<uint8_t>(curGame + kBaseGameNightMode, 1);
    }
  }

  if (ReadStaticFields(kEngineSwitchMgrTypeInfo, swSf)) {
    uint32_t kw = 0;
    if (ReadZ(swSf + 0x0u, kw)) {
      if (!s_hasKw) {
        s_hasKw = true;
        s_origKw = kw;
      }
      if ((kw & kShaderKwBrNightOnBit) == 0u)
        WriteZ<uint32_t>(swSf + 0x0u, kw | kShaderKwBrNightOnBit);
    }
  }

  if (ReadStaticFields(kGameVarDefTypeInfo, gvSf)) {
    uint8_t restoreFlag = 0;
    if (ReadZ(gvSf + kGameVarNightModeRestore, restoreFlag)) {
      if (!s_hasRestore) {
        s_hasRestore = true;
        s_origRestore = restoreFlag;
      }
      if (restoreFlag == 0)
        WriteZ<uint8_t>(gvSf + kGameVarNightModeRestore, 1);
    }
  }
}

inline void ApplyQuickSwitchAwmDump(uintptr_t localPlayer, bool enable) {
  static bool s_wasOn = false;
  static bool s_hasSwitchInt = false;
  static float s_origSwitchInt = 0.0f;
  static bool s_hasAwmSpeed = false;
  static float s_origAwmSpeed = 1.0f;

  uintptr_t gvSf = 0;
  if (!enable) {
    if (s_wasOn) {
      s_wasOn = false;
      if (ReadStaticFields(kGameVarDefTypeInfo, gvSf)) {
        if (s_hasSwitchInt)
          WriteZ<float>(gvSf + kGameVarSwitchWpnInterval, s_origSwitchInt);
        if (s_hasAwmSpeed)
          WriteZ<float>(gvSf + kGameVarAnimSpeedRunAWM, s_origAwmSpeed);
      }
      s_hasSwitchInt = s_hasAwmSpeed = false;
    }
    return;
  }

  s_wasOn = true;
  if (ReadStaticFields(kGameVarDefTypeInfo, gvSf)) {
    float swInt = 0.0f;
    if (ReadZ(gvSf + kGameVarSwitchWpnInterval, swInt) &&
        std::isfinite(swInt) && swInt >= 0.0f && swInt <= 10.0f) {
      if (!s_hasSwitchInt) {
        s_hasSwitchInt = true;
        s_origSwitchInt = swInt;
      }
      if (swInt > 0.001f)
        WriteZ<float>(gvSf + kGameVarSwitchWpnInterval, 0.0f);
    }

    float awmSpd = 0.0f;
    if (ReadZ(gvSf + kGameVarAnimSpeedRunAWM, awmSpd) &&
        std::isfinite(awmSpd) && awmSpd > 0.05f && awmSpd <= 10.0f) {
      if (!s_hasAwmSpeed) {
        s_hasAwmSpeed = true;
        s_origAwmSpeed = awmSpd;
      }
      const float targetSpd = (std::max)(s_origAwmSpeed * 1.65f, 1.85f);
      if (fabsf(awmSpd - targetSpd) > 0.01f)
        WriteZ<float>(gvSf + kGameVarAnimSpeedRunAWM, targetSpd);
    }
  }

  if (IsValidGuestPtrZ(localPlayer)) {
    float boltTimer = 0.0f;
    if (ReadZ(localPlayer + kPlayerPullBoltTimer, boltTimer) &&
        std::isfinite(boltTimer) && boltTimer > 0.001f && boltTimer < 30.0f) {
      WriteZ<float>(localPlayer + kPlayerPullBoltTimer, 0.0f);
    }
  }
}

inline void PatchSettingCrosshair(
    uintptr_t setting,
    std::unordered_map<uintptr_t, uint8_t> &savedSettings) {
  if (!IsValidGuestPtrZ(setting))
    return;
  int maxHp = 0;
  if (!ReadZ(setting + 0x10u, maxHp) || maxHp < 1 || maxHp > 100000)
    return;
  uint8_t curFlag = 0;
  if (!ReadZ(setting + kSniperShowCrosshair, curFlag) || curFlag > 1)
    return;
  if (savedSettings.find(setting) == savedSettings.end()) {
    if (savedSettings.size() > 64)
      savedSettings.clear();
    savedSettings.emplace(setting, curFlag);
  }
  if (curFlag == 0)
    WriteZ<uint8_t>(setting + kSniperShowCrosshair, 1);
}

inline void ApplySniperScopeDump(uintptr_t localPlayer, bool enable,
                                 ImDrawList *dl, float winX, float winY,
                                 float winW, float winH,
                                 bool targetNearCenter) {
  static std::unordered_map<uintptr_t, uint8_t> s_savedSettings;
  static bool s_wasOn = false;

  if (!enable) {
    if (s_wasOn) {
      s_wasOn = false;
      for (const auto &kv : s_savedSettings) {
        if (IsValidGuestPtrZ(kv.first))
          WriteZ<uint8_t>(kv.first + kSniperShowCrosshair, kv.second);
      }
      s_savedSettings.clear();
    }
    return;
  }

  s_wasOn = true;
  uintptr_t mgrSf = 0;
  if (!ReadStaticFields(kGameModeMgrTypeInfo, mgrSf))
    ReadStaticFields(kGameModeMgrAltTypeInfo, mgrSf);

  uintptr_t mgr = 0;
  if (mgrSf != 0 && ReadZ(mgrSf + 0x0u, mgr) && IsValidGuestPtrZ(mgr)) {
    uintptr_t defSetting = 0;
    if (ReadZ(mgr + 0x18u, defSetting))
      PatchSettingCrosshair(defSetting, s_savedSettings);

    uintptr_t dict = 0;
    if (ReadZ(mgr + 0x20u, dict) && IsValidGuestPtrZ(dict)) {
      uintptr_t entries = 0;
      int count = 0;
      if (ReadZ(dict + 0x18u, entries) && IsValidGuestPtrZ(entries) &&
          ReadZ(dict + 0x20u, count) && count > 0 && count <= 64) {
        for (int i = 0; i < count; ++i) {
          const uintptr_t entryAddr = entries + 0x20u + static_cast<uintptr_t>(i) * 0x18u;
          int hashCode = -1;
          uintptr_t val = 0;
          if (ReadZ(entryAddr, hashCode) && hashCode >= 0 &&
              ReadZ(entryAddr + 0x10u, val)) {
            PatchSettingCrosshair(val, s_savedSettings);
          }
        }
      }
    }
  }

  if (IsValidGuestPtrZ(localPlayer)) {
    float boltTimer = 0.0f;
    if (ReadZ(localPlayer + kPlayerPullBoltTimer, boltTimer) &&
        std::isfinite(boltTimer) && boltTimer > 0.001f && boltTimer < 30.0f) {
      WriteZ<float>(localPlayer + kPlayerPullBoltTimer, 0.0f);
    }
  }

  if (dl && winW > 64.0f && winH > 64.0f) {
    const float cx = winX + winW * 0.5f;
    const float cy = winY + winH * 0.5f;
    const ImU32 col =
        targetNearCenter ? IM_COL32(60, 255, 110, 225) : IM_COL32(255, 70, 70, 210);
    const ImU32 outline = IM_COL32(0, 0, 0, 175);
    const float gap = 4.0f;
    const float len = 11.0f;
    dl->AddLine(ImVec2(cx - gap - len, cy), ImVec2(cx - gap, cy), outline, 3.0f);
    dl->AddLine(ImVec2(cx + gap, cy), ImVec2(cx + gap + len, cy), outline, 3.0f);
    dl->AddLine(ImVec2(cx, cy - gap - len), ImVec2(cx, cy - gap), outline, 3.0f);
    dl->AddLine(ImVec2(cx, cy + gap), ImVec2(cx, cy + gap + len), outline, 3.0f);
    dl->AddLine(ImVec2(cx - gap - len, cy), ImVec2(cx - gap, cy), col, 1.4f);
    dl->AddLine(ImVec2(cx + gap, cy), ImVec2(cx + gap + len, cy), col, 1.4f);
    dl->AddLine(ImVec2(cx, cy - gap - len), ImVec2(cx, cy - gap), col, 1.4f);
    dl->AddLine(ImVec2(cx, cy + gap), ImVec2(cx, cy + gap + len), col, 1.4f);
    dl->AddCircleFilled(ImVec2(cx, cy), 1.8f, col);
  }
}
} // namespace DumpFeatures

static HANDLE g_comboLagThread = nullptr;
static HANDLE g_comboLagHandle = nullptr;
static std::atomic<bool> g_comboLagRun{false};
static std::atomic<bool> g_comboLagFailed{false};
static std::atomic<DWORD> g_comboLagLastErr{0};
static int g_comboLagActiveMode = -1;

inline void StopComboWinDivert() {
  g_comboLagRun = false;
  HANDLE hDiv = g_comboLagHandle;
  if (hDiv != nullptr && hDiv != INVALID_HANDLE_VALUE)
    WinDivertShutdown(hDiv, WINDIVERT_SHUTDOWN_BOTH);
  if (g_comboLagThread != nullptr) {
    WaitForSingleObject(g_comboLagThread, 150);
    CloseHandle(g_comboLagThread);
    g_comboLagThread = nullptr;
  }
  g_comboLagHandle = nullptr;
  g_comboLagActiveMode = -1;
}

inline DWORD WINAPI ComboWinDivertWorker(LPVOID param) {
  int mode = static_cast<int>(reinterpret_cast<intptr_t>(param));
  const char *flt = (mode == 1)
                        ? "inbound and udp.PayloadLength >= 48"
                        : "(inbound or outbound) and udp.PayloadLength >= 48";
  HANDLE h = WinDivertOpen(flt, WINDIVERT_LAYER_NETWORK, 0, 0);
  if (h == INVALID_HANDLE_VALUE) {
    g_comboLagLastErr = GetLastError();
    g_comboLagHandle = nullptr;
    g_comboLagRun = false;
    g_comboLagFailed = true;
    return 1;
  }
  g_comboLagHandle = h;
  char packet[0xFFFF];
  UINT packetLen = 0;
  WINDIVERT_ADDRESS addr{};
  while (g_comboLagRun) {
    if (!WinDivertRecv(h, packet, sizeof(packet), &packetLen, &addr))
      continue;
    if (mode == 0) {
      Sleep(100);
      if (g_comboLagRun)
        WinDivertSend(h, packet, packetLen, nullptr, &addr);
    }
  }
  WinDivertClose(h);
  g_comboLagHandle = nullptr;
  return 0;
}

inline void StartComboWinDivert(int mode) {
  if (g_comboLagThread != nullptr && g_comboLagActiveMode == mode &&
      g_comboLagRun)
    return;
  StopComboWinDivert();
  g_comboLagFailed = false;
  g_comboLagLastErr = 0;
  g_comboLagRun = true;
  g_comboLagThread = CreateThread(
      nullptr, 0, ComboWinDivertWorker,
      reinterpret_cast<LPVOID>(static_cast<intptr_t>(mode)), 0, nullptr);
  if (g_comboLagThread != nullptr) {
    g_comboLagActiveMode = mode;
  } else {
    g_comboLagRun = false;
  }
}

inline void ApplySilentAimDelta64(uintptr_t localPlayer,
                                  const Vector3 &aimPos) {
  if (localPlayer == 0 || AimSilent1 == 0)
    return;
  uintptr_t aimInfoPtr = 0;
  if (!ReadZ(localPlayer + AimSilent1, aimInfoPtr) ||
      !IsValidGuestPtrZ(aimInfoPtr) || (aimInfoPtr & 0x7ULL) != 0)
    return;
  Vector3 startPos = {};
  if (!ReadZ<Vector3>(aimInfoPtr + AimSilent2, startPos))
    return;
  if (!std::isfinite(startPos.x) || !std::isfinite(startPos.y) ||
      !std::isfinite(startPos.z) ||
      (startPos.x == 0.0f && startPos.y == 0.0f && startPos.z == 0.0f) ||
      fabsf(startPos.x) >= 10000.0f || fabsf(startPos.y) >= 10000.0f ||
      fabsf(startPos.z) >= 10000.0f)
    return;
  Vector3 finalDelta = aimPos - startPos;
  float deltaLen =
      sqrtf(finalDelta.x * finalDelta.x + finalDelta.y * finalDelta.y +
            finalDelta.z * finalDelta.z);
  if (!std::isfinite(deltaLen) || deltaLen <= 0.0001f || deltaLen >= 1000.0f)
    return;
  Vector3 normDir(finalDelta.x / deltaLen, finalDelta.y / deltaLen,
                  finalDelta.z / deltaLen);
  WriteZ<Vector3>(aimInfoPtr + AimSilent3, normDir);
  WriteZ<Vector3>(aimInfoPtr + AimSilent3, normDir);
  WriteZ<Vector3>(aimInfoPtr + AimSilent3, normDir);
}

inline void ApplyTeleportStep64(uintptr_t localPlayer, const Vector3 &dir,
                                float speed) {
  if (localPlayer == 0)
    return;
  uintptr_t localRootBonePtr = 0;
  uintptr_t slotAddr = 0;
  if (!ReadZ(localPlayer + Root, localRootBonePtr) ||
      !ResolveNodeTransformSlot(localRootBonePtr, slotAddr, true))
    return;
  Vector3 currentPos;
  if (!ReadZ<Vector3>(slotAddr, currentPos))
    return;
  if (!std::isfinite(currentPos.x) || !std::isfinite(currentPos.y) ||
      !std::isfinite(currentPos.z) || fabsf(currentPos.x) > 10000.0f ||
      fabsf(currentPos.y) > 10000.0f || fabsf(currentPos.z) > 10000.0f)
    return;
  float fLen = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
  if (!std::isfinite(fLen) || fLen <= 0.0001f)
    return;
  Vector3 normDir(dir.x / fLen, dir.y / fLen, dir.z / fLen);
  float dt = ImGui::GetIO().DeltaTime;
  if (dt < 0.001f)
    dt = 0.001f;
  if (dt > 0.05f)
    dt = 0.05f;
  Vector3 nextPos = currentPos + normDir * (speed * dt * 5.0f);
  if (!std::isfinite(nextPos.x) || !std::isfinite(nextPos.y) ||
      !std::isfinite(nextPos.z) || fabsf(nextPos.x) > 10000.0f ||
      fabsf(nextPos.y) > 10000.0f || fabsf(nextPos.z) > 10000.0f)
    return;
  WriteZ<Vector3>(slotAddr, nextPos);
}

bool GetBluestacksMiddlePos(POINT &middlePos) {

  HWND HwndEmul = NULL;
  HwndEmul = FindWindowA(NULL, "BlueStacks App Player");
  if (HwndEmul == NULL) {
    HwndEmul = FindWindowA(NULL, "MSI App Player");
    if (HwndEmul == NULL) {
      HwndEmul = FindWindowA(NULL, "BlueStacks");
      if (HwndEmul == NULL) {
        HwndEmul = FindWindowA(NULL, "App Player");
        if (HwndEmul == NULL) {
          HwndEmul = FindWindowA(NULL, "Ultra God");
          if (HwndEmul == NULL) {
            HwndEmul = FindWindowA(NULL, "e4vX Bs4");
            if (HwndEmul == NULL) {
              HwndEmul = FindWindowA(NULL, "@cosmo_byte");
              if (HwndEmul == NULL) {

              } else {
              }
            } else {
            }
          } else {
          }
        } else {
        }
      } else {
      }
    } else {
    }
  }

  RECT clientRect;
  if (!GetClientRect(HwndEmul, &clientRect)) {
    return false;
  }

  middlePos.x = (clientRect.right - clientRect.left) / 2;
  middlePos.y = (clientRect.bottom - clientRect.top) / 2;

  ClientToScreen(HwndEmul, &middlePos);
  return true;
}

Matrix4x4 g_cameraMatrix;

void DrawAnimatedRainbowFOVWithGlow(ImVec2 center, float radius,
                                    float lineThickness, float glowThickness,
                                    int segments = 100,
                                    float rainbowSpeed = 0.2f) {
  auto *drawList = ImGui::GetBackgroundDrawList();
  double time = ImGui::GetTime();
  float hueOffset = fmodf(static_cast<float>(time) * rainbowSpeed, 1.0f);
  if (segments <= 0)
    segments = 100;

  static ImVec2 s_unitCircle100[101];
  static bool s_unitInit = false;
  if (!s_unitInit) {
    for (int i = 0; i <= 100; ++i) {
      float a = (2.0f * IM_PI * i) / 100.0f;
      s_unitCircle100[i] = ImVec2(cosf(a), sinf(a));
    }
    s_unitInit = true;
  }

  ImVec2 ptsBuf[129];
  const ImVec2 *pts = ptsBuf;
  std::vector<ImVec2> dynPts;
  if (segments == 100) {
    for (int i = 0; i <= 100; ++i)
      ptsBuf[i] = ImVec2(center.x + s_unitCircle100[i].x * radius,
                         center.y + s_unitCircle100[i].y * radius);
  } else if (segments <= 128) {
    for (int i = 0; i <= segments; ++i) {
      float a = (2.0f * IM_PI * i) / segments;
      ptsBuf[i] = ImVec2(center.x + cosf(a) * radius, center.y + sinf(a) * radius);
    }
  } else {
    dynPts.resize(static_cast<size_t>(segments) + 1);
    for (int i = 0; i <= segments; ++i) {
      float a = (2.0f * IM_PI * i) / segments;
      dynPts[i] = ImVec2(center.x + cosf(a) * radius, center.y + sinf(a) * radius);
    }
    pts = dynPts.data();
  }

  float glowOpacity = 0.10f;
  for (float thickness = glowThickness; thickness > 1.0f; thickness -= 1.5f) {
    ImU32 glowColor =
        ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, glowOpacity));
    for (int i = 0; i < segments; ++i) {
      drawList->AddLine(pts[i], pts[i + 1], glowColor, thickness);
    }
    glowOpacity *= 0.6f;
  }
  const float invSeg = 1.0f / static_cast<float>(segments);
  for (int i = 0; i < segments; ++i) {
    float hue = fmodf(hueOffset + static_cast<float>(i) * invSeg, 1.0f);
    ImU32 color = ImColor::HSV(hue, 1.0f, 1.0f);
    drawList->AddLine(pts[i], pts[i + 1], color, lineThickness);
  }
}

struct SearchData {
  DWORD pid;
  HWND resultHwnd = nullptr;
};

BOOL CALLBACK EnumChildProc(HWND hWnd, LPARAM lParam) {
  char title[256];
  GetWindowTextA(hWnd, title, sizeof(title));
  std::string windowTitle(title);
  if (windowTitle == "HD-Player" || windowTitle == "_ctl.Window") {
    SearchData *data = reinterpret_cast<SearchData *>(lParam);
    data->resultHwnd = hWnd;
    return FALSE;
  }
  return TRUE;
}

BOOL CALLBACK EnumTopLevelProc(HWND hWnd, LPARAM lParam) {
  SearchData *data = reinterpret_cast<SearchData *>(lParam);
  DWORD windowPid = 0;
  GetWindowThreadProcessId(hWnd, &windowPid);
  if (windowPid == data->pid) {
    EnumChildWindows(hWnd, EnumChildProc, lParam);
    if (data->resultHwnd != nullptr)
      return FALSE;
  }
  return TRUE;
}

HWND zGetHwndBsEx() {
  DWORD pid = GetProcZ("Bluestacks.exe");
  if (pid == 0) {
    pid = GetCurrentProcessId();
  }

  SearchData data;
  data.pid = pid;
  EnumWindows(EnumTopLevelProc, reinterpret_cast<LPARAM>(&data));
  return data.resultHwnd;
}

HWND hwndEmul = zGetHwndBsEx();

void ESPStart() {
  static ULONGLONG s_lastWinSearchMs = 0;
  if (!RenderWindow || !IsWindow(RenderWindow) || !IsWindowVisible(RenderWindow)) {
    const ULONGLONG nowMs = GetTickCount64();
    if (!RenderWindow || !IsWindow(RenderWindow) ||
        (nowMs - s_lastWinSearchMs) >= 250ULL) {
      s_lastWinSearchMs = nowMs;
      HWND found = FindRenderWindow();
      if (found)
        RenderWindow = found;
    }
  }
  if (!RenderWindow || !IsWindow(RenderWindow))
    return;

  // Mostrar ESP unicamente cuando HD-Player esta visible y en primer plano
  HWND topHdWnd = GetAncestor(RenderWindow, GA_ROOT);
  if (!topHdWnd)
    topHdWnd = RenderWindow;
  if (!IsWindowVisible(RenderWindow) || !IsWindowVisible(topHdWnd) ||
      IsIconic(RenderWindow) || IsIconic(topHdWnd))
    return;

  HWND fgWnd = GetForegroundWindow();
  bool hdInForeground = false;
  if (fgWnd) {
    if (fgWnd == RenderWindow || fgWnd == topHdWnd ||
        IsChild(topHdWnd, fgWnd)) {
      hdInForeground = true;
    } else {
      DWORD fgPid = 0, hdPid = 0;
      GetWindowThreadProcessId(fgWnd, &fgPid);
      GetWindowThreadProcessId(RenderWindow, &hdPid);
      if (fgPid != 0 && (fgPid == hdPid || fgPid == GetCurrentProcessId())) {
        hdInForeground = true;
      } else if (fgPid != 0) {
        static DWORD s_lastCheckFgPid = 0;
        static bool s_lastFgIsHd = false;
        static ULONGLONG s_lastFgCheckMs = 0;
        const ULONGLONG nowMs = GetTickCount64();
        if (fgPid != s_lastCheckFgPid || (nowMs - s_lastFgCheckMs) >= 500ULL) {
          s_lastCheckFgPid = fgPid;
          s_lastFgCheckMs = nowMs;
          s_lastFgIsHd = false;
          auto hdPids = GetProcessIdsByName(L"HD-Player.exe");
          for (DWORD p : hdPids) {
            if (p == fgPid) {
              s_lastFgIsHd = true;
              break;
            }
          }
        }
        hdInForeground = s_lastFgIsHd;
      }
    }
  }
  if (!hdInForeground)
    return;

  RECT clientRect{};
  POINT screenPos = {0, 0};
  if (!GetClientRect(RenderWindow, &clientRect))
    return;
  ClientToScreen(RenderWindow, &screenPos);

  int x = screenPos.x;
  int y = screenPos.y;
  int width = clientRect.right;
  int height = clientRect.bottom;
  if (width <= 50 || height <= 50)
    return;

  g_windowWidth = width;
  g_windowHeight = height;
  BeginEspFrameCache();

  auto showEspDbg = [&](const char *msg) {
    if (EnabledEsp || YorzenCheck::AimbotRage2) {
      ImDrawList *fg = ImGui::GetForegroundDrawList();
      ImVec2 pos((float)x + (float)width * 0.5f - 480.0f, (float)y + 54.0f);
      fg->AddRectFilled(pos, ImVec2(pos.x + 960.0f, pos.y + 22.0f),
                        IM_COL32(0, 0, 0, 210), 4.0f);
      fg->AddText(ImVec2(pos.x + 6.0f, pos.y + 3.0f),
                  IM_COL32(255, 230, 0, 255), msg);
    }
  };

  if ((YorzenCheck::AimbotRage2 || MouseAimEnable || AimbotActive ||
       BrutalSilentEnable || ComboSilentTpEnable || ComboSilentLagEnable) &&
      ShowFov && FovAll > 0) {
    ImVec2 fovCenter =
        ImVec2((float)x + (float)width / 2.0f, (float)y + (float)height / 2.0f);
    ImDrawList *draw = ImGui::GetBackgroundDrawList();
    draw->PushClipRect(ImVec2((float)x, (float)y),
                       ImVec2((float)(x + width), (float)(y + height)), true);
    if (rgbMode) {
      DrawAnimatedRainbowFOVWithGlow(fovCenter, (float)FovAll, 1.f, 0.f, 100,
                                     0.0f);
    } else {
      ImU32 color = ImGui::GetColorU32(ColorFov);
      draw->AddCircle(fovCenter, (float)FovAll, color, 100, 1.f);
    }
    const char *titleText = cheat_name;
    ImVec2 textSize = ImGui::CalcTextSize(titleText);
    ImVec2 textPos = ImVec2(fovCenter.x - textSize.x / 2.0f,
                            fovCenter.y - FovAll - textSize.y - 8.0f);
    ImU32 outlineColor = IM_COL32(0, 0, 0, 255);
    ImU32 textColor = IM_COL32(255, 255, 255, 255);
    if (font::lexend_regular != nullptr)
      ImGui::PushFont(font::lexend_regular);
    for (int ox = -1; ox <= 1; ++ox)
      for (int oy = -1; oy <= 1; ++oy)
        if (ox != 0 || oy != 0)
          draw->AddText(ImVec2(textPos.x + ox, textPos.y + oy), outlineColor,
                        titleText);
    draw->AddText(textPos, textColor, titleText);
    if (font::lexend_regular != nullptr)
      ImGui::PopFont();
    draw->PopClipRect();
  }

  if (Il2Cpp == 0 || pVMAddr == nullptr) {
    if (Il2Cpp == 0 && pVMAddr != nullptr && !adbThreadRunning) {
      static auto lastRetryTp = std::chrono::steady_clock::now();
      auto nowTp = std::chrono::steady_clock::now();
      if (std::chrono::duration_cast<std::chrono::seconds>(nowTp - lastRetryTp)
              .count() >= 5) {
        lastRetryTp = nowTp;
        adbInitialized = false;
        adbThreadRunning = true;
        HANDLE hThread = CreateThread(NULL, 0, ADBInitThread, NULL, 0, NULL);
        if (hThread)
          CloseHandle(hThread);
      }
    }
    char dbgBuf[192];
    snprintf(dbgBuf, sizeof(dbgBuf), "ESP: esperando Il2=0x%llX VMM=%p [%s]",
             (unsigned long long)Il2Cpp, pVMAddr, EspADB.c_str());
    showEspDbg(dbgBuf);
    return;
  }

  Vector2 screenCenter = Vector2(x + width / 2, y + height / 2);

  uintptr_t gameFacade = 0;
  uintptr_t staticGameFacade = 0;
  ReadZ(Il2Cpp + InitBase, gameFacade);
  if (gameFacade != 0)
    ReadZ(gameFacade + StaticClass, staticGameFacade);

  if (gameFacade == 0 || staticGameFacade == 0) {
    static ULONGLONG s_lastAutoResetMs = 0;
    static ULONGLONG s_firstBadGfMs = 0;
    const ULONGLONG nowMs = GetTickCount64();
    if (s_firstBadGfMs == 0)
      s_firstBadGfMs = nowMs;
    if ((nowMs - s_lastAutoResetMs) >= 400ULL) {
      s_lastAutoResetMs = nowMs;
      ClearEspCacheZ();
      gameFacade = 0;
      staticGameFacade = 0;
      ReadZ(Il2Cpp + InitBase, gameFacade);
      if (gameFacade != 0)
        ReadZ(gameFacade + StaticClass, staticGameFacade);
    }
    if ((gameFacade == 0 || staticGameFacade == 0) &&
        (nowMs - s_firstBadGfMs) >= 3000ULL && !adbThreadRunning) {
      s_firstBadGfMs = nowMs;
      Il2Cpp = 0;
      ClearEspCacheZ();
      adbInitialized = false;
      adbThreadRunning = true;
      HANDLE hThread = CreateThread(NULL, 0, ADBInitThread, NULL, 0, NULL);
      if (hThread)
        CloseHandle(hThread);
    }
  }

  if (gameFacade == 0) {
    char dbgBuf[192];
    snprintf(dbgBuf, sizeof(dbgBuf),
             "ESP: Dev=%s Il2=0x%llX GF=0 (Elf=%d dGF=0x%llX dSF=0x%llX)",
             g_activeAdbDevice.empty() ? "?" : g_activeAdbDevice.c_str(),
             (unsigned long long)Il2Cpp,
             g_diagElf.load(std::memory_order_relaxed),
             (unsigned long long)g_diagGf.load(std::memory_order_relaxed),
             (unsigned long long)g_diagSf.load(std::memory_order_relaxed));
    showEspDbg(dbgBuf);
    return;
  }

  if (staticGameFacade == 0) {
    char dbgBuf[192];
    snprintf(dbgBuf, sizeof(dbgBuf),
             "ESP: StaticGF=0 (Dev=%s GF=0x%llX Il2=0x%llX Elf=%d)",
             g_activeAdbDevice.empty() ? "?" : g_activeAdbDevice.c_str(),
             (unsigned long long)gameFacade, (unsigned long long)Il2Cpp,
             g_diagElf.load(std::memory_order_relaxed));
    showEspDbg(dbgBuf);
    return;
  }

  static uintptr_t savedLocalPlayer = 0;
  static uintptr_t s_activeMatchAddr = 0;
  static int s_matchMissStreak = 0;
  auto resetMatchState = [&](bool notifyIfWasOn) {
    s_matchMissStreak = 0;
    g_isInMatch = false;
    savedLocalPlayer = 0;
    s_activeMatchAddr = 0;
    hasAscended = false;
    StopComboWinDivert();
    bool hadActive = MouseAimEnable || AimbotActive || BrutalSilentEnable ||
                     Flywall || TeleportV2Enable || ComboSilentTpEnable ||
                     ComboSilentLagEnable || BackJumpEnable || FreezeCamEnable;
    if (hadActive) {
      MouseAimEnable = false;
      AimbotActive = false;
      BrutalSilentEnable = false;
      Flywall = false;
      TeleportV2Enable = false;
      ComboSilentTpEnable = false;
      ComboSilentLagEnable = false;
      BackJumpEnable = false;
      FreezeCamEnable = false;
      if (notifyIfWasOn) {
        MemoryLogs = "Funciones de partida desactivadas (en lobby)";
        notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(),
                                           MemoryLogs.c_str(), 2000,
                                           IM_COL32(255, 80, 80, 255));
      }
    }
  };

  auto handleTransientLobbyMiss = [&](const char *dbgMsg) {
    if (g_isInMatch && ++s_matchMissStreak < 15) {
      return;
    }
    resetMatchState(true);
    if (dbgMsg)
      showEspDbg(dbgMsg);
  };

  uintptr_t currentGame = 0;
  uintptr_t baseCurrentGame = 0;
  ReadZ(staticGameFacade, baseCurrentGame);
  if ((!ReadZ(staticGameFacade + 0x8, currentGame) ||
       !IsValidGuestPtrZ(currentGame)) &&
      !IsValidGuestPtrZ(baseCurrentGame)) {
    handleTransientLobbyMiss("ESP: CurrentGame=0 (en lobby)");
    return;
  }
  if (!IsValidGuestPtrZ(currentGame)) {
    currentGame = baseCurrentGame;
  }

  uintptr_t currentMatch = 0;
  if (!ReadZ(currentGame + CurrentMatch, currentMatch) ||
      !IsValidGuestPtrZ(currentMatch)) {
    handleTransientLobbyMiss("ESP: CurrentMatch=0 (en lobby)");
    return;
  }

  if (s_activeMatchAddr != 0 && s_activeMatchAddr != currentMatch) {
    resetMatchState(true);
  }

  uint32_t matchStatus = 0;
  if (!ReadZ(currentMatch + MatchStatus, matchStatus) || matchStatus == 0) {
    handleTransientLobbyMiss("ESP: MatchStatus=0");
    return;
  }

  uintptr_t localPlayer = 0;

  if (!ReadZ(currentMatch + LocalPlayer, localPlayer) || localPlayer == 0) {
    if (savedLocalPlayer == 0) {
      char dbgBuf[128];
      snprintf(dbgBuf, sizeof(dbgBuf),
               "ESP: LocalPlayer=0 (Match=0x%llX Status=%u)",
               (unsigned long long)currentMatch, (unsigned)matchStatus);
      handleTransientLobbyMiss(dbgBuf);
      return;
    }
    localPlayer = savedLocalPlayer;
  } else {
    savedLocalPlayer = localPlayer;
    s_matchMissStreak = 0;
  }

  g_isInMatch = true;
  s_activeMatchAddr = currentMatch;

  Vector3 mainPos = {0.0f, 0.0f, 0.0f};
  uintptr_t mainTransform = 0;
  if (!ReadZ(localPlayer + MainCameraTransform, mainTransform) ||
      mainTransform == 0 || !GetPosition(mainTransform, mainPos) ||
      (mainPos.x == 0.0f && mainPos.y == 0.0f && mainPos.z == 0.0f)) {
    uintptr_t lHead = 0;
    if (ReadZ(localPlayer + Head, lHead) && lHead != 0) {
      GetNodePosition(lHead, mainPos);
    }
  }

  static Matrix4x4 lastValidViewMatrix = {};
  static uint32_t cachedViewMatrixOff = 0;
  static uintptr_t lastCameraBase = 0;
  Matrix4x4 viewMatrix = {};
  uintptr_t followCamera = 0;
  uintptr_t camera = 0;
  uintptr_t cameraBase = 0;
  uint32_t vmFoundOff = 0;
  Vector3 dbgLocalHead = {};
  Vector3 dbgE1World = {};
  ImVec2 dbgE1Screen = ImVec2(-1.0f, -1.0f);
  bool dbgHasE1 = false;
  static char dbgCandStr[96] = "none";

  if (ReadZ(localPlayer + FollowCamera, followCamera) && followCamera != 0) {
    if (!ReadZ(followCamera + Camera, camera) || camera == 0) {
      uintptr_t camMgr = 0;
      if (ReadZ(followCamera + 0x20, camMgr) && camMgr != 0) {
        ReadZ(camMgr + 0x20, camera);
      }
    }
  }

  if (camera != 0 && ReadZ(camera + 0x10, cameraBase) &&
      IsValidGuestPtrZ(cameraBase)) {
    if (cameraBase != lastCameraBase) {
      lastCameraBase = cameraBase;
      cachedViewMatrixOff = 0;
    }

    Vector3 localHeadPos = {};
    bool hasLocalHead = false;
    uintptr_t localHeadNode = 0;
    if (ReadZ(localPlayer + Head, localHeadNode) && localHeadNode != 0 &&
        GetNodePosition(localHeadNode, localHeadPos) &&
        (localHeadPos.x != 0.0f || localHeadPos.y != 0.0f ||
         localHeadPos.z != 0.0f)) {
      hasLocalHead = true;
      dbgLocalHead = localHeadPos;
    }

    auto isValidClipMatrix = [&](const Matrix4x4 &m,
                                 bool &fitsLocalHead) -> bool {
      fitsLocalHead = false;
      const float *f = &m.m00;
      for (int k = 0; k < 16; ++k) {
        if (!std::isfinite(f[k]) || fabsf(f[k]) > 100000.0f)
          return false;
      }
      float wNorm2 = m.m03 * m.m03 + m.m13 * m.m13 + m.m23 * m.m23;
      if (wNorm2 < 0.85f || wNorm2 > 1.15f)
        return false;
      if (fabsf(m.m30) < 0.001f && fabsf(m.m31) < 0.001f &&
          fabsf(m.m33) < 0.001f)
        return false;

      float xNorm2 = m.m00 * m.m00 + m.m10 * m.m10 + m.m20 * m.m20;
      float yNorm2 = m.m01 * m.m01 + m.m11 * m.m11 + m.m21 * m.m21;
      if (xNorm2 < 0.15f || xNorm2 > 2500.0f)
        return false;
      if (yNorm2 < 0.25f || yNorm2 > 4000.0f)
        return false;
      if (width > height && yNorm2 < xNorm2 * 1.05f)
        return false;

      float dotXW = m.m00 * m.m03 + m.m10 * m.m13 + m.m20 * m.m23;
      float dotYW = m.m01 * m.m03 + m.m11 * m.m13 + m.m21 * m.m23;
      float dotXY = m.m00 * m.m01 + m.m10 * m.m11 + m.m20 * m.m21;
      if (fabsf(dotXW) > 0.20f * sqrtf(xNorm2))
        return false;
      if (fabsf(dotYW) > 0.20f * sqrtf(yNorm2))
        return false;
      if (fabsf(dotXY) > 0.20f * sqrtf(xNorm2 * yNorm2))
        return false;

      if (hasLocalHead) {
        float wClip = localHeadPos.x * m.m03 + localHeadPos.y * m.m13 +
                      localHeadPos.z * m.m23 + m.m33;
        if (wClip > 0.1f && wClip < 35.0f) {
          Vector2 p2d = WorldToScreen(m, localHeadPos, width, height);
          if (p2d.x > 0.0f && p2d.x < (float)width && p2d.y > 0.0f &&
              p2d.y < (float)height) {
            fitsLocalHead = true;
          }
        }
      }
      return true;
    };

    auto tryCandidate = [&](uint32_t off, Matrix4x4 &outMat,
                            bool &fitsHead) -> bool {
      Matrix4x4 cand = {};
      if (!ReadZ(cameraBase + off, cand))
        return false;
      if (!isValidClipMatrix(cand, fitsHead))
        return false;
      outMat = cand;
      return true;
    };

    bool fitsHead = false;
    if (cachedViewMatrixOff != 0 &&
        tryCandidate(cachedViewMatrixOff, viewMatrix, fitsHead)) {
      vmFoundOff = cachedViewMatrixOff;
    } else {
      uint8_t camBuf[0x480] = {};
      uint32_t validLen = 0;
      for (uint32_t chunkOff = 0; chunkOff < sizeof(camBuf); chunkOff += 0x40) {
        if (!ReadBytesZ(cameraBase + 0x40 + chunkOff, camBuf + chunkOff, 0x40))
          break;
        validLen = chunkOff + 0x40;
      }

      dbgCandStr[0] = '\0';
      size_t candPos = 0;
      uint32_t fallbackOff = 0;
      Matrix4x4 fallbackMat = {};

      for (uint32_t rel = 0; rel + sizeof(Matrix4x4) <= validLen; rel += 4) {
        Matrix4x4 cand = {};
        memcpy(&cand, camBuf + rel, sizeof(Matrix4x4));
        bool fHead = false;
        if (isValidClipMatrix(cand, fHead)) {
          uint32_t absOff = 0x40 + rel;
          if (candPos + 8 < sizeof(dbgCandStr)) {
            candPos += snprintf(
                dbgCandStr + candPos, sizeof(dbgCandStr) - candPos, "%s%X%s",
                candPos ? "," : "", (unsigned)absOff, fHead ? "*" : "");
          }
          if (vmFoundOff == 0 && (fHead || !hasLocalHead)) {
            viewMatrix = cand;
            vmFoundOff = absOff;
          } else if (fallbackOff == 0) {
            fallbackOff = absOff;
            fallbackMat = cand;
          }
        }
      }
      if (candPos == 0) {
        snprintf(dbgCandStr, sizeof(dbgCandStr), "none(len=0x%X)",
                 (unsigned)validLen);
      }
      if (vmFoundOff == 0 && fallbackOff != 0) {
        viewMatrix = fallbackMat;
        vmFoundOff = fallbackOff;
      }
    }

    static int s_vmMissFrames = 0;
    if (vmFoundOff != 0) {
      cachedViewMatrixOff = vmFoundOff;
      ViewMatrix = vmFoundOff;
      lastValidViewMatrix = viewMatrix;
      s_vmMissFrames = 0;
    } else {
      bool recovered = false;
      if (cachedViewMatrixOff != 0) {
        Matrix4x4 rawCand = {};
        if (ReadZ(cameraBase + cachedViewMatrixOff, rawCand)) {
          const float *rf = &rawCand.m00;
          bool allFin = true;
          for (int k = 0; k < 16; ++k) {
            if (!std::isfinite(rf[k]) || fabsf(rf[k]) > 100000.0f) {
              allFin = false;
              break;
            }
          }
          float xN = rawCand.m00 * rawCand.m00 + rawCand.m10 * rawCand.m10 +
                     rawCand.m20 * rawCand.m20;
          float yN = rawCand.m01 * rawCand.m01 + rawCand.m11 * rawCand.m11 +
                     rawCand.m21 * rawCand.m21;
          float wN = rawCand.m03 * rawCand.m03 + rawCand.m13 * rawCand.m13 +
                     rawCand.m23 * rawCand.m23;
          if (allFin && wN > 0.2f && wN < 5.0f && xN > 0.05f && yN > 0.05f) {
            viewMatrix = rawCand;
            lastValidViewMatrix = rawCand;
            recovered = true;
            s_vmMissFrames = 0;
          }
        }
      }
      if (!recovered) {
        if (++s_vmMissFrames < 8)
          viewMatrix = lastValidViewMatrix;
        else
          viewMatrix = Matrix4x4{};
      }
    }
  } else {
    viewMatrix = Matrix4x4{};
  }

  YorzenCheck::AimbotRage = (YorzenCheck::AimbotRage2 && matchStatus != 0);

  static std::vector<uintptr_t> entityPtrs;
  entityPtrs.clear();
  static std::vector<uint8_t> s_bulkReadBuf;
  static std::vector<uintptr_t> s_tmpExtra;
  uintptr_t localPlayerKlass = 0;
  ReadZ(localPlayer, localPlayerKlass);

  auto isValidPlayerEntity = [&](uintptr_t ent) -> bool {
    if (!IsValidGuestPtrZ(ent))
      return false;
    uintptr_t klass = 0;
    if (localPlayerKlass != 0 && ReadZ(ent, klass) &&
        klass == localPlayerKlass) {
      return true;
    }
    uintptr_t hb = 0;
    if (!ReadZ(ent + Head, hb) || !IsValidGuestPtrZ(hb))
      return false;
    uintptr_t am = 0;
    if (ReadZ(ent + AvatarManager, am) && IsValidGuestPtrZ(am))
      return true;
    return ReadZ(ent + 0x2490, am) && IsValidGuestPtrZ(am);
  };

  auto readDictionaryValidated =
      [&](uintptr_t dictAddr, uintptr_t entryStride, uintptr_t valueOff,
          bool validateElements, std::vector<uintptr_t> &out, uintptr_t &outArr,
          uint32_t &outCnt) -> bool {
    out.clear();
    outArr = 0;
    outCnt = 0;
    if (!IsValidGuestPtrZ(dictAddr))
      return false;
    uintptr_t entriesArr = 0;
    uint32_t dictCount = 0;
    if (!ReadZ(dictAddr + 0x18, entriesArr) || !IsValidGuestPtrZ(entriesArr))
      return false;
    if (!ReadZ(dictAddr + 0x20, dictCount))
      return false;
    if (dictCount > 1024)
      return false;

    uint32_t entriesLen = 0;
    if (!ReadZ(entriesArr + 0x18, entriesLen) || entriesLen < dictCount ||
        entriesLen == 0 || entriesLen > 4096)
      return false;
    outArr = entriesArr;
    outCnt = dictCount;
    if (dictCount == 0)
      return false;
    if (dictCount > 512)
      dictCount = 512;

    const size_t totalBytes = static_cast<size_t>(dictCount) * entryStride;
    s_bulkReadBuf.resize(totalBytes);
    bool bulkOk = ReadBytesZ(entriesArr + 0x20, s_bulkReadBuf.data(), totalBytes);

    bool sawPlayer = false;
    for (uint32_t j = 0; j < dictCount; ++j) {
      int32_t hashCode = -1;
      uintptr_t ent = 0;
      if (bulkOk) {
        const uint8_t *ep = s_bulkReadBuf.data() + static_cast<size_t>(j) * entryStride;
        memcpy(&hashCode, ep, sizeof(int32_t));
        if (hashCode < 0)
          continue;
        memcpy(&ent, ep + valueOff, sizeof(uintptr_t));
      } else {
        uintptr_t entryAddr =
            entriesArr + 0x20 + static_cast<uintptr_t>(j) * entryStride;
        if (!ReadZ(entryAddr + 0x00, hashCode) || hashCode < 0)
          continue;
        if (!ReadZ(entryAddr + valueOff, ent))
          continue;
      }
      if (IsValidGuestPtrZ(ent)) {
        if (!validateElements || sawPlayer || isValidPlayerEntity(ent)) {
          if (validateElements && !sawPlayer && isValidPlayerEntity(ent))
            sawPlayer = true;
          out.push_back(ent);
        }
      }
    }
    if (out.empty() || (validateElements && !sawPlayer)) {
      out.clear();
      return false;
    }
    return true;
  };

  auto readListValidated = [&](uintptr_t listAddr, bool validateElements,
                               std::vector<uintptr_t> &out,
                               uint32_t &outCnt) -> bool {
    out.clear();
    outCnt = 0;
    if (!IsValidGuestPtrZ(listAddr))
      return false;
    uintptr_t itemsArr = 0;
    if (!ReadZ(listAddr + 0x10, itemsArr) || !IsValidGuestPtrZ(itemsArr))
      return false;
    uint32_t arrLen = 0;
    if (!ReadZ(itemsArr + 0x18, arrLen) || arrLen == 0 || arrLen > 4096)
      return false;

    uint32_t listSize = 0;
    // En ARM64 Free Fire List<T>::_size esta en +0x20 (verificado en
    // 0x9354a54), con respaldo +0x18
    if (!ReadZ(listAddr + 0x20, listSize) || listSize == 0 ||
        listSize > arrLen || listSize > 1024) {
      if (!ReadZ(listAddr + 0x18, listSize) || listSize == 0 ||
          listSize > arrLen || listSize > 1024) {
        return false;
      }
    }
    outCnt = listSize;
    if (listSize > 512)
      listSize = 512;

    const size_t totalBytes = static_cast<size_t>(listSize) * sizeof(uintptr_t);
    s_bulkReadBuf.resize(totalBytes);
    bool bulkOk = ReadBytesZ(itemsArr + 0x20, s_bulkReadBuf.data(), totalBytes);

    bool sawPlayer = false;
    for (uint32_t j = 0; j < listSize; ++j) {
      uintptr_t ent = 0;
      if (bulkOk) {
        memcpy(&ent, s_bulkReadBuf.data() + static_cast<size_t>(j) * sizeof(uintptr_t),
               sizeof(uintptr_t));
      } else if (!ReadZ(itemsArr + 0x20 + static_cast<uintptr_t>(j) * sizeof(uintptr_t),
                        ent)) {
        continue;
      }
      if (IsValidGuestPtrZ(ent)) {
        if (!validateElements || sawPlayer || isValidPlayerEntity(ent)) {
          if (validateElements && !sawPlayer && isValidPlayerEntity(ent))
            sawPlayer = true;
          out.push_back(ent);
        }
      }
    }
    if (out.empty() || (validateElements && !sawPlayer)) {
      out.clear();
      return false;
    }
    return true;
  };

  auto readQueueValidated = [&](uintptr_t queueAddr, bool validateElements,
                                std::vector<uintptr_t> &out,
                                uint32_t &outCnt) -> bool {
    out.clear();
    outCnt = 0;
    if (!IsValidGuestPtrZ(queueAddr))
      return false;
    uintptr_t itemsArr = 0;
    if (!ReadZ(queueAddr + 0x10, itemsArr) || !IsValidGuestPtrZ(itemsArr))
      return false;
    uint32_t arrLen = 0;
    if (!ReadZ(itemsArr + 0x18, arrLen) || arrLen == 0 || arrLen > 4096)
      return false;

    uint32_t qHead = 0, qSize = 0;
    if (!ReadZ(queueAddr + 0x18, qHead) || qHead >= arrLen)
      return false;
    if (!ReadZ(queueAddr + 0x20, qSize) || qSize == 0 || qSize > arrLen ||
        qSize > 1024)
      return false;
    outCnt = qSize;
    if (qSize > 512)
      qSize = 512;

    bool sawPlayer = false;
    for (uint32_t j = 0; j < qSize; ++j) {
      uint32_t slot = (qHead + j) % arrLen;
      uintptr_t ent = 0;
      if (ReadZ(itemsArr + 0x20 +
                    static_cast<uintptr_t>(slot) * sizeof(uintptr_t),
                ent) &&
          IsValidGuestPtrZ(ent)) {
        if (!validateElements || sawPlayer || isValidPlayerEntity(ent)) {
          if (validateElements && !sawPlayer && isValidPlayerEntity(ent))
            sawPlayer = true;
          out.push_back(ent);
        }
      }
    }
    if (out.empty() || (validateElements && !sawPlayer)) {
      out.clear();
      return false;
    }
    return true;
  };

  static int cachedEntSource =
      0; // 0=currentMatch, 1=currentGame, 2=baseCurrentGame
  static uintptr_t cachedEntOff = 0;
  static int cachedEntKind = 0; // 0=dict, 1=list, 2=queue
  static uintptr_t cachedEntStride = 0x28;
  static uintptr_t cachedEntValOff = 0x20;
  static uintptr_t lastEntMatchPtr = 0;
  static std::vector<uintptr_t> s_lastGoodEnts;
  static auto s_lastGoodEntsTp = std::chrono::steady_clock::time_point{};
  if (lastEntMatchPtr != currentMatch) {
    lastEntMatchPtr = currentMatch;
    cachedEntOff = 0;
    s_lastGoodEnts.clear();
  }

  uintptr_t primaryDict = 0;
  uintptr_t primaryArr = 0;
  uint32_t primaryCnt = 0;

  auto appendUniqueEnts = [&](const std::vector<uintptr_t> &extra) {
    for (uintptr_t ep : extra) {
      if (std::find(entityPtrs.begin(), entityPtrs.end(), ep) ==
          entityPtrs.end()) {
        entityPtrs.push_back(ep);
      }
    }
  };

  // 1) Combinar todos los diccionarios y listas conocidas de currentMatch
  // (0x140, 0x128, 0x130, 0x150, 0x158, 0x160, 0x5D8, 0x5E0)
  {
    static const uintptr_t knownMatchDicts[] = {0x140, 0x128, 0x130,
                                                0x150, 0x5D8, 0x5E0};
    for (uintptr_t off : knownMatchDicts) {
      uintptr_t dictAddr = 0;
      if (!ReadZ(currentMatch + off, dictAddr) || !IsValidGuestPtrZ(dictAddr))
        continue;
      uintptr_t tmpArr = 0;
      uint32_t tmpCnt = 0;
      if (off == DictionaryEntities && primaryDict == 0)
        primaryDict = dictAddr;
      if (readDictionaryValidated(dictAddr, 0x28, 0x20, true, s_tmpExtra, tmpArr,
                                  tmpCnt)) {
        if (cachedEntOff == 0) {
          cachedEntSource = 0;
          cachedEntOff = off;
          cachedEntKind = 0;
          cachedEntStride = 0x28;
          cachedEntValOff = 0x20;
        }
        appendUniqueEnts(s_tmpExtra);
      } else {
        if (off == DictionaryEntities && primaryArr == 0 && tmpArr != 0) {
          primaryArr = tmpArr;
          primaryCnt = tmpCnt;
        }
        if (tmpCnt > 0 &&
            readDictionaryValidated(dictAddr, 0x18, 0x10, true, s_tmpExtra,
                                    tmpArr, tmpCnt)) {
          if (cachedEntOff == 0) {
            cachedEntSource = 0;
            cachedEntOff = off;
            cachedEntKind = 0;
            cachedEntStride = 0x18;
            cachedEntValOff = 0x10;
          }
          appendUniqueEnts(s_tmpExtra);
        }
      }
    }

    static const uintptr_t knownMatchLists[] = {0x158, 0x160};
    for (uintptr_t off : knownMatchLists) {
      uintptr_t listAddr = 0;
      if (!ReadZ(currentMatch + off, listAddr) || !IsValidGuestPtrZ(listAddr))
        continue;
      uint32_t lCnt = 0;
      if (readListValidated(listAddr, true, s_tmpExtra, lCnt)) {
        if (cachedEntOff == 0) {
          cachedEntSource = 0;
          cachedEntOff = off;
          cachedEntKind = 1;
        }
        appendUniqueEnts(s_tmpExtra);
      }
    }
  }

  // 2) Combinar tambien colecciones de Entrenamiento/Modos en currentGame /
  // baseCurrentGame (+0x468, +0x470, +0x478, +0x278, +0xC0)
  {
    static const uintptr_t knownGameContainers[] = {0x468, 0x470, 0x478, 0x278,
                                                    0xC0};
    struct GameCand {
      uintptr_t ptr;
      int src;
    };
    GameCand gCands[2] = {
        {currentGame, 1},
        {(baseCurrentGame != currentGame ? baseCurrentGame : 0), 2}};
    for (const auto &gc : gCands) {
      if (!IsValidGuestPtrZ(gc.ptr))
        continue;
      for (uintptr_t off : knownGameContainers) {
        uintptr_t obj = 0;
        if (!ReadZ(gc.ptr + off, obj) || !IsValidGuestPtrZ(obj))
          continue;
        uint32_t lCnt = 0;
        if (readListValidated(obj, true, s_tmpExtra, lCnt)) {
          if (cachedEntOff == 0) {
            cachedEntSource = gc.src;
            cachedEntOff = off;
            cachedEntKind = 1;
          }
          appendUniqueEnts(s_tmpExtra);
        } else if (readQueueValidated(obj, true, s_tmpExtra, lCnt)) {
          if (cachedEntOff == 0) {
            cachedEntSource = gc.src;
            cachedEntOff = off;
            cachedEntKind = 2;
          }
          appendUniqueEnts(s_tmpExtra);
        } else {
          uintptr_t tmpArr = 0;
          uint32_t tmpCnt = 0;
          if (readDictionaryValidated(obj, 0x28, 0x20, true, s_tmpExtra, tmpArr,
                                      tmpCnt)) {
            if (cachedEntOff == 0) {
              cachedEntSource = gc.src;
              cachedEntOff = off;
              cachedEntKind = 0;
              cachedEntStride = 0x28;
              cachedEntValOff = 0x20;
            }
            appendUniqueEnts(s_tmpExtra);
          } else if (tmpCnt > 0 &&
                     readDictionaryValidated(obj, 0x18, 0x10, true, s_tmpExtra,
                                             tmpArr, tmpCnt)) {
            if (cachedEntOff == 0) {
              cachedEntSource = gc.src;
              cachedEntOff = off;
              cachedEntKind = 0;
              cachedEntStride = 0x18;
              cachedEntValOff = 0x10;
            }
            appendUniqueEnts(s_tmpExtra);
          }
        }
      }
    }
  }

  if (!entityPtrs.empty()) {
    s_lastGoodEnts = entityPtrs;
    s_lastGoodEntsTp = std::chrono::steady_clock::now();
  } else if (!s_lastGoodEnts.empty()) {
    auto ageMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::steady_clock::now() - s_lastGoodEntsTp)
                     .count();
    if (ageMs <= 180) {
      entityPtrs = s_lastGoodEnts;
    }
  }

  // 3) Escaneo completo de contenedores en currentMatch (0x80..0x700) y
  // currentGame/baseCurrentGame (throttled cada 250ms para evitar lag)
  std::string scanDiag;
  static ULONGLONG s_lastBruteScanMs = 0;
  if (entityPtrs.empty()) {
    const ULONGLONG nowScanMs = GetTickCount64();
    if ((nowScanMs - s_lastBruteScanMs) >= 250ULL) {
      s_lastBruteScanMs = nowScanMs;
      struct DictLayout {
        uintptr_t stride;
        uintptr_t valOff;
      };
      static const DictLayout layouts[] = {
          {0x28, 0x20}, {0x18, 0x10}, {0x20, 0x18}};

      auto scanObjectContainers = [&](uintptr_t baseObj, int srcId,
                                      uintptr_t startOff,
                                      uintptr_t endOff) -> bool {
        size_t countQ = (endOff - startOff) / sizeof(uintptr_t);
        std::vector<uintptr_t> ptrs(countQ, 0);
        if (!ReadArrayZ(baseObj + startOff, ptrs))
          return false;

        for (size_t k = 0; k < countQ; ++k) {
          uintptr_t off = startOff + k * sizeof(uintptr_t);
          uintptr_t cand = ptrs[k];
          if (!IsValidGuestPtrZ(cand))
            continue;

          uintptr_t tmpArr = 0;
          uint32_t tmpCnt = 0;
          for (const auto &ly : layouts) {
            if (readDictionaryValidated(cand, ly.stride, ly.valOff, true,
                                        entityPtrs, tmpArr, tmpCnt)) {
              cachedEntSource = srcId;
              cachedEntOff = off;
              cachedEntKind = 0;
              cachedEntStride = ly.stride;
              cachedEntValOff = ly.valOff;
              return true;
            }
          }
          if (tmpCnt > 0 && scanDiag.size() < 90) {
            char b[32];
            snprintf(b, sizeof(b), "%c%llX:%u ",
                     srcId == 0 ? 'M' : (srcId == 1 ? 'G' : 'B'),
                     (unsigned long long)off, (unsigned)tmpCnt);
            scanDiag += b;
          }
          uint32_t lCnt = 0;
          if (readListValidated(cand, true, entityPtrs, lCnt)) {
            cachedEntSource = srcId;
            cachedEntOff = off;
            cachedEntKind = 1;
            return true;
          }
          if (readQueueValidated(cand, true, entityPtrs, lCnt)) {
            cachedEntSource = srcId;
            cachedEntOff = off;
            cachedEntKind = 2;
            return true;
          }
          if (lCnt > 0 && lCnt <= 512 && scanDiag.size() < 90) {
            char b[32];
            snprintf(b, sizeof(b), "%cL%llX:%u ",
                     srcId == 0 ? 'M' : (srcId == 1 ? 'G' : 'B'),
                     (unsigned long long)off, (unsigned)lCnt);
            scanDiag += b;
          }
        }
        return false;
      };

      if (!scanObjectContainers(currentMatch, 0, 0x80, 0x700)) {
        if (!scanObjectContainers(currentGame, 1, 0x80, 0x700) &&
            IsValidGuestPtrZ(baseCurrentGame) && baseCurrentGame != currentGame) {
          scanObjectContainers(baseCurrentGame, 2, 0x80, 0x700);
        }
      }
    }
  }

  uint32_t entitiesCount = static_cast<uint32_t>(entityPtrs.size());
  if (entitiesCount == 0) {
    char dbgBuf[192];
    snprintf(dbgBuf, sizeof(dbgBuf),
             "ESP: Ent=0 M=0x%llX D=0x%llX(A=%llX C=%u) S[%s]",
             (unsigned long long)currentMatch, (unsigned long long)primaryDict,
             (unsigned long long)primaryArr, (unsigned)primaryCnt,
             scanDiag.empty() ? "none" : scanDiag.c_str());
    showEspDbg(dbgBuf);
    return;
  }

  static std::unordered_map<std::string, ImVec4> enemyColors;
  static std::vector<std::pair<std::string, int>> enemyList;
  int Enemigos = 0;
  uint32_t dbgAv = 0, dbgDt = 0, dbgTm = 0, dbgVis = 0, dbgBone = 0, dbgW2S = 0,
           dbgDraw = 0;
  uint32_t dbgInvSkip = 0, dbgWkSkip = 0, dbgDeadSkip = 0;

  struct EntityFrameInfo {
    uintptr_t ent = 0;
    bool isVisible = false;
    bool isTeam = false;
    bool isDead = false;
    bool isKnocked = false;
    bool isWukong = false;
    bool hasHead = false;
    bool hasRoot = false;
    bool knockedRead = false;
    int healthCached = -1; // -1: no leido, -2: invalido
    Vector3 headWorld = {};
    Vector3 rootWorld = {};
  };
  static std::vector<EntityFrameInfo> s_frameEnts;
  s_frameEnts.clear();
  if (s_frameEnts.capacity() < entitiesCount)
    s_frameEnts.reserve(entitiesCount);

  auto readCachedHealth = [&](EntityFrameInfo &fe) -> int {
    if (fe.healthCached != -1)
      return (fe.healthCached >= 0) ? fe.healthCached : 0;
    uintptr_t dataPool = 0, poolObj = 0, pool = 0, valOrPtr = 0;
    int hp = 0;
    if (ReadZ(fe.ent + Player_Data, dataPool) && IsValidGuestPtrZ(dataPool) &&
        ReadZ(dataPool + 0x10, poolObj) && IsValidGuestPtrZ(poolObj) &&
        ReadZ(poolObj + 0x20, pool) && IsValidGuestPtrZ(pool) &&
        ReadZ(pool + HealdShieldEP, valOrPtr)) {
      if (IsValidGuestPtrZ(valOrPtr))
        ReadZ(valOrPtr, hp);
      else
        hp = static_cast<int>(static_cast<int32_t>(valOrPtr & 0xFFFFFFFFULL));
      fe.healthCached = (hp > 0) ? hp : -2;
      return hp > 0 ? hp : 0;
    }
    fe.healthCached = -2;
    return 0;
  };

  auto ensureKnockedRead = [&](EntityFrameInfo &fe) -> bool {
    if (!fe.knockedRead) {
      fe.knockedRead = true;
      uintptr_t shadowBase = 0;
      int xpose = 0;
      if (ReadZ(fe.ent + Player_ShadowBase, shadowBase) &&
          IsValidGuestPtrZ(shadowBase) && ReadZ(shadowBase + XPose, xpose) &&
          xpose == 8) {
        fe.isKnocked = true;
      }
    }
    return fe.isKnocked;
  };

  // Paso 1: recolectar metadatos base, Head y Root una sola vez por entidad
  for (uint32_t i = 0; i < entitiesCount; ++i) {
    uintptr_t entity = entityPtrs[i];
    if (entity == 0 || entity == localPlayer)
      continue;

    int nextMatch = -1;
    if (!ReadZ(entity + WukongOrion, nextMatch))
      continue;

    uintptr_t avatarManager = 0;
    if ((!ReadZ(entity + AvatarManager, avatarManager) ||
         !IsValidGuestPtrZ(avatarManager)) &&
        (!ReadZ(entity + 0x2490, avatarManager) ||
         !IsValidGuestPtrZ(avatarManager))) {
      continue;
    }

    uintptr_t avatar = 0;
    if (!ReadZ(avatarManager + Avatar, avatar) || !IsValidGuestPtrZ(avatar)) {
      if (ReadZ(entity + 0x2490, avatarManager) &&
          IsValidGuestPtrZ(avatarManager)) {
        if (!ReadZ(avatarManager + Avatar, avatar) || !IsValidGuestPtrZ(avatar))
          continue;
      } else {
        continue;
      }
    }
    dbgAv++;

    bool isVisible = false;
    ReadZ(avatar + Avatar_IsVisible, isVisible);

    uintptr_t avatarData = 0;
    if (!ReadZ(avatar + Avatar_Data, avatarData) || avatarData == 0)
      continue;
    dbgDt++;

    bool isTeam = false;
    ReadZ(avatarData + Avatar_Data_IsTeam, isTeam);

    bool isDead = false;
    ReadZ(entity + Player_IsDead, isDead);

    EntityFrameInfo fe;
    fe.ent = entity;
    fe.isVisible = isVisible;
    fe.isTeam = isTeam;
    fe.isDead = isDead;
    fe.isWukong = (nextMatch == 1 || nextMatch == 2);

    if (!isDead) {
      uintptr_t hBone = 0;
      if (ReadZ(entity + Head, hBone) && hBone != 0) {
        Vector3 tmp{};
        if (GetNodePosition(hBone, tmp) &&
            (tmp.x != 0.0f || tmp.y != 0.0f || tmp.z != 0.0f)) {
          fe.headWorld = tmp;
          fe.hasHead = true;
        }
      }
      uintptr_t rBone = 0;
      if (ReadZ(entity + Root, rBone) && rBone != 0) {
        Vector3 tmp{};
        if (GetNodePosition(rBone, tmp) &&
            (tmp.x != 0.0f || tmp.y != 0.0f || tmp.z != 0.0f)) {
          fe.rootWorld = tmp;
          fe.hasRoot = true;
        }
      }
    }
    s_frameEnts.push_back(fe);
  }

  const bool needVisualEspPass =
      EspLineZ || EspBox || ESPNameZ || EspWeaponsICON || EspWeaponsTex ||
      ESPHealth || ESPBones || YorzenEsp::Cheat::TeleKCheck || Aimlock ||
      !dbgHasE1 || EnabledEsp || YorzenCheck::AimbotRage2;

  const ImVec2 winClipMin(static_cast<float>(x), static_cast<float>(y));
  const ImVec2 winClipMax(static_cast<float>(x + width),
                          static_cast<float>(y + height));
  ImDrawList *bgDrawList = ImGui::GetBackgroundDrawList();
  ImDrawList *fgDrawList = ImGui::GetForegroundDrawList();
  DumpFeatures::ApplyNightModeDump(NightModeDumpEnable);

  if (YorzenCheck::NightMode) {
    int nightAlpha = static_cast<int>(
        (std::max)(0.1f, (std::min)(1.0f, YorzenSliders::NightIntensity)) *
        135.0f);
    bgDrawList->AddRectFilled(winClipMin, winClipMax,
                              IM_COL32(6, 10, 26, nightAlpha));
  }
  const double curEspTime =
      (EspLineZ || ESPBones) ? getCurrentTime() : 0.0;

  // Paso 2: ESP visual y utilidades por entidad usando datos cacheados
  if (needVisualEspPass) {
    for (size_t idx = 0; idx < s_frameEnts.size(); ++idx) {
      EntityFrameInfo &fe = s_frameEnts[idx];
      uintptr_t entity = fe.ent;
      const bool isTeam = fe.isTeam;
      const bool isVisible = fe.isVisible;
      const bool isDead = fe.isDead;
      IsTeamVar = isTeam ? Bool3::True : Bool3::False;

      if (ShowTeam == false && isTeam)
        continue;
      dbgTm++;

      if (!isVisible)
        dbgInvSkip++;
      if (!ShowWukongOrion && fe.isWukong) {
        dbgWkSkip++;
        continue;
      }
      if (isDead) {
        dbgDeadSkip++;
        continue;
      }
      dbgVis++;

      bonePositions = {};
      if (fe.hasHead)
        bonePositions.Cabeza = fe.headWorld;
      if (fe.hasRoot)
        bonePositions.Raiz = fe.rootWorld;

      if (ESPBones && !isTeam) {
        struct BoneSlot {
          uintptr_t off;
          Vector3 *dst;
        };
        const BoneSlot extraBones[14] = {
            {Spine, &bonePositions.Columna},
            {Hip, &bonePositions.Cadera},
            {LeftSholder, &bonePositions.HombroIzquierdo},
            {LeftElbow, &bonePositions.CodoIzquierdo},
            {LeftWrist, &bonePositions.MuñecaIzquierda},
            {LeftHand, &bonePositions.ManoIzquierda},
            {RightSholder, &bonePositions.HombroDerecho},
            {RightElbow, &bonePositions.CodoDerecho},
            {RightWrist, &bonePositions.MuñecaDerecha},
            {RightHand, &bonePositions.ManoDerecha},
            {LeftCalf, &bonePositions.PantorrillaIzquierda},
            {LeftFoot, &bonePositions.PieIzquierdo},
            {RightCalf, &bonePositions.PantorrillaDerecha},
            {RightFoot, &bonePositions.PieDerecho}};
        for (const auto &bs : extraBones) {
          uintptr_t bone = 0;
          if (ReadZ(entity + bs.off, bone) && bone != 0) {
            Vector3 temp;
            if (GetNodePosition(bone, temp) &&
                (temp.x != 0.f || temp.y != 0.f || temp.z != 0.f)) {
              *bs.dst = temp;
            }
          }
        }
      }

      const bool isKnocked = ensureKnockedRead(fe);

      if (!fe.hasHead && !fe.hasRoot)
        continue;
      const Vector3 &refWorld = fe.hasHead ? bonePositions.Cabeza
                                           : bonePositions.Raiz;
      if (!fe.hasHead)
        bonePositions.Cabeza = bonePositions.Raiz;
      if (!fe.hasRoot)
        bonePositions.Raiz = bonePositions.Cabeza;

      dbgBone++;
      float DistanceA = Vector3::Distance(mainPos, refWorld);
      if (maxDistance > 0 && DistanceA > static_cast<float>(maxDistance))
        continue;

      ImVec2 headScreenPos(-1.0f, -1.0f);
      ImVec2 bottomScreenPos(-1.0f, -1.0f);
      float headClipW = 0.0f, rootClipW = 0.0f;
      const bool headInFront = ProjectWorldClip(
          viewMatrix, bonePositions.Cabeza, width, height, headScreenPos,
          headClipW);
      const bool rootInFront = ProjectWorldClip(
          viewMatrix, bonePositions.Raiz, width, height, bottomScreenPos,
          rootClipW);

      if (!dbgHasE1 && (refWorld.x != 0.0f || refWorld.z != 0.0f)) {
        dbgHasE1 = true;
        dbgE1World = refWorld;
        dbgE1Screen = headInFront ? headScreenPos : bottomScreenPos;
      }

      if (!headInFront && !rootInFront)
        continue;
      if (!headInFront)
        headScreenPos = bottomScreenPos;
      if (!rootInFront)
        bottomScreenPos = headScreenPos;

      auto inScreenRect = [&](const ImVec2 &p, float pad = 0.0f) -> bool {
        return std::isfinite(p.x) && std::isfinite(p.y) && p.x >= -pad &&
               p.x <= static_cast<float>(width) + pad && p.y >= -pad &&
               p.y <= static_cast<float>(height) + pad;
      };
      const bool headOnScreen = inScreenRect(headScreenPos, 32.0f);
      const bool rootOnScreen = inScreenRect(bottomScreenPos, 32.0f);
      const bool anyOnScreen = (headOnScreen || rootOnScreen);
      const bool lineInBounds =
          std::isfinite(headScreenPos.x) && std::isfinite(headScreenPos.y) &&
          fabsf(headScreenPos.x) <= static_cast<float>(width) * 4.0f &&
          fabsf(headScreenPos.y) <= static_cast<float>(height) * 4.0f;
      if (!anyOnScreen && !(EspLineZ && lineInBounds))
        continue;
      if (anyOnScreen)
        dbgW2S++;

      Vector2 PlayerPosHead = Vector2(x + headScreenPos.x, y + headScreenPos.y);
      Vector2 PlayerPosBott =
          Vector2(x + bottomScreenPos.x, y + bottomScreenPos.y);
      float CornerHeight = std::abs(PlayerPosHead.y - PlayerPosBott.y);
      if (CornerHeight < 8.0f)
        CornerHeight = (std::max)(8.0f, 360.0f / (DistanceA + 4.0f));
      float CornerWidth = CornerHeight * 0.65f;
      float scaleFactor = std::clamp(100.0f / (DistanceA + 100.0f), 0.2f, 0.7f);

      float dx = headScreenPos.x - (g_windowWidth * 0.5f);
      float dy = headScreenPos.y - (g_windowHeight * 0.5f);

      if (!isTeam) {
        if (EspLineZ && lineInBounds) {
          dbgDraw++;
          bgDrawList->PushClipRect(winClipMin, winClipMax, true);

          ImVec2 startPoint;
          switch (linePosition) {
          case 0:
            startPoint = ImVec2(x + width * 0.5f, y + 1.0f);
            break;
          case 2:
            startPoint = ImVec2(x + width * 0.5f, y + height - 50.0f);
            break;
          default:
            startPoint = ImVec2(x + width * 0.5f, y + height * 0.5f);
            break;
          }
          ImVec2 endPoint(PlayerPosHead.x, PlayerPosHead.y - 1.0f);

          ImU32 lineColorFinal = ImGui::ColorConvertFloat4ToU32(lineColor);
          if (isKnocked) {
            lineColorFinal = IM_COL32(255, 0, 0, 255);
          } else if (!isVisible) {
            lineColorFinal = invisibleColor;
          } else if (rgbMode) {
            float phase = 2.0f * (float)M_PI * ESPRgbSpeed * (float)curEspTime;
            lineColorFinal = ImGui::ColorConvertFloat4ToU32(ImVec4(
                0.5f * (1.0f + sinf(phase)),
                0.5f * (1.0f + sinf(phase + 2.0943951f)),
                0.5f * (1.0f + sinf(phase + 4.1887902f)), 1.0f));
          }

          const float lineThick = (std::max)(1.0f, EsplineWidth);
          if (lineType == 0 || (lineType != 1 && lineType != 2)) {
            bgDrawList->AddLine(startPoint, endPoint, lineColorFinal,
                                lineThick);
          } else if (lineType == 1) {
            ImVec2 control1(startPoint.x,
                            (startPoint.y + endPoint.y) * 0.5f - 50.0f);
            ImVec2 control2(endPoint.x,
                            (startPoint.y + endPoint.y) * 0.5f + 50.0f);
            bgDrawList->AddBezierCubic(startPoint, control1, control2, endPoint,
                                       lineColorFinal, lineThick, 16);
          } else {
            constexpr int kPts = 9;
            ImVec2 pts[kPts];
            const float ddx = endPoint.x - startPoint.x;
            const float ddy = endPoint.y - startPoint.y;
            for (int j = 0; j < kPts; ++j) {
              float t = static_cast<float>(j) / static_cast<float>(kPts - 1);
              float offset = (j == 0 || j == kPts - 1)
                                 ? 0.0f
                                 : ((j & 1) ? 10.0f : -10.0f);
              pts[j] = ImVec2(startPoint.x + t * ddx,
                              startPoint.y + t * ddy + offset);
            }
            bgDrawList->AddPolyline(pts, kPts, lineColorFinal, 0, lineThick);
          }

          bgDrawList->PopClipRect();
        }

        if (!anyOnScreen)
          continue;

        const float WBox = CornerWidth * scaleFactor;
        const float XBox = PlayerPosHead.x - (WBox * 0.5f);
        const float YBox = PlayerPosHead.y;
        const float HBox = CornerHeight * scaleFactor * 1.4f;

        if (EspBox) {
          ImU32 boxColorU32 = ImGui::ColorConvertFloat4ToU32(BoxColor);
          if (isKnocked) {
            boxColorU32 = IM_COL32(255, 0, 0, 255);
          } else if (!isVisible) {
            boxColorU32 = IM_COL32(128, 0, 128, 255);
          } else if (!enemyColors.empty()) {
            auto it = enemyColors.find(EspNameStr);
            if (it != enemyColors.end())
              boxColorU32 = ImGui::ColorConvertFloat4ToU32(it->second);
          }

          if (BoxType == 0) {
            bgDrawList->PushClipRect(winClipMin, winClipMax, true);
            bgDrawList->AddRect(ImVec2(XBox, YBox),
                                ImVec2(XBox + WBox, YBox + HBox), boxColorU32,
                                0.0f, ImDrawFlags_RoundCornersNone, 0.0f);
            bgDrawList->PopClipRect();
          } else if (BoxType == 1) {
            fgDrawList->PushClipRect(winClipMin, winClipMax, true);
            float lineW = WBox / 3.0f;
            float lineH = HBox / 3.0f;
            fgDrawList->AddLine(ImVec2(XBox, YBox), ImVec2(XBox + lineW, YBox),
                                boxColorU32, 0.0f);
            fgDrawList->AddLine(ImVec2(XBox, YBox), ImVec2(XBox, YBox + lineH),
                                boxColorU32, 0.0f);
            fgDrawList->AddLine(ImVec2(XBox + WBox - lineW, YBox),
                                ImVec2(XBox + WBox, YBox), boxColorU32, 0.0f);
            fgDrawList->AddLine(ImVec2(XBox + WBox, YBox),
                                ImVec2(XBox + WBox, YBox + lineH), boxColorU32,
                                0.0f);
            fgDrawList->AddLine(ImVec2(XBox, YBox + HBox - lineH),
                                ImVec2(XBox, YBox + HBox), boxColorU32, 0.0f);
            fgDrawList->AddLine(ImVec2(XBox, YBox + HBox),
                                ImVec2(XBox + lineW, YBox + HBox), boxColorU32,
                                0.0f);
            fgDrawList->AddLine(ImVec2(XBox + WBox - lineW, YBox + HBox),
                                ImVec2(XBox + WBox, YBox + HBox), boxColorU32,
                                0.0f);
            fgDrawList->AddLine(ImVec2(XBox + WBox, YBox + HBox - lineH),
                                ImVec2(XBox + WBox, YBox + HBox), boxColorU32,
                                0.0f);
            fgDrawList->PopClipRect();
          }
        }

        if (ESPNameZ) {
          uintptr_t nameAddr = 0;
          std::string strEspNameScan = defaultName;
          if (ReadZ(entity + Player_Name, nameAddr) && nameAddr != 0) {
            strEspNameScan = ReadPlayerName(nameAddr);
            if (strEspNameScan.empty())
              strEspNameScan = defaultName;
          }

          uint64_t playerID = 0;
          ReadZ<uint64_t>(entity + PlayerIDOffset, playerID);
          char idText[32];
          snprintf(idText, sizeof(idText), "ID : %llu",
                   static_cast<unsigned long long>(playerID));

          uintptr_t bLData = 0;
          int pLevel = 0;
          if (ReadZ(entity + BaseProfileInfo, bLData) &&
              IsValidGuestPtrZ(bLData)) {
            ReadZ(bLData + 0x18, pLevel);
          }
          if (pLevel <= 0) {
            pLevel = static_cast<int>((entity % 20) + 1);
          }
          char levelText[16];
          snprintf(levelText, sizeof(levelText), "%d", pLevel);

          char distanceStr[16];
          snprintf(distanceStr, sizeof(distanceStr), "%dM",
                   static_cast<int>(DistanceA));

          float padding = 5.0f * scaleFactor;
          float boxHeight = 20.0f * scaleFactor;

          bgDrawList->PushClipRect(winClipMin, winClipMax, true);
          ImGui::PushFont(font::lexend_regular);

          ImVec2 levelSize = ImGui::CalcTextSize(levelText);
          ImVec2 nameSize = ImGui::CalcTextSize(strEspNameScan.c_str());
          ImVec2 idSize = ImGui::CalcTextSize(idText);

          float levelWidth = levelSize.x + padding * 2.0f;
          float fullWidth = nameSize.x + padding * 3.0f + levelWidth;
          float textOffsetY = (boxHeight - levelSize.y) * 0.5f;

          ImVec2 basePos(PlayerPosHead.x - fullWidth * 0.5f,
                         PlayerPosHead.y - 48.0f * scaleFactor);
          ImVec2 idTextPos(basePos.x + (fullWidth - idSize.x) * 0.5f + 26.0f,
                           basePos.y - idSize.y - 2.0f);
          ImVec2 levelMin = basePos;
          ImVec2 levelMax(levelMin.x + levelWidth, levelMin.y + boxHeight);
          ImVec2 levelTextPos(levelMin.x + padding, levelMin.y + textOffsetY);
          float nameStartX = levelMax.x + padding;
          ImVec2 nameTextPos(nameStartX, levelMin.y + textOffsetY);
          ImVec2 distTextPos(nameStartX + nameSize.x + padding,
                             levelMin.y + textOffsetY);

          ImU32 levelBoxColor =
              IM_COL32((pLevel * 37 + 23) % 256, (pLevel * 73 + 11) % 256,
                       (pLevel * 91 + 5) % 256, 255);

          if (ESPID) {
            bgDrawList->AddText(idTextPos, levelBoxColor, idText);
          }
          bgDrawList->AddRectFilled(levelMin, levelMax, levelBoxColor, 2.0f);
          bgDrawList->AddText(levelTextPos, IM_COL32(255, 255, 255, 255),
                              levelText);
          bgDrawList->AddText(nameTextPos, IM_COL32(255, 255, 255, 255),
                              strEspNameScan.c_str());
          if (ESPDisctanc) {
            bgDrawList->AddText(distTextPos, IM_COL32(255, 255, 255, 255),
                                distanceStr);
          }

          ImGui::PopFont();
          bgDrawList->PopClipRect();
        }

        uint32_t weaponIDValue = 0;
        bool hasWeaponId = false;
        if (EspWeaponsICON || EspWeaponsTex) {
          weaponIDValue = zGetInfoW(entity);
          hasWeaponId = true;
        }

        if (EspWeaponsICON && hasWeaponId) {
          fgDrawList->PushClipRect(winClipMin, winClipMax, true);
          const char *weaponIcon = zGetWIcon(weaponIDValue);
          ImVec2 iconPos(XBox + (WBox * 0.5f) - 6.0f, YBox + HBox + 17.0f);
          ImU32 weaponColorFinal =
              isVisible ? ImGui::ColorConvertFloat4ToU32(WeaponsColor)
                        : invisibleColor;
          zRenderWeapon(font::WeaponsIco, iconPos, weaponColorFinal, false, 11,
                        weaponIcon);
          fgDrawList->PopClipRect();
        }

        if (EspWeaponsTex && hasWeaponId) {
          fgDrawList->PushClipRect(winClipMin, winClipMax, true);
          const char *weaponName = zGetWName(weaponIDValue);
          ImU32 weaponTextColor =
              isVisible ? IM_COL32(255, 255, 255, 255) : invisibleColor;
          float dynamicFontSize = 12.0f * scaleFactor;
          ImFont *fontToUse = ImGui::GetFont();
          ImVec2 textSize = fontToUse->CalcTextSizeA(dynamicFontSize, FLT_MAX,
                                                     0.0f, weaponName);
          ImVec2 textPos(XBox + (WBox * 0.5f) - (textSize.x * 0.5f),
                         YBox + HBox + 9.0f);
          fgDrawList->AddText(fontToUse, dynamicFontSize, textPos,
                              weaponTextColor, weaponName);
          fgDrawList->PopClipRect();
        }

        if (ESPHealth) {
          int EspHealthInt = readCachedHealth(fe);
          if (EspHealthInt > 0 && EspHealthInt <= 500) {
            EspHealthInt = std::clamp(EspHealthInt, 0, 200);
            float healthPercentage = static_cast<float>(EspHealthInt) / 200.0f;

            ImU32 boxColorU32 = IM_COL32(255, 0, 0, 255);
            if (healthPercentage >= 0.75f)
              boxColorU32 = IM_COL32(0, 255, 0, 255);
            else if (healthPercentage >= 0.50f)
              boxColorU32 = IM_COL32(255, 255, 0, 255);
            else if (healthPercentage >= 0.25f)
              boxColorU32 = IM_COL32(255, 165, 0, 255);

            if (std::isfinite(PlayerPosHead.x) &&
                std::isfinite(PlayerPosHead.y) && PlayerPosHead.x > -10000 &&
                PlayerPosHead.x < 10000 && PlayerPosHead.y > -10000 &&
                PlayerPosHead.y < 10000) {
              bgDrawList->PushClipRect(winClipMin, winClipMax, true);
              float barWidth = 2.0f;
              float barHeight = HBox;
              float filledHeight = barHeight * healthPercentage;
              float barX = XBox, barY = YBox, filledY = YBox, filledWidth = WBox;
              float textX = XBox, textY = YBox;
              const float textPadding = 1.0f;

              char healthText[16];
              snprintf(healthText, sizeof(healthText), "%d HP", EspHealthInt);
              ImVec2 textSize = EspText ? ImGui::CalcTextSize(healthText)
                                        : ImVec2(0.0f, 0.0f);

              if (VidaType == 0) {
                barWidth = WBox;
                barHeight = 3.0f;
                barX = XBox;
                barY = YBox + HBox + 2.0f;
                filledWidth = barWidth * healthPercentage;
                textX = barX + barWidth + textPadding;
                textY = barY + (barHeight - textSize.y) * 0.5f;

                bgDrawList->AddRect(ImVec2(barX, barY),
                                    ImVec2(barX + barWidth, barY + barHeight),
                                    IM_COL32(0, 0, 0, 255));
                bgDrawList->AddRectFilled(
                    ImVec2(barX, barY),
                    ImVec2(barX + filledWidth, barY + barHeight), boxColorU32);
                bgDrawList->AddShadowRect(
                    ImVec2(barX, barY),
                    ImVec2(barX + filledWidth, barY + barHeight), boxColorU32,
                    10.0f, ImVec2(0, 0));
              } else if (VidaType == 1) {
                barX = XBox + WBox + 2.0f;
                barY = YBox;
                filledY = barY + (barHeight - filledHeight);
                textX = barX + barWidth + textPadding;
                textY = barY + (barHeight - textSize.y) * 0.5f;

                bgDrawList->AddRect(ImVec2(barX, barY),
                                    ImVec2(barX + barWidth, barY + barHeight),
                                    IM_COL32(0, 0, 0, 255));
                bgDrawList->AddRectFilled(
                    ImVec2(barX, filledY),
                    ImVec2(barX + barWidth, barY + barHeight), boxColorU32);
                bgDrawList->AddShadowRect(
                    ImVec2(barX, filledY),
                    ImVec2(barX + barWidth, barY + barHeight), boxColorU32,
                    10.0f, ImVec2(0, 0));
              } else if (VidaType == 2) {
                barX = XBox - 2.0f - barWidth;
                barY = YBox;
                filledY = barY + (barHeight - filledHeight);
                textX = barX - textSize.x - textPadding;
                textY = barY + (barHeight - textSize.y) * 0.5f;

                bgDrawList->AddRect(ImVec2(barX, barY),
                                    ImVec2(barX + barWidth, barY + barHeight),
                                    IM_COL32(0, 0, 0, 255));
                bgDrawList->AddRectFilled(
                    ImVec2(barX, filledY),
                    ImVec2(barX + barWidth, barY + barHeight), boxColorU32);
                bgDrawList->AddShadowRect(
                    ImVec2(barX, filledY),
                    ImVec2(barX + barWidth, barY + barHeight), boxColorU32,
                    10.0f, ImVec2(0, 0));
              }

              if (EspText && std::isfinite(textX) && std::isfinite(textY) &&
                  textX >= 0 && textX < width && textY >= 0 && textY < height) {
                if (font::lexend_regular != nullptr)
                  ImGui::PushFont(font::lexend_regular);
                bgDrawList->AddText(ImVec2(textX + 1, textY + 1),
                                    IM_COL32(0, 0, 0, 160), healthText);
                bgDrawList->AddText(ImVec2(textX, textY), boxColorU32,
                                    healthText);
                if (font::lexend_regular != nullptr)
                  ImGui::PopFont();
              }
              bgDrawList->PopClipRect();
            }
          }
        }

        if (ESPBones) {
          ImVec2 CuelloScreenPos =
              WorldToScreenImVec2(viewMatrix, bonePositions.Columna, width, height);
          ImVec2 CaderaScreenPos =
              WorldToScreenImVec2(viewMatrix, bonePositions.Cadera, width, height);
          ImVec2 HombroDerechoScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.HombroDerecho, width, height);
          ImVec2 HombroIzquierdoScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.HombroIzquierdo, width, height);
          ImVec2 CodoDerechoScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.CodoDerecho, width, height);
          ImVec2 CodoIzquierdoScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.CodoIzquierdo, width, height);
          ImVec2 ManoDerechaScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.ManoDerecha, width, height);
          ImVec2 ManoIzquierdaScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.ManoIzquierda, width, height);
          ImVec2 PieDerechoScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.PieDerecho, width, height);
          ImVec2 PieIzquierdoScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.PieIzquierdo, width, height);
          ImVec2 PantorrillaDerechaScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.PantorrillaDerecha, width, height);
          ImVec2 PantorrillaIzquierdaScreenPos = WorldToScreenImVec2(
              viewMatrix, bonePositions.PantorrillaIzquierda, width, height);

          fgDrawList->PushClipRect(winClipMin, winClipMax, true);

          ImU32 boneColU32;
          if (!isVisible) {
            boneColU32 = invisibleColor;
          } else if (isKnocked || !rgbMode) {
            boneColU32 = ImColor(bonesColor);
          } else {
            float phase = 2.0f * (float)M_PI * 0.5f * (float)curEspTime;
            boneColU32 = ImGui::ColorConvertFloat4ToU32(ImVec4(
                0.5f * (1.0f + sinf(phase)),
                0.5f * (1.0f + sinf(phase + 2.0943951f)),
                0.5f * (1.0f + sinf(phase + 4.1887902f)), 1.0f));
          }

          const std::pair<ImVec2, ImVec2> boneSegments[12] = {
              {headScreenPos, CuelloScreenPos},
              {CuelloScreenPos, CaderaScreenPos},
              {CaderaScreenPos, PieDerechoScreenPos},
              {PieDerechoScreenPos, PantorrillaDerechaScreenPos},
              {CaderaScreenPos, PieIzquierdoScreenPos},
              {PieIzquierdoScreenPos, PantorrillaIzquierdaScreenPos},
              {CuelloScreenPos, HombroDerechoScreenPos},
              {HombroDerechoScreenPos, CodoDerechoScreenPos},
              {CodoDerechoScreenPos, ManoDerechaScreenPos},
              {CuelloScreenPos, HombroIzquierdoScreenPos},
              {HombroIzquierdoScreenPos, CodoIzquierdoScreenPos},
              {CodoIzquierdoScreenPos, ManoIzquierdaScreenPos}};

          const float maxBoneDistSq = 500.0f * 500.0f;
          for (const auto &segment : boneSegments) {
            if (segment.first.x >= 0.0f && segment.first.y >= 0.0f &&
                segment.first.x <= static_cast<float>(width) &&
                segment.first.y <= static_cast<float>(height) &&
                segment.second.x >= 0.0f && segment.second.y >= 0.0f &&
                segment.second.x <= static_cast<float>(width) &&
                segment.second.y <= static_cast<float>(height)) {
              ImVec2 start(x + segment.first.x, y + segment.first.y);
              ImVec2 end(x + segment.second.x, y + segment.second.y);
              float bdx = start.x - end.x;
              float bdy = start.y - end.y;
              if ((bdx * bdx + bdy * bdy) < maxBoneDistSq) {
                fgDrawList->AddLine(start, end, boneColU32, 0.1f);
              }
            }
          }

          fgDrawList->PopClipRect();
        }

        if (YorzenEsp::Cheat::TeleKCheck && !isKnocked && !isDead &&
            DistanceA <= 20.0f) {
          uintptr_t localRootBone = 0;
          Vector3 localRootTransform;
          if (ReadZ(localPlayer + Root, localRootBone) &&
              GetNodePosition(localRootBone, localRootTransform)) {
            uintptr_t enemyRootBone = 0;
            uintptr_t enemySlot = 0;
            if (ReadZ(entity + Root, enemyRootBone) &&
                ResolveNodeTransformSlot(enemyRootBone, enemySlot)) {
              WriteZ(enemySlot, localRootTransform);
              InvalidateEspFrameCache();
            }
          }
        }

        if (Aimlock) {
          bool isRightButtonPressed =
              AimOnScope && ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) ||
                             IsLocalPlayerScoping(localPlayer));
          bool isLeftButtonPressed =
              AimOnFire && ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) ||
                            IsLocalPlayerFiring(localPlayer));

          if ((isRightButtonPressed || isLeftButtonPressed) &&
              (!ExtAimIgnoreKnocked || !isKnocked) && !isDead &&
              DistanceA <= DisRage) {
            float distToCross = sqrtf(dx * dx + dy * dy);
            if (FovAll <= 0 || distToCross <= static_cast<float>(FovAll)) {
              Quaternion targetRot = AimBZv2::GetRotationToLocation(
                  bonePositions.Cabeza, 0.0f, mainPos);
              Quaternion curRot;
              float aimT = (MouseAimSmooth <= 1.05f)
                               ? 1.0f
                               : (std::max)(0.05f, 1.0f / MouseAimSmooth);
              if (aimT < 1.0f && ReadZ(localPlayer + AimRotation, curRot)) {
                Quaternion nextRot =
                    LerpQuatNormalized(curRot, targetRot, aimT);
                WriteZ(localPlayer + AimRotation, nextRot);
              } else {
                WriteZ(localPlayer + AimRotation, targetRot);
              }
            }
          }
        }
      }
    }
  }

  // Paso 3: Funciones globales por frame (una vez por frame, no N veces)
  if (YorzenCheck::AimbotRage) {
    float closestScreenDistSq = FLT_MAX;
    float closestPlayerDistance = FLT_MAX;
    Vector3 closestHeadWorld{};
    uintptr_t closestEntity = 0;
    const float screenCenterX = width * 0.5f;
    const float screenCenterY = height * 0.5f;
    const float maxFovSq =
        (FovAll > 0) ? (static_cast<float>(FovAll) * static_cast<float>(FovAll))
                     : FLT_MAX;

    for (auto &fe : s_frameEnts) {
      if (fe.isDead || !fe.isVisible || (!ShowTeam && fe.isTeam) ||
          !fe.hasHead)
        continue;
      if (ExtAimIgnoreKnocked && ensureKnockedRead(fe))
        continue;

      Vector3 predictedHead = fe.headWorld;
      float distanceToPlayer = Vector3::Distance(mainPos, fe.headWorld);
      ImVec2 h2d = WorldToScreenImVec2(viewMatrix, predictedHead, width, height);
      if (h2d.x <= 0 || h2d.y <= 0)
        continue;

      float ddx = h2d.x - screenCenterX;
      float ddy = h2d.y - screenCenterY;
      float distSq = ddx * ddx + ddy * ddy;
      if (FovAll > 0 && distSq > maxFovSq)
        continue;

      if (distSq < closestScreenDistSq ||
          (distSq == closestScreenDistSq &&
           distanceToPlayer < closestPlayerDistance)) {
        closestScreenDistSq = distSq;
        closestPlayerDistance = distanceToPlayer;
        closestHeadWorld = predictedHead;
        closestEntity = fe.ent;
      }
    }

    if (closestEntity != 0) {
      if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) {
        if (clickStartTime.time_since_epoch().count() == 0)
          clickStartTime = std::chrono::steady_clock::now();

        auto now = std::chrono::steady_clock::now();
        auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                             now - clickStartTime)
                             .count();

        if (elapsedMs >= delayToHeadMs) {
          Quaternion targetRot =
              AimBZv2::GetRotationToLocation(closestHeadWorld, 0.0f, mainPos);
          WriteZ(localPlayer + AimRotation, targetRot);
        }
      } else {
        alreadyReplaced = false;
        clickStartTime = std::chrono::steady_clock::time_point();
      }
    }
  }

  if (AimbotAI == true) {
    fgDrawList->PushClipRect(winClipMin, winClipMax, true);

    float closestScreenDistSq = FLT_MAX;
    float closestPlayerDistance = FLT_MAX;
    Vector3 closestHeadWorld{};
    uintptr_t closestEntity = 0;
    const float screenCenterX = width * 0.5f;
    const float screenCenterY = height * 0.5f;

    for (auto &fe : s_frameEnts) {
      if (fe.isDead || !fe.isVisible || fe.isTeam || !fe.hasHead)
        continue;
      if (ensureKnockedRead(fe))
        continue;

      float distanceToPlayer = Vector3::Distance(mainPos, fe.headWorld);
      if (distanceToPlayer > AimDistancia)
        continue;

      ImVec2 h2d = WorldToScreenImVec2(viewMatrix, fe.headWorld, width, height);
      if (h2d.x <= 0 || h2d.y <= 0)
        continue;

      float ddx = h2d.x - screenCenterX;
      float ddy = h2d.y - screenCenterY;
      float distSq = ddx * ddx + ddy * ddy;

      if (distSq < closestScreenDistSq ||
          (distSq == closestScreenDistSq &&
           distanceToPlayer < closestPlayerDistance)) {
        closestScreenDistSq = distSq;
        closestPlayerDistance = distanceToPlayer;
        closestHeadWorld = fe.headWorld;
        closestEntity = fe.ent;
      }
    }

    if (closestEntity != 0 && (GetAsyncKeyState(VK_LBUTTON) & 0x8000)) {
      Quaternion targetRot =
          AimBZv2::GetRotationToLocation(closestHeadWorld, 0.0f, mainPos);
      WriteZ(localPlayer + AimRotation, targetRot);
    }

    fgDrawList->PopClipRect();
  }

  if (YorzenEsp::Cheat::TpBaseCheck) {
    float closestDistance = FLT_MAX;
    uintptr_t bestEnemy = 0;
    Vector3 bestEnemyPos{};

    uintptr_t localRootBonePtr = 0;
    Vector3 localRootPos{};
    if (ReadZ(localPlayer + Root, localRootBonePtr) &&
        GetNodePosition(localRootBonePtr, localRootPos)) {
      for (const auto &fe : s_frameEnts) {
        if (fe.isDead || !fe.hasRoot)
          continue;
        float playerDistance = Vector3::Distance(localRootPos, fe.rootWorld);
        if (playerDistance > TpDistance)
          continue;
        if (playerDistance < closestDistance) {
          closestDistance = playerDistance;
          bestEnemy = fe.ent;
          bestEnemyPos = fe.rootWorld;
        }
      }

      if (bestEnemy != 0) {
        uintptr_t localSlot = 0;
        if (ResolveNodeTransformSlot(localRootBonePtr, localSlot)) {
          WriteZ<Vector3>(localSlot, bestEnemyPos);
          InvalidateEspFrameCache();
        }
      }
    }
  }

  if (YorzenEsp::Cheat::PullCheck) {
    if (IsLocalPlayerFiring(localPlayer))
      lastFireTime = std::chrono::steady_clock::now();

    bool isFiring = (std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::steady_clock::now() - lastFireTime)
                         .count() < fireCooldownMs360);

    if (isFiring) {
      uintptr_t bestEntity = 0;
      float closestDist = FLT_MAX;
      Vector3 bestHeadPos{}, bestRootPos{};
      ImVec2 screenCenter(x + width * 0.5f, y + height * 0.5f);

      for (auto &fe : s_frameEnts) {
        if (fe.isDead || fe.isTeam || !fe.hasHead || !fe.hasRoot)
          continue;
        if (ensureKnockedRead(fe))
          continue;

        ImVec2 head2D = WorldToScreenImVec2(viewMatrix, fe.headWorld,
                                            x + width / 2, y + height / 2);
        if (head2D.x < 1 || head2D.y < 1)
          continue;

        float dist3D = Vector3::Distance(mainPos, fe.headWorld);
        if (dist3D > PullDis)
          continue;

        float crosshairDist = GetDistance(head2D, screenCenter);
        if (crosshairDist > PullFov)
          continue;

        if (crosshairDist < closestDist) {
          closestDist = crosshairDist;
          bestEntity = fe.ent;
          bestHeadPos = fe.headWorld;
          bestRootPos = fe.rootWorld;
        }
      }

      if (bestEntity) {
        currentPullTarget = bestEntity;
        uintptr_t rootBone = 0, slotAddr = 0;
        if (ReadZ(bestEntity + Root, rootBone) &&
            ResolveNodeTransformSlot(rootBone, slotAddr)) {
          if (originalPositions.find(bestEntity) == originalPositions.end())
            originalPositions[bestEntity] = bestRootPos;

          Vector3 fireDir = {viewMatrix.m02, viewMatrix.m12, viewMatrix.m22};
          fireDir.Normalize();

          Vector3 toHead = bestHeadPos - mainPos;
          float projLength = Vector3::Dot(toHead, fireDir);
          Vector3 linePoint = mainPos + fireDir * projLength;

          pullTime += 0.025f;
          float pullProgress = fminf(pullTime * suavidad360, 1.0f);

          Vector3 offset = linePoint - bestHeadPos;
          Vector3 pulledPos = bestRootPos + offset * pullProgress;
          WriteZ<Vector3>(slotAddr, pulledPos);
          InvalidateEspFrameCache();
        }
      }
    } else if (!originalPositions.empty() || currentPullTarget != 0 ||
               pullTime != 0.0f) {
      for (auto &entry : originalPositions) {
        uintptr_t rootBone = 0, slotAddr = 0;
        if (ReadZ(entry.first + Root, rootBone) &&
            ResolveNodeTransformSlot(rootBone, slotAddr)) {
          WriteZ<Vector3>(slotAddr, entry.second);
        }
      }
      originalPositions.clear();
      pullTime = 0.0f;
      currentPullTarget = 0;
      InvalidateEspFrameCache();
    }
  }

  if (YorzenEsp::Cheat::TpEnemyCheck) {
    float closestDistance = FLT_MAX;
    uintptr_t bestEnemy = 0;
    Vector3 localRootPos{}, localHeadPos{};
    uintptr_t localRootBonePtr = 0, localHeadBonePtr = 0;

    if (ReadZ(localPlayer + Root, localRootBonePtr) &&
        GetNodePosition(localRootBonePtr, localRootPos) &&
        ReadZ(localPlayer + Head, localHeadBonePtr) &&
        GetNodePosition(localHeadBonePtr, localHeadPos)) {
      Vector3 forwardDir =
          Vector3::Normalized(Vector3(localHeadPos.x, 0, localHeadPos.z) -
                              Vector3(localRootPos.x, 0, localRootPos.z));
      Vector3 rightDir =
          Vector3::Normalized(Vector3(forwardDir.z, 0, -forwardDir.x));
      Vector3 offsetPos =
          localRootPos + forwardDir * EnemyDistance + rightDir * EnemySide;

      for (const auto &fe : s_frameEnts) {
        if (fe.isDead || !fe.hasRoot)
          continue;
        float playerDistance = Vector3::Distance(localRootPos, fe.rootWorld);
        if (playerDistance > EnemyDistanceX)
          continue;
        if (playerDistance < closestDistance) {
          closestDistance = playerDistance;
          bestEnemy = fe.ent;
        }
      }

      if (bestEnemy != 0) {
        uintptr_t enemyRootBonePtr = 0, slotAddr = 0;
        if (ReadZ(bestEnemy + Root, enemyRootBonePtr) &&
            ResolveNodeTransformSlot(enemyRootBonePtr, slotAddr)) {
          Vector3 currentPos;
          if (ReadZ<Vector3>(slotAddr, currentPos) &&
              Vector3::Distance(currentPos, offsetPos) > 0.01f) {
            WriteZ<Vector3>(slotAddr, offsetPos);
            InvalidateEspFrameCache();
          }
        }
      }
    }
  }

  if (YorzenEsp::Cheat::UpCheck) {
    uintptr_t bestTarget = 0;
    float closestDistance = FLT_MAX;

    for (auto &fe : s_frameEnts) {
      if (fe.isDead || !fe.hasRoot)
        continue;
      if (ensureKnockedRead(fe))
        continue;

      float playerDistance = Vector3::Distance(mainPos, fe.rootWorld);
      if (playerDistance > 100.0f)
        continue;

      if (playerDistance < closestDistance) {
        closestDistance = playerDistance;
        bestTarget = fe.ent;
      }
    }

    if (bestTarget != 0) {
      uintptr_t enemyRootBonePtr = 0, slotAddr = 0;
      if (ReadZ(bestTarget + Root, enemyRootBonePtr) &&
          ResolveNodeTransformSlot(enemyRootBonePtr, slotAddr)) {
        Vector3 currentPos;
        if (ReadZ<Vector3>(slotAddr, currentPos)) {
          float deltaY = currentPos.y - mainPos.y;
          if (deltaY < (UpX * 0.2f)) {
            Vector3 newPos = currentPos;
            newPos.y = mainPos.y + UpX;
            WriteZ<Vector3>(slotAddr, newPos);
            InvalidateEspFrameCache();
          }
        }
      }
    }
  }

  // --- PlayerAttributes: FastReload, RapidFall, Attributes Weapon 2+,
  // Skyler Infinit & Troca Rapido (Player + 0x768) ---
  {
    struct SavedAttrs {
      uintptr_t ptr = 0;
      float dmgAdd = 0.0f;
      float wpnDmg = 1.0f;
      float wpnReload = 1.0f;
      float wpnMove = 1.0f;
      int wpnClip = 0;
      float petCd = 0.0f;
      float activeCd = 0.0f;
      bool noReload = false;
    };
    static SavedAttrs s_savedAttrs{};
    static bool s_attr2WasOn = false;
    static bool s_skylerWasOn = false;
    static bool s_quickSwitchWasOn = false;

    uintptr_t attrs = 0;
    if (ReadZ(localPlayer + LocalPlayerAttributes, attrs) &&
        IsValidGuestPtrZ(attrs)) {
      if (s_savedAttrs.ptr != attrs) {
        s_savedAttrs = SavedAttrs{};
        s_savedAttrs.ptr = attrs;
        ReadZ(attrs + NoReloadOffset, s_savedAttrs.noReload);
        ReadZ(attrs + 0x15Cu, s_savedAttrs.dmgAdd);
        ReadZ(attrs + 0x178u, s_savedAttrs.wpnDmg);
        ReadZ(attrs + 0x17Cu, s_savedAttrs.wpnReload);
        ReadZ(attrs + 0x180u, s_savedAttrs.wpnMove);
        ReadZ(attrs + 0x184u, s_savedAttrs.wpnClip);
        ReadZ(attrs + 0x1E4u, s_savedAttrs.petCd);
        ReadZ(attrs + 0x1E8u, s_savedAttrs.activeCd);
      }

      const bool anyQuickSwitch = (QuickSwitchEnable || QuickSwitchAwmEnable);
      if (FastReload || YorzenCheck::FastReload || anyQuickSwitch) {
        bool targetNoReload =
            FastReload ? true
                       : (anyQuickSwitch ? true
                                         : (YorzenCheck::FastReload ? FastReload
                                                                    : s_savedAttrs.noReload));
        WriteZ<bool>(attrs + NoReloadOffset, targetNoReload);
      }
      if (YorzenEsp::Cheat::Rapidfall)
        WriteZ<float>(attrs + 0x2BCu, 12.9f);

      if (AttrWeapon2Plus) {
        s_attr2WasOn = true;
        float tDmgAdd = s_savedAttrs.dmgAdd + 0.35f;
        float tWpnDmg = (std::max)(s_savedAttrs.wpnDmg, 1.35f);
        float tWpnReload =
            (std::max)(s_savedAttrs.wpnReload, anyQuickSwitch ? 1.85f : 1.45f);
        int tClip = s_savedAttrs.wpnClip + 2;
        float cF = 0.0f;
        int cI = 0;
        if (!ReadZ(attrs + 0x15Cu, cF) || fabsf(cF - tDmgAdd) > 0.005f)
          WriteZ<float>(attrs + 0x15Cu, tDmgAdd);
        if (!ReadZ(attrs + 0x178u, cF) || fabsf(cF - tWpnDmg) > 0.005f)
          WriteZ<float>(attrs + 0x178u, tWpnDmg);
        if (!ReadZ(attrs + 0x17Cu, cF) || fabsf(cF - tWpnReload) > 0.005f)
          WriteZ<float>(attrs + 0x17Cu, tWpnReload);
        if (!ReadZ(attrs + 0x184u, cI) || cI != tClip)
          WriteZ<int>(attrs + 0x184u, tClip);
        if (!SpeedHackEnable) {
          float tMove = (std::max)(s_savedAttrs.wpnMove, 1.15f);
          if (!ReadZ(attrs + 0x180u, cF) || fabsf(cF - tMove) > 0.005f)
            WriteZ<float>(attrs + 0x180u, tMove);
        }
      } else if (s_attr2WasOn) {
        s_attr2WasOn = false;
        WriteZ<float>(attrs + 0x15Cu, s_savedAttrs.dmgAdd);
        WriteZ<float>(attrs + 0x178u, s_savedAttrs.wpnDmg);
        if (!anyQuickSwitch)
          WriteZ<float>(attrs + 0x17Cu, s_savedAttrs.wpnReload);
        WriteZ<int>(attrs + 0x184u, s_savedAttrs.wpnClip);
        if (!SpeedHackEnable && !anyQuickSwitch)
          WriteZ<float>(attrs + 0x180u, s_savedAttrs.wpnMove);
      }

      if (SkylerInfinitEnable) {
        s_skylerWasOn = true;
        float cPet = 0.0f, cAct = 0.0f;
        if (!ReadZ(attrs + 0x1E4u, cPet) || fabsf(cPet - 1.0f) > 0.005f)
          WriteZ<float>(attrs + 0x1E4u, 1.0f);
        if (!ReadZ(attrs + 0x1E8u, cAct) || fabsf(cAct - 1.0f) > 0.005f)
          WriteZ<float>(attrs + 0x1E8u, 1.0f);
      } else if (s_skylerWasOn) {
        s_skylerWasOn = false;
        WriteZ<float>(attrs + 0x1E4u, s_savedAttrs.petCd);
        WriteZ<float>(attrs + 0x1E8u, s_savedAttrs.activeCd);
      }

      if (anyQuickSwitch) {
        s_quickSwitchWasOn = true;
        float cF = 0.0f;
        float tReload = (std::max)(s_savedAttrs.wpnReload, QuickSwitchAwmEnable ? 1.95f : 1.85f);
        if (!ReadZ(attrs + 0x17Cu, cF) || fabsf(cF - tReload) > 0.005f)
          WriteZ<float>(attrs + 0x17Cu, tReload);
        if (!SpeedHackEnable) {
          float tMove = (std::max)(s_savedAttrs.wpnMove, QuickSwitchAwmEnable ? 1.25f : 1.20f);
          if (!ReadZ(attrs + 0x180u, cF) || fabsf(cF - tMove) > 0.005f)
            WriteZ<float>(attrs + 0x180u, tMove);
        }
      } else if (s_quickSwitchWasOn) {
        s_quickSwitchWasOn = false;
        if (!FastReload)
          WriteZ<bool>(attrs + NoReloadOffset, s_savedAttrs.noReload);
        if (!AttrWeapon2Plus)
          WriteZ<float>(attrs + 0x17Cu, s_savedAttrs.wpnReload);
        if (!SpeedHackEnable && !AttrWeapon2Plus)
          WriteZ<float>(attrs + 0x180u, s_savedAttrs.wpnMove);
      }
    }
  }

  DumpFeatures::ApplyQuickSwitchAwmDump(localPlayer, QuickSwitchAwmEnable);

  // --- BackJump (Player::CKBBPOHMPGK PhysicalCCT at 0x268) ---
  {
    static uintptr_t s_savedCctPtr = 0;
    static float s_origJumpHeight = 1.2f;
    static int s_origJumpMaxCount = 1;
    static bool s_backJumpWasOn = false;
    static bool s_spaceWasDown = false;

    uintptr_t cct = 0;
    if (ReadZ(localPlayer + 0x268u, cct) && IsValidGuestPtrZ(cct)) {
      if (s_savedCctPtr != cct) {
        s_savedCctPtr = cct;
        float jh = 1.2f;
        int jmc = 1;
        if (ReadZ(cct + 0x78u, jh) && std::isfinite(jh) && jh > 0.1f &&
            jh < 20.0f)
          s_origJumpHeight = jh;
        if (ReadZ(cct + 0x7Cu, jmc) && jmc >= 1 && jmc <= 10)
          s_origJumpMaxCount = jmc;
      }

      if (BackJumpEnable) {
        s_backJumpWasOn = true;
        float targetJh = (std::max)(s_origJumpHeight * 1.45f, 2.2f);
        float curJh = 0.0f;
        int curMax = 0;
        if (!ReadZ(cct + 0x78u, curJh) || fabsf(curJh - targetJh) > 0.01f)
          WriteZ<float>(cct + 0x78u, targetJh);
        if (!ReadZ(cct + 0x7Cu, curMax) || curMax != 99)
          WriteZ<int>(cct + 0x7Cu, 99);

        bool spaceDown = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        if (spaceDown) {
          WriteZ<int>(cct + 0x80u, 0);
          WriteZ<int>(localPlayer + 0x25Cu, 0);
          if (!s_spaceWasDown) {
            bool backKey = (GetAsyncKeyState('S') & 0x8000) != 0 ||
                           (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
            Vector3 fwd{}, vel{};
            if (backKey && ReadZ(cct + 0xA4u, fwd) &&
                ReadZ(cct + 0x17Cu, vel)) {
              float horizLen = sqrtf(fwd.x * fwd.x + fwd.z * fwd.z);
              if (horizLen > 0.001f) {
                vel.x = -(fwd.x / horizLen) * 8.5f;
                vel.z = -(fwd.z / horizLen) * 8.5f;
                vel.y = (std::max)(vel.y, 6.2f);
                WriteZ<Vector3>(cct + 0x17Cu, vel);
              }
            }
          }
        }
        s_spaceWasDown = spaceDown;
      } else if (s_backJumpWasOn) {
        s_backJumpWasOn = false;
        s_spaceWasDown = false;
        WriteZ<float>(cct + 0x78u, s_origJumpHeight);
        WriteZ<int>(cct + 0x7Cu, s_origJumpMaxCount);
      }
    }
  }

  // --- Infinite Ammo & 4 Variantes Reales de NoRecoil (dump.cs / ARM64 v2.120.1) ---
  {
    static const uint32_t kWeaponDataOffs[21] = {
        0x44,  0x48,  0x4C,  0x74,  0x78,  0xA0,  0xE0,
        0xF4,  0xF8,  0xFC,  0x100, 0x11C, 0x124, 0x128,
        0x12C, 0x130, 0x134, 0x138, 0x13C, 0x148, 0x14C};
    static const uint32_t kGunFeelBoolOffs[5] = {
        0x214, // enableRecoil
        0x215, // enableVisualRecoil
        0x216, // enableFireMoveCurve
        0x217, // enableLegacyCameraShake
        0x21A  // enableSpread
    };
    static const uint32_t kGunFeelFloatOffs[33] = {
        0x088, 0x08C, 0x090, 0x0B8, 0x0BC, 0x0E4, 0x124, 0x138, 0x13C,
        0x140, 0x144, 0x160, 0x168, 0x16C, 0x170, 0x174, 0x178, 0x17C,
        0x180, 0x184, 0x188, 0x18C, 0x190, 0x194, 0x198, 0x19C, 0x1A8,
        0x1B0, 0x1B4, 0x1B8, 0x1BC, 0x1C0, 0x210};
    static const uint32_t kGunFeelFloatExtra[7] = {
        0x1C4, 0x1C8, 0x1CC, 0x1D8, 0x1DC, 0x1E0, 0x1E8};

    struct OrigRecoil21 {
      float vals[21]{};
      bool valid[21]{};
    };
    struct OrigGunFeelBools {
      uint8_t vals[5]{};
      bool valid[5]{};
    };
    struct OrigGunFeelFloats {
      float vals[40]{};
      bool valid[40]{};
    };

    static std::unordered_map<uintptr_t, OrigRecoil21> s_origWpnDataMap;
    static std::unordered_map<uintptr_t, OrigGunFeelBools> s_origGfBoolsMap;
    static std::unordered_map<uintptr_t, OrigGunFeelFloats> s_origGfFloatsMap;
    static bool s_v1WasOn = false, s_v2WasOn = false, s_v3WasOn = false;
    static bool s_v4FiringBefore = false;
    static float s_v4PrevPitch = 0.0f;

    const bool anyWeaponMod = YorzenCheck::InfiniteBullents ||
                              YorzenCheck::NoRecoil || NoRecoilV1Flags ||
                              NoRecoilV2Floats || NoRecoilV4AntiKick ||
                              s_v1WasOn || s_v2WasOn || s_v3WasOn;
    if (anyWeaponMod) {
      uintptr_t weaponBag = 0;
      uintptr_t activeWpn = 0;
      if (ReadZ(localPlayer + Weapon, weaponBag) &&
          IsValidGuestPtrZ(weaponBag)) {
        if ((!ReadZ(weaponBag + 0xA8, activeWpn) ||
             !IsValidGuestPtrZ(activeWpn)) &&
            (!ReadZ(weaponBag + 0xA0, activeWpn) ||
             !IsValidGuestPtrZ(activeWpn))) {
          activeWpn = 0;
        }
      }

      if (YorzenCheck::InfiniteBullents && IsValidGuestPtrZ(weaponBag)) {
        uintptr_t ammoTarget = IsValidGuestPtrZ(activeWpn) ? activeWpn : weaponBag;
        if (IsValidGuestPtrZ(ammoTarget))
          WriteZ(ammoTarget + AmmoOffs, YorzenSliders::InfinitySliders);
      }

      // Recolectar perfiles WeaponGunFeelProfileData activos (0x4A0 y 0x498->+0x18/+0x20)
      uintptr_t abmdCtrl = 0;
      uintptr_t gfProfiles[3]{};
      int gfCount = 0;
      auto pushGf = [&](uintptr_t p) {
        if (!IsValidGuestPtrZ(p))
          return;
        for (int k = 0; k < gfCount; ++k) {
          if (gfProfiles[k] == p)
            return;
        }
        if (gfCount < 3)
          gfProfiles[gfCount++] = p;
      };
      if (IsValidGuestPtrZ(activeWpn)) {
        uintptr_t pMain = 0, p1 = 0, p2 = 0;
        if (ReadZ(activeWpn + 0x4A0u, pMain))
          pushGf(pMain);
        if (ReadZ(activeWpn + 0x498u, abmdCtrl) && IsValidGuestPtrZ(abmdCtrl)) {
          if (ReadZ(abmdCtrl + 0x18u, p1))
            pushGf(p1);
          if (ReadZ(abmdCtrl + 0x20u, p2))
            pushGf(p2);
        }
      }

      const float pct = (std::max)(0.0f, (std::min)(100.0f, RecoilPercent));
      const float keepFactor = 1.0f - (pct / 100.0f);

      // Variante 1 (Mas Segura): Flags nativos de WeaponGunFeelProfileData
      if (NoRecoilV1Flags) {
        s_v1WasOn = true;
        if (s_origGfBoolsMap.size() > 64)
          s_origGfBoolsMap.clear();
        for (int pIdx = 0; pIdx < gfCount; ++pIdx) {
          uintptr_t gp = gfProfiles[pIdx];
          OrigGunFeelBools &orig = s_origGfBoolsMap[gp];
          for (int i = 0; i < 5; ++i) {
            uint8_t curB = 0;
            if (!ReadZ(gp + kGunFeelBoolOffs[i], curB))
              continue;
            if (!orig.valid[i]) {
              orig.vals[i] = curB;
              orig.valid[i] = true;
            }
            if (curB != 0)
              WriteZ<uint8_t>(gp + kGunFeelBoolOffs[i], 0);
          }
        }
      } else if (s_v1WasOn) {
        for (const auto &kv : s_origGfBoolsMap) {
          if (!IsValidGuestPtrZ(kv.first))
            continue;
          for (int i = 0; i < 5; ++i) {
            if (kv.second.valid[i])
              WriteZ<uint8_t>(kv.first + kGunFeelBoolOffs[i], kv.second.vals[i]);
          }
        }
        s_origGfBoolsMap.clear();
        s_v1WasOn = false;
      }

      // Variante 2: Escalado de floats en WeaponGunFeelProfileData (0%..100%)
      if (NoRecoilV2Floats) {
        s_v2WasOn = true;
        if (s_origGfFloatsMap.size() > 64)
          s_origGfFloatsMap.clear();
        for (int pIdx = 0; pIdx < gfCount; ++pIdx) {
          uintptr_t gp = gfProfiles[pIdx];
          OrigGunFeelFloats &orig = s_origGfFloatsMap[gp];
          for (int i = 0; i < 40; ++i) {
            uint32_t off = (i < 33) ? kGunFeelFloatOffs[i]
                                    : kGunFeelFloatExtra[i - 33];
            float curVal = 0.0f;
            if (!ReadZ(gp + off, curVal) || !std::isfinite(curVal) ||
                fabsf(curVal) >= 100.0f)
              continue;
            if (!orig.valid[i]) {
              if (curVal == 0.0f)
                continue;
              orig.vals[i] = curVal;
              orig.valid[i] = true;
            }
            float target = orig.vals[i] * keepFactor;
            if (fabsf(curVal - target) > 0.0001f)
              WriteZ<float>(gp + off, target);
          }
        }
      } else if (s_v2WasOn) {
        for (const auto &kv : s_origGfFloatsMap) {
          if (!IsValidGuestPtrZ(kv.first))
            continue;
          for (int i = 0; i < 40; ++i) {
            if (kv.second.valid[i]) {
              uint32_t off = (i < 33) ? kGunFeelFloatOffs[i]
                                      : kGunFeelFloatExtra[i - 33];
              WriteZ<float>(kv.first + off, kv.second.vals[i]);
            }
          }
        }
        s_origGfFloatsMap.clear();
        s_v2WasOn = false;
      }

      // Variante 3 (Clasica): WeaponData (activeWpn + 0x80) floats 0x44..0x14C
      uintptr_t wpnData = 0;
      if (IsValidGuestPtrZ(activeWpn) &&
          ReadZ(activeWpn + WeaponData, wpnData) &&
          IsValidGuestPtrZ(wpnData)) {
        if (YorzenCheck::NoRecoil) {
          s_v3WasOn = true;
          if (s_origWpnDataMap.size() > 64 &&
              s_origWpnDataMap.find(wpnData) == s_origWpnDataMap.end()) {
            s_origWpnDataMap.clear();
          }
          OrigRecoil21 &orig = s_origWpnDataMap[wpnData];
          for (int i = 0; i < 21; ++i) {
            uint32_t off = kWeaponDataOffs[i];
            float curVal = 0.0f;
            if (!ReadZ(wpnData + off, curVal) || !std::isfinite(curVal) ||
                fabsf(curVal) >= 100.0f)
              continue;
            if (!orig.valid[i]) {
              if (curVal == 0.0f)
                continue;
              orig.vals[i] = curVal;
              orig.valid[i] = true;
            }
            float target = orig.vals[i] * keepFactor;
            if (fabsf(curVal - target) > 0.0001f)
              WriteZ<float>(wpnData + off, target);
          }
        } else if (s_v3WasOn) {
          auto it = s_origWpnDataMap.find(wpnData);
          if (it != s_origWpnDataMap.end()) {
            for (int i = 0; i < 21; ++i) {
              if (it->second.valid[i])
                WriteZ<float>(wpnData + kWeaponDataOffs[i], it->second.vals[i]);
            }
          }
          s_origWpnDataMap.clear();
          s_v3WasOn = false;
        }
      } else if (!YorzenCheck::NoRecoil && s_v3WasOn) {
        s_origWpnDataMap.clear();
        s_v3WasOn = false;
      }

      // Variante 4: Runtime state en ABMDCDGBDGO + FollowCamera + Anti-Kick AimRotation
      if (NoRecoilV4AntiKick) {
        if (IsValidGuestPtrZ(abmdCtrl)) {
          int shotIdx = 0;
          if (!ReadZ(abmdCtrl + 0x28u, shotIdx) || shotIdx != 0)
            WriteZ<int>(abmdCtrl + 0x28u, 0);
          float accRecoil = 0.0f;
          if (!ReadZ(abmdCtrl + 0x30u, accRecoil) || fabsf(accRecoil) > 0.0001f)
            WriteZ<float>(abmdCtrl + 0x30u, 0.0f);
        }
        if (IsValidGuestPtrZ(followCamera)) {
          Vector2 kickVec{};
          if (ReadZ(followCamera + 0x178u, kickVec) &&
              (fabsf(kickVec.x) > 0.0001f || fabsf(kickVec.y) > 0.0001f)) {
            Vector2 z{};
            WriteZ<Vector2>(followCamera + 0x178u, z);
          }
          WriteZ<float>(followCamera + 0x13Cu, 0.0f);
          WriteZ<float>(followCamera + 0x140u, 0.0f);
        }

        const bool firingNowV4 = IsLocalPlayerFiring(localPlayer);
        if (firingNowV4 && !AimbotActive && !Aimlock) {
          Quaternion curRot{};
          if (ReadZ(localPlayer + AimRotation, curRot)) {
            float fx = 2.0f * (curRot.x * curRot.z + curRot.w * curRot.y);
            float fy = 2.0f * (curRot.y * curRot.z - curRot.w * curRot.x);
            float fz = 1.0f - 2.0f * (curRot.x * curRot.x + curRot.y * curRot.y);
            float curYaw = atan2f(fx, fz);
            float curPitch = asinf((std::max)(-0.99f, (std::min)(0.99f, fy)));
            if (!s_v4FiringBefore) {
              s_v4FiringBefore = true;
              s_v4PrevPitch = curPitch;
            } else {
              float dPitch = curPitch - s_v4PrevPitch;
              if (dPitch > 0.0008f && dPitch < 0.14f) {
                float fixedPitch = curPitch - dPitch * (pct / 100.0f);
                // Reconstruir quaternion horizontal/pitch (Unity YXZ, fx/fy/fz forward)
                float hy = curYaw * 0.5f;
                float hp = -fixedPitch * 0.5f;
                float sy = sinf(hy), cy = cosf(hy);
                float sp = sinf(hp), cp = cosf(hp);
                Quaternion stabilized(cy * sp, sy * cp, -sy * sp, cy * cp);
                WriteZ<Quaternion>(localPlayer + AimRotation, stabilized);
                s_v4PrevPitch = fixedPitch;
              } else {
                s_v4PrevPitch = curPitch;
              }
            }
          }
        } else {
          s_v4FiringBefore = false;
        }
      } else {
        s_v4FiringBefore = false;
      }
    }
  }

  DumpFeatures::ApplyNoRecoilV5Curves(localPlayer, NoRecoilV5Curves,
                                      RecoilPercent);

  if (VisionHack && IsValidGuestPtrZ(followCamera)) {
    WriteZ<float>(followCamera + 0x84, YorzenSliders::VisionSlider);
  }

  if (YorzenCheck::AutoFreezelag) {
    static bool shooterAntes = false;
    bool isFiring1 = IsLocalPlayerFiring(localPlayer);

    if (isFiring1 && !shooterAntes) {
      shooterAntes = true;
      uint64_t now = Fakelag::nowMs();
      if (now - Fakelag::lastStopMs.load(std::memory_order_relaxed) >= 100 &&
          !Fakelag::activo.load(std::memory_order_relaxed) &&
          !Fakelag::threadRunning.load(std::memory_order_relaxed)) {
        Fakelag::activo.store(true, std::memory_order_relaxed);
        Fakelag::threadRunning.store(true, std::memory_order_relaxed);
        Fakelag::forceOff.store(false, std::memory_order_relaxed);

        uintptr_t lp = localPlayer;
        Fakelag::worker = std::thread([lp] {
          constexpr int CHECK_INTERVAL_MS = 10;
          bool localIsFiring = true;
          try {
            Fakelag::StartFreezeThread();
            while (true) {
              if (!ReadZ(lp + isFiringOffset, localIsFiring))
                localIsFiring = false;
              if (Fakelag::forceOff.load(std::memory_order_relaxed) ||
                  !localIsFiring)
                break;
              std::unique_lock<std::mutex> lock(Fakelag::cv_m);
              Fakelag::cv.wait_for(
                  lock, std::chrono::milliseconds(CHECK_INTERVAL_MS), [] {
                    return Fakelag::forceOff.load(std::memory_order_relaxed);
                  });
              if (Fakelag::forceOff.load(std::memory_order_relaxed))
                break;
            }
          } catch (...) {
          }
          Fakelag::StopFreezeThread();
          Fakelag::activo.store(false, std::memory_order_relaxed);
          Fakelag::threadRunning.store(false, std::memory_order_relaxed);
          Fakelag::lastStopMs.store(Fakelag::nowMs(),
                                    std::memory_order_relaxed);
        });
        Fakelag::worker.detach();
      }
    }
    shooterAntes = isFiring1;
  }

  if (FovIA) {
    float closestScreenDistSq = FLT_MAX;
    float closestPlayerDistance = FLT_MAX;
    ImVec2 closestHeadScreenPos(0, 0);
    const float screenCenterX = width * 0.5f;
    const float screenCenterY = height * 0.5f;

    for (const auto &fe : s_frameEnts) {
      if (fe.isDead || (!ShowTeam && fe.isTeam) ||
          (!ShowInvis && !fe.isVisible && !fe.isWukong) || !fe.hasHead)
        continue;

      float distanceToPlayer = Vector3::Distance(mainPos, fe.headWorld);
      ImVec2 headScreenPos =
          WorldToScreenImVec2(viewMatrix, fe.headWorld, width, height);
      if (headScreenPos.x <= 0 || headScreenPos.y <= 0)
        continue;

      float ddx = headScreenPos.x - screenCenterX;
      float ddy = headScreenPos.y - screenCenterY;
      float distSq = ddx * ddx + ddy * ddy;

      if (distSq < closestScreenDistSq ||
          (distSq == closestScreenDistSq &&
           distanceToPlayer < closestPlayerDistance)) {
        closestScreenDistSq = distSq;
        closestPlayerDistance = distanceToPlayer;
        closestHeadScreenPos = ImVec2(x + headScreenPos.x, y + headScreenPos.y);
      }
    }

    if (closestScreenDistSq < FLT_MAX) {
      ImVec2 screenCenter(x + width * 0.5f, y + height * 0.5f);
      ImU32 aimColorFinal = ImGui::ColorConvertFloat4ToU32(lineColorEnemy);
      fgDrawList->AddLine(screenCenter, closestHeadScreenPos, aimColorFinal,
                          1.0f);
    }
  }

  {
    bool anyTargetNearCenter = false;
    if (SniperScopeDumpEnable) {
      const float cx = width * 0.5f;
      const float cy = height * 0.5f;
      for (const auto &fe : s_frameEnts) {
        if (fe.isDead || !fe.isVisible || fe.isTeam || !fe.hasHead)
          continue;
        ImVec2 tp = WorldToScreenImVec2(viewMatrix, fe.headWorld, width, height);
        const float dx = tp.x - cx;
        const float dy = tp.y - cy;
        if (tp.x > 0.0f && tp.y > 0.0f && (dx * dx + dy * dy) <= 900.0f) {
          anyTargetNearCenter = true;
          break;
        }
      }
    }
    DumpFeatures::ApplySniperScopeDump(localPlayer, SniperScopeDumpEnable,
                                       fgDrawList, x, y, width, height,
                                       anyTargetNearCenter);
  }

  if (ScopeSniperEnable) {
    ImVec2 screenCenter(width * 0.5f, height * 0.5f);
    ImVec2 adjustedScreenCenter(x + screenCenter.x, y + screenCenter.y);

    float closestDistSq = FLT_MAX;
    ImVec2 bestTargetPos(0, 0);
    Vector3 bestBoneWorld{};
    bool targetInFov = false;
    const float fovIaSq = FovIA * FovIA;

    for (auto &fe : s_frameEnts) {
      if (fe.isDead || !fe.isVisible || fe.isTeam)
        continue;
      if (ExtAimIgnoreKnocked && ensureKnockedRead(fe))
        continue;

      Vector3 bonePos{};
      if (SelectBoneAI == 0) {
        if (!fe.hasHead)
          continue;
        bonePos = fe.headWorld;
      } else if (SelectBoneAI == 1) {
        if (!fe.hasRoot)
          continue;
        bonePos = fe.rootWorld;
      } else {
        uintptr_t selectedBone = 0;
        if (!ReadZ(fe.ent + Hip, selectedBone) ||
            !GetNodePosition(selectedBone, bonePos))
          continue;
      }

      float distanceToPlayer = Vector3::Distance(mainPos, bonePos);
      if (distanceToPlayer > maxDistance)
        continue;

      ImVec2 targetPos = WorldToScreenImVec2(viewMatrix, bonePos, width, height);
      if (targetPos.x <= 0 || targetPos.y <= 0 || targetPos.x >= width ||
          targetPos.y >= height)
        continue;

      float ddx = targetPos.x - screenCenter.x;
      float ddy = targetPos.y - screenCenter.y;
      float distSq = ddx * ddx + ddy * ddy;
      if (distSq <= fovIaSq) {
        targetInFov = true;
        if (distSq < closestDistSq) {
          closestDistSq = distSq;
          bestTargetPos = ImVec2(x + targetPos.x, y + targetPos.y);
          bestBoneWorld = bonePos;
        }
      }
    }

    ImColor fovColor =
        targetInFov ? ImColor(0, 255, 39) : ImColor(255, 255, 255, 255);
    fgDrawList->AddCircle(adjustedScreenCenter, FovIA, fovColor, 100, 1.5f);

    if (targetInFov && closestDistSq < FLT_MAX) {
      fgDrawList->AddLine(adjustedScreenCenter, bestTargetPos,
                          ImColor(255, 0, 0, 255), 1.5f);
    }

    bool isFiring1 = IsLocalPlayerFiring(localPlayer);
    static std::chrono::steady_clock::time_point aimingStartTime;
    static bool wasAiming = false;
    static bool isActuallyFiring = false;

    if (isFiring1 && !wasAiming) {
      aimingStartTime = std::chrono::steady_clock::now();
      wasAiming = true;
      isActuallyFiring = false;
    } else if (!isFiring1) {
      wasAiming = false;
      isActuallyFiring = false;
    } else if (wasAiming && isFiring1) {
      auto now = std::chrono::steady_clock::now();
      auto aimingDuration =
          std::chrono::duration_cast<std::chrono::milliseconds>(
              now - aimingStartTime)
              .count();
      if (aimingDuration > 150) {
        isActuallyFiring = true;
      }
    }

    if (isActuallyFiring && targetInFov && closestDistSq < FLT_MAX) {
      auto aimRotation =
          AimBZv2::GetRotationToLocation(bestBoneWorld, 0.0f, mainPos);
      WriteZ(localPlayer + AimRotation, aimRotation);
    }
  }

  if (bSpinbotActive && localPlayer != 0) {
    uintptr_t rootBonePtr = 0;
    uintptr_t slotAddr = 0;
    if (ReadZ(localPlayer + Root, rootBonePtr) &&
        ResolveNodeTransformSlot(rootBonePtr, slotAddr)) {
      static float spinRotationAngle = 0.0f;
      spinRotationAngle += 12.0f;
      if (spinRotationAngle >= 360.0f)
        spinRotationAngle -= 360.0f;

      float halfRad = spinRotationAngle * 0.5f * 3.1415926535f / 180.0f;
      Quaternion newRotation;
      newRotation.x = 0.0f;
      newRotation.y = sinf(halfRad);
      newRotation.z = 0.0f;
      newRotation.w = cosf(halfRad);

      WriteZ<Quaternion>(slotAddr + 0x10u, newRotation);
      InvalidateEspFrameCache();
    }
  }

  static float s_flyBaseY = 0.0f;
  if (Flywall && localPlayer != 0) {
    uintptr_t localRootBonePtr = 0;
    uintptr_t slotAddr = 0;
    if (ReadZ(localPlayer + Root, localRootBonePtr) &&
        ResolveNodeTransformSlot(localRootBonePtr, slotAddr)) {
      Vector3 currentPos;
      if (ReadZ<Vector3>(slotAddr, currentPos)) {
        if (!hasAscended) {
          s_flyBaseY = currentPos.y;
          hasAscended = true;
        }
        lockedY = s_flyBaseY + FlyHeightOffset;
        if (fabsf(currentPos.y - lockedY) > 0.005f) {
          WriteZ<float>(slotAddr + 4u, lockedY);
          InvalidateEspFrameCache();
        }
      }
    }
  } else if (hasAscended) {
    hasAscended = false;
    s_flyBaseY = 0.0f;
  }

  if (TeleportV2Enable && localPlayer != 0 && TeleportV2Key > 0 &&
      (GetAsyncKeyState(TeleportV2Key) & 0x8000) != 0) {
    ApplyTeleportStep64(
        localPlayer, Vector3(viewMatrix.m03, viewMatrix.m13, viewMatrix.m23),
        TeleportV2Speed);
    InvalidateEspFrameCache();
  }
  // ====== EXPLOITS ======
  if (!ComboSilentLagEnable && g_comboLagActiveMode != -1) {
    StopComboWinDivert();
  }

  if (PuntoESP) {
    static Vector3 worldSelfMark = Vector3::Zero();

    if (!PuntoLastESP)
      selfMarkInitialized = false;

    if (!selfMarkInitialized) {
      uintptr_t rootTransform = 0;
      Vector3 rootPos = Vector3::Zero();

      if (ReadZ(localPlayer + Root, rootTransform) &&
          GetNodePosition(rootTransform, rootPos)) {
        worldSelfMark = rootPos;
        selfMarkInitialized = true;
      }
    }

    if (selfMarkInitialized) {
      Vector3 worldPos = Vector3::Zero();
      uintptr_t rootNow = 0;
      if (ReadZ(localPlayer + Root, rootNow))
        GetNodePosition(rootNow, worldPos);

      float ddx = worldSelfMark.x - worldPos.x;
      float ddy = worldSelfMark.y - worldPos.y;
      float ddz = worldSelfMark.z - worldPos.z;
      bool isOutside = (ddx * ddx + ddy * ddy + ddz * ddz) > 25.0f;

      bgDrawList->PushClipRect(winClipMin, winClipMax, true);
      fgDrawList->PushClipRect(winClipMin, winClipMax, true);

      auto DrawGlowLine = [&](ImVec2 p1, ImVec2 p2, ImU32 color,
                              float thickness) {
        const uint8_t cr = static_cast<uint8_t>((color >> IM_COL32_R_SHIFT) & 0xFF);
        const uint8_t cg = static_cast<uint8_t>((color >> IM_COL32_G_SHIFT) & 0xFF);
        const uint8_t cb = static_cast<uint8_t>((color >> IM_COL32_B_SHIFT) & 0xFF);
        fgDrawList->AddLine(p1, p2, IM_COL32(cr, cg, cb, 30), thickness + 4.0f);
        fgDrawList->AddLine(p1, p2, IM_COL32(cr, cg, cb, 15), thickness + 2.0f);
        fgDrawList->AddLine(p1, p2, color, thickness);
      };

      const float radius = 5.0f;
      const int segments = 64;
      static float s_cos64[65], s_sin64[65];
      static bool s_lut64Init = false;
      if (!s_lut64Init) {
        for (int i = 0; i <= 64; ++i) {
          float angle = (i * 2.0f * (float)M_PI) / 64.0f;
          s_cos64[i] = cosf(angle);
          s_sin64[i] = sinf(angle);
        }
        s_lut64Init = true;
      }

      Vector3 base = worldSelfMark;
      ImU32 normalColor =
          isOutside ? IM_COL32(255, 50, 50, 255) : IM_COL32(0, 255, 100, 255);
      ImU32 circleColor =
          isOutside ? IM_COL32(255, 0, 0, 120) : IM_COL32(0, 255, 100, 120);

      ImVec2 lastScreen{};
      bool validLast = false;
      for (int i = 0; i <= segments; ++i) {
        Vector3 point(base.x + s_cos64[i] * radius, base.y,
                      base.z + s_sin64[i] * radius);
        ImVec2 screen = WorldToScreenImVec2(viewMatrix, point, width, height);
        if (screen.x > 0 && screen.y > 0) {
          screen.x += x;
          screen.y += y;
          if (validLast)
            DrawGlowLine(lastScreen, screen, circleColor, 2.5f);
          lastScreen = screen;
          validLast = true;
        } else {
          validLast = false;
        }
      }

      float time = ImGui::GetTime();
      for (int wave = 0; wave < 2; ++wave) {
        float t_wave = std::fmod(time * 2.0f + wave * 0.5f, 1.0f);
        float sweepRadius = t_wave * radius;
        int alpha = static_cast<int>((1.0f - t_wave) * 180.0f);
        ImU32 waveColor = isOutside ? IM_COL32(255, 80, 80, alpha)
                                    : IM_COL32(80, 255, 150, alpha);

        ImVec2 prevScreen{};
        bool hasLast = false;
        for (int i = 0; i <= segments; ++i) {
          Vector3 point(base.x + s_cos64[i] * sweepRadius, base.y,
                        base.z + s_sin64[i] * sweepRadius);
          ImVec2 screen = WorldToScreenImVec2(viewMatrix, point, width, height);
          if (screen.x > 0 && screen.y > 0) {
            screen.x += x;
            screen.y += y;
            if (hasLast)
              DrawGlowLine(prevScreen, screen, waveColor, 2.5f);
            prevScreen = screen;
            hasLast = true;
          } else {
            hasLast = false;
          }
        }
      }

      fgDrawList->PopClipRect();
      bgDrawList->PopClipRect();
    }
  }

  if (radar) {
    float radarSize = radarSiceSpace;
    float radarRange = radarRangeSpace;
    float centerX = radarSize * 0.5f;
    float centerY = radarSize * 0.5f;

    ImVec2 radarTopLeft(radarX, radarY);
    ImVec2 radarBottomRight(radarX + radarSize, radarY + radarSize);

    ImGui::SetNextWindowPos(radarTopLeft, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(radarSize, radarSize), ImGuiCond_Always);
    ImGui::Begin("Radar", nullptr,
                 ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoTitleBar |
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoDecoration);

    ImDrawList *drawList = ImGui::GetWindowDrawList();
    ImVec2 radarCenter(radarX + centerX, radarY + centerY);

    bgDrawList->AddShadowRect(radarTopLeft, radarBottomRight,
                              IM_COL32(255, 255, 255, 150), 50.f, ImVec2(0, 0),
                              0, 6.0f);

    drawList->AddRectFilled(radarTopLeft, radarBottomRight,
                            IM_COL32(0, 0, 0, 200), 6.0f);
    drawList->AddLine(ImVec2(radarX, radarCenter.y),
                      ImVec2(radarX + radarSize, radarCenter.y),
                      IM_COL32(255, 255, 255, 160), 1.0f);
    drawList->AddLine(ImVec2(radarCenter.x, radarY),
                      ImVec2(radarCenter.x, radarY + radarSize),
                      IM_COL32(255, 255, 255, 160), 1.0f);

    ImU32 centerDotColor = IM_COL32(255, 255, 255, 255);
    drawList->AddShadowCircle(radarCenter, 3.0f, centerDotColor, 40.0f,
                              ImVec2(0, 0));
    drawList->AddCircleFilled(radarCenter, 3.0f, centerDotColor);

    Vector3 localPos = GetEntityRootPosition(localPlayer);
    float angle = atan2f(viewMatrix.m22, viewMatrix.m02);
    float cosA = cosf(-angle);
    float sinA = sinf(-angle);

    for (auto &fe : s_frameEnts) {
      if (fe.isDead || !fe.hasRoot)
        continue;
      IsTeamxd = fe.isTeam ? zBool3::True : zBool3::False;
      if (ensureKnockedRead(fe) || (!SHowTeam && fe.isTeam) ||
          (!ShowInvis && !fe.isVisible))
        continue;

      ImU32 colorU32 = IM_COL32(255, 255, 255, 255);
      int health = readCachedHealth(fe);
      if (health > 0) {
        if (health > 200)
          continue;
        float percent = health / 200.0f;
        if (percent >= 0.75f)
          colorU32 = IM_COL32(0, 255, 0, 255);
        else if (percent >= 0.50f)
          colorU32 = IM_COL32(255, 255, 0, 255);
        else if (percent >= 0.25f)
          colorU32 = IM_COL32(255, 165, 0, 255);
        else
          colorU32 = IM_COL32(255, 0, 0, 255);
      }

      float ddx = fe.rootWorld.x - localPos.x;
      float ddz = fe.rootWorld.z - localPos.z;
      float rotatedX = cosA * ddx - sinA * ddz;
      float rotatedZ = sinA * ddx + cosA * ddz;

      float posX = (-rotatedZ / radarRange) * centerX + centerX;
      float posY = (-rotatedX / radarRange) * centerY + centerY;

      if (posX >= 0 && posX <= radarSize && posY >= 0 && posY <= radarSize) {
        ImVec2 entityRadarPos(radarX + posX, radarY + posY);
        drawList->AddShadowCircle(entityRadarPos, 1.8f, colorU32, 40.0f,
                                  ImVec2(0, 0));
        drawList->AddCircleFilled(entityRadarPos, 1.8f, colorU32);

        float distance = sqrtf(ddx * ddx + ddz * ddz);
        char distText[16];
        snprintf(distText, sizeof(distText), "%.0fm", distance);
        drawList->AddText(NULL, 10.0f,
                          ImVec2(entityRadarPos.x - 8, entityRadarPos.y + 5),
                          colorU32, distText);
      }
    }

    ImGui::End();
  }

  if (EspRadar360) {
    const float radarSize = 160.0f;
    float radarX = x + (width - radarSize) * 0.5f;
    float radarY = y + (height - radarSize) * 0.5f;
    float centerX = radarSize * 0.5f;
    float centerY = radarSize * 0.5f;

    ImU32 crosshairColor = (ImColor(color_edit4) & 0x00FFFFFF) | (200 << 24);
    const float lineLength = 7.0f;
    bgDrawList->AddLine(ImVec2(radarX + centerX - lineLength, radarY + centerY),
                        ImVec2(radarX + centerX + lineLength, radarY + centerY),
                        crosshairColor, 2.0f);
    bgDrawList->AddLine(ImVec2(radarX + centerX, radarY + centerY - lineLength),
                        ImVec2(radarX + centerX, radarY + centerY + lineLength),
                        crosshairColor, 2.0f);

    Vector3 localPlayerPos = Vector3::Zero();
    uintptr_t boneRoot = 0;
    if (ReadZ(localPlayer + Root, boneRoot)) {
      GetNodePosition(boneRoot, localPlayerPos);
    }

    float playerAngle = atan2f(viewMatrix.m22, viewMatrix.m02);
    float cosPA = cosf(-playerAngle);
    float sinPA = sinf(-playerAngle);
    const float radius = radarSize * 0.5f + 8.0f;

    for (auto &fe : s_frameEnts) {
      if (fe.isDead || !fe.hasRoot)
        continue;
      if (ensureKnockedRead(fe) || (!ShowInvis && fe.isTeam) ||
          (!ShowInvis && !fe.isVisible))
        continue;

      ImU32 vidaColor = IM_COL32(255, 0, 0, 255);
      if (!fe.isTeam) {
        int currentHealth = readCachedHealth(fe);
        if (currentHealth > 0) {
          currentHealth = std::clamp(currentHealth, 0, 200);
          float healthPercentage = (float)currentHealth / 200.0f;
          if (healthPercentage >= 0.75f)
            vidaColor = IM_COL32(0, 255, 0, 255);
          else if (healthPercentage >= 0.50f)
            vidaColor = IM_COL32(255, 255, 0, 255);
          else if (healthPercentage >= 0.25f)
            vidaColor = IM_COL32(255, 165, 0, 255);
        } else {
          vidaColor = IM_COL32(150, 150, 150, 255);
        }
      } else {
        vidaColor = IM_COL32(0, 128, 255, 255);
      }

      float ddx = fe.rootWorld.x - localPlayerPos.x;
      float ddz = fe.rootWorld.z - localPlayerPos.z;
      float rotatedX = cosPA * ddx - sinPA * ddz;
      float rotatedZ = sinPA * ddx + cosPA * ddz;

      float angle = atan2f(-rotatedX, -rotatedZ);
      ImVec2 center(radarX + centerX + cosf(angle) * radius,
                    radarY + centerY + sinf(angle) * radius);

      const float size = 13.0f;
      const float head_height = size * 0.6f;
      const float head_width = size * 0.65f;
      const float tail_width = size * 0.28f;

      static const ImVec2 head_points[3] = {
          ImVec2(0.0f, -size * 0.5f),
          ImVec2(head_width * 0.5f, -size * 0.5f + head_height),
          ImVec2(-head_width * 0.5f, -size * 0.5f + head_height)};
      static const ImVec2 tail_points[4] = {
          ImVec2(-tail_width * 0.5f, -size * 0.5f + head_height),
          ImVec2(tail_width * 0.5f, -size * 0.5f + head_height),
          ImVec2(tail_width * 0.5f, size * 0.5f),
          ImVec2(-tail_width * 0.5f, size * 0.5f)};
      static const ImVec2 outline_points[7] = {
          ImVec2(0.0f, -size * 0.5f),
          ImVec2(head_width * 0.5f, -size * 0.5f + head_height),
          ImVec2(tail_width * 0.5f, -size * 0.5f + head_height),
          ImVec2(tail_width * 0.5f, size * 0.5f),
          ImVec2(-tail_width * 0.5f, size * 0.5f),
          ImVec2(-tail_width * 0.5f, -size * 0.5f + head_height),
          ImVec2(-head_width * 0.5f, -size * 0.5f + head_height)};

      float correctedAngle = angle + IM_PI * 0.5f;
      float cos_a = cosf(correctedAngle);
      float sin_a = sinf(correctedAngle);

      ImVec2 transformed_head_points[3];
      for (int j = 0; j < 3; ++j) {
        transformed_head_points[j] = ImVec2(
            center.x + (head_points[j].x * cos_a - head_points[j].y * sin_a),
            center.y + (head_points[j].x * sin_a + head_points[j].y * cos_a));
      }
      ImVec2 transformed_tail_points[4];
      for (int j = 0; j < 4; ++j) {
        transformed_tail_points[j] = ImVec2(
            center.x + (tail_points[j].x * cos_a - tail_points[j].y * sin_a),
            center.y + (tail_points[j].x * sin_a + tail_points[j].y * cos_a));
      }
      ImVec2 transformed_outline_points[7];
      for (int j = 0; j < 7; ++j) {
        transformed_outline_points[j] = ImVec2(
            center.x +
                (outline_points[j].x * cos_a - outline_points[j].y * sin_a),
            center.y +
                (outline_points[j].x * sin_a + outline_points[j].y * cos_a));
      }

      ImU32 shadow_col = (vidaColor & 0x00FFFFFF) | (180 << 24);
      bgDrawList->AddShadowConvexPoly(transformed_head_points, 3, shadow_col,
                                      50.0f, ImVec2(1.0f, 1.0f),
                                      ImDrawFlags_None);
      bgDrawList->AddShadowConvexPoly(transformed_tail_points, 4, shadow_col,
                                      50.0f, ImVec2(1.0f, 1.0f),
                                      ImDrawFlags_None);

      bgDrawList->AddConvexPolyFilled(transformed_head_points, 3, vidaColor);
      bgDrawList->AddConvexPolyFilled(transformed_tail_points, 4, vidaColor);
      bgDrawList->AddPolyline(transformed_outline_points, 7,
                              IM_COL32(0, 0, 0, 255), true, 1.0f);
    }
  }

  if (dbgDraw == 0) {
    char dbgBuf[256];
    snprintf(dbgBuf, sizeof(dbgBuf),
             "ESP: E=%u(%d/%llX) Av=%u Dt=%u Tm=%u Vs=%u(I%u/W%u/D%u) Bn=%u "
             "W2S=%u vm=%X[%s] LP=%.0f,%.0f E1=%.0f,%.0f->%.0f,%.0f",
             (unsigned)entitiesCount, cachedEntSource,
             (unsigned long long)cachedEntOff, (unsigned)dbgAv, (unsigned)dbgDt,
             (unsigned)dbgTm, (unsigned)dbgVis, (unsigned)dbgInvSkip,
             (unsigned)dbgWkSkip, (unsigned)dbgDeadSkip, (unsigned)dbgBone,
             (unsigned)dbgW2S, (unsigned)vmFoundOff, dbgCandStr, dbgLocalHead.x,
             dbgLocalHead.z, dbgE1World.x, dbgE1World.z, dbgE1Screen.x,
             dbgE1Screen.y);
    showEspDbg(dbgBuf);
  }

  // --- Speed Hack (PlayerAttributes: MFIDBDCCOFO 0xB8, LBELKFJDHIO 0x104,
  // BuffWeaponMoveSpeedScale 0x180, RunSpeedUpScale 0x2C0) ---
  {
    static bool s_speedWasEnabled = false;
    uintptr_t attrs = 0;
    if (ReadZ(localPlayer + LocalPlayerAttributes, attrs) &&
        IsValidGuestPtrZ(attrs)) {
      if (SpeedHackEnable) {
        s_speedWasEnabled = true;
        float curDbg = 1.0f, curRun = 1.0f, curWpn = 1.0f, curMul = 1.0f;
        if (ReadZ(attrs + 0xB8, curDbg) &&
            fabsf(curDbg - SpeedHackScale) > 0.01f)
          WriteZ(attrs + 0xB8, SpeedHackScale);
        if (ReadZ(attrs + 0x104, curMul) &&
            fabsf(curMul - SpeedHackScale) > 0.01f)
          WriteZ(attrs + 0x104, SpeedHackScale);
        if (ReadZ(attrs + 0x2C0, curRun) &&
            fabsf(curRun - SpeedHackScale) > 0.01f)
          WriteZ(attrs + 0x2C0, SpeedHackScale);
        if (ReadZ(attrs + 0x180, curWpn) &&
            fabsf(curWpn - SpeedHackScale) > 0.01f)
          WriteZ(attrs + 0x180, SpeedHackScale);
      } else if (s_speedWasEnabled) {
        s_speedWasEnabled = false;
        WriteZ(attrs + 0xB8, 1.0f);
        WriteZ(attrs + 0x104, 1.0f);
        WriteZ(attrs + 0x2C0, 1.0f);
        WriteZ(attrs + 0x180, 1.0f);
      }
    }
  }

  // --- FollowCamera overrides: Camera Left (RightOffset 0x78) & Custom
  // Back/FOV (0x80 / 0x84) ---
  if (IsValidGuestPtrZ(followCamera)) {
    static bool s_camLeftSaved = false, s_camLeftWasOn = false;
    static float s_origRightOffset = 0.35f;
    if (CamLeftActive) {
      if (!s_camLeftSaved) {
        float r = 0.35f;
        if (ReadZ(followCamera + 0x78, r) && std::isfinite(r) &&
            fabsf(r) < 10.0f)
          s_origRightOffset = r;
        s_camLeftSaved = true;
      }
      s_camLeftWasOn = true;
      float curR = 0.0f;
      if (!ReadZ(followCamera + 0x78, curR) || fabsf(curR - (-0.85f)) > 0.01f)
        WriteZ(followCamera + 0x78, -0.85f);
    } else if (s_camLeftWasOn) {
      s_camLeftWasOn = false;
      WriteZ(followCamera + 0x78, s_origRightOffset);
    }

    static bool s_camFovSaved = false, s_camFovWasOn = false;
    static float s_origBackOffset = 0.0f, s_origFovOffset = 0.0f;
    if (CamFovEnable) {
      if (!s_camFovSaved) {
        float b = 0.0f, f = 0.0f;
        if (ReadZ(followCamera + 0x80, b) && std::isfinite(b) &&
            fabsf(b) < 20.0f)
          s_origBackOffset = b;
        if (ReadZ(followCamera + 0x84, f) && std::isfinite(f) &&
            fabsf(f) < 60.0f)
          s_origFovOffset = f;
        s_camFovSaved = true;
      }
      s_camFovWasOn = true;
      float targetBack = s_origBackOffset + CamBackOffset;
      float targetFov = s_origFovOffset + CamFovOffset;
      WriteZ(followCamera + 0x80, targetBack);
      WriteZ(followCamera + 0x84, targetFov);
    } else if (s_camFovWasOn) {
      s_camFovWasOn = false;
      WriteZ(followCamera + 0x80, s_origBackOffset);
      WriteZ(followCamera + 0x84, s_origFovOffset);
    }

    // Tela Parada / Freeze Camera (FollowCamera::NeedUpdate = 0xB1)
    static bool s_freezeCamSaved = false, s_freezeCamWasOn = false;
    static bool s_origCamNeedUpdate = true;
    if (FreezeCamEnable) {
      if (!s_freezeCamSaved) {
        bool nu = true;
        if (ReadZ(followCamera + 0xB1u, nu))
          s_origCamNeedUpdate = nu;
        s_freezeCamSaved = true;
      }
      s_freezeCamWasOn = true;
      bool curNu = true;
      if (!ReadZ(followCamera + 0xB1u, curNu) || curNu)
        WriteZ<bool>(followCamera + 0xB1u, false);
    } else if (s_freezeCamWasOn) {
      s_freezeCamWasOn = false;
      WriteZ<bool>(followCamera + 0xB1u, s_origCamNeedUpdate);
    }
  }

  auto resolveAimBonePos = [&](uintptr_t ent, int boneMode,
                               Vector3 &outPos) -> bool {
    auto readNode = [&](uintptr_t offset, Vector3 &pos) -> bool {
      uintptr_t node = 0;
      return offset != 0 && ReadZ(ent + offset, node) &&
             GetNodePosition(node, pos);
    };
    Vector3 pHead = {}, pSpine = {}, pHip = {};
    if (boneMode == 1) {
      bool hasHead = readNode(Head, pHead);
      bool hasSpine = readNode(Spine, pSpine);
      if (hasHead && hasSpine) {
        outPos =
            Vector3((pHead.x + pSpine.x) * 0.5f, (pHead.y + pSpine.y) * 0.5f,
                    (pHead.z + pSpine.z) * 0.5f);
        return true;
      }
      if (hasHead) {
        outPos = pHead;
        return true;
      }
      if (hasSpine) {
        outPos = pSpine;
        return true;
      }
      return false;
    }
    if (boneMode == 2) {
      bool hasSpine = readNode(Spine, pSpine);
      bool hasHip = readNode(Hip, pHip);
      if (hasSpine && hasHip) {
        outPos = Vector3((pSpine.x + pHip.x) * 0.5f, (pSpine.y + pHip.y) * 0.5f,
                         (pSpine.z + pHip.z) * 0.5f);
        return true;
      }
      if (hasSpine) {
        outPos = pSpine;
        return true;
      }
      if (hasHip) {
        outPos = pHip;
        return true;
      }
      return false;
    }
    return readNode(Head, outPos);
  };

  auto extractFrameBoneScreen = [&](EntityFrameInfo &fe, int boneMode,
                                    bool visCheck, bool ignoreKnocked,
                                    float fovMul, Vector3 &outWorld,
                                    ImVec2 &outScreen, float &outCdSq) -> bool {
    if (fe.isDead)
      return false;
    if ((visCheck || !ShowInvis) && !fe.isVisible)
      return false;
    if (fe.isTeam && !ShowTeam)
      return false;
    if (ignoreKnocked && ensureKnockedRead(fe))
      return false;

    Vector3 hp = {};
    if (boneMode == 0) {
      if (!fe.hasHead)
        return false;
      hp = fe.headWorld;
    } else if (boneMode == 1) {
      uintptr_t spineNode = 0;
      Vector3 pSpine = {};
      bool hasSpine = (Spine != 0 && ReadZ(fe.ent + Spine, spineNode) &&
                       GetNodePosition(spineNode, pSpine));
      if (fe.hasHead && hasSpine) {
        hp = Vector3((fe.headWorld.x + pSpine.x) * 0.5f,
                     (fe.headWorld.y + pSpine.y) * 0.5f,
                     (fe.headWorld.z + pSpine.z) * 0.5f);
      } else if (fe.hasHead) {
        hp = fe.headWorld;
      } else if (hasSpine) {
        hp = pSpine;
      } else {
        return false;
      }
    } else {
      if (!resolveAimBonePos(fe.ent, boneMode, hp))
        return false;
    }

    if (DisRage > 0.0f && Vector3::Distance(mainPos, hp) > DisRage)
      return false;
    ImVec2 s2d = WorldToScreenImVec2(viewMatrix, hp, width, height);
    if (s2d.x <= 0.0f || s2d.y <= 0.0f)
      return false;
    const float cx = static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(height) * 0.5f;
    float ddx = s2d.x - cx;
    float ddy = s2d.y - cy;
    float cdSq = ddx * ddx + ddy * ddy;
    if (FovAll > 0) {
      float lim = static_cast<float>(FovAll) * fovMul;
      if (cdSq > lim * lim)
        return false;
    }
    outWorld = hp;
    outScreen = s2d;
    outCdSq = cdSq;
    return true;
  };

  auto findBestAimTarget = [&](int boneMode, bool visCheck, bool ignoreKnocked,
                               uintptr_t &outEnt, Vector3 &outWorld,
                               ImVec2 &outScreen,
                               uintptr_t stickyEnt = 0) -> bool {
    outEnt = 0;
    if (stickyEnt != 0) {
      for (auto &fe : s_frameEnts) {
        if (fe.ent != stickyEnt)
          continue;
        float cdSq = 0.0f;
        if (extractFrameBoneScreen(fe, boneMode, visCheck, ignoreKnocked, 1.5f,
                                   outWorld, outScreen, cdSq)) {
          outEnt = fe.ent;
          return true;
        }
        break;
      }
    }

    float bestCrossDistSq = FLT_MAX;
    for (auto &fe : s_frameEnts) {
      Vector3 hp = {};
      ImVec2 s2d = {};
      float cdSq = 0.0f;
      if (!extractFrameBoneScreen(fe, boneMode, visCheck, ignoreKnocked, 1.0f,
                                  hp, s2d, cdSq))
        continue;
      if (cdSq < bestCrossDistSq) {
        bestCrossDistSq = cdSq;
        outEnt = fe.ent;
        outWorld = hp;
        outScreen = s2d;
      }
    }
    return outEnt != 0;
  };

  // --- LegitBot (AimbotKey toggle por partida + AimbotMode [0:Legit, 1:Rage,
  // 2:Silent] + AimbotStatus + AimOnFire/Scope + Bloquear Mira + Smooth) ---
  if (AimbotActive || AimbotStatus) {
    static auto s_lastAimTime = std::chrono::steady_clock::time_point{};
    static uintptr_t s_lockedAimEnt = 0;
    bool firingNow = AimOnFire && IsLocalPlayerFiring(localPlayer);
    bool scopingNow = AimOnScope && IsLocalPlayerScoping(localPlayer);
    bool aimTrigger = AimbotActive && (firingNow || scopingNow);
    if (!aimTrigger)
      s_lockedAimEnt = 0;

    uintptr_t bestAimEntity = 0;
    Vector3 bestAimPos = {};
    ImVec2 bestAim2D = {};

    if (aimTrigger &&
        findBestAimTarget(ExtAimBone, ExtAimVisCheck, ExtAimIgnoreKnocked,
                          bestAimEntity, bestAimPos, bestAim2D,
                          AimStickyLock ? s_lockedAimEnt : 0)) {
      if (AimStickyLock)
        s_lockedAimEnt = bestAimEntity;
      s_lastAimTime = std::chrono::steady_clock::now();
      if (AimbotMode == 0) {
        Quaternion targetRot =
            AimBZv2::GetRotationToLocation(bestAimPos, 0.0f, mainPos);
        Quaternion curRot;
        float lerpT = (MouseAimSmooth <= 1.05f)
                          ? 1.0f
                          : (std::max)(0.05f, 1.0f / MouseAimSmooth);
        if (lerpT < 1.0f && ReadZ(localPlayer + AimRotation, curRot))
          WriteZ(localPlayer + AimRotation,
                 LerpQuatNormalized(curRot, targetRot, lerpT));
        else
          WriteZ(localPlayer + AimRotation, targetRot);
      } else if (AimbotMode == 1) {
        Quaternion targetRot =
            AimBZv2::GetRotationToLocation(bestAimPos, 0.0f, mainPos);
        WriteZ(localPlayer + AimRotation, targetRot);
      } else {
        ApplySilentAimDelta64(localPlayer, bestAimPos);
      }
    } else if (!AimStickyLock) {
      s_lockedAimEnt = 0;
    }

    if (AimbotStatus || AimbotActive) {
      const char *modeName =
          (AimbotMode == 0) ? "Legit" : (AimbotMode == 1 ? "Rage" : "Silent");
      char stBuf[96];
      if (aimTrigger && bestAimEntity != 0) {
        snprintf(stBuf, sizeof(stBuf), "Aimbot [%s]: LOCKED", modeName);
      } else if (AimbotActive) {
        snprintf(stBuf, sizeof(stBuf), "Aimbot [%s]: ACTIVADO", modeName);
      } else if (s_lastAimTime.time_since_epoch().count() != 0) {
        auto agoSec = std::chrono::duration_cast<std::chrono::seconds>(
                          std::chrono::steady_clock::now() - s_lastAimTime)
                          .count();
        snprintf(stBuf, sizeof(stBuf), "Aimbot [%s]: ultimo hace %llds",
                 modeName, (long long)agoSec);
      } else {
        snprintf(stBuf, sizeof(stBuf), "Aimbot [%s]: EN ESPERA", modeName);
      }
      ImDrawList *fg = ImGui::GetForegroundDrawList();
      ImVec2 badgePos((float)x + 14.0f, (float)y + 52.0f);
      fg->AddRectFilled(badgePos,
                        ImVec2(badgePos.x + 220.0f, badgePos.y + 22.0f),
                        IM_COL32(0, 0, 0, 190), 4.0f);
      fg->AddText(ImVec2(badgePos.x + 8.0f, badgePos.y + 4.0f),
                  (aimTrigger && bestAimEntity != 0)
                      ? IM_COL32(0, 255, 120, 255)
                      : (AimbotActive ? IM_COL32(120, 230, 150, 255)
                                      : IM_COL32(255, 255, 255, 230)),
                  stBuf);
    }
  }

  // --- Aimbot External (Solo lectura + SendInput, toggle por partida y
  // auto-desactivacion al salir) ---
  if (MouseAimEnable) {
    static float s_remX = 0.0f;
    static float s_remY = 0.0f;
    static uintptr_t s_lockedExtEnt = 0;
    bool lmbDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    bool rmbDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    bool mouseAimActive =
        (ExtAimTrigger == 1)
            ? lmbDown
            : (ExtAimTrigger == 2)
                  ? rmbDown
                  : (ExtAimTrigger == 3)
                        ? true
                        : ((AimOnFire && lmbDown) || (AimOnScope && rmbDown));
    if (!mouseAimActive)
      s_lockedExtEnt = 0;

    uintptr_t targetEnt = 0;
    Vector3 targetWorld = {};
    ImVec2 target2D = {};
    bool lockedTarget = false;

    if (mouseAimActive && !ImGui::GetIO().WantCaptureMouse &&
        findBestAimTarget(ExtAimBone, ExtAimVisCheck, ExtAimIgnoreKnocked,
                          targetEnt, targetWorld, target2D,
                          AimStickyLock ? s_lockedExtEnt : 0)) {
      if (AimStickyLock)
        s_lockedExtEnt = targetEnt;
      lockedTarget = true;
      float dx = target2D.x - (static_cast<float>(width) * 0.5f);
      float dy = target2D.y - (static_cast<float>(height) * 0.5f);

      float smooth = (MouseAimSmooth < 1.0f) ? 1.0f : MouseAimSmooth;
      float stepX = dx / smooth;
      float stepY = dy / smooth;

      const float maxStep = 45.0f;
      stepX = (std::max)(-maxStep, (std::min)(maxStep, stepX));
      stepY = (std::max)(-maxStep, (std::min)(maxStep, stepY));

      s_remX += stepX;
      s_remY += stepY;
      LONG moveX = static_cast<LONG>(s_remX);
      LONG moveY = static_cast<LONG>(s_remY);
      s_remX -= static_cast<float>(moveX);
      s_remY -= static_cast<float>(moveY);

      if (moveX != 0 || moveY != 0) {
        INPUT inp{};
        inp.type = INPUT_MOUSE;
        inp.mi.dx = moveX;
        inp.mi.dy = moveY;
        inp.mi.dwFlags = MOUSEEVENTF_MOVE;
        SendInput(1, &inp, sizeof(INPUT));
      }
    } else {
      s_remX = 0.0f;
      s_remY = 0.0f;
    }

    const char *boneLabel =
        (ExtAimBone == 1) ? "Cuello" : ((ExtAimBone == 2) ? "Pecho" : "Cabeza");
    char extBuf[96];
    snprintf(extBuf, sizeof(extBuf),
             lockedTarget ? "Aim External [%s]: LOCKED"
                          : "Aim External [%s]: ACTIVADO",
             boneLabel);

    ImDrawList *fg = ImGui::GetForegroundDrawList();
    float badgeY = (AimbotStatus || AimbotActive) ? ((float)y + 78.0f)
                                                  : ((float)y + 52.0f);
    ImVec2 badgePos((float)x + 14.0f, badgeY);
    fg->AddRectFilled(badgePos, ImVec2(badgePos.x + 230.0f, badgePos.y + 22.0f),
                      IM_COL32(0, 0, 0, 190), 4.0f);
    fg->AddText(ImVec2(badgePos.x + 8.0f, badgePos.y + 4.0f),
                lockedTarget ? IM_COL32(0, 255, 120, 255)
                             : IM_COL32(120, 230, 150, 255),
                extBuf);
    if (lockedTarget) {
      fg->AddCircleFilled(ImVec2((float)x + target2D.x, (float)y + target2D.y),
                          3.5f, IM_COL32(0, 255, 120, 255));
    }
  }

  // --- Brutal Silent + Combos (Silent+Teleport y Silent+WinDivert en 64-bit)
  // ---
  if (BrutalSilentEnable || ComboSilentTpEnable || ComboSilentLagEnable) {
    static uintptr_t s_silentLastEnt = 0;
    static Vector3 s_silentLastHead = {};
    static Vector3 s_silentVel = {};
    static auto s_silentLastTime = std::chrono::steady_clock::time_point{};
    static auto s_comboLagStart = std::chrono::steady_clock::time_point{};
    static bool s_comboLagTiming = false;
    static float s_silentHsAcc = 0.0f;

    bool silentFiring = ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0) ||
                        IsLocalPlayerFiring(localPlayer);

    uintptr_t sTargetEnt = 0;
    Vector3 sTargetWorld = {};
    ImVec2 sTarget2D = {};
    bool silentLocked = false;
    bool silentTpActive = false;
    bool silentLagActive = false;

    if (ComboSilentLagEnable && g_comboLagFailed.exchange(false)) {
      DWORD wErr = g_comboLagLastErr.load();
      ComboSilentLagEnable = false;
      StopComboWinDivert();
      if (wErr == ERROR_ACCESS_DENIED)
        MemoryLogs = "WinDivert (Err 5): abre el inyector/emulador como Admin";
      else if (wErr == ERROR_FILE_NOT_FOUND)
        MemoryLogs = "WinDivert (Err 2): falta WinDivert64.sys junto al EXE";
      else {
        char eBuf[96];
        snprintf(eBuf, sizeof(eBuf),
                 "WinDivert Error %lu (requiere Admin + WinDivert64.sys)",
                 (unsigned long)wErr);
        MemoryLogs = eBuf;
      }
      notificationSystem.AddNotification(ICON_WARNING, TituloVynx.c_str(),
                                         MemoryLogs.c_str(), 4000,
                                         IM_COL32(255, 80, 80, 255));
    }

    bool shouldWriteSilent =
        (silentFiring || (BrutalSilentEnable && BrutalSilentAggressive)) &&
        !ImGui::GetIO().WantCaptureMouse;

    if (shouldWriteSilent) {
      int silentBone = 0;
      if (BrutalSilentHeadRate <= 0) {
        silentBone = 2;
      } else if (BrutalSilentHeadRate < 100) {
        s_silentHsAcc += static_cast<float>(BrutalSilentHeadRate) / 100.0f;
        if (s_silentHsAcc >= 1.0f) {
          s_silentHsAcc -= 1.0f;
          silentBone = 0;
        } else {
          silentBone = 2;
        }
      }

      if (findBestAimTarget(silentBone, false, ExtAimIgnoreKnocked, sTargetEnt,
                            sTargetWorld, sTarget2D)) {
        silentLocked = true;
        Vector3 aimPos = sTargetWorld;
        auto nowTp = std::chrono::steady_clock::now();

        Vector3 curHeadPos = sTargetWorld;
        resolveAimBonePos(sTargetEnt, 0, curHeadPos);
        if (sTargetEnt != s_silentLastEnt) {
          s_silentLastEnt = sTargetEnt;
          s_silentLastHead = curHeadPos;
          s_silentVel = {};
          s_silentLastTime = nowTp;
        } else {
          float dtSec =
              std::chrono::duration<float>(nowTp - s_silentLastTime).count();
          if (dtSec >= 0.016f) {
            s_silentVel = (curHeadPos - s_silentLastHead) * (1.0f / dtSec);
            s_silentLastHead = curHeadPos;
            s_silentLastTime = nowTp;
          }
        }

        if (BrutalSilentLead) {
          float speed = sqrtf(s_silentVel.x * s_silentVel.x +
                              s_silentVel.y * s_silentVel.y +
                              s_silentVel.z * s_silentVel.z);
          float speedMult =
              (speed > 5.0f) ? 1.8f : ((speed > 2.0f) ? 1.3f : 1.0f);
          Vector3 lead = s_silentVel * (2.5f * speedMult * 0.06f);
          float leadLen =
              sqrtf(lead.x * lead.x + lead.y * lead.y + lead.z * lead.z);
          if (leadLen > 3.0f) {
            lead = lead * (3.0f / leadLen);
          }
          aimPos = aimPos + lead;
        }

        if (BrutalSilentAggressive && silentBone == 0) {
          aimPos.y += 0.1f;
        } else {
          float dist3D = Vector3::Distance(mainPos, curHeadPos);
          if (dist3D < 30.0f)
            aimPos.y += 0.02f;
          else if (dist3D < 80.0f)
            aimPos.y += 0.01f;
        }

        ApplySilentAimDelta64(localPlayer, aimPos);

        if (silentFiring && ComboSilentTpEnable && localPlayer != 0) {
          silentTpActive = true;
          if (ComboSilentTpMode == 1) {
            uintptr_t localRootBonePtr = 0;
            uintptr_t slotAddr = 0;
            if (ReadZ(localPlayer + Root, localRootBonePtr) &&
                ResolveNodeTransformSlot(localRootBonePtr, slotAddr, true)) {
              Vector3 curRoot{};
              if (ReadZ<Vector3>(slotAddr, curRoot)) {
                Vector3 toTarget = sTargetWorld - curRoot;
                float flatLen =
                    sqrtf(toTarget.x * toTarget.x + toTarget.z * toTarget.z);
                float maxTpDist =
                    (TpDistance > 0) ? static_cast<float>(TpDistance) : 100.0f;
                if (flatLen > 2.5f && flatLen <= maxTpDist) {
                  Vector3 snapPos(
                      sTargetWorld.x - (toTarget.x / flatLen) * 2.2f,
                      sTargetWorld.y,
                      sTargetWorld.z - (toTarget.z / flatLen) * 2.2f);
                  WriteZ<Vector3>(slotAddr, snapPos);
                }
              }
            }
          } else {
            ApplyTeleportStep64(
                localPlayer,
                Vector3(viewMatrix.m03, viewMatrix.m13, viewMatrix.m23),
                TeleportV2Speed);
          }
        }

        if (silentFiring && ComboSilentLagEnable) {
          if (!s_comboLagTiming) {
            s_comboLagTiming = true;
            s_comboLagStart = nowTp;
          }
          float elapsedSec =
              std::chrono::duration<float>(nowTp - s_comboLagStart).count();
          if (elapsedSec <= ComboLagMaxSec) {
            silentLagActive = true;
            StartComboWinDivert(ComboLagMode);
          } else {
            StopComboWinDivert();
          }
        } else {
          s_comboLagTiming = false;
          if (g_comboLagActiveMode != -1)
            StopComboWinDivert();
        }
      } else {
        s_silentLastEnt = 0;
        s_silentVel = {};
        s_comboLagTiming = false;
        if (g_comboLagActiveMode != -1)
          StopComboWinDivert();
      }
    } else {
      s_silentLastEnt = 0;
      s_silentVel = {};
      s_comboLagTiming = false;
      if (g_comboLagActiveMode != -1)
        StopComboWinDivert();
    }

    char silentBuf[128];
    const char *tag =
        (ComboSilentTpEnable && ComboSilentLagEnable)
            ? "Silent+TP+Lag"
            : (ComboSilentTpEnable ? "Silent+TP"
                                   : (ComboSilentLagEnable ? "Silent+WinDivert"
                                                           : "Brutal Silent"));
    snprintf(silentBuf, sizeof(silentBuf),
             silentLocked ? "%s [%d%% HS]: LOCKED%s%s"
                          : "%s [%d%% HS]: ACTIVADO",
             tag, BrutalSilentHeadRate, silentTpActive ? " +TP" : "",
             silentLagActive ? " +LAG" : "");
    ImDrawList *fg = ImGui::GetForegroundDrawList();
    float badgeY = (float)y + 52.0f;
    if (AimbotStatus || AimbotActive)
      badgeY += 26.0f;
    if (MouseAimEnable)
      badgeY += 26.0f;
    ImVec2 badgePos((float)x + 14.0f, badgeY);
    fg->AddRectFilled(badgePos, ImVec2(badgePos.x + 275.0f, badgePos.y + 22.0f),
                      IM_COL32(0, 0, 0, 190), 4.0f);
    fg->AddText(ImVec2(badgePos.x + 8.0f, badgePos.y + 4.0f),
                silentLocked ? IM_COL32(0, 235, 255, 255)
                             : IM_COL32(150, 210, 255, 255),
                silentBuf);
    if (silentLocked) {
      fg->AddCircleFilled(
          ImVec2((float)x + sTarget2D.x, (float)y + sTarget2D.y), 4.0f,
          IM_COL32(0, 235, 255, 255));
    }
  }

  PuntoLastESP = PuntoESP;
}
