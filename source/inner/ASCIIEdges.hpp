/// Langulus::Module::ASCII
/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Langulus/Math/Color.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <string_view>

namespace Langulus::ASCII {
   inline Math::RGBAf EdgeForeground(Math::RGBAf const& surface, Real distance) {
      constexpr Real halfContrastDistance = 32;
      const auto range = distance / halfContrastDistance;
      const auto opacity = 1 / (1 + range * range);
      const auto luminance = 0.299f * surface.r + 0.587f * surface.g + 0.114f * surface.b;
      const float ink = luminance >= 0.5f ? 0.0f : 1.0f;
      const auto tint = [=](float channel) {
         return std::lerp(std::clamp(channel, 0.0f, 1.0f), ink, static_cast<float>(opacity));
      };
      return {tint(surface.r), tint(surface.g), tint(surface.b), 1.0f};
   }

   struct SlopedStroke {
      std::string_view glyph;
      int span = 0;
   };

   inline SlopedStroke SlopedEdgeGlyph(
      bool vertical, int outward, float split, auto const& depthAt
   ) {
      const auto sample = [&](int along, int across) {
         return vertical ? depthAt(outward * across, along) : depthAt(along, outward * across);
      };
      const auto advance = [&](int along, int across) -> std::optional<int> {
         const auto inside = sample(along, across);
         const auto outside = sample(along, across + 1);
         if (not inside or not outside)
            return {};
         if (*inside <= split) {
            if (*outside > split)
               return across;
            const auto next = sample(along, across + 2);
            if (next and *next > split)
               return across + 1;
         }
         else if (*outside > split) {
            const auto next = sample(along, across - 1);
            if (next and *next <= split)
               return across - 1;
         }
         return {};
      };

      constexpr int radius = 12;
      constexpr int phaseRadius = 4;
      constexpr int ambiguityRadius = 64;
      std::array<int, ambiguityRadius> left, right;
      int leftHeight = 0, rightHeight = 0;
      int span = 0;
      bool rises = false, falls = false;
      for (int i = 1; i <= radius; ++i) {
         const auto a = advance(-i, leftHeight);
         const auto b = advance( i, rightHeight);
         if (not a or not b)
            break;
         rises |= *a < leftHeight or *b > rightHeight;
         falls |= *a > leftHeight or *b < rightHeight;
         if (rises and falls)
            break;
         left[i - 1] = leftHeight = *a;
         right[i - 1] = rightHeight = *b;
         span = i;
      }

      const auto height = [&](int along) {
         return along < 0 ? left[-along - 1] : along > 0 ? right[along - 1] : 0;
      };
      const auto fit = [&](int before, int after) -> std::optional<float> {
         const int count = before + after + 1;
         int moment = 0, squared = 0, sum = 0, alongSum = 0;
         for (int i = -before; i <= after; ++i) {
            alongSum += i;
            squared += i * i;
            sum += height(i);
            moment += i * height(i);
         }
         const float slope = static_cast<float>(count * moment - alongSum * sum)
            / (count * squared - alongSum * alongSum);

         if (count > 2 * phaseRadius + 1) {
            // A repeating staircase can give a different least-squares angle
            // at each phase. Prefer a simple slope if it explains every step.
            for (int denominator = 1; denominator <= 8; ++denominator) {
               const auto numerator = static_cast<int>(std::round(slope * denominator));
               int lo = 0, hi = 0;
               for (int i = -before; i <= after; ++i) {
                  const auto residual = denominator * height(i) - i * numerator;
                  lo = std::min(lo, residual);
                  hi = std::max(hi, residual);
               }
               if (hi - lo < denominator)
                  return static_cast<float>(numerator) / denominator;
            }
         }

         const float phase = (sum - alongSum * slope) / count;
         for (int i = -before; i <= after; ++i) {
            if (std::abs(height(i) - (phase + i * slope)) > 0.65f)
               return {};
         }
         return slope;
      };
      if (span < 2)
         return {};
      auto slope = fit(span, span);
      const bool traced = slope.has_value();
      if (not slope and span > phaseRadius) {
         span = phaseRadius;
         slope = fit(span, span);
      }
      if (not slope or *slope == 0)
         return {};

      constexpr float sideBarLimit = 2.0f / 3;
      constexpr float scanlineLimit = 0.5f;
      constexpr float intermediateLimit = 0.8f;
      const auto steepness = std::abs(*slope);
      // One staircase step over the sampled baseline can change the family.
      // Look farther only near a cutoff, and keep tracing on the unclipped side.
      const auto nearLimit = [=](float limit) {
         return std::abs(steepness - limit) <= 1.0f / (2 * span);
      };
      if (traced and (vertical ? nearLimit(sideBarLimit)
         : nearLimit(scanlineLimit) or nearLimit(intermediateLimit))) {
         const auto extend = [&](int direction, auto& heights) {
            int reach = span;
            for (; reach < ambiguityRadius; ++reach) {
               const auto previous = heights[reach - 1];
               const auto next = advance(direction * (reach + 1), previous);
               if (not next or (*next - previous) * direction * *slope < 0)
                  break;
               heights[reach] = *next;
            }
            return reach;
         };
         const int before = extend(-1, left);
         const int after = extend(1, right);
         if (before + after > 2 * span) {
            if (const auto extended = fit(before, after); extended and *extended * *slope > 0)
               slope = extended;
         }
      }

      const int phaseSpan = std::min(phaseRadius, span);
      int phaseSum = 0;
      for (int i = 0; i < phaseSpan; ++i)
         phaseSum += left[i] + right[i];
      const auto offset = static_cast<float>(outward * phaseSum) / (2 * phaseSpan + 1);
      const auto fittedSteepness = std::abs(*slope);
      if (vertical and fittedSteepness <= sideBarLimit)
         return {offset < -0.17f ? "⎸" : offset > 0.17f ? "⎹" : "|", span};
      if (not vertical and fittedSteepness <= scanlineLimit) {
         constexpr std::string_view scanlines[] {"‾", "⎺", "⎻", "-", "⎼", "⎽", "_"};
         return {scanlines[std::clamp(static_cast<int>(std::round(offset * 6)) + 3, 0, 6)], span};
      }

      const bool rising = outward * *slope < 0;
      if (not vertical and fittedSteepness <= intermediateLimit)
         return {rising ? "⟋" : "⟍", span};
      return {rising ? "╱" : "╲", span};
   }

