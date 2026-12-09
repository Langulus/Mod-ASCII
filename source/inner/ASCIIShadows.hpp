/// Langulus::Module::ASCII
/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ASCIIRaster.hpp"
#include <limits>
#include <vector>

namespace Langulus::ASCIIRaster {
   struct ShadowMap {
      static constexpr int DirectionalSize = 128;
      static constexpr int PointFaceSize = 64;

      Mat4 projection;
      int size = 0;
      std::vector<float> depth;

      void Clear(int resolution, Mat4 const& matrix) {
         projection = matrix;
         size = resolution;
         depth.assign(size * size, 1.0f);
      }

      void Draw(std::array<Vec4, 3> const& triangle) {
         ClipDepth(triangle, [&](auto const& a, auto const& b, auto const& c) {
            Rasterize(a, b, c, size, size, [](bool) { return true; },
               [&](int x, int y, Real z, Real, Real, Real slope) {
                  // Half a texel of slope accounts for the difference between
                  // the receiver and the closest shadow-map sample.
                  const auto biased = z + 0.0001_real + std::min(slope * 0.5_real, 0.02_real);
                  auto& stored = depth[y * size + x];
                  stored = std::min(stored, static_cast<float>(biased));
               });
         });
      }

      auto Visibility(Vec4 const& position) const -> Real {
         const Vec4 clip = projection * position;
         if (not (clip.w > 0))
            return 1;
         const Vec3 p {clip.xyz() / clip.w};
         constexpr Real fringe = 0.00001_real;
         if (std::abs(p.x) > 1 + fringe or std::abs(p.y) > 1 + fringe or std::abs(p.z) > 1)
            return 1;

         const int x = std::clamp(static_cast<int>((p.x + 1) * size / 2), 0, size - 1);
         const int y = std::clamp(static_cast<int>((1 - p.y) * size / 2), 0, size - 1);
         return p.z <= depth[y * size + x] ? 1_real : 0_real;
      }
   };

   inline auto ShadowCubeFace(Vec3 const& fromLight) -> size_t {
      const auto a = fromLight.Abs();
      if (a.x >= a.y and a.x >= a.z)
         return fromLight.x < 0 ? 1 : 0;
      if (a.y >= a.z)
         return fromLight.y < 0 ? 3 : 2;
      return fromLight.z < 0 ? 5 : 4;
   }

   inline auto ShadowCubeProjection(Vec3 const& position, Real range, size_t face) -> Mat4 {
      const Vec3 forward[] {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
      const auto view = Mat4::LookAt(-forward[face], face == 2 or face == 3
         ? Vec3 {0, 0, 1} : Vec3 {0, 1, 0}) * Mat4::Translate(-position);
      return Matrix::PerspectiveFOV<Real>(90_deg, 1, range / 128, range) * view;
   }

   inline auto DirectionalShadowProjection(Vec3 const& direction, auto const& forEachCorner) -> Mat4 {
      const auto view = Mat4::LookAt(direction,
         std::abs(direction.y) > 0.9_real ? Vec3 {0, 0, 1} : Vec3 {0, 1, 0});
      Range3 bounds {Vec3 {std::numeric_limits<Real>::max()}, Vec3 {std::numeric_limits<Real>::lowest()}};
      forEachCorner([&](Vec4 const& point) {
         const Vec4 p = view * point;
         bounds.mMin = Math::Min(bounds.mMin, Vec3 {p.xyz()});
         bounds.mMax = Math::Max(bounds.mMax, Vec3 {p.xyz()});
      });
      const Vec3 center = (bounds.mMin + bounds.mMax) / 2;
      const Vec3 extent = Math::Max((bounds.mMax - bounds.mMin) * 0.51_real, Vec3 {0.001_real});
      return Mat4::Scale(Vec4 {1 / extent.x, 1 / extent.y, -1 / extent.z, 1})
         * Mat4::Translate(-center) * view;
   }
}
