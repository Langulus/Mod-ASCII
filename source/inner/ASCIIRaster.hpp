/// Langulus::Module::ASCII
/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../Export.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace Langulus::ASCIIRaster {
   struct RasterVertex {
      Vec4 position;
      Vec3 weights;
   };

   // Keep the original triangle's barycentrics through clipping, then
   // interpolate them divided by W to recover world-space attributes.
   inline void ClipDepth(std::array<Vec4, 3> const& triangle, auto&& draw) {
      std::array<RasterVertex, 5> a {{
         {triangle[0], {1, 0, 0}}, {triangle[1], {0, 1, 0}}, {triangle[2], {0, 0, 1}}
      }};
      std::array<RasterVertex, 5> b;
      size_t count = 3;
      for (const auto sign : {1_real, -1_real}) {
         size_t next = 0;
         auto previous = a[count - 1];
         auto distance = previous.position.w + sign * previous.position.z;
         for (size_t i = 0; i < count; ++i) {
            const auto& current = a[i];
            const auto currentDistance = current.position.w + sign * current.position.z;
            if ((distance < 0) != (currentDistance < 0)) {
               const auto t = distance / (distance - currentDistance);
               b[next++] = {
                  previous.position + (current.position - previous.position) * t,
                  previous.weights + (current.weights - previous.weights) * t
               };
            }
            if (currentDistance >= 0)
               b[next++] = current;
            previous = current;
            distance = currentDistance;
         }
         if (next < 3)
            return;
         count = next;
         std::copy_n(b.begin(), count, a.begin());
      }

      for (size_t i = 0; i < count; ++i) {
         auto& v = a[i];
         if (not (v.position.w > 0))
            return;
         v.weights /= v.position.w;
         v.position /= v.position.w;
      }
      for (size_t i = 1; i + 1 < count; ++i)
         draw(a[0], a[i], a[i + 1]);
   }

   inline void Rasterize(RasterVertex const& a, RasterVertex const& b, RasterVertex const& c,
      int width, int height, auto&& acceptWinding, auto&& draw
   ) {
      const auto screen = [&](Vec4 const& p) -> Vec2 {
         return {(p.x + 1) * width / 2, (1 - p.y) * height / 2};
      };
      const Vec2 p = screen(a.position), q = screen(b.position), r = screen(c.position);
      const auto edge = [](Vec2 const& u, Vec2 const& v) {
         return u.x * v.y - u.y * v.x;
      };
      const Vec2 ab = q - p, ac = r - p;
      const auto area = edge(ab, ac);
      if (not std::isfinite(area) or area == 0 or not acceptWinding(area < 0))
         return;

      const auto lower = [](Real x, Real y, Real z, int size) {
         return static_cast<int>(std::clamp(std::floor(std::min({x, y, z})), 0_real, Real(size)));
      };
      const auto upper = [](Real x, Real y, Real z, int size) {
         return static_cast<int>(std::clamp(std::ceil(std::max({x, y, z})), 0_real, Real(size)));
      };
      const int left = lower(p.x, q.x, r.x, width), right = upper(p.x, q.x, r.x, width);
      const int top = lower(p.y, q.y, r.y, height), bottom = upper(p.y, q.y, r.y, height);
      const auto invArea = 1 / area;
      const auto dzB = b.position.z - a.position.z, dzC = c.position.z - a.position.z;
      const auto depthSlope = (std::abs(dzB * ac.y - dzC * ab.y)
         + std::abs(dzC * ab.x - dzB * ac.x)) * std::abs(invArea);
      for (int y = top; y < bottom; ++y) {
         for (int x = left; x < right; ++x) {
            const Vec2 delta {x + 0.5_real - p.x, y + 0.5_real - p.y};
            const auto s = edge(delta, ac) * invArea;
            const auto t = edge(ab, delta) * invArea;
            if (s < 0 or t < 0 or s + t > 1)
               continue;
            draw(x, y, a.position.z + dzB * s + dzC * t, s, t, depthSlope);
         }
      }
   }
}