   // Samples are in row-major order, with the glyph drawn at index 4.
   inline std::string_view EdgeGlyph(
      std::array<float, 9> const& depth, float clearDepth, auto const& colorAt,
      auto const& depthAt
   ) {
      const auto center = depth[4];
      if (center == clearDepth)
         return " ";

      // Perspective depth is compressed near the far plane. Keep a floor
      // above interpolation noise without losing distant edges.
      const auto headroom = clearDepth - center;
      const auto tolerance = std::max(8 * std::numeric_limits<float>::epsilon(),
         0.005f * headroom);
      const auto lowContrast = [&](int index) {
         constexpr float threshold = 0.10f;
         const auto& a = colorAt(4);
         const auto& b = colorAt(index);
         const float r = a.r - b.r, g = a.g - b.g, bDiff = a.b - b.b;
         return r*r + g*g + bDiff*bDiff < threshold*threshold;
      };

      struct Corner {
         int acrossA, acrossB, alongA, alongB, flankA, flankB, inside;
         std::string_view glyph;
      };
      constexpr Corner corners[] {
         {1, 3, 5, 7, 2, 6, 8, "┌"},
         {1, 5, 3, 7, 0, 8, 6, "┐"},
         {7, 3, 5, 1, 0, 8, 2, "└"},
         {7, 5, 3, 1, 2, 6, 0, "┘"}
      };
      for (const auto& c : corners) {
         // The two flanks distinguish a turn from a diagonal silhouette.
         const auto farthestInside = std::max({center, depth[c.alongA], depth[c.alongB], depth[c.inside]});
         const auto nearestOutside = std::min({depth[c.acrossA], depth[c.acrossB], depth[c.flankA], depth[c.flankB]});
         const auto gap = nearestOutside - farthestInside;
         if (gap <= tolerance)
            continue;
         const auto nearestInside = std::min({center, depth[c.alongA], depth[c.alongB], depth[c.inside]});
         if ((nearestOutside == clearDepth or gap > farthestInside - nearestInside)
         and lowContrast(c.acrossA) and lowContrast(c.acrossB))
            return c.glyph;
      }

      // The stroke can lie on a tilted surface; require the gap between
      // surfaces to exceed the depth variation within the stroke.
      const auto farthest = *std::max_element(depth.begin(), depth.end());
      const auto split = center + (farthest - center) * 0.5f;
      unsigned farther = 0;
      if (farthest - center > tolerance) {
         auto nearestInside = center;
         auto farthestInside = center;
         auto nearestOutside = farthest;
         for (int i = 0; i < 9; ++i) {
            if (depth[i] > split) {
               farther |= 1u << i;
               nearestOutside = std::min(nearestOutside, depth[i]);
            }
            else {
               nearestInside = std::min(nearestInside, depth[i]);
               farthestInside = std::max(farthestInside, depth[i]);
            }
         }
         if (nearestOutside - farthestInside <= tolerance + (farthestInside - nearestInside))
            farther = 0;
      }

      if (farther) {
         constexpr unsigned diagonals = (1u << 0) | (1u << 2) | (1u << 6) | (1u << 8);
         constexpr unsigned cardinals = (1u << 1) | (1u << 3) | (1u << 5) | (1u << 7);
         std::string_view glyph;
         if ((farther & diagonals) == diagonals) {
            // Thin strokes use one bit per arm, ordered north, west, east, south.
            unsigned arms = 0;
            for (const int i : {1, 3, 5, 7})
               arms = (arms << 1) | ((farther & (1u << i)) == 0);
            constexpr std::string_view strokes[] {
               " ", "╷", "╶", "┌", "╴", "┐", "─", "┬",
               "╵", "│", "└", "├", "┘", "┤", "┴", "┼"
            };
            glyph = strokes[arms];
         }
         else if (farther == cardinals) {
            const auto diagonalGap = (depth[0] - depth[2]) + (depth[8] - depth[6]);
            glyph = std::abs(diagonalGap) > 2 * tolerance ? "⤫" : "╳";
         }
         else {
            // A single recessed diagonal is an inside rather than outside corner.
            constexpr std::array<std::string_view, 9> insideCorners {
               "╯", {}, "╰", {}, {}, {}, "╮", {}, "╭"
            };
            for (const int i : {0, 2, 6, 8}) {
               if (farther != (1u << i))
                  continue;

               const int dx = i % 3 - 1, dy = i / 3 - 1;
               const auto alongX = depthAt(2 * dx, 0), alongY = depthAt(0, 2 * dy);
               const auto outsideX = depthAt(2 * dx, dy), outsideY = depthAt(dx, 2 * dy);
               // Only a turn keeps both arms in front while the recess continues
               // behind both. A diagonal step would trace a second line here.
               if (not alongX or not alongY or not outsideX or not outsideY
               or *alongX > split or *alongY > split or *outsideX <= split or *outsideY <= split)
                  return " ";
               glyph = insideCorners[i];
               break;
            }
         }
         if (not glyph.empty()) {
            for (int i = 0; i < 9; ++i) {
               if ((farther & (1u << i)) and not lowContrast(i))
                  return " ";
            }
            return glyph;
         }
      }

      const auto bend = [&](float middle, float a, float b) {
         const auto before = a - middle;
         const auto after = b - middle;
         const auto change = before + after;
         // A plane has constant screen-space depth slope. At a depth step,
         // draw on the near side, but also keep valleys (both sides nearer).
         if (change < 0 and (before >= -tolerance or after >= -tolerance))
            return 0.0f;
         return std::abs(change);
      };

      struct Direction {
         int a, b;
         float weight, strength;
         std::string_view glyph;
      };
      const Direction directions[] {
         {3, 5, 1.0f, bend(center, depth[3], depth[5]), "│"},
         {1, 7, 1.0f, bend(center, depth[1], depth[7]), "─"},
         {2, 6, 0.5f, bend(center, depth[2], depth[6]), "╲"},
         {0, 8, 0.5f, bend(center, depth[0], depth[8]), "╱"}
      };
      const Direction* best = nullptr;
      auto score = tolerance;
      for (int i = 0; i < 4; ++i) {
         // Prefer a sharp bend across the stroke and a steady slope along it.
         const auto& edge = directions[i];
         const auto& along = directions[i ^ 1];
         const auto candidate = edge.strength * edge.weight - along.strength * along.weight;
         if (candidate > score) {
            score = candidate;
            best = &edge;
         }
      }
      if (best and (not lowContrast(best->a) or not lowContrast(best->b)))
         return " ";

      SlopedStroke stroke;
      for (const bool vertical : {false, true}) {
         const int before = vertical ? 3 : 1;
         const int after = vertical ? 5 : 7;
         const bool farBefore = (farther & (1u << before)) != 0;
         const bool farAfter = (farther & (1u << after)) != 0;
         if (farBefore != farAfter and lowContrast(before) and lowContrast(after)) {
            const auto candidate = SlopedEdgeGlyph(vertical, farBefore ? -1 : 1, split, depthAt);
            if (candidate.span > stroke.span)
               stroke = candidate;
         }
      }
      if (stroke.span)
         return stroke.glyph;
      if (not best)
         return " ";

      // Suppress weaker parallel responses across the stroke. Break ties
      // toward the nearer cell, then by scan order for equal depths.
      for (const int i : {best->a, best->b}) {
         if (depth[i] == clearDepth)
            continue;
         const auto outer = depthAt(2 * (i % 3 - 1), 2 * (i / 3 - 1));
         if (not outer)
            continue;
         const auto nearby = bend(depth[i], center, *outer);
         const auto difference = (nearby - best->strength) * best->weight;
         if (difference > tolerance or (std::abs(difference) <= tolerance
         and (depth[i] < center or (depth[i] == center and i == best->a))))
            return " ";
      }
      return best->glyph;
   }
}
